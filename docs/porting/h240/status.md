# GC-01 H240-VER2.2 support

This experimental French target runs Rad Pro on the H240-VER2.2 board
with a CA32F0156L2. It provides a color interface, five-button navigation,
low-power shutdown and raw pulse measurements. Choose CPS or CPM under **Settings >
Measurements**. Use the latest sample or a 10-, 30- or 60-second rolling
rate. The average view can freeze the result after a selected duration or
statistical precision. The history view graphs the last ten minutes of
the current session in CPM. Date and time use the CA32 real-time clock.

Hold the center button for about one second to turn off the counter.
On battery, Rad Pro stops measurements and puts the display and processor
to sleep after the button is released and any battery indication ends.
Hold the center button again to resume counting. USB insertion wakes the
processor and briefly shows the battery indicator with measurements
stopped. The board power rail remains held in STOP.

## Build

```sh
pio run -d platform.io -e h240-ca32f0156l2-fr
```

PlatformIO produces `platform.io/.pio/build/h240-ca32f0156l2-fr/radpro-h240.bin`
with the application CRC filled in. It also emits the raw BIN, ELF and
linker map. The flash layout allocates 96 KiB to the program, 4 KiB to
settings and 28 KiB to the journal. The SWD kit can migrate an exact
earlier 40 KiB Rad Pro image and restore the off-device factory backup.
Run `tools/sign.py` from a fresh release directory to assemble the H240
binary, checksum and SWD installation kit. Installation requires the
qualified factory profile and a full backup from the device.

## Architecture

| Area | Implementation |
| --- | --- |
| Startup | CA32 Cortex-M0 at 16 MHz using HSI with a 1 kHz system tick. The linker reserves 96 KiB at `0x08000000` and 1,536 bytes of stack in the 8 KiB SRAM budget. |
| Board I/O | [`platform.io/src/ca32`](../../../platform.io/src/ca32) owns CA32 GPIO, display, buttons, power, ADC and Geiger timing. |
| Display | The GC9307-family color panel uses SPI1 and the existing MCU renderer. TIM1 controls its backlight. |
| Pulse acquisition | TIM3 samples the active-low PA10 detector input at about 15 kHz. TIM14 drives the converter on PA15 at a nominal 2 kHz and 20% duty. |
| Measurements | The shared `RADPRO_RAW_COUNTER` profile consumes hardware counter deltas and displays rates, elapsed time and totals. After a main-loop delay that outlasts the sample buffer, totals retain all pulses and the chart shows the missing intervals as gaps. |
| Feedback | The buzzer and backlight share TIM1. The pulse LED and vibrator use the factory GPIO assignments. |
| Image integrity | The H240 build fills the linker-reserved CRC word. Startup checks the CRC and a healthy display before starting measurements. |

## Storage qualification

The packaged build keeps settings in RAM. `H240_STANDBY_FLASH_WRITE`
enables an experimental settings backend that can program the dedicated
state page only after the image checksum passes and measurement stops.
Power loss while recycling that single page can lose the last saved state.
The integrated build uses a new page identifier for this experimental
format. It starts from defaults when it encounters older H240 settings.
The journal partition is reserved. To enable continuous logging, an
instrumented board test must show that the detector counts known pulses
while flash programming and page erase are in progress. The current
sampling interrupt depends on the clock that changes during programming.

Dose conversion, dose alarms, the random generator and PC export require
board-specific qualification. Battery voltage uses the factory gauge
thresholds as an estimate.

## Validation

The hardware bring-up build passed cold boot, view and menu navigation,
and standby and wake on one H240-VER2.2. It reported 81 background pulses in 7 minutes 21 seconds
(11.0 CPM). A full 128 KiB readback matched the expected image. A
supervised factory restore reproduced the original 128 KiB and booted.
Host tests cover multi-digit rendering and keeping measurements disabled
after a latched display fault. Converter waveform, detector response and
recovery after power loss during a flash write require separate tests.

The 32-page migration from the earlier Rad Pro image succeeded on one
H240. All 128 KiB matched the expected image in readback. A software
reset reached the measurement view, reported a healthy display and
counted background pulses. That build started the RTC oscillator but
failed to synchronize its registers.

The corrected build synchronizes the RTC and programs its divider without
clearing the clock. The divider reads back as zero on the tested H240
even while its counter advances once per second. In a 24-page SWD update,
the full 128 KiB readback matched the expected image. The update preserved
all 32 KiB reserved for settings and the log. UTC set before programming survived
the software reset. After boot the counter advanced by three seconds in
3.1 seconds and read within two seconds of the host. Retention after
disconnecting the battery remains untested. The full factory restore for
this layout passed host simulation using the actual 128 KiB capture.

The H240, FS2011 STM32, GC-01 CH32 and GC-01 APM32 targets built with
PlatformIO Core 6.2.0 and ST STM32 20.0.0.
`sh tests/test-raw-counter.sh` covers counter wrap, delayed processing,
isolated pulses, CPS/CPM formatting, timed acquisitions, graph rendering
and display-fault guards. It also exercises the center-button timer,
the USB and battery transitions, and mock registers for STOP and wake.
The pre-integration STOP build passed a full 128 KiB SWD update readback
and booted into measurement on the tested board. Posting the normal power-key event via
SWD stopped measurement, drove PA15 low and gated TIM14. The debug port
then stopped serving memory requests while USB was reported connected.
The firmware's USB detection state was unavailable at that point.
The owner reported that the device woke after the follow-up check.
The probe was unavailable for a register-level check after wake. Wake on
USB insertion and battery current in STOP remain unverified.
`sh tests/test-h240-persistence.sh` checks RTC
initialization and settings recovery with host mocks.

[Hardware wiring](hardware.md) · [Register provenance](reverse-engineering.md) · [Source references](sources.md)
