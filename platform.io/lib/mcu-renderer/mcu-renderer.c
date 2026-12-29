/*
 * MCU renderer
 * Core module
 *
 * (C) 2023-2026 Gissio
 *
 * License: MIT
 */

#include "mcu-renderer.h"

#define MR_FONT_HEADER_SIZE 22

// Forces inlining of per-pixel helpers, which -Os would otherwise keep out of
// line when they have several callers
#if defined(__GNUC__)
#define MR_ALWAYS_INLINE inline __attribute__((always_inline))
#define MR_NO_INLINE __attribute__((noinline))
#elif defined(_MSC_VER)
#define MR_ALWAYS_INLINE __forceinline
#define MR_NO_INLINE __declspec(noinline)
#else
#define MR_ALWAYS_INLINE inline
#define MR_NO_INLINE
#endif

typedef struct
{
    int16_t font_cap_height;
    int16_t font_ascent;
    int16_t font_descent;
    int16_t font_boundingbox_left;
    int16_t font_boundingbox_bottom;
    int16_t font_boundingbox_width;
    int16_t font_boundingbox_height;

    uint8_t glyph_boundingbox_left_bitnum;
    uint8_t glyph_boundingbox_bottom_bitnum;
    uint8_t glyph_boundingbox_width_bitnum;
    uint8_t glyph_boundingbox_height_bitnum;
    uint8_t glyph_advance_bitnum;
    uint8_t glyph_pixel_bitnum;
    // Size of the probability tables that follow the header
    int16_t font_probabilities_size;
} mr_font_header_t;

static inline const mr_font_header_t *mr_get_font_header(mr_t *mr)
{
    return (const mr_font_header_t *)mr->font;
}

// Text decoding

static mr_charcode mr_decode_c_string(const uint8_t **strp)
{
    const uint8_t *str = *strp;
    *strp += 1;

    return *str;
}

static mr_charcode mr_decode_utf8(const uint8_t **strp)
{
    const uint8_t *str = *strp;
    uint8_t lead = str[0];
    uint32_t length = 1;
    mr_charcode codepoint = lead;

    if (lead & 0x80)
    {
        // The number of leading 1 bits is the sequence length
        uint32_t mask = 0x40;
        for (; lead & mask; mask >>= 1)
            length++;

        if ((length < 2) || (length > 4))
            return 0;

        codepoint = lead & (mask - 1);
    }

    for (uint32_t i = 1; i < length; i++)
    {
        if ((str[i] >> 6) != 0x02)
            return 0;
        codepoint = (codepoint << 6) | (str[i] & 0x3f);
    }

    *strp += length;

    return codepoint;
}

static mr_charcode mr_decode_utf16(const uint8_t **strp)
{
    const uint16_t *str = (const uint16_t *)*strp;
    uint16_t highSurrogate = str[0];

    if ((highSurrogate >> 11) != 0x1b)
    {
        *strp += 2;

        return highSurrogate;
    }
    else
    {
        uint16_t lowSurrogate = str[1];
        if (((highSurrogate >> 10) != 0x36) &&
            ((lowSurrogate >> 10) != 0x37))
            return 0;

        *strp += 4;

        return (0x10000 +
                ((highSurrogate & 0x3ff) << 10 |
                 (lowSurrogate & 0x3ff)));
    }
}

// Data decoding

static int16_t mr_get_short(const int16_t *data)
{
    const uint8_t *data_bytes = (uint8_t *)data;

    int16_t value = (data_bytes[0] << 8) | data_bytes[1];

    return value;
}

static int32_t mr_get_variable_length_word(const uint8_t **data)
{
    int32_t value = 0;

    while (true)
    {
        uint8_t n = **data;

        value = (value << 7) | (n & 0x7f);

        (*data)++;

        if (!(n & 0x80))
            break;
    }

    return value;
}

// Geometry

// Converts drawing coordinates to framebuffer coordinates. display_width and
// display_height are the physical (unrotated) display size.
static MR_ALWAYS_INLINE void mr_rotate_point(mr_t *mr,
                                             int32_t *x,
                                             int32_t *y)
{
    // Rotating by 180 degrees mirrors both axes, by 90 and 270 degrees swaps
    // the axes and mirrors one
    int32_t point_x = *x;

    if (mr->display_rotation & 1)
    {
        *x = *y;
        *y = point_x;
    }
    if ((mr->display_rotation == MR_DISPLAY_ROTATION_90) ||
        (mr->display_rotation == MR_DISPLAY_ROTATION_180))
        *x = mr->display_width - 1 - *x;
    if (mr->display_rotation >= MR_DISPLAY_ROTATION_180)
        *y = mr->display_height - 1 - *y;
}

