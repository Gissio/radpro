# MCU renderer
# fontconv
# (C) 2023-2025 Gissio

import argparse
import itertools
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


# Encoding (see docs/font-format.md)
#
# Bit sequences are (value, bitnum) pairs: the bits are read from the least
# significant bit of value on.

def encode_variable(value):
    """Encodes an unsigned integer in groups of 7 bits, most significant first."""
    chunks = [value & 0x7f]
    while value > 0x7f:
        value >>= 7
        chunks.append(0x80 | (value & 0x7f))

    return bytes(reversed(chunks))


def encode_unary(value):
    return (1 << value) - 1, value + 1


def encode_rice(value, fixed_bitnum):
    quotient, quotient_bitnum = encode_unary(value >> fixed_bitnum)
    remainder = value & ((1 << fixed_bitnum) - 1)

    return (remainder | (quotient << fixed_bitnum),
            fixed_bitnum + quotient_bitnum)


def join_bits(sequences):
    """Joins bit sequences into one."""
    value = 0
    bitnum = 0

    for sequence_value, sequence_bitnum in sequences:
        value |= (sequence_value & ((1 << sequence_bitnum) - 1)) << bitnum
        bitnum += sequence_bitnum

    return value, bitnum


def get_bitnum(values):
    """Returns the bits for the largest magnitude of values, without a sign bit."""
    return max((~value if value < 0 else value).bit_length() for value in values)


def get_runs(glyph, pixel_bitnum):
    """Splits a glyph into (pixel value, length) runs: black and white pixels
    form runs, other pixels are runs of length 1."""
    values = [pixel >> (8 - pixel_bitnum) for pixel in glyph.bitmap]
    white_value = (1 << pixel_bitnum) - 1

    runs = []
    for value, group in itertools.groupby(values):
        length = len(list(group))

        if value in (0, white_value):
            runs.append((value, length))
        else:
            runs.extend([(value, 1)] * length)

    return runs


