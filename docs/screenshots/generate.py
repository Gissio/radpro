"""
Generates the screenshots (view-*.png, menu-*.png) and the title images
(radpro-title-tryme.png, radpro-media.png) in docs/img from the firmware.

Builds the simulator firmware (platform.io/src, with the flags of the
radpro-color-landscape simulator target in CMakeLists.txt) into a headless
host program (harness.c), runs one script per screenshot and writes the
images at 2x, like the simulator window. Screenshots are deterministic: the
simulated pulses use a fixed seed, and the clock runs with the simulation.

Each script starts from a freshly powered-on counter with default settings
(no saved state). See harness.c for the script commands; in addition,
"clock HH:MM" sets the time shown in the title bar.

Usage: python generate.py [--out DIR] [--list] [name ...]
Needs gcc on the PATH (on Windows, for example MSYS2 UCRT64; run it from
PowerShell or cmd) and Pillow.
"""

import argparse
import calendar
import concurrent.futures
import glob
import os
import re
import subprocess
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
FIRMWARE = os.path.join(ROOT, 'platform.io')
SRC = os.path.join(FIRMWARE, 'src')
IMG = os.path.join(ROOT, 'docs', 'img')

LANGUAGE = 'en'

# Flags of the radpro-color-landscape simulator target (CMakeLists.txt),
# without SDL (MCURENDERER_SDL) and the serial port (SIMULATOR_COMM)
CFLAGS = [
    '-std=c2x', '-O1', '-w',
    '-DLANGUAGE="%s"' % LANGUAGE,
    '-DSTRINGS="strings/%s.h"' % LANGUAGE,
    '-DMCUMAX_PAWN_EVAL_DISABLED',
    '-DSIMULATOR',
    '-DFLASH_BASE_=0x0', '-DFLASH_SIZE_=0x10000', '-DFLASH_PAGE_SIZE=0x400',
    '-DFLASH_WORD_SIZE=0x2', '-DFIRMWARE_BASE=0', '-DFIRMWARE_SIZE=0',
    '-DSTART_POWERED',
    '-DTUBE_HV_PWM',
    '-DSIMULATE_PULSES',
    '-DKEYBOARD_5_KEYS', '-DKEYBOARD_KEY_POWER_OK',
    '-DBUZZER',
    '-DVIBRATOR',
    '-DPULSE_LED',
    '-DAPP_CLOUDCHAMBER',
    '-DAPP_INTERVALS',
    '-DAPP_RNG',
    '-DAPP_CHESS',
    '-DDISPLAY_320X240', '-DDISPLAY_COLOR',
    '-DFONT_SYMBOLS="fonts/font_symbols_color.h"',
    '-DFONT_LARGE="fonts/font_large_color_115.h"',
    '-DFONT_SMALL="fonts/font_small_%s_color_21.h"' % LANGUAGE,
    '-DFONT_MEDIUM="fonts/font_medium_%s_color_32.h"' % LANGUAGE,
]
INCLUDES = [SRC, os.path.join(SRC, 'system'), os.path.join(FIRMWARE, 'lib', 'mcu-max'),
            os.path.join(FIRMWARE, 'lib', 'mcu-renderer')]

# Replaced by harness.c
REPLACED = ['main.c', 'sdl/sdlsim_display.c', 'sdl/sdlsim_keyboard.c',
            'sdl/sdlsim_buzzer.c', 'sdl/sdlsim_rtc.c']

SCALE = 2

# Highlighted rectangle (left, top, right, bottom, in display pixels): the
# rest of the image is dimmed
BAR_HIGHLIGHT = (1, 158, 184, 240)
LOCK_HIGHLIGHT = (178, 6, 210, 39)

# Common setup: display always on, rate warning at 1 µSv/h and rate alarm
# at 10 µSv/h (rateAlerts[] indices in measurements/pulses.c)
SETUP = '''
set displaySleep 5
set rateWarning 2
set rateAlarm 5
wait 3
'''

