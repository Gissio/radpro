/**
 * MCU renderer
 * Core module
 *
 * (C) 2023-2025 Gissio
 *
 * License: MIT
 */

#if !defined(MCURENDERER_H)
#define MCURENDERER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Switches (defined as compiler define parameters)

#if !defined(MCURENDERER_WITHOUT_BITMAP_SUPPORT)
#define MCURENDERER_BITMAP_SUPPORT
#endif

#if !defined(MCURENDERER_WITHOUT_IMAGE_SUPPORT)
#define MCURENDERER_IMAGE_SUPPORT
#endif

// Instance

struct mr_t_;

typedef struct mr_t_ mr_t;

// Color

typedef uint16_t mr_color_t;

#define MR_COLOR_BLEND_TABLE_SIZE ((1 << 5) + 1)

// Deprecated: use MR_COLOR_BLEND_TABLE_SIZE
#define COLOR_BLEND_TABLE_SIZE MR_COLOR_BLEND_TABLE_SIZE

/**
 * Macro for converting RGB888 colors to RGB565 colors using bit truncation. Best for UIs.
 *
 * @param color_code The RGB888 color code.
 *
 * @return The RGB565 color.
 */
#define mr_get_color(color_code)                       \
    (((((((color_code) >> 16) & 0xff) >> 3) << 11) |   \
      (((((color_code) >> 8) & 0xff) >> 2) << 5) |     \
      (((((color_code) >> 0) & 0xff) >> 3) << 0)))

/**
 * Macro for converting RGB888 colors to RGB565 colors using rounding. Best color accuracy.
 *
 * @param color_code The RGB888 color code.
 *
 * @return The RGB565 color.
 */
#define mr_get_color_rounding(color_code)                             \
    ((((((((color_code) >> 16) & 0xff) * 249 + 1014) >> 11) << 11) |  \
      ((((((color_code) >> 8) & 0xff) * 253 + 505) >> 10) << 5) |     \
      ((((((color_code) >> 0) & 0xff) * 249 + 1014) >> 11) << 0)))

// Basic color palette

#define MR_COLOR_BLACK mr_get_color(0x000000)
#define MR_COLOR_RED mr_get_color(0xf7453a)
#define MR_COLOR_GREEN mr_get_color(0x4aae52)
#define MR_COLOR_YELLOW mr_get_color(0xffeb3a)
#define MR_COLOR_BLUE mr_get_color(0x2196f7)
#define MR_COLOR_PURPLE mr_get_color(0x9c28ad)
#define MR_COLOR_CYAN mr_get_color(0x00bad6)
#define MR_COLOR_WHITE mr_get_color(0xffffff)

// Geometry

typedef struct
{
    int16_t x;
    int16_t y;
} mr_point_t;

typedef struct
{
    int16_t x;
    int16_t y;
    int16_t width;
    int16_t height;
} mr_rectangle_t;

typedef enum
{
    MR_DISPLAY_ROTATION_0,
    MR_DISPLAY_ROTATION_90,
    MR_DISPLAY_ROTATION_180,
    MR_DISPLAY_ROTATION_270,
} mr_display_rotation_t;

void mr_draw_rectangle_framebuffer_monochrome_vertical(mr_t *mr,
                                                       const mr_rectangle_t *rectangle);
void mr_draw_rectangle_framebuffer_color(mr_t *mr,
                                         const mr_rectangle_t *rectangle);

// Text

// Largest width of a glyph, in pixels
#if !defined(MCURENDERER_GLYPH_WIDTH_MAX)
#define MCURENDERER_GLYPH_WIDTH_MAX 64
#endif

typedef struct
{
    // Arithmetic decoder
    const uint8_t *data;
    uint32_t range;
    uint32_t code;

    // Probabilities of the pixels
    const uint8_t *probabilities;

    int8_t boundingbox_left;
    int8_t boundingbox_bottom;
    uint8_t boundingbox_width;
    uint8_t boundingbox_height;
    uint8_t advance;
} mr_glyph_t;

typedef uint32_t mr_charcode;

typedef mr_charcode (*mr_get_charcode_callback_t)(const uint8_t **str);

bool mr_draw_string_framebuffer_monochrome_vertical(mr_t *mr,
                                                    const uint8_t *str,
                                                    const mr_rectangle_t *rectangle,
                                                    const mr_point_t *offset,
                                                    mr_get_charcode_callback_t get_charcode_callback);
bool mr_draw_string_framebuffer_color(mr_t *mr,
                                      const uint8_t *str,
                                      const mr_rectangle_t *rectangle,
                                      const mr_point_t *offset,
                                      mr_get_charcode_callback_t get_charcode_callback);
bool mr_draw_string_textbuffer(mr_t *mr,
                               const uint8_t *str,
                               const mr_rectangle_t *rectangle,
                               const mr_point_t *offset,
                               mr_get_charcode_callback_t get_charcode_callback);

