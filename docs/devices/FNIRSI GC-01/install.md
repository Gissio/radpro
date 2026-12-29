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

## Step 2: Start the Installer

1. Make sure your device is powered off.
2. Connect it to your computer using the USB data cable.
3. A **USB drive** should appear.

   > If no drive appears, see Troubleshooting below.

4. **Wait 10 seconds.** Windows writes its own files to the drive when it appears, and copying too early makes the installation fail.
5. In File Explorer, copy `fnirsi-gc01/radpro-fnirsi-gc01-installer-x.y.z.bin` from the extracted folder to the USB drive. This replaces the firmware of the device.

The device restarts, the drive disappears, and the screen shows **Open the web installer**.

## Step 3: Install Rad Pro

1. Keep the device connected, and open the Rad Pro web installer in Chrome or Edge: <https://gissio.github.io/radpro-installer/>
2. Follow the steps on the page. When the browser asks for a serial port, choose the one of your device.

The web installer detects the microprocessor of your device, and installs the right firmware. This can take a minute or more.

> If the installation is interrupted, keep the device connected, reload the page and try again. If the device was disconnected, start again from step 2.

### Troubleshooting

**No USB drive appears:**

* Make sure your USB cable supports data transfer
* Try another USB port
* Try a USB hub
* Try another Windows computer
* Hold **Right/Settings + OK/Power** to expose the USB drive
* After plugging in, press the **reset switch** (located near the USB connector, opposite the charge LED)

**The installer doesn't start:**

* Disconnect the device, connect it again, wait 10 seconds and copy the file again. After a failed copy, copying again without disconnecting doesn't work.
* Hold **OK/Power** before plugging in the USB cable, and keep holding throughout the process
* Try another USB port or a USB hub

**The screen shows "Unknown MCU":**

* The installer doesn't know the microprocessor of your device, so it stopped without changing anything else. Restore the original firmware as explained below, and [open an issue](https://github.com/Gissio/radpro/issues) with a photo of the circuit board.

**Want to restore the original firmware?**

* Connect the device, wait 10 seconds, and copy the stock firmware from the [firmware](firmware) folder to the USB drive

**Still no joy?**

* Try the alternative installation instructions: [install-stlink.md](install-stlink.md)

## Step 4: Basic Controls

Once installed, here are the essential controls:

### Navigation

* **Press Up / Down:** Change view / navigate menus
* **Press Right:** Select / open the app list
* **Press Left:** Go back / switch secondary display

### System

* **Hold OK:** Power on/off
* **Hold Left + OK:** Toggle lock mode

### Measurement Screen

* **Hold Left:** Reset measurement / dismiss alerts (in any app)
* **Hold Right:** Toggle pulse sound
* **Press OK:** Turn off display

### Random generator

* **Press Right:** Restart random generator

## Step 5: First Configuration

Check that background radiation readings are in the expected range of **~0.05–0.25 µSv/h**.

If readings are too low:

1. Open **Settings > Geiger tube > Tube type**
2. Select **HH614**

## Step 6: Finish Up

* 📖 **Read the documentation**:
  * [Rad Pro user's manual](../../users-manual.md) – Easy guide to using Rad Pro
  * [Rad Pro reference manual](../../reference-manual.md) – Technical reference for Rad Pro
  * [Ionizing radiation field guide](https://github.com/Gissio/ionizing-radiation-field-guide) – Learn about ionizing radiation
* ⭐ **Support the project** by starring the repository: [https://github.com/Gissio/radpro](https://github.com/Gissio/radpro)
* 👥 **Help us grow** — share Rad Pro on social networks, forums, or with fellow enthusiasts!

## Hardware Notes

### CH32F103R8 (WCH) Devices

<!-- Calculated as follows:

* With 1-byte differential values: [5 pages * (1 timestamp record/page [10 bytes] + 1014 differential records/page [1 byte each])] = 5075 records
* With 2-byte differential values: [5 pages * (1 timestamp record/page [10 bytes] + 507 differential records/page [2 byte each])] = 2540 records

* 60-minute and 10-minute intervals require 2-byte differential values.
* 1-minute intervals and less require 1-byte differential values.

 -->

#### Data Storage Capacity

Rad Pro stores up to **5,075 measurements**.

At typical background radiation (~20 CPM), this corresponds to:

* **60-minute interval:** ~105 days
* **10-minute interval:** ~17 days
* **1-minute interval:** ~84 hours
* **10-second interval:** ~14 hours
* **1-second interval:** ~84 minutes

#### High Voltage (HV) Profiles

* **Factory default:**
  9.207 kHz frequency, 75% duty cycle

### APM32F103R8 (Geehy) Devices

<!-- Calculated as follows:

* With 1-byte differential values: [71 pages * (1 timestamp record/page [10 bytes] + 1014 differential records/page [1 byte each])] = 72065 records
* With 2-byte differential values: [71 pages * (1 timestamp record/page [10 bytes] + 507 differential records/page [2 byte each])] = 36068 records

* 60-minute and 10-minute intervals require 2-byte differential values.
* 1-minute intervals and less require 1-byte differential values.

 -->

#### Data Storage Capacity

Rad Pro stores up to **72,065 measurements**.

At typical background radiation (~20 CPM), this corresponds to:

* **60-minute interval:** ~1502 days
* **10-minute interval:** ~250 days
* **1-minute interval:** ~50 days
* **10-second interval:** ~8 days
* **1-second interval:** ~20 hours
