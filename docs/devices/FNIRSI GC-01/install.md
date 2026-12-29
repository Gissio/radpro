# Installing Rad Pro on the FNIRSI GC-01/JOY-IT JT-RAD01

This guide explains how to install **Rad Pro** on FNIRSI GC-01 and JOY-IT JT-RAD01 Geiger counters.

If Rad Pro 4.0 or newer is already installed on your device, you can upgrade using the [Rad Pro web installer](https://gissio.github.io/radpro-installer/). If you have an older version of Rad Pro, download the data log before following this guide.

## What You'll Need

* A **USB data cable** (charging-only cables will not work)
* A **Windows 10 or Windows 11 computer**

> ⚠️ **Use a Windows 10/11 computer.** macOS and Linux are not supported for installation. If something goes wrong on an unsupported OS, recovery requires a Windows machine.

## Step 1: Download the Firmware

1. Go to the Rad Pro releases page: <https://github.com/Gissio/radpro/releases>
2. Download the latest `radpro-[version].zip`.
3. Extract the archive on your computer.

## Step 2: Flash Rad Pro

1. Make sure your device is powered off.
2. Connect it to your computer using the USB data cable.
3. A **USB drive** should appear.

   > If no drive appears, see Troubleshooting below.

4. Open the extracted firmware folder: `fnirsi-gc01_[microprocessor]/firmware/` and choose the correct firmware file: `radpro-fnirsi-gc01_[microprocessor]-[language]-x.y.z.bin`
   * `[microprocessor]` is `apm32f103rbt6` or `ch32f103r8t6`. Start with `apm32f103rbt6`. If you get a **Drive full** error, disconnect the device and retry using `ch32f103r8t6`.
   * `[language]` is a two-letter code (e.g., `en`, `es`)
5. **Wait at least 10 seconds after the drive appears.** Windows writes its own files to it first, and copying too early makes the installation fail.
6. Copy the file to the USB drive using File Explorer.

The device will automatically reboot when the transfer completes.

After reboot, **Rad Pro is installed**.

### Troubleshooting

**Device not detected:**

* Make sure your USB cable supports data transfer
* Try another USB port
* Try a USB hub
* Try another Windows computer
* Hold **Right/Settings + OK/Power** to expose the USB drive
* After plugging in, press the **reset switch** (located near the USB connector, opposite the charge LED)

**Installation fails:**

* Disconnect the device, connect it again, wait 10 seconds and copy the file again. After a failed copy, copying again without disconnecting doesn't work.
* Try another USB port
* Try a USB hub
* Hold **OK/Power** before plugging in the USB cable, and keep holding throughout the process

**Want to restore the original firmware?**

* Copy the stock firmware from the [firmware](firmware) folder to the device using the same process, including the 10-second wait

**Still no joy?**

* Try the alternative installation instructions: [install-stlink.md](install-stlink.md)

## Step 3: Basic Controls

Once installed, here are the essential controls:

### Navigation

* **Press Up / Down:** Change view / navigate menus
* **Press Right:** Select / open the app list
* **Press OK:** Select (in menus)
* **Press Left:** Go back / switch secondary display

### System

* **Hold OK:** Power on/off
* **Hold Left + OK:** Toggle lock mode

### Measurement Screen

* **Hold Left:** Reset measurement / dismiss alerts (in any app)
* **Hold Right:** Toggle pulse sound
* **Press OK:** Turn off display

### Random generator

Not available on CH32F103R8 devices, which also leave out chess in Chinese, Japanese and Korean.

* **Press Right:** Restart random generator

## Step 4: First Configuration

Check that background radiation readings are in the expected range of **~0.05–0.25 µSv/h**.

If readings are too low:

1. Open **Settings > Geiger tube > Tube type**
2. Select **HH614**

## Step 5: Finish Up

* 📖 **Read the documentation**:
  * [Rad Pro user's manual](../../users-manual.md) – Easy guide to using Rad Pro
  * [Rad Pro reference manual](../../reference-manual.md) – Technical reference for Rad Pro
  * [Ionizing radiation field guide](https://github.com/Gissio/ionizing-radiation-field-guide) – Learn about ionizing radiation
* ⭐ **Support the project** by starring the repository: [https://github.com/Gissio/radpro](https://github.com/Gissio/radpro)
* 👥 **Help us grow** — share Rad Pro on social networks, forums, or with fellow enthusiasts!

## Hardware Notes

### CH32F103R8 (WCH) Devices

<!-- Calculated as follows:

* With 1-byte differential values: [4 pages * (1 timestamp record/page [10 bytes] + 1014 differential records/page [1 byte each])] = 4060 records
* With 2-byte differential values: [4 pages * (1 timestamp record/page [10 bytes] + 507 differential records/page [2 byte each])] = 2032 records

* 60-minute and 10-minute intervals require 2-byte differential values.
* 1-minute intervals and less require 1-byte differential values.

 -->

#### Data Storage Capacity

Rad Pro stores up to **4,060 measurements** (fewer in some languages).

At typical background radiation (~20 CPM), this corresponds to:

* **60-minute interval:** ~84 days
* **10-minute interval:** ~14 days
* **1-minute interval:** ~67 hours
* **10-second interval:** ~11 hours
* **1-second interval:** ~67 minutes

#### High Voltage (HV) Profiles

* **Factory default:**
  9.207 kHz frequency, 75% duty cycle

### APM32F103R8 (Geehy) Devices

<!-- Calculated as follows:

* With 1-byte differential values: [60 pages * (1 timestamp record/page [10 bytes] + 1014 differential records/page [1 byte each])] = 60900 records
* With 2-byte differential values: [60 pages * (1 timestamp record/page [10 bytes] + 507 differential records/page [2 byte each])] = 30480 records

* 60-minute and 10-minute intervals require 2-byte differential values.
* 1-minute intervals and less require 1-byte differential values.

 -->

#### Data Storage Capacity

Rad Pro stores up to **60,900 measurements** (fewer in some languages).

At typical background radiation (~20 CPM), this corresponds to:

* **60-minute interval:** ~1270 days
* **10-minute interval:** ~211 days
* **1-minute interval:** ~42 days
* **10-second interval:** ~7 days
* **1-second interval:** ~16 hours