static inline int16_t mr_min(int16_t a,
                             int16_t b)
{
    return (a < b) ? a : b;
}

static inline int16_t mr_max(int16_t a,
                             int16_t b)
{
    return (a > b) ? a : b;
}

// I/O

static void mr_send_byte(mr_t *mr,
                         uint8_t value,
                         bool is_command)
{
    mr_set_command(mr, is_command);
    mr_send(mr, value);
}

void mr_send_command(mr_t *mr,
                     uint8_t command)
{
    mr_send_byte(mr, command, true);
}

void mr_send_data(mr_t *mr,
                  uint8_t value)
{
    mr_send_byte(mr, value, false);
}

void mr_send_sequence(mr_t *mr,
                      const uint8_t *sequence)
{
    mr_set_chipselect(mr, true);

    // MR_END() has no value byte
    mr_sequence_t sequenceCommand;
    while ((sequenceCommand = *sequence++) != MR_SEQ_END)
    {
        uint8_t value = *sequence++;

        if (sequenceCommand == MR_SEQ_SLEEP)
            mr->sleep_callback(value);
        else if (sequenceCommand == MR_SEQ_SET_RESET)
            mr->set_reset_callback(value);
        else
            // MR_SEQ_SEND_COMMAND or MR_SEQ_SEND_DATA
            mr_send_byte(mr, value, sequenceCommand == MR_SEQ_SEND_COMMAND);
    }

    mr_set_chipselect(mr, false);
}

// Framebuffer pixels

// Sets a monochrome framebuffer pixel. A color is on when its most
// significant bit is set. Not inlined: with the rotation, it is much larger
// than a call.
static MR_NO_INLINE void mr_set_pixel_framebuffer_monochrome_vertical(mr_t *mr,
                                                                      int32_t x,
                                                                      int32_t y,
                                                                      mr_color_t color)
{
    mr_rotate_point(mr, &x, &y);
    uint8_t *buffer = (uint8_t *)mr->buffer +
                      (y >> 3) * mr->display_width +
                      x;
    uint8_t mask = 1 << (y & 0b111);

    if (color >> 15)
        *buffer |= mask;
    else
        *buffer &= ~mask;
}

static MR_ALWAYS_INLINE void mr_set_pixel_framebuffer_color(mr_t *mr,
                                                            int32_t x,
                                                            int32_t y,
                                                            mr_color_t color)
{
    mr_rotate_point(mr, &x, &y);
    mr_color_t *buffer = (mr_color_t *)mr->buffer +
                         y * mr->display_width +
                         x;

    *buffer = color;
}

// Rectangle rendering

void mr_draw_rectangle_framebuffer_monochrome_vertical(mr_t *mr,
                                                       const mr_rectangle_t *rectangle)
{
    int32_t x, y;

    for (y = rectangle->y;
         y < rectangle->y + rectangle->height;
         y++)
    {
        for (x = rectangle->x;
             x < rectangle->x + rectangle->width;
             x++)
            mr_set_pixel_framebuffer_monochrome_vertical(mr, x, y, mr->fill_color);
    }
}

void mr_draw_rectangle_framebuffer_color(mr_t *mr,
                                         const mr_rectangle_t *rectangle)
{
    int32_t x, y;

    for (y = rectangle->y;
         y < rectangle->y + rectangle->height;
         y++)
    {
        for (x = rectangle->x;
             x < rectangle->x + rectangle->width;
             x++)
            mr_set_pixel_framebuffer_color(mr, x, y, mr->fill_color);
    }
}

// Image rendering

// Draws a bitmap into a monochrome vertical or a color framebuffer
static MR_ALWAYS_INLINE void mr_draw_bitmap_framebuffer(mr_t *mr,
                                                        const mr_rectangle_t *rectangle,
                                                        const uint8_t *bitmap,
                                                        bool is_monochrome)
{
    int32_t x, y;

    for (y = rectangle->y;
         y < rectangle->y + rectangle->height;
         y++)
    {
        uint32_t source_index = 0;

        for (x = rectangle->x;
             x < rectangle->x + rectangle->width;
             x++)
        {
            mr_color_t color = mr_get_bitmap_pixel(bitmap, source_index++)
                                   ? mr->stroke_color
                                   : mr->fill_color;

            if (is_monochrome)
                mr_set_pixel_framebuffer_monochrome_vertical(mr, x, y, color);
            else
                mr_set_pixel_framebuffer_color(mr, x, y, color);
        }

        bitmap += ((source_index + 7) >> 3);
    }
}

void mr_draw_bitmap_framebuffer_monochrome_vertical(mr_t *mr,
                                                    const mr_rectangle_t *rectangle,
                                                    const uint8_t *bitmap)
{
    mr_draw_bitmap_framebuffer(mr, rectangle, bitmap, true);
}

