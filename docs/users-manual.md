# Rad Pro User's Manual

**Rad Pro** is a custom firmware that enhances the capabilities of supported Geiger counters. It provides advanced measurement tools, data logging, alerting, and visualization features beyond stock firmware.

## 1. Getting Started: What You're Measuring

Before using Rad Pro, it helps to understand what the device is actually telling you.

### 1.1 Instantaneous Rate

<img src="img/view-instantaneous.png" alt="Instantaneous rate" width="320px"/>

The **instantaneous rate** is the current intensity of ionizing radiation detected by the Geiger tube.

* Typically expressed in **µSv/h** or **CPM**
* Based on detected pulses from the Geiger tube
* Shown as a continuously updated estimate

Because radiation is random, instantaneous readings may fluctuate significantly.

Fast-changing numbers do not necessarily indicate changing radiation levels—they often reflect statistical noise.

### 1.2 Average Rate

<img src="img/view-average.png" alt="Average rate" width="320px"/>

Rad Pro improves measurement reliability by averaging measurements over time.

* **Short averaging** → faster response, more noise
* **Long averaging** → slower response, more stable results

Each reading includes a **confidence interval**, indicating its precision.

> **Key idea:** A stable reading requires both time and enough detected counts.

In low-radiation environments, stability takes longer to achieve.

In practice:

* Use the instantaneous rate to detect changes
* Use the average rate to assess actual levels

### 1.3 Cumulative Dose

<img src="img/view-cumulative.png" alt="Cumulative dose" width="320px"/>

While the instantaneous rate tells you "how intense right now", the dose tells you "how much over time".

* Continuously accumulated during operation
* Saved when you turn off the device: if it loses power while on, the dose accumulated since you turned it on is lost
* Useful for tracking total exposure

## 2. Using the Device

### 2.1 Apps

<img src="img/view-apps.png" alt="App list" width="320px"/>

The home screen, **Radiation**, shows the instantaneous rate, the average rate and the cumulative dose. Everything else is organized into apps:

* **History:** radiation levels over time
* **Cloud chamber** (if supported): a track on the screen for every detected pulse
* **EMF meter** (if supported): electric and magnetic field strength
* **Random generator** (if supported): random numbers from radioactive decay
* **Chess** (if supported): play against the device
* **Intervals** (if supported): how much time passes between pulses
* **Statistics:** tube and device information
* **Settings**

Press **Select** in the home screen to open the app list. **Back** returns from an app to the list, and from the list to the home screen. The list wraps around: from the first app, the up arrow goes straight to **Settings**.

The controls work the same everywhere:

* The **arrow keys** change the view, or move through menus. In **History**, they change the time period.
* **Select** opens the selected item, and **Back** goes back.
* In the home screen, **Back** switches the secondary value. In the **EMF meter** app, **Select** does.
* On the Bosean FS-1000, Bosean FS-5000, GQ GMC-800, GQ GMC-800V2 and UNI-T UT334A, the home screen is different: the **up/left** key goes to the next view, and the **down/right** key switches the secondary value. On the GQ GMC-800 and GQ GMC-800V2, **Back** turns the display off. On the Bosean FS-5000 and UNI-T UT334A, **OK** does.
* **Holding Back** dismisses an alert, in any app. If there is no alert to dismiss, it resets the current measurement. On the Bosean FS-1000, Bosean FS-5000 and UNI-T UT334A, this takes a long hold (one second), and only resets in the home screen. The cumulative dose asks for confirmation first.

**Note:** To find these keys on your device, refer to the device installation instructions.

### 2.2 Visual Bar

<img src="img/view-visualbar.png" alt="Visual bar" width="320px"/>

The **visual bar** on the instantaneous rate screen represents radiation levels on a logarithmic scale.

* Each step corresponds to a **10× increase**
* Designed to make both low and high levels readable
* On color displays, the zones above the rate warning and rate alarm levels are shaded (except in the night theme)

This allows you to quickly recognize significant changes without focusing on exact values.

### 2.3 History Screen

<img src="img/view-history.png" alt="History screen" width="320px"/>

Rad Pro records and visualizes measurements over multiple time scales:

* 10 minutes
* 1 hour
* 1 day
* 1 week
* 1 month
* 1 year

These views help you:

* Identify trends
* Detect anomalies
* Understand long-term exposure patterns

