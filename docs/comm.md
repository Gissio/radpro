# Rad Pro USB Communications Protocol

This document outlines the configuration and commands for establishing a USB data connection with a Rad Pro device using an ASCII-based, request-response protocol. All commands and responses terminate with `\r\n` (ASCII carriage return and newline).

## USB Configuration

To connect to a Rad Pro device via USB, use the following settings:

* **Baudrate**: 115200
* **Data bits**: 8
* **Parity**: None
* **Stop bits**: 1
* **Flow control**: None

## Protocol Overview

The protocol operates on a request-response model, with commands sent as ASCII text. Responses begin with `OK` for success or `ERROR` for invalid/erroneous requests. Requests with unexpected trailing arguments, out-of-range numbers or more than 63 characters are answered with `ERROR`. All numerical values are in decimal format unless otherwise specified.

A previous client that closed the port before reading its response may leave that response pending on the device. After opening the port, wait about 100 ms and discard any received data (e.g., `reset_input_buffer()` in pySerial) before sending the first request. Otherwise every response may be shifted by one.

## Commands

### Get Device Identification

* **Request**: `GET deviceId\r\n`
* **Response**: `OK [hardware-id];[software-id];[device-id]\r\n`
* **Description**: Retrieves the device's hardware and software details.
  * `[hardware-id]`: Hardware type, e.g., `FS2011 (STM32F051C8)`, `Bosean FS-600`, `GQ GMC-800`, or `Rad Pro simulator`.
  * `[software-id]`: Software version, e.g., `Rad Pro 2.0/en` (version/language).
  * `[device-id]`: Unique device identifier.
* **Example**:

  ```text
  GET deviceId
  OK FS2011 (STM32F051C8);Rad Pro 2.0/en;b5706d937087f975b5812810
  ```

### Get Device Power

* **Request**: `GET devicePower\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the device's power state (`0`: off, `1`: on).
* **Example**:

  ```text
  GET devicePower
  OK 1
  ```

### Set Device Power

* **Request**: `SET devicePower [value]\r\n`
* **Response**: `OK\r\n`
* **Description**: Sets the device's power state (`0`: off, `1`: on).
* **Example**:

  ```text
  SET devicePower 1
  OK
  ```

### Get Device Battery Voltage

* **Request**: `GET deviceBatteryVoltage\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the battery voltage (all cells) in volts, with three decimal places.
* **Example**:

  ```text
  GET deviceBatteryVoltage
  OK 1.421
  ```

### Get Device Date And Time

* **Request**: `GET deviceTime\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the device's current UNIX timestamp (seconds since 1/1/1970).
* **Example**:

  ```text
  GET deviceTime
  OK 1690000000
  ```

### Set Device Date And Time

* **Request**: `SET deviceTime [value]\r\n`
* **Response**: `OK\r\n`
* **Description**: Sets the device's date and time using a UNIX timestamp.
* **Example**:

  ```text
  SET deviceTime 1690000300
  OK
  ```

### Get Device Time Zone

* **Request**: `GET deviceTimeZone\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the device's time zone offset from UTC (in hours).
* **Example**:

  ```text
  GET deviceTimeZone
  OK 1.0
  ```

### Set Device Time Zone

* **Request**: `SET deviceTimeZone [value]\r\n`
* **Response**: `OK\r\n`
* **Description**: Sets the device's time zone offset from UTC (in hours), rounded to the nearest whole hour.
* **Example**:

  ```text
  SET deviceTimeZone -5.0
  OK
  ```

### Get Tube Type

* **Request**: `GET tubeType\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the tube's type.
* **Example**:

  ```text
  GET tubeType
  OK M4011
  ```

### Get Tube Lifetime

* **Request**: `GET tubeTime\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the tube's operational lifetime in seconds.
* **Example**:

  ```text
  GET tubeTime
  OK 16000
  ```

### Set Tube Lifetime

* **Request**: `SET tubeTime [value]\r\n`
* **Response**: `OK\r\n`
* **Description**: Sets the tube's operational lifetime in seconds.
* **Example**:

  ```text
  SET tubeTime 17000
  OK
  ```

### Get Tube Pulse Count

