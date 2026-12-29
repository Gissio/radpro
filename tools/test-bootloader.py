# Rad Pro
# Tests the bootloader of a device: reads the flash memory, and optionally
# installs a firmware
#
# (C) 2026 Gissio
#
# License: MIT
#

import argparse
import os
import sys
import time

import serial

BAUDRATE = 115200

SYNC = 0x7F
ACK = 0x79
READY = 0x79

GET = 0x00
GET_ID = 0x02
READ = 0x11
GO = 0x21
WRITE = 0x31
ERASE = 0x43

BLOCK_SIZE = 256
PAGE_TRIES = 3

RECONNECT_TIMEOUT = 10

# Device name: loader, flash base, flash size, flash page size, firmware offset,
# whether the microcontroller is the USB device
DEVICES = {
    "FS2011 (STM32F051C8)": ("loader-fs2011-stm32f051c8", 0x08000000, 0x10000, 0x400, 0, False),
    "FS2011 (GD32F150C8)": ("loader-fs2011-gd32f150c8", 0x08000000, 0x10000, 0x400, 0, False),
    "FS2011 (GD32F103C8)": ("loader-fs2011-gd32f103c8", 0x08000000, 0x10000, 0x400, 0, False),
    "Bosean FS-600": ("loader-bosean-fs600", 0x08000000, 0x20000, 0x800, 0, False),
    "Bosean FS-1000": ("loader-bosean-fs1000", 0x08000000, 0x20000, 0x800, 0, False),
    "FNIRSI GC-01 (CH32F103C8)": ("loader-fnirsi-gc01_ch32f103r8", 0x08000000, 0x10000, 0x400, 0x4000, True),
    "FNIRSI GC-01 (APM32F103CB)": ("loader-fnirsi-gc01_apm32f103rb", 0x08000000, 0x20000, 0x400, 0x4000, True),
    "FNIRSI GC-03": ("loader-fnirsi-gc03", 0x08000000, 0x40000, 0x1000, 0x6000, True),
    "GQ GMC-800V2": ("loader-gq-gmc800v2", 0x08000000, 0x40000, 0x800, 0x5000, True),
}