Like the visual bar, history plots use a **logarithmic scale**.

### 2.4 Intervals Screen

<img src="img/view-intervals.png" alt="Intervals screen" width="320px"/>

Shows how much time passes between one pulse and the next:

* Each bar covers intervals up to twice as long as the previous one, from 10 µs (left) to 100 s (right)
* The height of a bar shows how many intervals of that length were counted
* Both axes use a **logarithmic scale**

Radioactive decay is random, so the bars form a single hump. Its peak is close to the average interval, and moves to the left as the radiation level rises.

Rad Pro records the intervals from power-on, also while you use other apps. Hold **Back** to start over. On the Bosean FS-5000 and UNI-T UT334A, hold **down/right** for one second instead. On the Bosean FS-1000, turn the device off and on.

### 2.5 Lock Mode

<img src="img/view-lock.png" alt="Lock mode" width="320px"/>

**Lock mode** prevents accidental input while the device is being carried or handled.

* Shows the essentials on a single screen: the instantaneous rate and the cumulative dose, plus the electric (E) and magnetic (M) fields on devices with an EMF meter
* Shows a padlock in the title bar, which alternates with the bell during an alert
* Ignores all keys, except to turn the display on and off, to dismiss alerts and, on devices with voice, to hear the instantaneous rate
* Requires a key combination to lock and unlock
* Unlocking returns to the app you were using

**Note:** To toggle lock mode, refer to the device installation instructions.

## 3. Alerts

<img src="img/view-alert.png" alt="Alerts" width="320px"/>

Rad Pro can notify you when radiation levels exceed defined thresholds.

### 3.1 Alert Types

* **Warning** — early indication
* **Alarm** — critical threshold exceeded

### 3.2 Alert Signals

Alerts may use:

* Sound
* Vibration
* LED indication
* Display flashing

### 3.3 Behavior

* Alerts remain active until acknowledged
* Acknowledging does **not** clear the condition
* Visual indicators remain active while thresholds are exceeded; rate alerts end once the rate is clearly below the threshold

## 4. Data Logging

<img src="img/view-datalog.png" alt="Datalog" width="320px"/>

### 4.1 Storage

Measurements can be logged to:

* Internal flash memory
* External systems via USB

### 4.2 What Gets Recorded

Each record includes:

* Timestamp
* Cumulative dose

### 4.3 Export

Data can be:

* Exported via USB
* Processed using external tools
* Uploaded to online services

## 5. Configuration

<img src="img/view-settings.png" alt="Settings" width="320px"/>

Rad Pro is highly configurable to match your use case.

### 5.1 Measurement Settings

You can configure:

* Averaging intervals
* Tube sensitivity (calibration)
* Units (µSv/h, CPM, times background, etc.)

### 5.2 Alerts

* Threshold values
* Alert types and signals

### 5.3 Device Settings

* Time and timezone
* Display behavior
* Power management

## 6. Random Generator

<img src="img/view-rng.png" alt="Random generator" width="320px"/>

Rad Pro includes a true random number generator based on physical radiation events.

Available outputs:

* Numbers (decimal, hexadecimal, binary)
* Passwords (ASCII / alphanumeric)
* Dice rolls
* Coin flips

**Note:** To restart the number generator, refer to the device installation instructions.

## 7. Best Practices

For reliable measurements:

* Ensure the proper Geiger tube is selected
* Allow time for readings to stabilize
* Prefer averaged readings for decision-making
* Use instantaneous readings to detect changes

## 8. Limitations

Keep in mind:

* Instantaneous readings are inherently noisy
* Low radiation environments require longer averaging
* Accuracy depends on correct calibration
* Some features depend on hardware capabilities

## 9. Troubleshooting

**The clock resets every time the device is turned on**
→ Replace the CR1220 backup battery (FNIRSI GC-01).

**The splash screen lasts up to 60 seconds**
→ Replace the CR1220 backup battery (FNIRSI GC-01).

**Pulses are not indicated**
→ Disable Settings > Pulses > Threshold.

## 10. Further Resources

* [Installation guides](../README.md#Installation) – For supported devices
* [Rad Pro reference manual](reference-manual.md) – Technical reference for Rad Pro
* [Ionizing radiation field guide](https://github.com/Gissio/ionizing-radiation-field-guide) – Learn about ionizing radiation
* [Rad Pro developer's manual](developers-manual.md) – Technical details for developers