* **Request**: `GET tubePulseCount\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the tube's lifetime pulse count, which overflows to 0 after 2³²-1. Updated continuously.
* **Example**:

  ```text
  GET tubePulseCount
  OK 1500
  ```

### Set Tube Pulse Count

* **Request**: `SET tubePulseCount [value]\r\n`
* **Response**: `OK\r\n`
* **Description**: Sets the tube's lifetime pulse count.
* **Example**:

  ```text
  SET tubePulseCount 1600
  OK
  ```

### Get Tube Rate

* **Request**: `GET tubeRate\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the tube's instantaneous rate in counts per minute (cpm), with three decimal places, updated every second. For better precision, calculate the rate using two `GET tubePulseCount` measurements over a time interval: `(pulse_count_end - pulse_count_start) / time_interval_in_minutes`.
* **Example**:

  ```text
  GET tubeRate
  OK 142.857
  ```

### Get Tube Sensitivity

* **Request**: `GET tubeSensitivity\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the tube's effective sensitivity in cpm/µSv/h, with three decimal places. This is the tube sensitivity (the tube type's default or the custom value) multiplied by the factor from the source compensation setting. With Cs-137 source compensation (factor 1.0), it equals the tube sensitivity.
* **Example**:

  ```text
  GET tubeSensitivity
  OK 153.800
  ```

### Get Tube Dead Time

* **Request**: `GET tubeDeadTime\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns an upper bound of the tube's dead time in seconds, with seven decimal places.
* **Example**:

  ```text
  GET tubeDeadTime
  OK 0.0002420
  ```

### Get Tube Dead-Time Compensation

* **Request**: `GET tubeDeadTimeCompensation\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the tube's dead-time compensation in seconds, with seven decimal places. Returns `0.0000000` if disabled.
* **Example**:

  ```text
  GET tubeDeadTimeCompensation
  OK 0.0002500
  ```

### Get Tube PWM Frequency (Supported Devices)

* **Request**: `GET tubeHVFrequency\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the PWM frequency of the high-voltage generator in Hz, with two decimal places.
* **Example**:

  ```text
  GET tubeHVFrequency
  OK 1250.00
  ```

### Set Tube PWM Frequency (Supported Devices)

* **Request**: `SET tubeHVFrequency [value]\r\n`
* **Response**: `OK\r\n`
* **Description**: Sets the PWM frequency of the high-voltage generator (100 to 100000 Hz), with up to two decimal places.
* **Example**:

  ```text
  SET tubeHVFrequency 2500.00
  OK
  ```

### Get Tube PWM Duty Cycle (Supported Devices)

* **Request**: `GET tubeHVDutyCycle\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the PWM duty cycle of the high-voltage generator, with five decimal places.
* **Example**:

  ```text
  GET tubeHVDutyCycle
  OK 0.09750
  ```

### Set Tube PWM Duty Cycle (Supported Devices)

* **Request**: `SET tubeHVDutyCycle [value]\r\n`
* **Response**: `OK\r\n`
* **Description**: Sets the PWM duty cycle (0.0 to 1.0), with up to five decimal places.
* **Example**:

  ```text
  SET tubeHVDutyCycle 0.05
  OK
  ```

### Get Electric Field (Supported Devices)

* **Request**: `GET electricField\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the electric field in volts per meter, with three decimal places.
* **Example**:

  ```text
  GET electricField
  OK 16.231
  ```

### Get Magnetic Field (Supported Devices)

