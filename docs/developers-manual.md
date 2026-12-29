# Rad Pro Developer's Manual

## Build

To build the software, follow these steps:

* Install [Visual Studio Code](https://code.visualstudio.com/).
* From Visual Studio Code / Extensions, install the [PlatformIO IDE](https://platformio.org/) extension.
* Open the `platform.io` folder to begin building the firmware.
* Once you've built the firmware, sign the resulting binaries with the `tools/sign.py` script: from a terminal, install the [requirements](reference-manual.md#radpro-tool), go to the `tools` folder and start the `sign.py` script. The signed `.bin` firmware files should appear in the `tools` folder.
* You can also build the software as a simulator by opening the project's root folder from Visual Studio Code. You'll need the [libsdl2](https://github.com/libsdl-org/SDL) and [libsercomm](https://github.com/ingeniamc/sercomm) library, which you can install using the [vcpkg](https://vcpkg.io/en/getting-started.html) package manager.

## Loaders

On devices whose system bootloader can't use the serial port or USB (currently the FS2011, FS-600, FS-1000 and GC-01), `START bootloader` receives a loader: a program that runs from RAM and reads, erases and writes the flash memory.

* To build a loader, select its PlatformIO environment (for example, `loader-fs2011-stm32f051c8`). Loaders are not signed. All are built from `stm32_loader.c`, and use the flash memory code of the firmware.
* To test it, connect the device, go to the `tools` folder and run `python test-bootloader.py -p [port]`. It saves the content of the flash memory to `flash.bin`, without changing the device.
* To also install a signed firmware, add `-i [file]`. The settings and the data log are kept. If the installation is interrupted, **do not disconnect the device**: run the command again. Otherwise, the device will not start, and can only be recovered with an ST-LINK (GC-01: with the USB drive of the manufacturer's bootloader).

See the [communications protocol description](comm.md#ram-bootloader) for details.

## Installers

On devices whose bootloader shows up as a USB drive (currently the GC-01), an installer takes the place of the firmware: it starts a loader for the web installer. It is not signed, and never changes the flash memory by itself.

* Build the loaders of the device first, because the installer includes one of them. Then, build the `installer-fnirsi-gc01` environment. The `tools/sign.py` script copies the installer to the `tools` folder.
* The bootloaders of the GC-01 write whatever the computer sends, in the order it arrives. To test an installer, copy it with File Explorer, 10 seconds after the drive appears. Some programs set the size of the file last, which makes the installation fail.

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
