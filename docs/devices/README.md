# Supported Devices

Each device folder holds two documents:

* **install.md**: installation guide for users (installing, updating, restoring the original firmware, basic controls, data storage capacity).
* **hardware.md**: hardware reference for developers (overview, MCU pinout, connectors, display initialization), in the same layout for every device.

| Device | MCU | Display | Installation | Docs |
| --- | --- | --- | --- | --- |
| FS2011/YT-203B | STM32F051C8, GD32F150C8, GD32F103C8 | 128×64 monochrome | ST-LINK | [Install](FS2011/install.md), [Hardware](FS2011/hardware.md) |
| Bosean FS-600/FS-1000 | STM32G070CB | 128×64 monochrome | ST-LINK | [Install](Bosean%20FS-600,%20FS-1000/install.md), [Hardware](Bosean%20FS-600,%20FS-1000/hardware.md) |
| Bosean FS-5000 | STM32L431RC | 240×320 color | ST-LINK | [Install](Bosean%20FS-5000/install.md), [Hardware](Bosean%20FS-5000/hardware.md) |
| FNIRSI GC-01/JOY-IT JT-RAD01 | CH32F103R8T6, APM32F103RBT6 | 320×240 color | USB (ST-LINK as fallback) | [Install](FNIRSI%20GC-01/install.md), [Install (ST-LINK)](FNIRSI%20GC-01/install-stlink.md), [Hardware](FNIRSI%20GC-01/hardware.md) |
| FNIRSI GC-03 | CH32F203RC | 240×320 color | USB | [Install](FNIRSI%20GC-03/install.md), [Hardware](FNIRSI%20GC-03/hardware.md) |
| GQ GMC-800/GMC-800V2 | GD32F303RC | 240×320 color | USB | [Install](GQ%20GMC-800/install.md), [Hardware](GQ%20GMC-800/hardware.md) |
| UNI-T UT334A | FM33LC043N | 240×320 color | ST-LINK | [Install](UNI-T%20UT334A/install.md), [Hardware](UNI-T%20UT334A/hardware.md) |

## Hardware Reference Layout

Every `hardware.md` uses these sections, in this order (sections with nothing known are left out):

1. **Overview**: one table with the MCU, board revisions, display, keys, Geiger tube, HV supply, battery, communication and other peripherals.
2. **MCU Pinout**: one table (`Pin | Mode | Signal | Notes`), sorted by port and pin. Signal names are the firmware's names (`KEY_LEFT`, `TUBE_HV`, …); physical key labels, active levels, board variants and unused pins go in Notes.
3. **Connectors**: one table per connector, with its orientation stated above the table.
4. **Integrated Circuits**: reference designators and parts, when known.
5. **Display**: controller, resolution and bus, then the initialization sequence as hex bytes (`command data… ; description`, delays and pin changes as comment lines).
6. Device-specific sections as needed (pulse detection, HV supply, power, known issues, debugging).