// Returns the pixel at a bit index of a monochrome bitmap row
static inline bool mr_get_bitmap_pixel(const uint8_t *bitmap,
                                       uint32_t index)
{
    return (bitmap[index >> 3] >> (index & 0b111)) & 0b1;
}

void mr_draw_bitmap_framebuffer_monochrome_vertical(mr_t *mr,
                                                    const mr_rectangle_t *rectangle,
                                                    const uint8_t *bitmap);
void mr_draw_bitmap_framebuffer_color(mr_t *mr,
                                      const mr_rectangle_t *rectangle,
                                      const uint8_t *bitmap);

void mr_draw_image_framebuffer_monochrome_vertical(mr_t *mr,
                                                   const mr_rectangle_t *rectangle,
                                                   const mr_color_t *image);
void mr_draw_image_framebuffer_color(mr_t *mr,
                                     const mr_rectangle_t *rectangle,
                                     const mr_color_t *image);

// I/O

typedef void (*mr_sleep_callback_t)(uint32_t value);
typedef void (*mr_set_reset_callback_t)(bool value);
typedef void (*mr_set_chipselect_callback_t)(bool value);
typedef void (*mr_set_command_callback_t)(bool value);
typedef void (*mr_send_callback_t)(uint16_t value);

void mr_send_command(mr_t *mr,
                     uint8_t command);

void mr_send_data(mr_t *mr,
                  uint8_t value);

typedef enum
{
    MR_SEQ_SLEEP,
    MR_SEQ_SET_RESET,
    MR_SEQ_SEND_COMMAND,
    MR_SEQ_SEND_DATA,
    MR_SEQ_END,
} mr_sequence_t;

#define MR_SLEEP(value) (MR_SEQ_SLEEP), (value)
#define MR_SET_RESET(value) (MR_SEQ_SET_RESET), (value)
#define MR_SEND_COMMAND(value) (MR_SEQ_SEND_COMMAND), (value)
#define MR_SEND_DATA(value) (MR_SEQ_SEND_DATA), (value)
#define MR_END() (MR_SEQ_END)

void mr_send_sequence(mr_t *mr,
                      const uint8_t *sequence);

// Common

typedef void (*mr_draw_rectangle_callback_t)(mr_t *mr,
                                             const mr_rectangle_t *rectangle);
typedef void (*mr_draw_bitmap_callback_t)(mr_t *mr,
                                          const mr_rectangle_t *rectangle,
                                          const uint8_t *bitmap);
typedef void (*mr_draw_image_callback_t)(mr_t *mr,
                                         const mr_rectangle_t *rectangle,
                                         const mr_color_t *image);
// Returns false if the string could not be drawn
typedef bool (*mr_draw_string_callback_t)(mr_t *mr,
                                          const uint8_t *str,
                                          const mr_rectangle_t *rectangle,
                                          const mr_point_t *offset,
                                          mr_get_charcode_callback_t get_charcode_callback);
typedef void (*mr_draw_textbuffer_callback_t)(mr_t *mr,
                                              uint8_t *buffer,
                                              uint32_t buffer_pitch,
                                              mr_rectangle_t *rectangle);

struct mr_t_
{
    mr_draw_rectangle_callback_t draw_rectangle_callback;
#if defined(MCURENDERER_BITMAP_SUPPORT)
    mr_draw_bitmap_callback_t draw_bitmap_callback;
#endif
#if defined(MCURENDERER_IMAGE_SUPPORT)
    mr_draw_image_callback_t draw_image_callback;
#endif
    mr_draw_string_callback_t draw_string_callback;
    mr_draw_textbuffer_callback_t draw_textbuffer_callback;
    mr_sleep_callback_t sleep_callback;
    mr_set_reset_callback_t set_reset_callback;
    mr_set_chipselect_callback_t set_chipselect_callback;
    mr_set_command_callback_t set_command_callback;
    mr_send_callback_t send_callback;
    mr_send_callback_t send16_callback;

    int16_t display_width;
    int16_t display_height;
    mr_display_rotation_t display_rotation;
    void *display;

    void *buffer;
    uint32_t buffer_size;

    mr_color_t stroke_color;
    mr_color_t fill_color;

    mr_color_t blend_table[MR_COLOR_BLEND_TABLE_SIZE];
    const uint8_t *font;
    mr_glyph_t glyph;
};

void mr_init(mr_t *mr);

static inline void mr_set_chipselect(mr_t *mr, bool value)
{
    mr->set_chipselect_callback(value);
}

static inline void mr_set_command(mr_t *mr, bool value)
{
    mr->set_command_callback(value);
}

static inline void mr_send(mr_t *mr, uint8_t value)
{
    mr->send_callback(value);
}

static inline void mr_send16(mr_t *mr, uint16_t value)
{
    mr->send16_callback(value);
}

// API functions

/**
 * Sets the stroke/text color.
 *
 * @param mr The mcu-renderer instance.
 * @param font The text color.
 */
void mr_set_stroke_color(mr_t *mr,
                         mr_color_t color);

