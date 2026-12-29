# MCU renderer
# fontconv
# (C) 2023-2025 Gissio

import argparse
import os
import struct

from bdflib import reader
import freetype

DEFAULT_PIXELS = 16
DEFAULT_BITS_PER_PIXEL = 4

# Codepoints that start a new block, so that looking up a Latin or Cyrillic
# letter skips fewer glyphs
BLOCK_START_CODEPOINTS = (0x41, 0x61, 0x410, 0x430)


class Glyph:
    def __init__(self, left, bottom, width, height, advance, bitmap):
        self.left = left
        self.bottom = bottom
        self.width = width
        self.height = height
        self.advance = advance

        # 8-bit coverage values, row by row from the top
        self.bitmap = bitmap


class Font:
    def __init__(self, variable_name):
        self.name = ''
        self.copyright = ''
        self.variable_name = variable_name

        self.size = None
        self.cap_height = None
        self.ascent = None
        self.descent = None
        self.pixel_bitnum = None

        self.glyphs = {}

    def get_boundingbox(self):
        """Returns left, bottom, right and top of the union of all glyphs."""
        glyphs = self.glyphs.values()

        return (min(glyph.left for glyph in glyphs),
                min(glyph.bottom for glyph in glyphs),
                max(glyph.left + glyph.width for glyph in glyphs),
                max(glyph.bottom + glyph.height for glyph in glyphs))


# Codepoint sets

def parse_codepoint_set(codepoint_set):
    """Parses a codepoint set such as "0x20,0x30-0x39" into a list."""
    codepoints = []

    for item in filter(None, codepoint_set.split(',')):
        start, separator, end = item.partition('-')
        start = int(start, 0)
        end = int(end, 0) if separator else start

        if not 0 <= start <= end:
            raise RuntimeError(f'invalid codepoint set: {item}')

        codepoints.extend(range(start, end + 1))

    return codepoints


def build_codepoint_set(codepoints):
    """Builds a codepoint set string from codepoints."""
    ranges = []

    for codepoint in sorted(codepoints):
        if ranges and codepoint == ranges[-1][1] + 1:
            ranges[-1][1] = codepoint
        else:
            ranges.append([codepoint, codepoint])

    return ','.join(hex(start) if start == end else f'{hex(start)}-{hex(end)}'
                    for start, end in ranges)


# Font loading

def get_bdf_property(bdf_font, key, default_value):
    value = bdf_font.properties.get(key.encode('utf-8'), default_value)

    return value.decode('utf-8') if isinstance(value, bytes) else value


def load_bitmap_font(path, codepoints, font):
    with open(path, 'rb') as font_file:
        bdf_font = reader.read_bdf(font_file)

    font.name = get_bdf_property(
        bdf_font, 'FAMILY_NAME', bdf_font.name.decode('utf-8'))
    weight_name = get_bdf_property(bdf_font, 'WEIGHT_NAME', '')
    if weight_name:
        font.name += ' ' + weight_name
    font.copyright = get_bdf_property(
        bdf_font, 'COPYRIGHT', bdf_font.comments)

    for bdf_glyph in bdf_font.glyphs:
        if codepoints and bdf_glyph.codepoint not in codepoints:
            continue

        width = bdf_glyph.bbW
        height = bdf_glyph.bbH
        # BDF rows are stored bottom up, with the leftmost pixel in the most
        # significant bit
        bitmap = [((bdf_glyph.data[height - 1 - y] >> (width - 1 - x)) & 1) * 255
                  for y in range(height)
                  for x in range(width)]

        font.glyphs[bdf_glyph.codepoint] = Glyph(bdf_glyph.bbX,
                                                 bdf_glyph.bbY,
                                                 width,
                                                 height,
                                                 bdf_glyph.advance,
                                                 bitmap)

    _, bottom, _, top = font.get_boundingbox()
    font.size = get_bdf_property(bdf_font, 'POINT_SIZE', bdf_font.ptSize)
    font.ascent = get_bdf_property(bdf_font, 'FONT_ASCENT', top)
    font.descent = get_bdf_property(bdf_font, 'FONT_DESCENT', -bottom)
    font.cap_height = get_bdf_property(bdf_font, 'CAP_HEIGHT', bdf_font.ptSize)
    font.pixel_bitnum = 1