def is_erased(data):
    # The CH32F2 erases to 0xe339
    return data in (b"\xff" * len(data), b"\x39\xe3" * (len(data) // 2))


def get_checksum(data):
    """Checksum of a program uploaded to RAM"""

    checksum = 0
    for byte in reversed(data):
        checksum = (checksum >> 1) | ((checksum & 1) << 31)
        checksum = (checksum + byte) & 0xFFFFFFFF

    return checksum


class BootloaderError(Exception):
    pass


def request(port, command):
    """Send a Rad Pro request; returns the response, or None"""

    port.reset_input_buffer()
    port.write(command.encode("ascii") + b"\r\n")
    response = port.readline().decode("ascii", "replace").strip()

    return response[2:].strip() if response.startswith("OK") else None


def reconnect(port, parity):
    """Waits for a USB device to come back, after it restarts its USB"""

    port.close()
    port.parity = parity
    time.sleep(0.5)

    end = time.monotonic() + RECONNECT_TIMEOUT
    while True:
        try:
            port.open()
            return
        except serial.SerialException:
            if time.monotonic() > end:
                raise
            time.sleep(0.1)


def xor(data):
    value = 0
    for byte in data:
        value ^= byte

    return value


class Loader:
    """STM32 bootloader protocol (AN3155)"""

    def __init__(self, port):
        self.port = port

    def sync(self, timeout=3):
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            self.port.reset_input_buffer()
            self.port.write(bytes([SYNC]))
            if self.port.read(1) == bytes([ACK]):
                # Discard late answers to previous attempts
                time.sleep(0.1)
                self.port.reset_input_buffer()

                return True

        return False

    def read(self, count):
        data = self.port.read(count)
        if len(data) != count:
            raise BootloaderError(f"received {len(data)} of {count} bytes")

        return data

    def send(self, data, what):
        self.port.write(data)
        answer = self.read(1)[0]
        if answer != ACK:
            raise BootloaderError(f"{what} rejected (0x{answer:02x})")

    def command(self, command):
        self.send(bytes([command, command ^ 0xFF]), f"command 0x{command:02x}")

    def address(self, address):
        data = address.to_bytes(4, "big")
        self.send(data + bytes([xor(data)]), f"address 0x{address:08x}")

    def get(self):
        """Returns the list of commands"""

        self.command(GET)
        data = self.read(self.read(1)[0] + 1)
        if self.read(1)[0] != ACK:
            raise BootloaderError("bad end of response")

        return list(data[1:])

    def get_name(self):
        self.command(GET_ID)
        data = self.read(self.read(1)[0] + 1)
        if self.read(1)[0] != ACK:
            raise BootloaderError("bad end of response")

        return data.decode("ascii", "replace")

    def read_memory(self, address, count):
        self.command(READ)
        self.address(address)
        self.send(bytes([count - 1, (count - 1) ^ 0xFF]), "byte count")

        return self.read(count)

    def write_memory(self, address, data):
        self.command(WRITE)
        self.address(address)
        data = bytes([len(data) - 1]) + data
        self.send(data + bytes([xor(data)]), "data")

    def erase(self, page):
        self.command(ERASE)
        self.send(bytes([0, page, page]), f"erase of page {page}")

    def go(self, address):
        self.command(GO)
        self.address(address)


def get_crc(data):
    """STM32 CRC of 32-bit words"""

    crc = 0xFFFFFFFF
    for i in range(0, len(data), 4):
        crc ^= int.from_bytes(data[i : i + 4], "little")
        for _ in range(32):
            crc = ((crc << 1) ^ 0x04C11DB7 if crc & 0x80000000 else crc << 1) & 0xFFFFFFFF

    return crc


def check_firmware(firmware, name, flash, page_size, offset):
    """Checks that a firmware suits the device and its stored settings"""

    if not firmware or len(firmware) % page_size or len(firmware) > len(flash) - offset:
        raise BootloaderError("wrong firmware size")
    if get_crc(firmware[:-4]) != int.from_bytes(firmware[-4:], "little"):
        raise BootloaderError("wrong firmware checksum (is it signed?)")
    if name.encode("ascii") + b";" not in firmware:
        raise BootloaderError("the firmware is for another device")
    # Location of the settings, which is written by sign.py. An unfinished
    # update has none to compare with.
    installed = flash[offset + 0x20 : offset + 0x28]
    if not is_erased(installed) and firmware[0x20:0x28] != installed:
        raise BootloaderError("the firmware stores the settings elsewhere")


def read_page(loader, address, page_size):
    return b"".join(loader.read_memory(address + i, BLOCK_SIZE) for i in range(0, page_size, BLOCK_SIZE))


def write_page(loader, flash_base, page, data):
    """Erases, writes and verifies a page"""

    page_size = len(data)
    address = flash_base + page * page_size
    for i in range(PAGE_TRIES):
        try:
            loader.erase(page)
            # Backwards: a manufacturer's bootloader stays active until the start
            # of the firmware is written
            for j in reversed(range(0, page_size, BLOCK_SIZE)):
                loader.write_memory(address + j, data[j : j + BLOCK_SIZE])
            if read_page(loader, address, page_size) == data:
                return
            error = "verification failed"
        except BootloaderError as e:
            error = e
            # The loader gives up on an unfinished command after about 1 s
            time.sleep(1.5)
            if not loader.sync():
                raise BootloaderError("the loader doesn't answer")
        print(f"\nPage {page}: {error}, trying again")

    raise BootloaderError(f"can't write page {page}")


def install(loader, flash_base, page_size, firmware, first_page):
    """Installs a firmware. The first page is written last: until then, the
    firmware does not start."""

    pages = [firmware[i : i + page_size] for i in range(0, len(firmware), page_size)]

    loader.erase(first_page)
    for page in list(range(1, len(pages))) + [0]:
        write_page(loader, flash_base, first_page + page, pages[page])
        print(f"\rInstalling: {100 * (page or len(pages)) // len(pages)}%", end="", flush=True)
    print()


def test_page(loader, flash_base, page_size, flash):
    """Tests erasing and writing on an empty page"""

    pages = [i for i in range(len(flash) // page_size) if is_erased(flash[i * page_size : (i + 1) * page_size])]
    if not pages:
        raise BootloaderError("there is no empty page")
    page = pages[-1]

    write_page(loader, flash_base, page, bytes((i * 7 + i // 256) & 0xFF for i in range(page_size)))
    loader.erase(page)
    if not is_erased(read_page(loader, flash_base + page * page_size, page_size)):
        raise BootloaderError("can't erase the page")
    print(f"Tested erasing and writing on empty page {page}")


def read_flash(loader, flash_base, flash_size):
    start = time.monotonic()
    flash = b""
    while len(flash) < flash_size:
        flash += loader.read_memory(flash_base + len(flash), BLOCK_SIZE)
        print(f"\rReading: {100 * len(flash) // flash_size}%", end="", flush=True)
    print(f", {time.monotonic() - start:.1f} s")

    return flash


def test_bootloader(port, build_path, output, firmware=None, page_test=False):
    """Saves the content of the flash memory, and installs a firmware"""

    loader = Loader(port)

    # Upload the loader, unless a previous test left it running
    device_id = request(port, "GET deviceId")
    if device_id:
        print("Device: " + device_id)

        name = device_id.split(";")[0]
        if name not in DEVICES:
            raise BootloaderError("this device is not supported")

        with open(os.path.join(build_path, DEVICES[name][0], "firmware.bin"), "rb") as f:
            program = f.read()

        if request(port, "START bootloader") is None:
            raise BootloaderError("this firmware can't start the bootloader")

        end = time.monotonic() + 3
        while port.read(1) != bytes([READY]):
            if time.monotonic() > end:
                raise BootloaderError("the bootloader doesn't answer")

        port.write(len(program).to_bytes(4, "big") + get_checksum(program).to_bytes(4, "big") + program)
        port.flush()
        # Let the serial adapter send its buffer before changing the parity
        time.sleep(0.2)

        if DEVICES[name][5]:
            reconnect(port, serial.PARITY_EVEN)

    port.parity = serial.PARITY_EVEN
    if not loader.sync():
        raise BootloaderError("the loader doesn't answer")

    commands = loader.get()
    name = loader.get_name()
    print(f"Loader: {name}, commands " + " ".join(f"{c:02x}" for c in commands))
    if name not in DEVICES:
        raise BootloaderError("this device is not supported")
    _, flash_base, flash_size, page_size, offset, is_usb = DEVICES[name]

    flash = read_flash(loader, flash_base, flash_size)
    if not is_erased(flash[offset : offset + page_size]):
        with open(output, "wb") as f:
            f.write(flash)
        print("Saved to " + output)
    else:
        print("Unfinished update: not saved, to keep any previous backup")

    if page_test:
        test_page(loader, flash_base, page_size, flash)

    if firmware:
        check_firmware(firmware, name, flash, page_size, offset)
        install(loader, flash_base, page_size, firmware, offset // page_size)

        if read_flash(loader, flash_base, flash_size) != flash[:offset] + firmware + flash[offset + len(firmware) :]:
            raise BootloaderError("verification failed: do not disconnect the device, and try again")
        print("Verified: the firmware is correct, and nothing else has changed")

    # Restart the device
    loader.go(flash_base + offset)
    if is_usb:
        reconnect(port, serial.PARITY_NONE)
        # Wait for the firmware to start
        time.sleep(2)
        print("Restarted: " + (request(port, "GET deviceId") or "no answer"))
    else:
        port.parity = serial.PARITY_NONE


def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")

    parser = argparse.ArgumentParser(description="Tests the bootloader of a device: saves its flash memory, and optionally installs a firmware.")
    parser.add_argument("-p", "--port", required=True, help="serial port")
    parser.add_argument("-o", "--output", default="flash.bin", help="file for the content of the flash memory")
    parser.add_argument("-t", "--test-page", action="store_true", help="test erasing and writing on an empty page")
    parser.add_argument("-i", "--install", help="signed firmware to install")
    parser.add_argument("-b", "--build", default=os.path.join(root, "platform.io", ".pio", "build"), help="PlatformIO build folder")
    args = parser.parse_args()

    try:
        firmware = None
        if args.install:
            with open(args.install, "rb") as f:
                firmware = f.read()

        with serial.Serial(args.port, BAUDRATE, timeout=0.5) as port:
            test_bootloader(port, args.build, args.output, firmware, args.test_page)
    except (BootloaderError, serial.SerialException, OSError) as error:
        sys.exit(f"\nerror: {error}")


if __name__ == "__main__":
    main()