/**
 * Sets the fill/background color.
 *
 * @param mr The mcu-renderer instance.
 * @param color The fill color.
 */
void mr_set_fill_color(mr_t *mr,
                       mr_color_t color);

/**
 * Draws a filled rectangle with the fill color.
 *
 * @param mr The mcu-renderer instance.
 * @param rectangle The rectangle.
 */
void mr_draw_rectangle(mr_t *mr,
                       const mr_rectangle_t *rectangle);

#if defined(MCURENDERER_BITMAP_SUPPORT)
/**
 * Draws a monochrome bitmap using the stroke and fill colors.
 *
 * @param mr The mcu-renderer instance.
 * @param rectangle The rectangle.
 * @param bitmap The bitmap data.
 */
void mr_draw_bitmap(mr_t *mr,
                    const mr_rectangle_t *rectangle,
                    const uint8_t *bitmap);
#endif

#if defined(MCURENDERER_IMAGE_SUPPORT)
/**
 * Draws a color RGB565 image.
 *
 * @param mr The mcu-renderer instance.
 * @param rectangle The rectangle.
 * @param image The image data.
 */
void mr_draw_image(mr_t *mr,
                   const mr_rectangle_t *rectangle,
                   const mr_color_t *image);
#endif

/**
 * Sets the font.
 *
 * @param mr The mcu-renderer instance.
 * @param font The font.
 */
void mr_set_font(mr_t *mr,
                 const uint8_t *font);

/**
 * Draws a C-string.
 *
 * @param mr The mcu-renderer instance.
 * @param str The string.
 * @param rectangle The rectangle containing the text.
 * @param offset The upper (ascent) left corner of the text relative to the text rectangle.
 *
 * @return false if the text could not be drawn completely: the display's text
 * buffer is smaller than the font's bounding box (width * height bytes), and
 * nothing is drawn, or a glyph extends outside the font's bounding box, and the
 * pixels outside are clipped.
 */
bool mr_draw_text(mr_t *mr,
                  const char *str,
                  const mr_rectangle_t *rectangle,
                  const mr_point_t *offset);

/**
 * Draws a UTF-8 string.
 *
 * @param mr The mcu-renderer instance.
 * @param str The string.
 * @param rectangle The rectangle containing the text.
 * @param offset The upper (ascent) left corner of the text relative to the text rectangle.
 *
 * @return false if the text could not be drawn (see mr_draw_text()).
 */
bool mr_draw_utf8_text(mr_t *mr,
                       const uint8_t *str,
                       const mr_rectangle_t *rectangle,
                       const mr_point_t *offset);

/**
 * Draws a UTF-16 string.
 *
 * @param mr The mcu-renderer instance.
 * @param str The string.
 * @param rectangle The rectangle containing the text.
 * @param offset The upper (ascent) left corner of the text relative to the text rectangle.
 *
 * @return false if the text could not be drawn (see mr_draw_text()).
 */
bool mr_draw_utf16_text(mr_t *mr,
                        const uint16_t *str,
                        const mr_rectangle_t *rectangle,
                        const mr_point_t *offset);

/**
 * Returns the pixel width of a C-string.
 *
 * The pixel width is calculated adding the respective glyph widths.
 *
 * @param mr The mcu-renderer instance.
 * @param str The string.
 *
 * @return The pixel width.
 */
int16_t mr_get_text_width(mr_t *mr,
                          const char *str);

/**
 * Returns the pixel width of a UTF-8 string.
 *
 * The pixel width is calculated adding the respective glyph widths.
 *
 * @param mr The mcu-renderer instance.
 * @param str The string.
 *
 * @return The pixel width.
 */
int16_t mr_get_utf8_text_width(mr_t *mr,
                               const uint8_t *str);

/**
 * Returns the pixel width of a UTF-16 string.
 *
 * The pixel width is calculated adding the respective glyph widths.
 *
 * @param mr The mcu-renderer instance.
 * @param str The string.
 *
 * @return The pixel width.
 */
int16_t mr_get_utf16_text_width(mr_t *mr,
                                const uint16_t *str);

/**
 * Returns the current font's cap height (height of uppercase A).
 *
 * @param mr The mcu-renderer instance.
 *
 * @return The cap height.
 */
int16_t mr_get_cap_height(mr_t *mr);

/**
 * Returns the current font's ascent (baseline to top of line).
 *
 * @param mr The mcu-renderer instance.
 *
 * @return The ascent.
 */
int16_t mr_get_ascent(mr_t *mr);

/**
 * Returns the current font's descent (bottom of line to baseline).
 *
 * @param mr The mcu-renderer instance.
 *
 * @return The descent.
 */
int16_t mr_get_descent(mr_t *mr);

/**
 * Returns the current font's line height (ascent + descent).
 *
 * @param mr The mcu-renderer instance.
 *
 * @return The line height.
 */
int16_t mr_get_line_height(mr_t *mr);

#ifdef __cplusplus
}
#endif

#endif