def decode_sfnt_name(name):
    try:
        if name.platform_id == 1:  # Macintosh
            return name.string.decode('utf-8')
        elif name.platform_id == 3:  # Windows
            return name.string.decode('utf-16-be')
        else:
            return name.string.decode('utf-8', errors='ignore')
    except UnicodeDecodeError:
        return ''


def load_vector_font(path, codepoints, font, pixels, pixel_bitnum):
    face = freetype.Face(path)

    if face.is_scalable:
        face.set_char_size(int(64 * pixels))
    else:
        pixels = 0

    font_family = ''
    font_subfamily = ''
    for i in range(face.sfnt_name_count):
        name = face.get_sfnt_name(i)
        if name.name_id == 0:
            font.copyright = decode_sfnt_name(name)
        elif name.name_id == 1:
            font_family = decode_sfnt_name(name)
        elif name.name_id == 2:
            font_subfamily = decode_sfnt_name(name)
    if font_family:
        font.name = f'{font_family} {font_subfamily}'.strip()
    else:
        font.name = os.path.splitext(os.path.basename(path))[0]
    if pixels:
        font.name += f' {int(pixels)}'

    for codepoint, glyph_index in face.get_chars():
        if codepoints and codepoint not in codepoints:
            continue

        face.load_glyph(glyph_index, freetype.FT_LOAD_RENDER)
        bitmap = face.glyph.bitmap
        # freetype-py builds a new list each time buffer is read
        buffer = bitmap.buffer

        font.glyphs[codepoint] = Glyph(face.glyph.bitmap_left,
                                       face.glyph.bitmap_top - bitmap.rows,
                                       bitmap.width,
                                       bitmap.rows,
                                       face.glyph.advance.x // 64,
                                       [buffer[y * bitmap.pitch + x]
                                        for y in range(bitmap.rows)
                                        for x in range(bitmap.width)])

    font.size = int(pixels)
    font.cap_height = (face.size.ascender + face.size.descender) // 64
    font.ascent = face.size.ascender // 64
    font.descent = -face.size.descender // 64
    font.pixel_bitnum = pixel_bitnum


# Encoding
#
# An encoded font holds:
#
# * Header: cap height, ascent, descent, and left, bottom, width and height of
#   the font's bounding box (int16, big endian); number of bits of the glyph
#   fields (left, bottom, width, height, advance) and of a pixel (uint8); size
#   of the probability tables (int16, big endian).
# * Probability tables.
# * Blocks of glyphs with consecutive codepoints: size of the glyphs and first
#   codepoint (variable-length), glyphs. A block of size 0 ends the font.
# * Glyph: size (variable-length), data.
#
# The glyph data is a sequence of bits, compressed with an arithmetic coder: the
# better the probability of each bit is known, the less space it takes. The
# probabilities (of the bit being 1, in 1/256) are measured on the whole font:
#
# * Glyph fields, most significant bit first: one probability per bit. Left and
#   bottom are relative to the font's bounding box.
# * Pixels, row by row from the top. Each has a level: black, gray or white (0, 1
#   or 2). First bit: the level is that of the left pixel. If not, second bit:
#   it is the one after the next, cyclically, instead of the next one. If it is
#   gray, the bits of the pixel's value follow, most significant bit first. The
#   first two bits depend on the neighborhood: levels of the left, top and
#   top-left pixels, and whether the top-right pixel is not black. The value
#   bits depend on the bits before them. Fonts of 1 bpp have only two levels, so
#   only the first bit.

GLYPH_LEVELS_MAX = 3
GLYPH_CONTEXTS = 2 * GLYPH_LEVELS_MAX ** 3


def encode_variable(value):
    """Encodes an unsigned integer in groups of 7 bits, most significant first."""
    chunks = [value & 0x7f]
    while value > 0x7f:
        value >>= 7
        chunks.append(0x80 | (value & 0x7f))

    return bytes(reversed(chunks))