SCENARIOS = {
    'view-instantaneous': (SETUP + '''
usvh 0.2
wait 120
clock 15:14
screenshot
''', None),

    'view-visualbar': (SETUP + '''
usvh 0.2
wait 120
clock 15:14
screenshot
''', BAR_HIGHLIGHT),

    # The alert icon flashes with the heartbeat: wait for an "on" second
    'view-alert': (SETUP + '''
usvh 25
wait 61
clock 15:30
screenshot
''', None),

    'view-average': (SETUP + '''
usvh 0.17
press down
wait 367
clock 15:18
screenshot
''', None),

    'view-cumulative': (SETUP + '''
usvh 0.17
press down
press down
wait 482
clock 15:20
screenshot
''', None),

    # Levels high enough that 5 s bins stay within one decade
    'view-history': (SETUP + '''
usvh 0.24
press right
press right
wait 180
usvh 0.19
wait 120
usvh 0.32
wait 90
usvh 0.22
wait 240
clock 15:22
screenshot
''', None),

    'view-lock': (SETUP + '''
usvh 0.2
wait 120
press left+ok 1200
press up
wait 1
clock 15:35
screenshot
''', LOCK_HIGHLIGHT),

    'view-cloud-chamber': (SETUP + '''
set rateWarning 0
press right
press down
press right
usvh 5
wait 15
clock 15:38
screenshot
''', None),

    'view-intervals': (SETUP + '''
usvh 0.2
press right
press down
press down
press right
wait 3600
clock 15:39
screenshot
''', None),

    'view-apps': (SETUP + '''
press right
clock 15:37
screenshot
''', None),

    'view-settings': (SETUP + '''
press right
press up
press right
clock 15:38
screenshot
''', None),

    'view-datalog': (SETUP + '''
press right
press up
press right
press down
press down
press down
press down
press right
clock 15:43
screenshot
''', None),

    # Settings > Measurements > Instantaneous
    'menu-instantaneous': (SETUP + '''
press right
press up
press right
press down
press down
press right
press down
press down
press down
press right
clock 15:45
screenshot
''', None),

    'view-rng': ('''
set displaySleep 5
wait 3
cps 50
press right
press down
press down
press down
press right
press down
press right
wait 20
clock 15:40
screenshot
''', None),
}


# Title images: the README title, which links to the simulator, and the social
# preview of the GitHub repository. They show the name and a screenshot at
# background radiation (Dusk theme), over the tracks of the Cloud chamber.
TITLE = SETUP + '''
set displayTheme 1
set instantaneousAveraging 1
usvh 0.14
wait 1290
clock 12:32
screenshot
'''

# Title images, and whether they have the button and rounded corners
TITLES = {
    'radpro-title-tryme': True,
    'radpro-media': False,
}

TITLE_SIZE = (1280, 640)
TITLE_FONT = os.path.join(ROOT, 'fonts', 'NotoSans-SemiBold.ttf')
TITLE_NAME = 'Rad Pro'
TITLE_DESCRIPTION = ['Open-source firmware', 'for Geiger counters']
TITLE_BUTTON = 'Try the simulator'
TITLE_SCREEN = (588, 80)

# Colors of the Dusk theme (ui/draw.c), and of the tracks
TITLE_TEXT_COLOR = (0xb0, 0xb0, 0xb0)
TITLE_BUTTON_COLOR = (0x84, 0xb3, 0xef)
TITLE_FRAME_COLOR = (0x3d, 0x3d, 0x3d)
TITLE_TRACK_COLOR = (0x78, 0x80, 0x8a)

TITLE_TRACK_SEED = 0x123c123
TITLE_TRACK_NUM = 90
TITLE_TRACK_PIXEL_SIZE = 4
TITLE_TRACK_AGES = (0, 0, 1, 0, 2, 0, 1, 3)  # in seconds: older tracks fade


# Build

def generate_settings_setter(path):
    """Writes setSettingsField(): sets a Settings bitfield by name."""
    header = open(os.path.join(SRC, 'system', 'settings.h'), encoding='utf-8').read()
    fields = re.findall(r'^    FIELD\((\w+), \d+\)', header, re.MULTILINE)

    with open(path, 'w', encoding='utf-8') as f:
        f.write('#include <string.h>\n\n#include "system/settings.h"\n\n'
                'bool setSettingsField(const char *name, int32_t value)\n{\n')
        for field in fields:
            f.write('    if (!strcmp(name, "%s"))\n    {\n        settings.%s = value;\n\n'
                    '        return true;\n    }\n' % (field, field))
        f.write('\n    return false;\n}\n')


