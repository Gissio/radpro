"""
Checks what the keys do on each key map, and the tracks of the Cloud chamber.

Builds the firmware for each key map into a headless host program, with the
harness of the screenshots (docs/screenshots), presses keys and checks the
state of the firmware:

  1. home   Each key does its action in the home screen, and nothing else.
  2. apps   In the apps without options, Select does nothing and Back goes
            back. Also starts Intervals over.
  3. lock   Lock mode, with and without an alert: the display off key works,
            other keys only turn on the display, and nothing powers it off.
  4. cloud  The Cloud chamber draws one track per pulse up to a sensitivity of
            600 cpm/uSv/h, and as many as with 600 above it.
  5. sleep  The display stays on in the Cloud chamber, and turns off in other
            screens and in lock mode.

Usage: python check.py [key map ...]
Needs gcc and nm on the PATH (on Windows, for example MSYS2 UCRT64; run it from
PowerShell or cmd) and Pillow.
"""

import concurrent.futures
import glob
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SCREENSHOTS = os.path.join(HERE, '..', '..', 'docs', 'screenshots')

sys.dont_write_bytecode = True
sys.path.insert(0, SCREENSHOTS)
import generate  # noqa: E402

TAP, SHORT, LONG = 100, 500, 1300  # ms

# Keys of each action: the same as in the installation guides. "off" (display
# off), "sound" (pulse sound) and "restart" (start Intervals over) are missing
# where there is no key for them.
KEYS_5 = {
    'up': ('up', TAP), 'down': ('down', TAP), 'select': ('right', TAP), 'back': ('left', TAP),
    'previous view': ('up', TAP), 'next view': ('down', TAP), 'next tab': ('left', TAP),
    'reset': ('left', LONG), 'restart': ('left', LONG), 'sound': ('right', LONG),
    'off': ('ok', TAP), 'power': ('ok', LONG), 'lock': ('left+ok', LONG),
}
KEY_MAPS = {
    'FS-1000': (['-DKEYBOARD_2_KEYS'], {
        'up': ('left', TAP), 'down': ('right', TAP), 'select': ('right', SHORT), 'back': ('left', SHORT),
        'next view': ('left', TAP), 'next tab': ('right', TAP),
        'reset': ('left', LONG), 'lock': ('left+right', LONG),
    }),
    'FS-5000': (['-DKEYBOARD_3_KEYS'], {  # and UT334A
        'up': ('left', TAP), 'down': ('right', TAP), 'select': ('right', SHORT), 'back': ('left', SHORT),
        'next view': ('left', TAP), 'next tab': ('right', TAP),
        'reset': ('left', LONG), 'restart': ('right', LONG), 'sound': ('left+right', LONG),
        'off': ('ok', TAP), 'power': ('ok', LONG), 'lock': ('left+ok', LONG),
    }),
    'GMC-800': (['-DKEYBOARD_4_KEYS', '-DVOICE'], {
        'up': ('up', TAP), 'down': ('down', TAP), 'select': ('right', TAP), 'back': ('left', TAP),
        'next view': ('up', TAP), 'next tab': ('down', TAP),
        'reset': ('left', LONG), 'restart': ('left', LONG), 'sound': ('down', LONG),
        'off': ('left', TAP), 'lock': ('left+right', LONG),
    }),
    'FS2011': (['-DKEYBOARD_5_KEYS'], KEYS_5),
    'GC-01': (['-DKEYBOARD_5_KEYS', '-DKEYBOARD_KEY_POWER_OK'], KEYS_5),  # and FS-600
    'GC-03': (['-DKEYBOARD_5_KEYS', '-DKEYBOARD_KNOB', '-DEMFMETER'], KEYS_5),
}