def get_glyph_fields(glyph, boundingbox):
    return (glyph.left - boundingbox[0],
            glyph.bottom - boundingbox[1],
            glyph.width,
            glyph.height,
            glyph.advance)


def get_glyph_bits(glyph, boundingbox, field_bitnums, pixel_bitnum):
    """Returns the bits of a glyph as (index of the probability, bit) pairs."""
    bits = []

    # Fields
    index = 0
    for value, bitnum in zip(get_glyph_fields(glyph, boundingbox),
                             field_bitnums):
        for shift in reversed(range(bitnum)):
            bits.append((index, (value >> shift) & 1))
            index += 1

    # Pixels
    same_index = index
    next_index = same_index + GLYPH_CONTEXTS
    gray_index = next_index + GLYPH_CONTEXTS

    white_value = (1 << pixel_bitnum) - 1
    level_num = min(white_value + 1, GLYPH_LEVELS_MAX)

    # Levels of a row, between a black pixel at each side
    top_levels = [0] * (glyph.width + 2)
    for y in range(glyph.height):
        levels = [0] * (glyph.width + 2)

        for x in range(glyph.width):
            value = glyph.bitmap[y * glyph.width + x] >> (8 - pixel_bitnum)
            if value == 0:
                level = 0
            elif value == white_value:
                level = level_num - 1
            else:
                level = 1
            levels[x + 1] = level

            context = levels[x]
            context = context * level_num + top_levels[x + 1]
            context = context * level_num + top_levels[x]
            context = context * 2 + (top_levels[x + 2] != 0)

            level_step = (level - levels[x]) % level_num
            bits.append((same_index + context, int(level_step == 0)))
            if level_step and level_num == GLYPH_LEVELS_MAX:
                bits.append((next_index + context, level_step - 1))

            if level not in (0, level_num - 1):
                node = 1
                for shift in reversed(range(pixel_bitnum)):
                    bit = (value >> shift) & 1
                    bits.append((gray_index + node, bit))
                    node = 2 * node + bit

        top_levels = levels

    return bits


def get_probabilities(glyphs_bits, size):
    """Returns the probability of each kind of bit being 1, in 1/256."""
    counts = [[0, 0] for _ in range(size)]
    for bits in glyphs_bits:
        for index, bit in bits:
            counts[index][bit] += 1

    return [min(max(round(256 * ones / (zeros + ones)), 1), 255)
            if zeros + ones else 128
            for zeros, ones in counts]


def encode_bits(bits, probabilities):
    """Encodes bits with an arithmetic coder. Returns the data, and the number of
    bytes the decoder reads, which may be larger."""
    low = 0
    range_ = 1
    read_size = 0

    for index, bit in bits:
        # As the decoder does
        while range_ < (1 << 24):
            low <<= 8
            range_ <<= 8
            read_size += 1

        bound = (range_ >> 8) * probabilities[index]
        if bit:
            range_ = bound
        else:
            low += bound
            range_ -= bound

    # Shortest data that is within the range whatever bytes follow it
    for size in range(read_size + 1):
        shift = 8 * (read_size - size)
        value = (low + (1 << shift) - 1) >> shift

        if ((value + 1) << shift) <= low + range_:
            return value.to_bytes(size, 'big'), read_size


def decode_bits(data, indexes, probabilities):
    """Decodes the bits with the given probability indexes, as mr_get_glyph_bit()
    does."""
    data = iter(data)
    range_ = 1
    code = 0

    bits = []
    for index in indexes:
        while range_ < (1 << 24):
            range_ <<= 8
            code = (code << 8) | next(data)

        bound = (range_ >> 8) * probabilities[index]
        if code < bound:
            range_ = bound
            bits.append(1)
        else:
            range_ -= bound
            code -= bound
            bits.append(0)

    return bits