void mr_draw_bitmap_framebuffer_color(mr_t *mr,
                                      const mr_rectangle_t *rectangle,
                                      const uint8_t *bitmap)
{
    mr_draw_bitmap_framebuffer(mr, rectangle, bitmap, false);
}

void mr_draw_image_framebuffer_monochrome_vertical(mr_t *mr,
                                                   const mr_rectangle_t *rectangle,
                                                   const mr_color_t *image)
{
    int32_t x, y;

    for (y = rectangle->y;
         y < rectangle->y + rectangle->height;
         y++)
    {
        for (x = rectangle->x;
             x < rectangle->x + rectangle->width;
             x++)
            mr_set_pixel_framebuffer_monochrome_vertical(mr, x, y, *image++);
    }
}

void mr_draw_image_framebuffer_color(mr_t *mr,
                                     const mr_rectangle_t *rectangle,
                                     const mr_color_t *image)
{
    int32_t x, y;

    for (y = rectangle->y;
         y < rectangle->y + rectangle->height;
         y++)
    {
        for (x = rectangle->x;
             x < rectangle->x + rectangle->width;
             x++)
            mr_set_pixel_framebuffer_color(mr, x, y, *image++);
    }
}

// Text rendering

static inline mr_color_t mr_fast_blend(uint32_t foreground_color,
                                       uint32_t background_color,
                                       uint8_t alpha)
{
    // alpha = (alpha_8bit + 4) >> 3;

    foreground_color = (foreground_color | (foreground_color << 16)) &
                       0b00000111111000001111100000011111;
    background_color = (background_color | (background_color << 16)) &
                       0b00000111111000001111100000011111;

    uint32_t result = ((((foreground_color - background_color) * alpha) >> 5) +
                       background_color) &
                      0b00000111111000001111100000011111;

    return (mr_color_t)((result >> 16) | result);
}

static void mr_update_blend_table(mr_t *mr)
{
    if ((mr->blend_table[0] == mr->fill_color) &&
        (mr->blend_table[MR_COLOR_BLEND_TABLE_SIZE - 1] == mr->stroke_color))
        return;

    for (int i = 0; i < MR_COLOR_BLEND_TABLE_SIZE; i++)
        mr->blend_table[i] = mr_fast_blend(mr->stroke_color,
                                           mr->fill_color,
                                           i);
}

// Scales a pixel value to alpha: round(value * 32 / max)
#if defined(__ARM_FEATURE_IDIV)

static inline uint8_t mr_get_alpha(uint8_t pixel_bitnum,
                                   uint8_t value)
{
    uint32_t max_value = (1U << pixel_bitnum) - 1;

    return (value * 32 + max_value / 2) / max_value;
}

#else

// Without a hardware divider: (value * factor + 128) >> 8 is exact for every
// value of 1 to 8 bpp
static const uint16_t mr_alpha_factors[] = {
    8189, 2727, 1167, 544, 264, 128, 64, 32};

static inline uint8_t mr_get_alpha(uint8_t pixel_bitnum,
                                   uint8_t value)
{
    return (value * mr_alpha_factors[pixel_bitnum - 1] + 128) >> 8;
}

#endif

// Glyph decoding (see tools/fontconv.py for the format)

// Decodes one bit, which is 1 with the given probability (in 1/256)
static MR_NO_INLINE uint32_t mr_get_glyph_bit(mr_glyph_t *glyph,
                                              uint32_t probability)
{
    while (glyph->range < (1U << 24))
    {
        glyph->range <<= 8;
        glyph->code = (glyph->code << 8) | *glyph->data++;
    }

    uint32_t bound = (glyph->range >> 8) * probability;

    if (glyph->code < bound)
    {
        glyph->range = bound;

        return 1;
    }
    else
    {
        glyph->range -= bound;
        glyph->code -= bound;

        return 0;
    }
}

// Pixel levels: 0 (black), 1 (gray) or, as the highest level, white. Fonts of
// 1 bpp have no gray, so they have 2 levels.
#define MR_GLYPH_LEVELS_MAX 3

// Neighborhoods of a pixel in fonts with gray: levels of the left, top and
// top-left pixels, and whether the top-right pixel is not black
#define MR_GLYPH_CONTEXTS (MR_GLYPH_LEVELS_MAX * MR_GLYPH_LEVELS_MAX * MR_GLYPH_LEVELS_MAX * 2)

// Levels of a row of pixels, and of a black pixel after the last one
#if defined(MCURENDERER_GLYPH_WIDTH_MAX)

// One byte per level: smaller and faster code, for glyphs up to this width
#define MR_GLYPH_LEVELS_SIZE (MCURENDERER_GLYPH_WIDTH_MAX + 1)