# Functions added to source files, to read their static data
ACCESSORS = {
    'ui/view.c': 'const char *getShownView(void) { return (const char *)view.onViewEvent; }',
    'ui/menu.c': 'const char *getShownMenu(void) { return currentMenu ? getString(currentMenu->title) : ""; }\n'
                 'uint32_t getShownMenuIndex(void) { return currentMenu ? currentMenu->state->selectedIndex : 0; }',
    'measurements/measurements.c': 'uint32_t getHomeView(void) { return measurements.viewIndex[0]; }',
    'measurements/instantaneous.c': 'uint32_t getHomeTab(void) { return instantaneousTab; }',
    'apps/intervals.c': 'uint32_t getIntervalNum(void)\n{\n    uint32_t sum = 0;\n'
                        '    for (uint32_t i = 0; i < ARRAY_SIZE(intervals.counts); i++)\n'
                        '        sum += intervals.counts[i];\n    return sum;\n}',
    'apps/cloudchamber.c': 'uint32_t getTrackNum(void) { return MIN(cloudChamber.pulseCounts[0] - '
                           'cloudChamber.pulseCounts[1], CLOUDCHAMBER_TRACKS_MAX); }',
}

SETUP = '''seed 1
set displaySleep 5
set rateWarning 0
set rateAlarm 0
usvh 0
wait 1
'''
ALERT = 'set rateWarning 3\nusvh 50\nwait 30\n'


# Build

def write(path, text):
    with open(path, 'w', encoding='utf-8') as f:
        f.write(text)


def write_sources(directory):
    """Returns the source files of the host program."""
    harness = open(os.path.join(SCREENSHOTS, 'harness.c'), encoding='utf-8').read()
    for old, new in (('static bool runCommand(', 'static bool runHarnessCommand('),
                     ('int main(void)\n', '#include "commands.c"\n\nint main(void)\n')):
        assert harness.count(old) == 1, old
        harness = harness.replace(old, new)
    sources = [os.path.join(directory, name) for name in ('harness.c', 'setters.c')]
    write(sources[0], harness)
    generate.generate_settings_setter(sources[1])

    replaced = {os.path.normpath(os.path.join(generate.SRC, path)) for path in generate.REPLACED}
    for name, functions in ACCESSORS.items():
        path = os.path.normpath(os.path.join(generate.SRC, name))
        replaced.add(path)
        sources.append(os.path.join(directory, name.replace('/', '_')))
        write(sources[-1], '#include "%s"\n\n%s\n' % (path.replace('\\', '/'), functions))

    lib = os.path.join(generate.FIRMWARE, 'lib')
    sources.append(os.path.join(lib, 'mcu-renderer', 'mcu-renderer.c'))
    sources += glob.glob(os.path.join(lib, 'mcu-max', '*.c'))
    sources += [path for path in glob.glob(os.path.join(generate.SRC, '**', '*.c'), recursive=True)
                if os.path.normpath(path) not in replaced]
    return sources


