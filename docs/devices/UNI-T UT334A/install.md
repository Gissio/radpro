# Installing Rad Pro on the UNI-T UT334A

This guide explains how to install **Rad Pro** on UNI-T UT334A Geiger counters.

The UT334A has no USB data connection: its USB-C socket only charges. Installing, updating and restoring always go through the SWD pads inside the device.

## What You'll Need

* An **ST-LINK V2 programmer** (or compatible clone)
* A **fine soldering iron** and thin wire (or pogo pins) for the SWD pads
* **Tweezers** or a push-button, to hold the MCU in reset during installation
* A **charged battery** in the device
* A **Phillips screwdriver**
* A **computer** (Windows, Linux, or macOS)

Windows only:

* Install the ST-LINK driver:
  [https://www.st.com/en/development-tools/stsw-link009.html](https://www.st.com/en/development-tools/stsw-link009.html)

### Safety

* **High voltage:** the HV section (LM3478 converter, 1.5 mH inductor, diode multiplier and tube ends) carries about 400 V. The SWD pads are away from it, but do not touch the HV parts while the device is open.
* **Never connect the ST-LINK 3.3 V pin.** The board runs from its own battery (3.0 V). Powered from the ST-LINK, the MCU browns out during erase/program and the flash ends up half written.
* **Never accept "unlock", "unsecure" or "remove read protection"** in any tool. On this MCU it erases the whole chip, including the original firmware.
* Do not use STM32CubeProgrammer or ST-LINK Utility: the MCU is a Fudan FM33LC043N, not an STM32.

## Step 1: Download the Firmware

1. Go to the Rad Pro releases page: <https://github.com/Gissio/radpro/releases>
2. Download the latest `radpro-[version].zip`.
3. Extract the archive on your computer.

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
* The ST-LINK's RST line cannot reset this board. Whenever the installer asks you to **hold NRST**, short pad 1 to GND with tweezers or a push-button.

⚠️ Double-check all connections before powering anything. Incorrect wiring can damage the device.

![ST-LINK V2 programmer](../../img/ST-LINK-V2.png)

## Step 3: Flash Rad Pro

Keep the battery connected, leave the ST-LINK 3.3 V pin unconnected and unplug USB.

1. Open the extracted firmware folder: `uni-t-ut334a/`
2. Run the Installer:
   * **Windows:** double-click `install.bat`
   * **Linux:** run `./install.sh` in a terminal
   * **macOS:** open Terminal and run `install.sh`
3. When prompted, enter your preferred language (e.g., `en`, `es`)
4. The original firmware turns the SWD pins into outputs right after boot, so the programmer can only connect while the MCU is held in reset. When the installer asks, **hold NRST**, and release it when told to.

The original firmware is automatically **backed up** into the `backup/` folder.

Rad Pro is flashed to the device. Hold **OK** for about 3 seconds to power on.

> The original firmware is not distributed with Rad Pro. Keep the backup file safe, in at least two places—it is the only way to restore the original firmware. Do not publish it: it is UNI-T's copyrighted firmware.

If the installer reports that the device is **read-protected**, stop: the original firmware cannot be backed up, and installing Rad Pro would be a one-way trip.

### Troubleshooting

* **The installer cannot connect:** check the wiring, and make sure you hold NRST until the installer tells you to release it.
* **Flash controller locked ("Nothing was erased"):** disconnect the battery for 5 seconds, reconnect it and run the installer again.
* **Verification fails:** do not power-cycle the device. Run the installer again, or restore the original firmware.
* **The device stays dark after a failed session:** disconnect the battery for 5 seconds, reconnect it and run the installer again.

### Restoring Original Firmware

* **Windows:** drag the backup file onto `install.bat`
* **Linux/macOS:** pass the backup file to `install.sh`

### Updating Rad Pro

Rad Pro leaves the SWD pins free, so no NRST hold is needed once it is installed. Connect the ST-LINK as for the installation, **switch the device on** (while off, the MCU sleeps and does not answer the programmer), and run the update script instead of the installer:

* **Windows:** double-click `update.bat`
* **Linux:** run `./update.sh` in a terminal
* **macOS:** open Terminal and run `update.sh`

When prompted, enter the language of the installed firmware.

The device's flash memory, including the data log, is first **backed up** into the `backup/` folder. The settings are also kept, unless the release notes say that the new version resets them.

The update stops without changing the device if the new firmware stores the data log elsewhere in memory (which can happen when you choose a different language). In that case, [download the data log](../../users-manual.md#43-export) first (requires the [serial connection](#add-a-serial-connection)), then use the installer.

## Step 4: Reassemble the Device

* Disconnect the ST-LINK
* Reassemble the device

If you want to update Rad Pro later without opening the device, bring the SWD pads out first.

## Step 5: Basic Controls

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

## Step 6: First Configuration

The **HH614** tube type (**Settings > Geiger tube > Tube type**) is selected by default.

## Step 7: Optional Mods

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

## Step 8: Finish Up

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
