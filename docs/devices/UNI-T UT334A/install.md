# Installing Rad Pro on the UNI-T UT334A

This guide explains how to install **Rad Pro** on UNI-T UT334A Geiger counters.

The UT334A has no USB data connection: its USB-C socket only charges. Installing, updating and restoring always go through the SWD pads inside the device.

> ⚠️ The stock firmware is not distributed with Rad Pro. Back up your own device's firmware ([Step 3](#step-3-back-up-the-original-firmware)) before installing: without it, there is no way back.

## What You'll Need

* An **ST-LINK V2 programmer** (or compatible clone)
* **OpenOCD 0.12** or newer (for example, the [xPack OpenOCD](https://xpack-dev-tools.github.io/openocd-xpack/) build, or the one PlatformIO installs in `~/.platformio/packages/tool-openocd`)
* A **bash shell** (Git Bash on Windows) to run the flashing scripts
* A **fine soldering iron** and thin wire (or pogo pins) for the SWD pads
* **Tweezers** or a push-button, to hold the MCU in reset during the first connection
* A **charged battery** in the device
* A **Phillips screwdriver**
* A **computer** (Windows, Linux, or macOS)

Windows only:

* Install the ST-LINK driver:
  [https://www.st.com/en/development-tools/stsw-link009.html](https://www.st.com/en/development-tools/stsw-link009.html)

### Safety

* **High voltage:** the HV section (LM3478 converter, 1.5 mH inductor, diode multiplier and tube ends) carries about 400 V. The SWD pads are away from it, but do not touch the HV parts while the device is open.
* **Never connect the ST-LINK 3.3 V pin.** The board runs from its own battery (3.0 V). Powered from the ST-LINK, the MCU browns out during erase/program and the flash ends up half written.
* **Never accept "unlock", "unsecure" or "remove read protection"** in any tool. On this MCU it erases the whole chip, including the stock firmware.
* Do not use STM32CubeProgrammer or ST-LINK Utility: the MCU is a Fudan FM33LC043N, not an STM32.

## Step 1: Download the Firmware

1. Go to the Rad Pro releases page: <https://github.com/Gissio/radpro/releases>
2. Download the latest `radpro-[version].zip`.
3. Extract the archive on your computer.
4. Open the extracted folder `uni-t-ut334a/`. It holds the OpenOCD configuration (`fm33-stlink.cfg`), the flashing tools (`tools/`) and the firmware (`firmware/radpro-uni-t-ut334a-[language]-x.y.z.bin`, where `[language]` is a two-letter code such as `en` or `es`).

Run the commands in the following steps from this folder.

## Step 2: Connect the ST-LINK Programmer

1. Power off the device.
2. Unscrew the back case and carefully open the enclosure.
3. Locate the **row of 5 pads** to the left of the MCU. The square pad is pad 1.

### Wiring

| ST-LINK | Pad | MCU (FM33LC043N, QFN-32) |
| --- | --- | --- |
| GND | 5 | GND |
| SWDIO | 2 | Pin 1 (PD8) |
| SWCLK | 3 | Pin 32 (PD7) |
| RST | **Leave disconnected** | – |
| 3.3 V | **Never connect** | – |
| – | 1: NRST | Pin 2 (shorted to GND by hand, see below) |
| – | 4: VDD (3.0 V) | – |

### Tips

* The MCU package is fine pitch: inspect for solder bridges after soldering.
* The ST-LINK's RST line cannot reset this board. Whenever this guide says to **hold NRST**, short pad 1 to GND with tweezers or a push-button.

⚠️ Double-check all connections before powering anything. Incorrect wiring can damage the device.

![ST-LINK V2 programmer](../../img/ST-LINK-V2.png)

## Step 3: Back Up the Original Firmware

The stock firmware is not distributed with Rad Pro. **Your backup is the only way to restore it**, so do not skip this step.

The stock firmware turns the SWD pins into outputs right after boot, so the programmer can only connect while NRST is held low. The configuration then stops the CPU at its first instruction and reads the flash.

1. Hold NRST (short pad 1 to GND).
2. While holding it, run:

   ```sh
   O=~/.platformio/packages/tool-openocd   # your OpenOCD folder
   end=$((SECONDS+180))
   while [ $SECONDS -lt $end ]; do
     out=$(timeout 150 $O/bin/openocd -s $O/openocd/scripts -f fm33-stlink.cfg -c "init; fm33_session" 2>&1)
     echo "$out" | grep -q DPIDR && { echo "$out"; break; }
   done
   ```

3. Keep holding NRST for about 10 seconds, then **release it**. The script prints `ARMED`, then `HALTED at reset vector`.
4. Check the result:
   * **`UNPROTECTED`:** the script writes `ut334a_stock_1.bin`, `ut334a_stock_2.bin` and `ut334a_stock_3.bin` (the 256 KB flash, read three times), plus the information area and RAM.
   * **`PROTECTED`:** **stop.** This unit cannot be backed up, and installing Rad Pro would be a one-way trip.
5. Verify that the three dumps are identical:

   ```sh
   sha256sum ut334a_stock_*.bin
   ```

   If they differ, the connection was unreliable: dump again. Also check that the files are not all `0x00` or all `0xFF`.

> Keep the backup file safe, in at least two places. Do not publish it: it is UNI-T's copyrighted firmware.

## Step 4: Flash Rad Pro

Keep the battery connected, leave the ST-LINK 3.3 V pin unconnected and unplug USB.

1. **Test the connection** (read-only). Hold NRST and release it when the script prints `ARMED`:

   ```sh
   tools/fm33_flash.sh dryrun
   ```

   It must print `UNPROTECTED`.

2. **Flash.** Hold NRST again and release it when the script prints `ARMED`:

   ```sh
   tools/fm33_flash.sh flash firmware/radpro-uni-t-ut334a-[language]-x.y.z.bin --erase-it
   ```

   The script erases the flash, programs the image, reads it back and compares it (about 6 minutes). It must end with `VERIFY OK`.

3. Hold **OK** for about 3 seconds to power on.

**Troubleshooting:**

* **Flash controller locked ("Nothing was erased"):** disconnect the battery for 5 seconds, reconnect it and try again.
* **`VERIFY FAILED`:** do not power-cycle the device. Flash again, or restore the original firmware.
* **Device stays dark after a failed session:** disconnect the battery for 5 seconds, or hold NRST and run:

  ```sh
  openocd -s <openocd>/openocd/scripts -f fm33-stlink.cfg -c "init; source tools/fm33_clear_debug.tcl"
  ```

  then release NRST. If the flash was left half written, flash again.

### Updating Rad Pro

Rad Pro leaves the SWD pins free, so no NRST hold is needed once it is installed. Switch the device on (while off, the MCU sleeps and SWD does not answer), then add `--no-nrst` as the **last** argument:

```sh
tools/fm33_flash.sh dryrun --no-nrst
tools/fm33_flash.sh flash firmware/radpro-uni-t-ut334a-[language]-x.y.z.bin --erase-it --no-nrst
```

Flashing erases the whole flash, including the settings and the data log. If you need the data log, [download it](../../users-manual.md#43-export) first (requires the [serial connection](#add-a-serial-connection)).

### Restoring the Original Firmware

Switch the device on and flash your backup:

```sh
tools/fm33_flash.sh flash ut334a_stock_1.bin --erase-it --no-nrst
```

This takes about 23 minutes.

> The restore procedure has been tested against a model of the flash controller, but has not yet been run on real hardware.

## Step 5: Reassemble the Device

* Disconnect the ST-LINK
* Reassemble the device

If you want to update Rad Pro later without opening the device, bring the SWD pads out first.

## Step 6: Basic Controls

Once installed, here are the essential controls:

### Navigation

* **Press Left / Right:** Change measurement screen / navigate menus
* **Short Hold Right:** Open settings (measurement screen) / select (menus)
* **Press OK:** Select (menus)
* **Short Hold Left:** Go back

### System

* **Hold OK:** Power on/off
* **Hold Left + OK:** Toggle lock mode

### Measurement Screen

* **Press OK:** Switch secondary display
* **Hold Left:** Reset measurement / dismiss alerts
* **Hold Left + Right:** Toggle pulse sound

### Random generator

* **Press OK:** Restart random generator

## Step 7: First Configuration

The **HH614** tube type (**Settings > Geiger tube > Tube type**) is selected by default.

## Step 8: Optional Mods

### Add a Serial Connection

Rad Pro's data export, live streaming and PC software (e.g. GeigerLog) need a serial connection, which the UT334A lacks.

**Requires:**

* A 3.3 V USB-to-serial converter (FTDI, CH340 or CP2102)
* A 1 kΩ resistor
* Thin wire (e.g., wire-wrap)

**Connections:**

| Converter | UT334A |
| --- | --- |
| TX | **1 kΩ** in series → PD0 (QFN pin 30, UART5 RX) |
| RX | PD1 (QFN pin 31, UART5 TX) |
| GND | GND |
| VCC | **Leave unconnected** |

* The MCU runs at 3.0 V: use 3.3 V logic (never 5 V), and keep the 1 kΩ resistor.
* Settings: 115200 baud, 8N1.
* Rad Pro opens the port only while USB power is present, so keep the charger plugged in.
* Test with a terminal: `GET deviceId` answers `OK UNI-T UT334A;...`.

The converter can also be fitted inside the device, on the USB-C socket's D+/D− lines (see the [hardware reference](hardware.md#internal-usb-serial-mod)).

## Step 9: Finish Up

* 📖 **Read the documentation**:
  * [Rad Pro user's manual](../../users-manual.md) – Easy guide to using Rad Pro
  * [Rad Pro reference manual](../../reference-manual.md) – Technical reference for Rad Pro
  * [Ionizing radiation field guide](https://github.com/Gissio/ionizing-radiation-field-guide) – Learn about ionizing radiation
* ⭐ **Support the project** by starring the repository: [https://github.com/Gissio/radpro](https://github.com/Gissio/radpro)
* 👥 **Help us grow** — share Rad Pro on social networks, forums, or with fellow enthusiasts!

## Hardware Notes

<!-- Calculated as follows:

* Flash: 256 KB, 512-byte pages. Firmware 128 KB + 1 settings page → 255 datalog pages.
* Each page: 4-byte page state + 9-byte absolute record (padded to 12 bytes) → 496 bytes for differential records.

* With 1-byte differential values: [255 pages * (1 absolute record/page + 496 differential records/page [1 byte each])] = 126735 records
* With 2-byte differential values: [255 pages * (1 absolute record/page + 248 differential records/page [2 bytes each])] = 63495 records

* 60-minute and 10-minute intervals require 2-byte differential values.
* 1-minute intervals and less require 1-byte differential values.

 -->

### Data Storage Capacity

Rad Pro stores up to **126,735 measurements**.

At typical background radiation (~20 CPM), this corresponds to:

* **60-minute interval:** ~2645 days
* **10-minute interval:** ~440 days
* **1-minute interval:** ~88 days
* **10-second interval:** ~14 days
* **1-second interval:** ~35 hours

### High Voltage (HV) Generation

The HV is generated by an LM3478 boost converter, which the MCU can only start and stop (no PWM). Like the stock firmware, Rad Pro runs it in bursts: 5 ms every 24 ms, plus 2–3 ms after each pulse. There are no HV profile settings.

### Known Issues

* **Mains hum:** while the device is plugged into a laptop that is running on its charger, touching the device or holding a hand near the tube gives false counts (hundreds to thousands of CPM), caused by the charger's leakage current. Don't take readings in that setup: run on battery, from a phone, or with the laptop charger unplugged.
* The MCU stays in deep sleep while the device is off. Settings and the data log survive a battery change; after the battery is disconnected, the clock restarts at 2000-01-01 until you set the time.
