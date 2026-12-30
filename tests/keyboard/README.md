# Keyboard check

Checks what the keys of each model do, the display sleep and the number of tracks of the Cloud chamber. Run it after any change to the keyboard, the lock mode, the app list or the menus.

```sh
python check.py                  # about 15 s
python check.py FS-1000 GMC-800  # only some key maps
```

Requires `gcc`, `nm` and Pillow. On Windows, run it from PowerShell or the MSYS2 UCRT64 shell, with MSYS2's `gcc` on the PATH.

## What it does

`check.py` compiles the firmware for each key map into a host program, with the harness of the [screenshots](../../docs/screenshots/README.md). It then presses keys and checks the state of the firmware:

| Key map | Models |
|---|---|
| `FS-1000` | Bosean FS-1000 (2 keys) |
| `FS-5000` | Bosean FS-5000, UNI-T UT334A (3 keys) |
| `GMC-800` | GQ GMC-800 (4 keys, voice) |
| `FS2011` | FS2011 (5 keys) |
| `GC-01` | Bosean FS-600, FNIRSI GC-01 (5 keys, OK is also the power key) |
| `GC-03` | FNIRSI GC-03 (5 keys, EMF meter) |

1. **Home:** each key does its action, and nothing else.
2. **Apps:** in History, Cloud chamber, Intervals and Statistics, Select does nothing and Back goes back. Also starts Intervals over.
3. **Lock mode**, with and without an alert: the display off key works, other keys only turn on the display, and nothing powers it off.
4. **Cloud chamber:** one track per pulse up to a sensitivity of 600 cpm/µSv/h, and as many as with 600 above it.
5. **Display sleep:** the display stays on in the Cloud chamber, and turns off in the other screens and in lock mode.

If you change the keys on purpose, change `KEY_MAPS` in `check.py` the same way.

It doesn't check the knob of the GC-03, the voice of the GMC-800 or the keys of the menus and the games.