def get_repeats(runs, max_length):
    """Returns, for each run index, the (length, num) repeats that start there:
    the next length runs occur num times in a row."""
    repeats = [[] for _ in runs]

    for length in range(2, max_length + 1):
        # Number of runs from index on that equal the run length runs later
        match_num = 0

        for index in reversed(range(len(runs) - length)):
            if runs[index] == runs[index + length]:
                match_num += 1
                if match_num >= length:
                    repeats[index].append((length, 1 + match_num // length))
            else:
                match_num = 0

    return repeats


class EncoderSettings:
    def __init__(self, font):
        glyphs = font.glyphs.values()

        self.boundingbox_left_bitnum = 1 + \
            get_bitnum(glyph.left for glyph in glyphs)
        self.boundingbox_bottom_bitnum = 1 + \
            get_bitnum(glyph.bottom for glyph in glyphs)
        self.boundingbox_width_bitnum = get_bitnum(
            glyph.width for glyph in glyphs)
        self.boundingbox_height_bitnum = get_bitnum(
            glyph.height for glyph in glyphs)
        self.advance_bitnum = get_bitnum(glyph.advance for glyph in glyphs)
        self.pixel_bitnum = font.pixel_bitnum

        self.run_length_black_bitnum = 0
        self.run_length_white_bitnum = 0


def encode_run(run, settings):
    value, length = run
    pixel_bitnum = settings.pixel_bitnum

    if value == 0:
        return join_bits([(value, pixel_bitnum),
                          encode_rice(length, settings.run_length_black_bitnum)])
    elif value == (1 << pixel_bitnum) - 1:
        return join_bits([(value, pixel_bitnum),
                          encode_rice(length - 1, settings.run_length_white_bitnum)])
    else:
        return value, pixel_bitnum


def encode_repeat(repeat_length, repeat_num, settings):
    """Encodes a repeat marker: the next repeat_length symbols occur repeat_num
    times."""
    return join_bits([(0, settings.pixel_bitnum),
                      encode_rice(0, settings.run_length_black_bitnum),
                      encode_unary(repeat_length - 2),
                      encode_unary(repeat_num - 2)])


def encode_glyph(glyph, runs, repeats, settings):
    """Encodes a glyph's size and data."""
    symbols = [encode_run(run, settings) for run in runs]
    # Bits of the symbols before each index
    offsets = [0, *itertools.accumulate(bitnum for _, bitnum in symbols)]

    sequences = [(glyph.left, settings.boundingbox_left_bitnum),
                 (glyph.bottom, settings.boundingbox_bottom_bitnum),
                 (glyph.width, settings.boundingbox_width_bitnum),
                 (glyph.height, settings.boundingbox_height_bitnum),
                 (glyph.advance, settings.advance_bitnum)]

    index = 0
    while index < len(symbols):
        # Find the repeat that replaces the most bits
        best_bitnum = 0
        for length, num in repeats[index]:
            bitnum = offsets[index + length * num] - offsets[index + length]
            if bitnum > best_bitnum:
                best_length, best_num, best_bitnum = length, num, bitnum

        if best_bitnum:
            marker = encode_repeat(best_length, best_num, settings)

            if marker[1] < best_bitnum:
                sequences.append(marker)
                sequences += symbols[index:index + best_length]
                index += best_length * best_num

                continue

        sequences.append(symbols[index])
        index += 1

    value, bitnum = join_bits(sequences)
    data = value.to_bytes((bitnum + 7) // 8, 'little')

    return encode_variable(len(data)) + data


def encode_font_with_settings(font, glyphs, settings):
    left, bottom, right, top = font.get_boundingbox()

    encoded_font = bytearray(struct.pack('>7h',
                                         font.cap_height,
                                         font.ascent,
                                         font.descent,
                                         left,
                                         bottom,
                                         right - left,
                                         top - bottom))
    for value in (settings.boundingbox_left_bitnum,
                  settings.boundingbox_bottom_bitnum,
                  settings.boundingbox_width_bitnum,
                  settings.boundingbox_height_bitnum,
                  settings.advance_bitnum,
                  settings.pixel_bitnum,
                  settings.run_length_black_bitnum,
                  settings.run_length_white_bitnum):
        encoded_font += encode_variable(value)

    # Blocks of glyphs with consecutive codepoints: [first codepoint, data]
    blocks = []
    for codepoint, glyph, runs, repeats in glyphs:
        if (not blocks or
                codepoint != next_codepoint or
                codepoint in BLOCK_START_CODEPOINTS):
            blocks.append([codepoint, bytearray()])

        blocks[-1][1] += encode_glyph(glyph, runs, repeats, settings)
        next_codepoint = codepoint + 1

    for block_codepoint, block in blocks:
        encoded_font += encode_variable(len(block))
        encoded_font += encode_variable(block_codepoint)
        encoded_font += block

    encoded_font += encode_variable(0)

    return encoded_font


def encode_font(font):
    """Encodes the font with the run length parameters that give the smallest
    font."""
    settings = EncoderSettings(font)

    # Runs and repeats don't depend on the run length parameters
    glyphs = []
    for codepoint, glyph in sorted(font.glyphs.items()):
        runs = get_runs(glyph, settings.pixel_bitnum)
        glyphs.append((codepoint, glyph, runs,
                       get_repeats(runs, glyph.width - 1)))

    best_encoded_font = None
    for black_bitnum, white_bitnum in itertools.product(range(8), repeat=2):
        settings.run_length_black_bitnum = black_bitnum
        settings.run_length_white_bitnum = white_bitnum

        encoded_font = encode_font_with_settings(font, glyphs, settings)

        if best_encoded_font is None or len(encoded_font) < len(best_encoded_font):
            best_encoded_font = encoded_font

    return best_encoded_font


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
    encoded_font = encode_font(font)
    write_encoded_font(font, encoded_font, args.output_filename,
                       args.extern_filename)


if __name__ == '__main__':
    main()