static MR_ALWAYS_INLINE uint32_t mr_get_glyph_level(const uint8_t *levels,
                                                    uint32_t x)
{
    return levels[x];
}

static MR_ALWAYS_INLINE void mr_set_glyph_level(uint8_t *levels,
                                                uint32_t x,
                                                uint32_t level)
{
    levels[x] = level;
}

#else

// Four levels per byte: holds glyphs of any width, as widths are 8 bits
#define MR_GLYPH_LEVELS_SIZE (256 / 4)

static MR_ALWAYS_INLINE uint32_t mr_get_glyph_level(const uint8_t *levels,
                                                    uint32_t x)
{
    return (levels[x / 4] >> (2 * (x % 4))) & 0b11;
}

static MR_ALWAYS_INLINE void mr_set_glyph_level(uint8_t *levels,
                                                uint32_t x,
                                                uint32_t level)
{
    uint32_t shift = 2 * (x % 4);

    levels[x / 4] = (levels[x / 4] & ~(0b11 << shift)) | (level << shift);
}

#endif

typedef struct
{
    mr_glyph_t *glyph;

    uint32_t pixel_white;
    uint32_t level_num;

    int32_t x;
    uint32_t left_level;
    uint32_t top_left_level;

    // Levels of the last row: from x on, those of the row above
    uint8_t levels[MR_GLYPH_LEVELS_SIZE];
} mr_glyph_decoder_t;

static void mr_init_glyph_decoder(mr_t *mr,
                                  mr_glyph_decoder_t *decoder)
{
    uint32_t pixel_white = (1U << mr_get_font_header(mr)->glyph_pixel_bitnum) - 1;

    decoder->glyph = &mr->glyph;
    decoder->pixel_white = pixel_white;
    decoder->level_num = (pixel_white == 1) ? 2 : MR_GLYPH_LEVELS_MAX;
    decoder->x = 0;
    decoder->left_level = 0;
    decoder->top_left_level = 0;

    for (uint32_t i = 0; i < sizeof(decoder->levels); i++)
        decoder->levels[i] = 0;
}

// Returns the next pixel of the current glyph
static uint32_t mr_get_glyph_pixel(mr_glyph_decoder_t *decoder)
{
    mr_glyph_t *glyph = decoder->glyph;
    uint32_t pixel_white = decoder->pixel_white;
    uint32_t level_num = decoder->level_num;
    int32_t x = decoder->x;
    uint32_t top_level = mr_get_glyph_level(decoder->levels, x);

    uint32_t context = decoder->left_level;
    context = context * level_num + top_level;
    context = context * level_num + decoder->top_left_level;
    context = context * 2 + (mr_get_glyph_level(decoder->levels, x + 1) != 0);

    // The level is that of the left pixel, or one of the next ones, cyclically
    const uint8_t *probabilities = glyph->probabilities;
    uint32_t level = decoder->left_level;
    if (!mr_get_glyph_bit(glyph, probabilities[context]))
    {
        level++;
        if (level_num == MR_GLYPH_LEVELS_MAX)
            level += mr_get_glyph_bit(glyph, probabilities[MR_GLYPH_CONTEXTS + context]);
        if (level >= level_num)
            level -= level_num;
    }

    uint32_t value = 0;
    if (level == (level_num - 1))
        value = pixel_white;
    else if (level)
    {
        // Gray: bits from the most significant one, after a leading 1
        value = 1;
        while (value <= pixel_white)
            value = 2 * value + mr_get_glyph_bit(glyph, probabilities[2 * MR_GLYPH_CONTEXTS + value]);
        value &= pixel_white;
    }

    mr_set_glyph_level(decoder->levels, x, level);
    decoder->left_level = level;
    decoder->top_left_level = top_level;

    if (++decoder->x >= glyph->boundingbox_width)
    {
        decoder->x = 0;
        decoder->left_level = 0;
        decoder->top_left_level = 0;
    }

    return value;
}

// Returns the screen position of the current glyph's top-left pixel
static mr_point_t mr_get_glyph_position(mr_t *mr,
                                        const mr_point_t *pen)
{
    return (mr_point_t){
        pen->x + mr->glyph.boundingbox_left,
        pen->y - (mr->glyph.boundingbox_bottom + mr->glyph.boundingbox_height)};
}

// Glyph drawing