def encode_font(font):
    boundingbox = font.get_boundingbox()
    left, bottom, right, top = boundingbox
    glyphs = [glyph for _, glyph in sorted(font.glyphs.items())]

    # The renderer keeps glyph metrics in 8 bits
    if (not all(-128 <= value <= 127
                for glyph in glyphs
                for value in (glyph.left, glyph.bottom)) or
        not all(0 <= value <= 255
                for glyph in glyphs
                for value in (glyph.width, glyph.height, glyph.advance))):
        raise RuntimeError('glyphs too large')

    field_bitnums = [max(values).bit_length()
                     for values in zip(*(get_glyph_fields(glyph, boundingbox)
                                         for glyph in glyphs))]

    probabilities_size = sum(field_bitnums)
    if font.pixel_bitnum == 1:
        probabilities_size += 2 ** 4
    else:
        probabilities_size += 2 * GLYPH_CONTEXTS + (1 << font.pixel_bitnum)

    glyphs_bits = [get_glyph_bits(glyph, boundingbox,
                                  field_bitnums, font.pixel_bitnum)
                   for glyph in glyphs]
    probabilities = get_probabilities(glyphs_bits, probabilities_size)

    encoded_font = bytearray(struct.pack('>7h6Bh',
                                         font.cap_height,
                                         font.ascent,
                                         font.descent,
                                         left,
                                         bottom,
                                         right - left,
                                         top - bottom,
                                         *field_bitnums,
                                         font.pixel_bitnum,
                                         probabilities_size))
    encoded_font += bytes(probabilities)

    # Blocks of glyphs with consecutive codepoints: [first codepoint, data]
    blocks = []
    encoded_glyphs = []
    for codepoint, bits in zip(sorted(font.glyphs), glyphs_bits):
        if (not blocks or
                codepoint != next_codepoint or
                codepoint in BLOCK_START_CODEPOINTS):
            blocks.append([codepoint, bytearray()])

        data, read_size = encode_bits(bits, probabilities)
        encoded_glyphs.append((bits, len(blocks) - 1,
                               len(blocks[-1][1]) + len(encode_variable(len(data))),
                               read_size))
        blocks[-1][1] += encode_variable(len(data)) + data
        next_codepoint = codepoint + 1

    block_offsets = []
    for block_codepoint, block in blocks:
        encoded_font += encode_variable(len(block))
        encoded_font += encode_variable(block_codepoint)
        block_offsets.append(len(encoded_font))
        encoded_font += block

    encoded_font += encode_variable(0)

    # The decoder may read a few bytes after the last glyphs
    encoded_glyphs = [(bits, block_offsets[block_index] + offset, read_size)
                      for bits, block_index, offset, read_size in encoded_glyphs]
    size = max(offset + read_size for _, offset, read_size in encoded_glyphs)
    encoded_font += bytes(max(size - len(encoded_font), 0))

    # Verify
    for bits, offset, read_size in encoded_glyphs:
        data = encoded_font[offset:offset + read_size]
        if decode_bits(data, (index for index, _ in bits),
                       probabilities) != [bit for _, bit in bits]:
            raise RuntimeError('glyph encoding failed')

    return encoded_font


# Output

def write_encoded_font_header(file, font):
    left, bottom, right, top = font.get_boundingbox()
    define_name = font.variable_name.upper()

    file.write(f'/**\n')
    file.write(f' * Font: {font.name}\n')
    file.write(f' * Copyright: {font.copyright}\n')
    file.write(f' * Codepoints: {build_codepoint_set(font.glyphs.keys())}\n')
    file.write(f' */\n\n')

    file.write(f'#include <stdint.h>\n\n')

    for name, value in (('SIZE', font.size),
                        ('ASCENT', font.ascent),
                        ('DESCENT', font.descent),
                        ('CAP_HEIGHT', font.cap_height),
                        ('LINE_HEIGHT', font.ascent + font.descent),
                        ('BOUNDINGBOX_LEFT', left),
                        ('BOUNDINGBOX_BOTTOM', bottom),
                        ('BOUNDINGBOX_WIDTH', right - left),
                        ('BOUNDINGBOX_HEIGHT', top - bottom)):
        file.write(f'#define {define_name}_{name} {value}\n')
    file.write('\n')