def run_tool(arguments):
    result = subprocess.run(arguments, capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError('%s:\n%s' % (arguments[-1], result.stderr))
    return result.stdout


def build(executor, directory, sources, names):
    """Builds the host program of each key map. Returns, for each, its path and
    the names of its functions by address (relative to main)."""
    flags = [flag for flag in generate.CFLAGS if not flag.startswith('-DKEYBOARD')]
    flags += ['-I' + path for path in [HERE] + generate.INCLUDES]

    def compile_source(name, index):
        obj = os.path.join(directory, '%s-%03d.o' % (name, index))
        run_tool(['gcc', '-c'] + flags + KEY_MAPS[name][0] + ['-o', obj, sources[index]])
        return obj

    objects = {name: [executor.submit(compile_source, name, i) for i in range(len(sources))]
               for name in names}
    programs = {}
    for name in names:
        exe = os.path.join(directory, name + '.exe')
        run_tool(['gcc'] + [obj.result() for obj in objects[name]] + ['-lm', '-o', exe])
        symbols = [line.split() for line in run_tool(['nm', exe]).splitlines()]
        addresses = {words[2].lstrip('_'): int(words[0], 16)
                     for words in symbols if len(words) == 3 and words[1] in 'tT'}
        programs[name] = exe, {str(address - addresses['main']): function
                               for function, address in addresses.items()}
    return programs


# Checks

class Check:
    """A counter, and the script of what is done with it."""

    def __init__(self, name, program):
        self.keys = KEY_MAPS[name][1]
        self.exe, self.functions = program
        self.script = SETUP
        self.labels = []

    def add(self, text):
        self.script += text + '\n'

    def press(self, action):
        self.add('press %s %d' % self.keys[action])

    def state(self, label):
        self.add('state')
        self.labels.append(label)

    def open_app(self, app):
        """Opens an app from the home screen; the last apps are counted from the end."""
        self.press('select')
        for _ in range(abs(app)):
            self.press('down' if app > 0 else 'up')
        self.press('select')

    def run(self):
        """Returns the state at each label."""
        with tempfile.TemporaryDirectory() as directory:
            result = subprocess.run([self.exe], input=self.script, cwd=directory, capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(result.stderr)
        states = {}
        for label, line in zip(self.labels, result.stdout.splitlines(), strict=True):
            state = dict(field.split('=', 1) for field in line.split(';'))
            state['view'] = self.functions[state['view']]
            state['screen'] = state['view'], state['menu'] if 'Menu' in state['view'] else ''
            states[label] = state
        return states


def compare(errors, label, state, before, **changes):
    """Checks the changes since another state, and that there are no others."""
    for field in ('screen', 'home', 'tab', 'on', 'display', 'locked', 'sound', 'alert'):
        expected = changes.get(field, before[field])
        if state[field] != expected:
            errors.append('%s: %s is %s, not %s' % (label, field, state[field], expected))


APP_LIST = ('onMenuViewEvent', 'Rad Pro')

HOME_CHANGES = {
    'previous view': {'home': '2'},
    'next view': {'home': '1'},
    'next tab': {'tab': '1'},
    'select': {'screen': APP_LIST},
    'reset': {},
    'sound': {'sound': '1'},
    'off': {'display': '0'},
    'power': {'screen': ('onPowerOffViewEvent', ''), 'on': '0', 'display': '0'},
    'lock': {'locked': '1', 'display': '0'},
}


def check_home(name, program, action):
    check = Check(name, program)
    if action not in check.keys:
        return None
    # A low rate, which does not fall to 0 as soon as the pulses stop
    check.add('set pulseSound 0\nusvh 2\nwait 60\nusvh 0')
    check.state('before')
    check.press(action)
    check.state('after')
    states = check.run()

    errors = []
    compare(errors, action, states['after'], states['before'], **HOME_CHANGES[action])
    if action != 'power' and (float(states['after']['rate']) == 0) != (action == 'reset'):
        errors.append('%s: rate is %s' % (action, states['after']['rate']))
    return errors


# Position in the app list, and view
APPS = {
    'History': (0, 'onHistoryViewEvent'),
    'Cloud chamber': (1, 'onCloudChamberViewEvent'),
    'Intervals': (-3, 'onIntervalsViewEvent'),
    'Statistics': (-2, 'onStatisticsViewEvent'),
}


def check_app(name, program, app):
    check = Check(name, program)
    check.state('home')
    check.add('usvh 50\nwait 30')
    check.open_app(APPS[app][0])
    check.add('usvh 0')
    check.state('app')
    check.press('select')
    check.state('select')
    if app == 'Intervals' and 'restart' in check.keys:
        check.press('restart')
        check.state('restart')
    check.press('back')
    check.state('back')
    check.press('back')
    check.state('back again')
    states = check.run()

    errors = []
    screen = APPS[app][1], ''
    for label, state in states.items():
        compare(errors, label, state, states['home'],
                screen={'home': states['home']['screen'], 'back': APP_LIST,
                        'back again': states['home']['screen']}.get(label, screen))
    if app == 'Intervals':
        for label, state in states.items():
            if label in ('app', 'select', 'restart') and (state['intervals'] == '0') != (label == 'restart'):
                errors.append('%s: %s intervals' % (label, state['intervals']))
    return errors


# Screens where the counter is locked: position in the app list, None if not
# opened
LOCKED_SCREENS = {'home': None, 'app list': None, 'History': 0, 'Settings': -1}


def check_lock(name, program, screen, alert):
    check = Check(name, program)
    if alert:
        check.add(ALERT)
    if screen == 'app list':
        check.press('select')
    elif screen != 'home':
        check.open_app(LOCKED_SCREENS[screen])
    check.state('start')
    check.press('lock')
    check.state('lock')
    # An alert shows its measurement when the display is off
    check.add('wait 2')
    check.state('locked')

    off = check.keys.get('off')
    keys = sorted(set('+'.join(key for key, _ in check.keys.values()).split('+')))
    for key in keys:
        check.add('press %s %d' % (key, TAP))
        check.state('wake with ' + key)
        check.add('press %s %d' % (key, TAP))
        check.state('press ' + key)
        if off != (key, TAP):
            # Display off again, for the next key
            check.press('lock')
            check.press('lock')
    for key in keys:
        if key != 'left':
            check.add('press %s %d' % (key, LONG))
            check.state('hold ' + key)
    check.press('reset')
    check.state('reset')
    check.press('lock')
    check.state('unlock')
    states = check.run()

    errors = []
    pending = str(int(alert))
    for label, state in states.items():
        if label in ('start', 'lock'):
            continue
        expected = {'locked': '1', 'display': '1', 'alert': pending, 'sound': state['sound']}
        if label == 'locked' or off and label == 'press ' + off[0]:
            expected['display'] = '0'
        elif label in ('reset', 'unlock'):
            expected['alert'] = '0'
            if label == 'unlock':
                expected['locked'] = '0'
        compare(errors, label, state, states['locked'], **expected)
    compare(errors, 'lock', states['lock'], states['start'], locked='1', display='0',
            screen=states['lock' if alert else 'start']['screen'])
    if not alert and states['unlock']['screen'] != states['start']['screen']:
        errors.append('unlock: another screen')
    return errors


CLOUD_SECONDS = 60


def check_cloud(name, program, index, rate):
    check = Check(name, program)
    check.add('sensitivity %d\nusvh %g' % (index, rate))
    check.open_app(APPS['Cloud chamber'][0])
    for i in range(CLOUD_SECONDS):
        check.add('wait 1')
        check.state(i)
    states = check.run()

    # 1 to 10,000 cpm/uSv/h, in 240 steps
    sensitivity = 10 ** (4 * (index - 1) / 240)
    expected = min(sensitivity, 600) * rate / 60 * CLOUD_SECONDS
    tracks = sum(int(state['tracks']) for state in states.values())
    if abs(tracks - expected) > 5 * expected ** 0.5:
        return ['%d tracks, not about %d' % (tracks, expected)]
    return []


def check_sleep(name, program):
    check = Check(name, program)
    # 30 seconds
    check.add('set displaySleep 1')
    expected = {}

    def wait(label, seconds, display):
        check.add('wait %d' % seconds)
        check.state(label)
        expected[label] = display

    wait('home', 32, '0')
    check.press('next tab')  # Turns on the display
    check.open_app(APPS['Cloud chamber'][0])
    wait('Cloud chamber', 1000, '1')
    check.press('lock')
    wait('lock', 1, '0')
    check.press('next tab')
    wait('locked, after a key', 5, '1')
    wait('locked', 10, '0')
    check.press('next tab')
    check.press('lock')
    wait('unlocked', 1000, '1')
    check.press('back')
    wait('app list', 20, '1')
    wait('app list, later', 12, '0')
    states = check.run()

    return ['%s: display is %s' % (label, states[label]['display'])
            for label in expected if states[label]['display'] != expected[label]]


def main():
    names = sys.argv[1:] or list(KEY_MAPS)
    unknown = [name for name in names if name not in KEY_MAPS]
    if unknown:
        sys.exit('unknown key map: %s (use: %s)' % (', '.join(unknown), ', '.join(KEY_MAPS)))

    with tempfile.TemporaryDirectory() as directory, \
            concurrent.futures.ThreadPoolExecutor(max(1, (os.cpu_count() or 2) * 3 // 4)) as executor:
        programs = build(executor, directory, write_sources(directory), names)

        checks = []
        for name in names:
            checks += [(check_home, name, action) for action in HOME_CHANGES]
            checks += [(check_app, name, app) for app in APPS]
            checks += [(check_lock, name, screen, alert) for screen in LOCKED_SCREENS for alert in (False, True)]
            checks.append((check_sleep, name))
        checks += [(check_cloud, names[0], index, rate) for index in (122, 241) for rate in (1.2, 10)]

        futures = [(check, executor.submit(check[0], check[1], programs[check[1]], *check[2:]))
                   for check in checks]
        num = failed = 0
        for (function, name, *arguments), future in futures:
            errors = future.result()
            if errors is None:
                continue
            num += 1
            failed += bool(errors)
            if errors:
                print('%s %s %s:\n  %s' % (name, function.__name__[6:], ' '.join(map(str, arguments)), '\n  '.join(errors)))

    print('%d checks, %d failed' % (num, failed))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