// Draws the glyph into a monochrome vertical framebuffer, where every non-blank
// pixel is set to the stroke color, or into a color framebuffer, where pixels
// are blended
static MR_ALWAYS_INLINE void mr_draw_glyph_framebuffer(mr_t *mr,
                                                       const mr_point_t *pen,
                                                       const mr_rectangle_t *rectangle,
                                                       bool is_monochrome)
{
    mr_glyph_decoder_t decoder;
    mr_init_glyph_decoder(mr, &decoder);

    uint8_t pixel_bitnum = mr_get_font_header(mr)->glyph_pixel_bitnum;

    // Drawing coordinates of the glyph
    mr_point_t position = mr_get_glyph_position(mr, pen);
    int32_t right = position.x + mr->glyph.boundingbox_width;
    int32_t bottom = position.y + mr->glyph.boundingbox_height;

    for (int32_t y = position.y; y < bottom; y++)
    {
        for (int32_t x = position.x; x < right; x++)
        {
            uint32_t value = mr_get_glyph_pixel(&decoder);

            if (value &&
                (x >= rectangle->x) &&
                (x < rectangle->x + rectangle->width) &&
                (y >= rectangle->y) &&
                (y < rectangle->y + rectangle->height))
            {
                if (is_monochrome)
                    mr_set_pixel_framebuffer_monochrome_vertical(mr, x, y, mr->stroke_color);
                else
                    mr_set_pixel_framebuffer_color(mr, x, y, mr->blend_table[mr_get_alpha(pixel_bitnum, value)]);
            }
        }
    }
}

static void mr_draw_glyph_framebuffer_monochrome_vertical(mr_t *mr,
                                                          const mr_point_t *pen,
                                                          const mr_rectangle_t *rectangle)
{
    mr_draw_glyph_framebuffer(mr, pen, rectangle, true);
}

static void mr_draw_glyph_framebuffer_color(mr_t *mr,
                                            const mr_point_t *pen,
                                            const mr_rectangle_t *rectangle)
{
    mr_draw_glyph_framebuffer(mr, pen, rectangle, false);
}

// Draws the glyph's alpha values into the text buffer at buffer coordinates
// (left, top), keeping the maximum where glyphs overlap. Pixels outside the
// buffer are clipped. Returns false if any of the glyph's non-blank pixels were
// clipped.
static bool mr_draw_glyph_textbuffer(mr_t *mr,
                                     int32_t left,
                                     int32_t top,
                                     int32_t buffer_pitch,
                                     int32_t buffer_height)
{
    int32_t right = left + mr->glyph.boundingbox_width;
    int32_t bottom = top + mr->glyph.boundingbox_height;

    mr_glyph_decoder_t decoder;
    mr_init_glyph_decoder(mr, &decoder);

    uint8_t pixel_bitnum = mr_get_font_header(mr)->glyph_pixel_bitnum;

    bool is_clipped = false;

    for (int32_t y = top; y < bottom; y++)
    {
        for (int32_t x = left; x < right; x++)
        {
            uint32_t value = mr_get_glyph_pixel(&decoder);
            if (!value)
                continue;

            // Unsigned compares also reject negative coordinates
            if (((uint32_t)x < (uint32_t)buffer_pitch) &&
                ((uint32_t)y < (uint32_t)buffer_height))
            {
                uint8_t alpha = mr_get_alpha(pixel_bitnum, value);
                uint8_t *buffer = (uint8_t *)mr->buffer +
                                  buffer_pitch * y +
                                  x;

                if (*buffer < alpha)
                    *buffer = alpha;
            }
            else
                is_clipped = true;
        }
    }

    return !is_clipped;
}

// Text processing

// Starts decoding a glyph: gets its metrics
static void mr_get_glyph_metrics(mr_t *mr,
                                 const uint8_t *data)
{
    const mr_font_header_t *font_header = mr_get_font_header(mr);
    const uint8_t *probabilities = mr->font + MR_FONT_HEADER_SIZE;
    mr_glyph_t *glyph = &mr->glyph;

    // The first bit loads the code
    glyph->data = data;
    glyph->range = 1;
    glyph->code = 0;

    // Fields: left, bottom, width, height, advance
    const uint8_t *field_bitnum = &font_header->glyph_boundingbox_left_bitnum;
    uint8_t *field = (uint8_t *)&glyph->boundingbox_left;

    for (uint32_t i = 0; i < 5; i++)
    {
        uint32_t value = 0;

        for (uint32_t j = field_bitnum[i]; j; j--)
            value = 2 * value + mr_get_glyph_bit(glyph, *probabilities++);

        field[i] = value;
    }

    // Left and bottom are relative to the font's bounding box
    glyph->boundingbox_left += mr_get_short(&font_header->font_boundingbox_left);
    glyph->boundingbox_bottom += mr_get_short(&font_header->font_boundingbox_bottom);

    glyph->probabilities = probabilities;
}