* **Request**: `GET magneticField\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns the magnetic field in Tesla, with nine decimal places.
* **Example**:

  ```text
  GET magneticField
  OK 0.000000025
  ```

### Retrieve Data Log

* **Request**: `GET datalog [start-time] [end-time] [max-record-num]\r\n`
* **Response**: `OK [data]\r\n`
* **Description**: Fetches data log records stored in flash memory. All parameters are optional.
  * `[start-time]`: UNIX timestamp (seconds since 1/1/1970) to include records from this time onward. Use `0` to include all earlier records.
  * `[end-time]`: UNIX timestamp to include records up to this time. Use `4294967295` to include all later records.
  * `[max-record-num]`: Maximum number of records to return.
  * `[data]`: Semicolon-separated records, each containing comma-separated fields. The first record lists field names (`time`, `tubePulseCount`), followed by measurements records (ordered from least to most recent). Empty records (`;;`) indicate the start of a new logging session.
  * Note: Data logging is paused during the download process.
  * Note: If the download is interrupted on the device (e.g., by a clock change, a logging mode change, a data log reset or powering off), the response ends with an `ERROR` record (`;ERROR`), indicating that the data is incomplete.
* **Example**:

  ```text
  GET datalog 1690000000
  OK time,tubePulseCount;;1690000000,1542;1690000060,1618;1690000120,1693
  ```

### Reset Data Log

* **Request**: `RESET datalog\r\n`
* **Response**: `OK\r\n`
* **Description**: Clears the data log in flash memory.
* **Example**:

  ```text
  RESET datalog
  OK
  ```

### Retrieve Random Data (Supported Devices)

* **Request**: `GET randomData\r\n`
* **Response**: `OK [value]\r\n`
* **Description**: Returns up to 16 bytes from the random generator, in hexadecimal (0-9, a-f). Returns `OK` without a value when no random data is available yet. Returns `ERROR` on devices without the random generator: the FNIRSI GC-01 (CH32), and custom builds without `APP_RNG`.
* **Example**:

  ```text
  GET randomData
  OK 9155facb75c00e331cf7fd625102f37a
  ```

### Start Bootloader (Supported Devices)

* **Request**: `START bootloader\r\n`
* **Response**: `OK\r\n`
* **Description**: Powers off the measurements, shows "Update mode" and starts the bootloader. On most devices, this is the system bootloader of the microcontroller. On the FS2011, FS-600, FS-1000, GC-01, GC-03 and GMC-800V2, it is the RAM bootloader described below.
* **Example**:

  ```text
  START bootloader
  OK
  ```

#### RAM bootloader

The RAM bootloader receives a program and runs it from RAM. It uses the same serial settings as the rest of the protocol (115200 baud, 8N1).

1. After the `OK` response, the device sends the byte `0x79` when it is ready.
2. Send, without waiting for further responses:
   * The size of the program in bytes (32 bits, most significant byte first).
   * The checksum of the program (32 bits, most significant byte first).
   * The program.
3. The device checks the program and runs it.

If the checksum is wrong, the program is too large (the last 512 bytes of the RAM are reserved; on the GC-01, the maximum is 6144 bytes; on the GC-03 and GMC-800V2, 7168 bytes), or no byte arrives for about 10 seconds, the device restarts.

The checksum is the value that becomes zero after doing the following for every byte of the program: subtract the byte, then rotate left by one bit. To calculate it, start from zero and go through the program backwards: rotate right by one bit, then add the byte.

The program is stored at the start of the RAM (`0x20000000`; on the GC-01, `0x20003400`; on the GC-03, `0x20005400`; on the GMC-800V2, `0x20004000`) and must begin with its initial stack pointer and the address of its first function. The power stays on, also when USB is disconnected. The program starts with interrupts disabled and the watchdog running (it must be reloaded at least every 0.5 seconds), and never returns: to restart the device, stop reloading the watchdog.

The microcontroller of the GC-01, GC-03 and GMC-800V2 is itself the USB device. The program must therefore start USB again: the serial port disappears for a moment, and comes back with the same serial number. To restart the device, the program must start the firmware directly, with its initial stack pointer: after a reset, the manufacturer's bootloader can stay active while a computer is connected.

`platform.io/src/stm32/stm32_loader.c` is such a program. It speaks the protocol of the STM32 system bootloader (ST application note AN3155) at 115200 baud, 8E1. Differences: Get ID returns the name of the device, the whole flash memory can't be erased at once, and Go only restarts the device (on the GC-01, GC-03 and GMC-800V2, the serial port disappears again for a moment). After erasing flash memory, it waits for the host for as long as the device has power, so that an interrupted update can be resumed. `tools/test-bootloader.py` shows how to use both.

### Error Handling

* **Response**: `ERROR\r\n`
* **Description**: Returned for invalid or erroneous requests.
* **Example**:

  ```text
  SET time
  ERROR
  ```