def build(directory):
    sources = [os.path.join(HERE, 'harness.c'), os.path.join(directory, 'setters.c'),
               os.path.join(FIRMWARE, 'lib', 'mcu-renderer', 'mcu-renderer.c')]
    sources += glob.glob(os.path.join(FIRMWARE, 'lib', 'mcu-max', '*.c'))
    replaced = {os.path.normpath(os.path.join(SRC, path)) for path in REPLACED}
    sources += [path for path in glob.glob(os.path.join(SRC, '**', '*.c'), recursive=True)
                if os.path.normpath(path) not in replaced]

    generate_settings_setter(sources[1])

    includes = ['-I' + path for path in INCLUDES]

    def compile_source(index_source):
        index, source = index_source
        obj = os.path.join(directory, '%03d.o' % index)
        result = subprocess.run(['gcc', '-c'] + CFLAGS + includes + [source, '-o', obj],
                                capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError('%s:\n%s' % (source, result.stderr))
        return obj

    with concurrent.futures.ThreadPoolExecutor() as executor:
        objects = list(executor.map(compile_source, enumerate(sources)))

    exe = os.path.join(directory, 'harness.exe')
    result = subprocess.run(['gcc'] + objects + ['-o', exe, '-lm'], capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError('link:\n' + result.stderr)
    return exe


# Run

def get_screenshot_names(script):
    """Returns the screenshot names of a script ("screenshot" alone: "screenshot")."""
    names = []
    for line in script.split('\n'):
        words = line.split()
        if words[:1] == ['screenshot']:
            names.append(words[1] if len(words) > 1 else 'screenshot')
    return names


def to_harness_script(script, workdir):
    """Resolves "clock HH:MM" and the screenshot paths for the harness."""
    lines = []
    for line in script.strip().split('\n'):
        words = line.split()
        if words[:1] == ['clock'] and ':' in words[1]:
            hour, minute = (int(value) for value in words[1].split(':'))
            line = 'clock %d' % calendar.timegm((2026, 6, 15, hour, minute, 0))
        elif words[:1] == ['screenshot']:
            name = words[1] if len(words) > 1 else 'screenshot'
            line = 'screenshot ' + os.path.join(workdir, name + '.ppm')
        lines.append(line)
    return '\n'.join(lines) + '\n'


def run_script(exe, directory, name, script):
    """Runs a script; returns its screenshots (name: image at 1x)."""
    workdir = os.path.join(directory, name)
    os.makedirs(workdir)

    # Each run starts with an empty flash (radpro-settings.bin in workdir)
    result = subprocess.run([exe], input=to_harness_script(script, workdir), cwd=workdir,
                            capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError('%s: %s' % (name, result.stderr.strip()))

    return {screenshot: Image.open(os.path.join(workdir, screenshot + '.ppm')).convert('RGB')
            for screenshot in get_screenshot_names(script)}


def upscale(image):
    return image.resize((image.width * SCALE, image.height * SCALE), Image.NEAREST)


def dim(value):
    """Dims a channel outside the highlight, like the earlier hand-made images."""
    return max(0, round(0.75 * value - 3.25))


def highlight_rectangle(image, rectangle):
    dimmed = image.point(dim)
    dimmed.paste(image.crop(rectangle), rectangle[:2])
    return dimmed


def get_next_random(value):
    """getNextRandom() in ui/cloudchamber.c."""
    value ^= (value << 13) & 0xffffffff
    value ^= value >> 17
    value ^= (value << 5) & 0xffffffff
    return value


def get_track_pixel_phase(x, y):
    value = ((x + (y << 8)) * 0x9e3779b1) & 0xffffffff
    value = ((value ^ (value >> 15)) * 0x85ebca77) & 0xffffffff
    return value >> 30


def draw_tracks(draw, avoid):
    """Draws tracks like drawCloudChamberTracks() in ui/cloudchamber.c, except
    those that touch the rectangles to avoid."""
    size = TITLE_TRACK_PIXEL_SIZE
    width, height = (value // size for value in TITLE_SIZE)
    seed = TITLE_TRACK_SEED

    for i in range(TITLE_TRACK_NUM):
        age = TITLE_TRACK_AGES[i % len(TITLE_TRACK_AGES)]

        seed = get_next_random(seed)
        x = ((seed & 0xffff) * width) >> 16
        y = ((seed >> 16) * height) >> 16

        seed = get_next_random(seed)
        thick = (seed & 0xff) < 90
        length = 7 if thick else 30
        dx = ((((seed >> 8) & 0xfff) * (2 * length + 1)) >> 12) - length
        dy = (((seed >> 20) * (2 * length + 1)) >> 12) - length

        if any((min(x, x + dx) * size < right) and ((max(x, x + dx) + 1) * size > left) and
               (min(y, y + dy) * size < bottom) and ((max(y, y + dy) + 1) * size > top)
               for left, top, right, bottom in avoid):
            continue

        # Bresenham's line algorithm
        step_x = -1 if dx < 0 else 1
        step_y = -1 if dy < 0 else 1
        dx = abs(dx)
        dy = abs(dy)
        error = dx - dy
        for _ in range(max(dx, dy) + 1):
            pixels = [(x, y)]
            if thick:
                pixels.append((x + (dy > dx), y + (dy <= dx)))
            for pixel_x, pixel_y in pixels:
                if get_track_pixel_phase(pixel_x, pixel_y) >= age:
                    left, top = pixel_x * size, pixel_y * size
                    draw.rectangle((left, top, left + size - 1, top + size - 1),
                                   fill=TITLE_TRACK_COLOR)

            error2 = 2 * error
            if error2 > -dy:
                error -= dy
                x += step_x
            if error2 < dx:
                error += dx
                y += step_y


def get_rounded_mask(size, radius):
    """Returns an antialiased mask of a rounded rectangle."""
    supersampling = 4
    mask = Image.new('L', (size[0] * supersampling, size[1] * supersampling))
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, mask.width - 1, mask.height - 1),
                                           radius * supersampling, fill=255)
    return mask.resize(size, Image.LANCZOS)


def draw_title(screenshot, is_button):
    image = Image.new('RGB', TITLE_SIZE)
    draw = ImageDraw.Draw(image)

    # Without the button, the text is centered vertically
    top = 0 if is_button else 45

    draw_tracks(draw, [(60, top + 164, 540, top + 300),
                       (60, top + 300, 530, top + (508 if is_button else 410))])

    draw.text((72, top + 176), TITLE_NAME, font=ImageFont.truetype(TITLE_FONT, 116),
              fill=(255, 255, 255), anchor='lt')
    for i, line in enumerate(TITLE_DESCRIPTION):
        draw.text((76, top + 308 + 50 * i), line, font=ImageFont.truetype(TITLE_FONT, 38),
                  fill=TITLE_TEXT_COLOR, anchor='lt')

    if is_button:
        button = Image.new('RGB', (330, 68), TITLE_BUTTON_COLOR)
        image.paste(button, (76, 424), get_rounded_mask(button.size, 34))
        draw.text((241, 457), TITLE_BUTTON, font=ImageFont.truetype(TITLE_FONT, 32),
                  fill=(0, 0, 0), anchor='mm')

    screen = upscale(screenshot)
    frame = Image.new('RGB', (screen.width + 12, screen.height + 12), TITLE_FRAME_COLOR)
    x, y = TITLE_SCREEN
    image.paste(frame, (x - 6, y - 6), get_rounded_mask(frame.size, 18))
    image.paste(screen, (x, y), get_rounded_mask(screen.size, 12))

    if is_button:
        image.putalpha(get_rounded_mask(image.size, 24))
    return image


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    parser.add_argument('names', nargs='*', help='images to generate (default: all)')
    parser.add_argument('--out', default=IMG, help='output directory (default: docs/img)')
    parser.add_argument('--list', action='store_true', help='list the images')
    args = parser.parse_args()

    if args.list:
        print('\n'.join(list(SCENARIOS) + list(TITLES)))
        return

    names = args.names or (list(SCENARIOS) + list(TITLES))
    unknown = [name for name in names if name not in SCENARIOS and name not in TITLES]
    if unknown:
        sys.exit('unknown image: ' + ', '.join(unknown))

    os.makedirs(args.out, exist_ok=True)

    with tempfile.TemporaryDirectory() as directory:
        print('Building...')
        exe = build(directory)

        # Images sharing a script run it once
        runs = {}

        def run(name, script):
            if script not in runs:
                runs[script] = run_script(exe, directory, name, script)
            return runs[script]

        for name in names:
            if name in SCENARIOS:
                script, highlight = SCENARIOS[name]
                image = upscale(run(name, script)['screenshot'])
                if highlight:
                    image = highlight_rectangle(image, tuple(value * SCALE for value in highlight))
            else:
                image = draw_title(run(name, TITLE)['screenshot'], TITLES[name])

            path = os.path.join(args.out, name + '.png')
            image.save(path)
            print(path)


if __name__ == '__main__':
    main()