static bool mr_get_glyph(mr_t *mr,
                         mr_charcode charcode)
{
    // Search block
    const uint8_t *block_end = mr->font + MR_FONT_HEADER_SIZE +
                               mr_get_short(&mr_get_font_header(mr)->font_probabilities_size);
    const uint8_t *block = block_end;
    mr_charcode block_charcode = 0;

    while (true)
    {
        const uint8_t *block_next = block_end;

        uint32_t block_offset =
            mr_get_variable_length_word(&block_next);
        if (block_offset == 0)
            break;

        mr_charcode block_charcode_next =
            mr_get_variable_length_word(&block_next);
        if (charcode < block_charcode_next)
            break;

        block = block_next;
        block_end = block_next + block_offset;
        block_charcode = block_charcode_next;
    }

    // Search glyph
    while (block < block_end)
    {
        int32_t glyph_size = mr_get_variable_length_word(&block);

        if (block_charcode == charcode)
        {
            mr_get_glyph_metrics(mr, block);

            return true;
        }

        block_charcode++;
        block += glyph_size;
    }

    return false;
}

// Decodes the next character and loads its glyph, skipping characters missing
// from the font. Returns false at the end of the string.
static bool mr_get_next_glyph(mr_t *mr,
                              const uint8_t **str,
                              mr_get_charcode_callback_t get_charcode_callback)
{
    while (true)
    {
        mr_charcode charcode = get_charcode_callback(str);

        if (!charcode)
            return false;

        if (mr_get_glyph(mr, charcode))
            return true;
    }
}

static int16_t mr_get_string_width(mr_t *mr,
                                   const uint8_t *str,
                                   mr_get_charcode_callback_t get_charcode_callback)
{
    int16_t width = 0;

    while (mr_get_next_glyph(mr, &str, get_charcode_callback))
        width += mr->glyph.advance;

    return width;
}

static inline mr_rectangle_t mr_get_font_boundingbox(mr_t *mr)
{
    const mr_font_header_t *font_header = mr_get_font_header(mr);

    return (mr_rectangle_t){
        mr_get_short(&font_header->font_boundingbox_left),
        mr_get_short(&font_header->font_boundingbox_bottom),
        mr_get_short(&font_header->font_boundingbox_width),
        mr_get_short(&font_header->font_boundingbox_height)};
}

typedef void (*mr_draw_framebuffer_glyph_t)(mr_t *mr,
                                           const mr_point_t *pen,
                                           const mr_rectangle_t *rectangle);

static bool mr_draw_string_framebuffer(mr_t *mr,
                                       const uint8_t *str,
                                       const mr_rectangle_t *rectangle,
                                       const mr_point_t *offset,
                                       mr_get_charcode_callback_t get_charcode_callback,
                                       mr_draw_framebuffer_glyph_t draw_glyph)
{
    mr_draw_rectangle(mr, rectangle);

    mr_point_t pen = {
        rectangle->x + offset->x,
        rectangle->y + offset->y + mr_get_ascent(mr)};

    while (mr_get_next_glyph(mr, &str, get_charcode_callback))
    {
        draw_glyph(mr,
                   &pen,
                   rectangle);

        pen.x += mr->glyph.advance;
    }

    return true;
}

bool mr_draw_string_framebuffer_monochrome_vertical(mr_t *mr,
                                                    const uint8_t *str,
                                                    const mr_rectangle_t *rectangle,
                                                    const mr_point_t *offset,
                                                    mr_get_charcode_callback_t get_charcode_callback)
{
    return mr_draw_string_framebuffer(mr,
                                      str,
                                      rectangle,
                                      offset,
                                      get_charcode_callback,
                                      mr_draw_glyph_framebuffer_monochrome_vertical);
}

bool mr_draw_string_framebuffer_color(mr_t *mr,
                                      const uint8_t *str,
                                      const mr_rectangle_t *rectangle,
                                      const mr_point_t *offset,
                                      mr_get_charcode_callback_t get_charcode_callback)
{
    mr_update_blend_table(mr);

    return mr_draw_string_framebuffer(mr,
                                      str,
                                      rectangle,
                                      offset,
                                      get_charcode_callback,
                                      mr_draw_glyph_framebuffer_color);
}

// A coordinate beyond any edge of the text rectangle
#define MR_FAR 0x40000000