def write_encoded_font(font, encoded_font, path, extern_path):
    declaration = f'const uint8_t {font.variable_name}[{len(encoded_font)}]'

    with open(path, 'w') as file:
        write_encoded_font_header(file, font)

        file.write(f'{declaration} = {{\n')
        for i in range(0, len(encoded_font), 16):
            row = encoded_font[i:i + 16]
            file.write('    ' + ', '.join(f'0x{byte:02x}' for byte in row) + ',\n')
        file.write(f'}};\n')

    if extern_path is not None:
        with open(extern_path, 'w') as file:
            write_encoded_font_header(file, font)

            file.write(f'extern {declaration};\n')


def main():
    # Parse arguments
    parser = argparse.ArgumentParser(
        description='Converts a .ttf/.otf/.bdf file to the mcu-renderer format.')
    parser.add_argument('-s', '--codepoint-set',
                        dest='codepoint_set',
                        default='',
                        help='set Unicode codepoints to convert (e.g. "32-255" or "0x2e,0x30-0x39")')
    parser.add_argument('-p', '--pixels',
                        dest='pixels',
                        type=float,
                        default=DEFAULT_PIXELS,
                        help=f'set number of pixels per em-square for font rasterization (supports fractional values)')
    parser.add_argument('-b', '--bits-per-pixel',
                        dest='bits_per_pixel',
                        type=int,
                        default=DEFAULT_BITS_PER_PIXEL,
                        choices=range(1, 9),
                        help=f'set bits per pixel (default: {DEFAULT_BITS_PER_PIXEL})')
    parser.add_argument('-a', '--ascent',
                        dest='ascent',
                        type=int,
                        help='override font ascent (baseline to top of line)')
    parser.add_argument('-d', '--descent',
                        dest='descent',
                        type=int,
                        help='override font descent (bottom of line to baseline)')
    parser.add_argument('-c', '--cap-height',
                        dest='cap_height',
                        type=int,
                        help='override font cap height')
    parser.add_argument('-n', '--variable-name',
                        dest='variable_name',
                        help='override C-language font variable name')
    parser.add_argument('-e', '--extern-filename',
                        dest='extern_filename',
                        help='write .h file with defines only')
    parser.add_argument('input_filename')
    parser.add_argument('output_filename')
    args = parser.parse_args()

    if args.pixels <= 0:
        print('error: pixels must be positive')
        exit(1)

    if args.variable_name is not None:
        font_variable_name = args.variable_name
    else:
        basename = os.path.splitext(os.path.basename(args.output_filename))[0]
        font_variable_name = ''.join(
            c if c.isalnum() else '_' for c in basename)

    print(f'Building {args.output_filename}...')

    # Read font
    font = Font(font_variable_name)
    try:
        codepoints = set(parse_codepoint_set(args.codepoint_set))

        if args.input_filename.lower().endswith('.bdf'):
            load_bitmap_font(args.input_filename, codepoints, font)
        else:
            load_vector_font(args.input_filename,
                             codepoints,
                             font,
                             args.pixels,
                             args.bits_per_pixel)

        if not font.glyphs:
            raise RuntimeError('no glyphs to convert')

    except Exception as e:
        print(f'error: {e}')
        exit(1)

    if args.ascent is not None:
        font.ascent = args.ascent
    if args.descent is not None:
        font.descent = args.descent
    if args.cap_height is not None:
        font.cap_height = args.cap_height

    # Verify missing characters
    missing_codepoints = codepoints - font.glyphs.keys()
    if missing_codepoints:
        print('warning: requested codepoints not available: ' +
              build_codepoint_set(missing_codepoints))

    # Encode and write
    try:
        encoded_font = encode_font(font)
    except RuntimeError as e:
        print(f'error: {e}')
        exit(1)

    write_encoded_font(font, encoded_font, args.output_filename,
                       args.extern_filename)


if __name__ == '__main__':
    main()
