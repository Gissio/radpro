# Rad Pro Developer's Manual

## Build

To build the software, follow these steps:

* Install [Visual Studio Code](https://code.visualstudio.com/).
* From Visual Studio Code / Extensions, install the [PlatformIO IDE](https://platformio.org/) extension.
* Open the `platform.io` folder to begin building the firmware.
* Once you've built the firmware, sign the resulting binaries with the `tools/sign.py` script: from a terminal, install the [requirements](reference-manual.md#radpro-tool), go to the `tools` folder and start the `sign.py` script. The signed `.bin` firmware files should appear in the `tools` folder.
* You can also build the software as a simulator by opening the project's root folder from Visual Studio Code. You'll need the [libsdl2](https://github.com/libsdl-org/SDL) and [libsercomm](https://github.com/ingeniamc/sercomm) library, which you can install using the [vcpkg](https://vcpkg.io/en/getting-started.html) package manager.

## PlatformIO Environments

There is one environment per device and language. `platform.io/platformio.ini` is generated: do not edit it. Instead, edit `tools/platformio.ini.base` and `tools/build-env.py`, go to the `tools` folder and run `python build-env.py`.

`build-env.py` also sets the size of the firmware for each device and language. **Do not change it in a released firmware**: the settings and the data log are stored after the firmware, so an update would not find them.

## Releases

A release needs the [radpro-installer](https://github.com/Gissio/radpro-installer) and [radpro-simulator](https://github.com/Gissio/radpro-simulator) repositories next to this one, and the package template, which is not in a repository: a folder with the installation scripts of each device, OpenOCD and an empty `backup` folder.

1. Set `FIRMWARE_VERSION` in `platform.io/src/system/system.h`, and complete `RELEASES.md` and the device guides. If the user interface changed, [regenerate the screenshots](screenshots/README.md).
2. Build all environments: go to the `platform.io` folder and run `pio run`.
3. Sign the firmware: go to the `tools` folder and run `python sign.py`. The files are saved as `[device]/firmware/radpro-[device]-[language]-[version].bin`. Check that it shows no warnings: files that are missing or too large are skipped.
4. Test the signed firmware on the devices.
5. Make the package: copy the template to a folder named `radpro-[version]`, and copy the `[device]` folders from `tools` into it.
6. Compress the package **on Linux** (or WSL), with `zip -ry radpro-[version].zip radpro-[version]`. Windows doesn't save the execute permission of the scripts and OpenOCD, so they would not start on Linux and macOS.
7. Update the web installer, as described in its [README](https://github.com/Gissio/radpro-installer#development).
8. Update the simulator: on Linux (or WSL), install the environment described in `tools/build-simulator.sh`, go to the `tools` folder and run the script. First check that `CMakeLists.txt` has the key settings of the FNIRSI GC-01 (`KEYBOARD_5_KEYS` and `KEYBOARD_KEY_POWER_OK`).
9. Publish the package. Push the web installer and the simulator at the same time: GitHub Pages publishes them right away.

For a beta, use a version such as `4.0beta1`, and skip the web installer. Building only English is enough: `pio run -e [device]-en`.

## Loaders

On devices whose system bootloader can't use the serial port or USB (currently the FS2011, FS-600, FS-1000, GC-01, GC-03 and GMC-800V2), `START bootloader` receives a loader: a program that runs from RAM and reads, erases and writes the flash memory.

* To build a loader, select its PlatformIO environment (for example, `loader-fs2011-stm32f051c8`). Loaders are not signed. All are built from `stm32_loader.c`, and use the flash memory code of the firmware.
* To test it, connect the device, go to the `tools` folder and run `python test-bootloader.py -p [port]`. It saves the content of the flash memory to `flash.bin`, without changing the device.
* To also install a signed firmware, add `-i [file]`. The settings and the data log are kept. If the installation is interrupted, **do not disconnect the device**: run the command again. Otherwise, the device will not start, and can only be recovered with an ST-LINK (GC-01, GC-03, GMC-800V2: with the USB drive of the manufacturer's bootloader).

See the [communications protocol description](comm.md#ram-bootloader) for details.

## Internal Storage Format

Data is stored internally using a compressed storage format. Integer values are represented in big-endian byte order.

### Data Encodings

    0b0xxxxxxx

Encodes a differential value from 0 to 127.

    0b10xxxxxx 0bxxxxxxxx

Encodes a differential value from 0 to 16383.

    0b110xxxxx 0bxxxxxxxx 0bxxxxxxxx

Encodes a differential value from 0 to 2097151.

    0b1110xxxx 0bxxxxxxxx 0bxxxxxxxx 0bxxxxxxxx

Encodes a differential value from 0 to 268435455.

    0b11110000 0bxxxxxxxx 0bxxxxxxxx 0bxxxxxxxx 0bxxxxxxxx

Encodes a differential value from 0 to 4294967295.

    0b11110001 [32-bit timestamp] [32-bit pulse count]

Sets 60 minute time intervals and encodes initial timestamp and pulse count.

    0b11110010 [32-bit timestamp] [32-bit pulse count]

Sets 10 minute time intervals and encodes initial timestamp and pulse count.

    0b11110011 [32-bit timestamp] [32-bit pulse count]

Sets 1 minute time intervals and encodes initial timestamp and pulse count.

    0b11110100 [32-bit timestamp] [32-bit pulse count]

Sets 10 second time intervals and encodes initial timestamp and pulse count.

    0b11110101 [32-bit timestamp] [32-bit pulse count]

Sets 1 second time intervals and encodes initial timestamp and pulse count.

    0b11111000

Marks the start of a new logging session.

    0b11111110

Dummy value for memory alignment.