// Draws the rectangle from (left, top) to (right, bottom), exclusive, clipped
// to the text rectangle: from the text buffer, which starts at (left, top), or
// with the fill color if buffer_pitch is 0
static void mr_draw_textbuffer_rectangle(mr_t *mr,
                                         const mr_rectangle_t *rectangle,
                                         int32_t left,
                                         int32_t top,
                                         int32_t right,
                                         int32_t bottom,
                                         int32_t buffer_pitch)
{
    int32_t rectangle_right = rectangle->x + rectangle->width;
    int32_t rectangle_bottom = rectangle->y + rectangle->height;

    int32_t clipped_left = (left > rectangle->x) ? left : rectangle->x;
    int32_t clipped_top = (top > rectangle->y) ? top : rectangle->y;
    if (right > rectangle_right)
        right = rectangle_right;
    if (bottom > rectangle_bottom)
        bottom = rectangle_bottom;

    if ((clipped_left >= right) || (clipped_top >= bottom))
        return;

    mr_rectangle_t draw_rectangle = {
        clipped_left,
        clipped_top,
        right - clipped_left,
        bottom - clipped_top};

    if (buffer_pitch)
        mr->draw_textbuffer_callback(mr,
                                     (uint8_t *)mr->buffer +
                                         buffer_pitch * (clipped_top - top) +
                                         (clipped_left - left),
                                     buffer_pitch,
                                     &draw_rectangle);
    else
        mr_draw_rectangle(mr, &draw_rectangle);
}

// Renders the string through a text buffer of buffer_pitch x font bounding box
// height pixels. The buffer holds the columns from the left edge of the oldest
// glyph not yet sent to the display. When the next glyph doesn't fit, the
// columns left of that glyph are sent, the remaining columns are moved to the
// start of the buffer, and blank space up to the glyph is filled directly, so
// a buffer of one font bounding box always holds the next glyph. Blank space
// left and right of the text is filled the same way.
//
// The buffer must be zero outside the columns in use: the user provides it
// zero-filled, and each draw clears the columns it used.
bool mr_draw_string_textbuffer(mr_t *mr,
                               const uint8_t *str,
                               const mr_rectangle_t *rectangle,
                               const mr_point_t *offset,
                               mr_get_charcode_callback_t get_charcode_callback)
{
    mr_rectangle_t font_boundingbox = mr_get_font_boundingbox(mr);

    // The text buffer must hold at least one font bounding box
    int32_t buffer_height = font_boundingbox.height;
    int32_t buffer_pitch = (buffer_height > 0)
                               ? (int32_t)(mr->buffer_size / (uint32_t)buffer_height)
                               : 0;
    if (buffer_pitch < font_boundingbox.width)
        return false;

    // Pen in buffer coordinates; the baseline is at the font's top
    int32_t pen_x = offset->x;
    int32_t pen_y = font_boundingbox.y + font_boundingbox.height;
    // Buffer start in screen coordinates, and number of buffer columns in use
    int32_t buffer_x = rectangle->x;
    int32_t buffer_y = rectangle->y + offset->y + mr_get_ascent(mr) - pen_y;
    int32_t buffer_bottom = buffer_y + buffer_height;
    int32_t buffer_width = 0;

    bool is_complete = true;

    mr_update_blend_table(mr);

    while (true)
    {
        bool has_glyph = mr_get_next_glyph(mr, &str, get_charcode_callback);
        int32_t glyph_left = pen_x + mr->glyph.boundingbox_left;
        int32_t glyph_right = glyph_left + mr->glyph.boundingbox_width;

        // Number of columns to shift the buffer left by
        int32_t shift;
        if (!has_glyph)
        {
            // End of string: send the whole buffer, and fill up to the
            // right edge of the text rectangle
            shift = MR_FAR;
        }
        else if (!mr->glyph.boundingbox_width ||
                 !mr->glyph.boundingbox_height)
        {
            // Glyph without pixels
            pen_x += mr->glyph.advance;

            continue;
        }
        else if (!buffer_width)
            // Empty buffer: start it at the glyph's left edge
            shift = glyph_left;
        else if (glyph_right > buffer_pitch)
            // Glyph doesn't fit: send the columns left of it. Columns
            // already sent can't be reused, so a glyph extending left of
            // the buffer is clipped.
            shift = (glyph_left > 0) ? glyph_left : 0;
        else
            shift = 0;

        if (shift > 0)
        {
            int32_t draw_width = (shift < buffer_width)
                                     ? shift
                                     : buffer_width;
            int32_t move_width = buffer_width - draw_width;

            mr_draw_textbuffer_rectangle(mr,
                                         rectangle,
                                         buffer_x,
                                         buffer_y,
                                         buffer_x + draw_width,
                                         buffer_bottom,
                                         buffer_pitch);

            // Blank space between the buffer and the glyph or the right
            // edge
            mr_draw_textbuffer_rectangle(mr,
                                         rectangle,
                                         buffer_x + buffer_width,
                                         buffer_y,
                                         buffer_x + shift,
                                         buffer_bottom,
                                         0);

            // Move the columns the glyph overlaps to the buffer start, and
            // clear the rest
            uint8_t *line = mr->buffer;
            for (int32_t y = 0; y < buffer_height; y++)
            {
                // Forward copy: the source is right of the destination
                for (int32_t x = 0; x < buffer_width; x++)
                    line[x] = (x < move_width) ? line[x + draw_width] : 0;
                line += buffer_pitch;
            }

            buffer_width = move_width;
        }

        buffer_x += shift;

        if (!has_glyph)
            break;

        pen_x -= shift;
        glyph_left -= shift;
        glyph_right -= shift;

        is_complete &= mr_draw_glyph_textbuffer(mr,
                                                glyph_left,
                                                pen_y -
                                                    (mr->glyph.boundingbox_bottom +
                                                     mr->glyph.boundingbox_height),
                                                buffer_pitch,
                                                buffer_height);

        if (glyph_right > buffer_pitch)
            glyph_right = buffer_pitch;
        if (glyph_right > buffer_width)
            buffer_width = glyph_right;

        pen_x += mr->glyph.advance;
    }

    // Fill the text rectangle above and below the text
    mr_draw_textbuffer_rectangle(mr,
                                 rectangle,
                                 -MR_FAR,
                                 -MR_FAR,
                                 MR_FAR,
                                 buffer_y,
                                 0);
    mr_draw_textbuffer_rectangle(mr,
                                 rectangle,
                                 -MR_FAR,
                                 buffer_bottom,
                                 MR_FAR,
                                 MR_FAR,
                                 0);

    return is_complete;
}

// Internal functions

void mr_init(mr_t *mr)
{
    // Not memset(): some C libraries' versions are much larger than this loop
    uint8_t *data = (uint8_t *)mr;
    for (uint32_t i = 0; i < sizeof(mr_t); i++)
        data[i] = 0;
}

// API functions

void mr_set_stroke_color(mr_t *mr,
                         mr_color_t color)
{
    mr->stroke_color = color;
}

void mr_set_fill_color(mr_t *mr,
                       mr_color_t color)
{
    mr->fill_color = color;
}

void mr_draw_rectangle(mr_t *mr,
                       const mr_rectangle_t *rectangle)
{
    mr->draw_rectangle_callback(mr, rectangle);
}

void mr_set_font(mr_t *mr,
                 const uint8_t *font)
{
    mr->font = font;
}

bool mr_draw_text(mr_t *mr,
                  const char *str,
                  const mr_rectangle_t *rectangle,
                  const mr_point_t *offset)
{
    return mr->draw_string_callback(mr,
                                    (const uint8_t *)str,
                                    rectangle,
                                    offset,
                                    mr_decode_c_string);
}

bool mr_draw_utf8_text(mr_t *mr,
                       const uint8_t *str,
                       const mr_rectangle_t *rectangle,
                       const mr_point_t *offset)
{
    return mr->draw_string_callback(mr,
                                    str,
                                    rectangle,
                                    offset,
                                    mr_decode_utf8);
}

bool mr_draw_utf16_text(mr_t *mr,
                        const uint16_t *str,
                        const mr_rectangle_t *rectangle,
                        const mr_point_t *offset)
{
    return mr->draw_string_callback(mr,
                                    (const uint8_t *)str,
                                    rectangle,
                                    offset,
                                    mr_decode_utf16);
}

int16_t mr_get_text_width(mr_t *mr,
                          const char *str)
{
    return mr_get_string_width(mr,
                               (const uint8_t *)str,
                               mr_decode_c_string);
}

int16_t mr_get_utf8_text_width(mr_t *mr,
                               const uint8_t *str)
{
    return mr_get_string_width(mr,
                               str,
                               mr_decode_utf8);
}

int16_t mr_get_utf16_text_width(mr_t *mr,
                                const uint16_t *str)
{
    return mr_get_string_width(mr,
                               (uint8_t *)str,
                               mr_decode_utf16);
}

int16_t mr_get_cap_height(mr_t *mr)
{
    return mr_get_short(&mr_get_font_header(mr)->font_cap_height);
}

int16_t mr_get_ascent(mr_t *mr)
{
    return mr_get_short(&mr_get_font_header(mr)->font_ascent);
}

int16_t mr_get_descent(mr_t *mr)
{
    return mr_get_short(&mr_get_font_header(mr)->font_descent);
}

int16_t mr_get_line_height(mr_t *mr)
{
    return mr_get_ascent(mr) + mr_get_descent(mr);
}

#if defined(MCURENDERER_BITMAP_SUPPORT)
void mr_draw_bitmap(mr_t *mr,
                    const mr_rectangle_t *rectangle,
                    const uint8_t *bitmap)
{
    mr->draw_bitmap_callback(mr, rectangle, bitmap);
}
#endif

#if defined(MCURENDERER_IMAGE_SUPPORT)
void mr_draw_image(mr_t *mr,
                   const mr_rectangle_t *rectangle,
                   const mr_color_t *image)
{
    mr->draw_image_callback(mr, rectangle, image);
}
#endif
