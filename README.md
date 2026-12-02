# ATmega8 Gas and Smoke Detection System

An educational, open-source project for building gas/smoke alarm prototypes with an **ATmega8** microcontroller. The repository contains several independent sketches: an infrared (IR) sensing experiment with frequency-swept excitation, and MQ sensor versions with multi-level alarms, LEDs, and buzzers. The original Persian project report is available in [`Gas_Detector_Project_Report.pdf`](Gas_Detector_Project_Report.pdf).

> **Safety notice:** This is an educational and experimental project. It is not certified for life or property protection. Do not use it as a primary fire or gas alarm. Use certified safety equipment for real-world protection.

## Features

- ATmega8 support through Arduino IDE and the MiniCore core.
- An IR excitation experiment that uses Timer1 to sweep through several frequencies, reads an analog sensor, and reports a relative smoke-signal level over Serial.
- MQ-based sketches with normal, warning, and emergency states.
- Status indication using a heartbeat LED, warning blink, and emergency strobe pattern.
- Active and passive buzzer support in the applicable sketches.
- A variant with exponential moving average (EMA) filtering and low-sensor-reading fault detection.
- Test-input behavior for simulating alarm thresholds in some variants.

## Repository layout

| Path | Description |
|---|---|
| `gas_detector_watchdogtimer/gas_detector_watchdogtimer.ino` | IR frequency-sweep example. It reports a relative signal/smoke level over Serial. Despite the directory name, this sketch does not configure the hardware Watchdog timer. |
| `gas_detector/gas_detector.ino` | Basic MQ alarm with analog/digital inputs, LED, buzzer, and test input. |
| `gas_detector_passivebuzzer/gas_detector_passivebuzzer.ino` | MQ variant using an active buzzer for the warning state and a frequency-swept passive buzzer for emergency alerts. |
| `gas_detector_sensor_fault/gas_detector_sensor_fault.ino` | MQ variant with EMA filtering and detection of a very low reading that may indicate a sensor fault. |
| `Gas_Detector_Project_Report.pdf` | Persian report covering the project, alarm logic, connections, and a sample sketch. |
| `gas_detector/build/MiniCore.avr.8/` | Build outputs currently included in the repository. The `.ino` files are the editable source files. |

Open and build one sketch folder at a time. The `.ino` files are separate programs with their own `setup()` and `loop()` functions; do not compile them together as one Arduino sketch.

## Required components

For an MQ-based variant:

- An ATmega8-based board and a stable, suitable power supply.
- An MQ sensor module with an analog output and, if needed, a digital output.
- Indicator LEDs and current-limiting resistors.
- An active and/or passive buzzer, depending on the selected sketch.
- A test button for variants that implement a test input.
- Jumper wires and a breadboard or PCB.

For the IR experiment, you will also need an infrared LED, a driver suited to the LED current, and an optical sensor/receiver with an analog output. The LED output must match the Timer1 OC1A pin mapping for your selected board.

## Pin mapping

### MQ variant with passive buzzer and fault detection

| Signal | Arduino pin in code | ATmega8 pin | Description |
|---|---:|---|---|
| `LED_STROBE` | D4 | PD4 | Warning LED; uses a three-flash pattern during emergency. Add a series resistor. |
| `LED_HEART` | D12 | PB4 | Status/heartbeat LED. |
| `BUZZER_ACTIVE` | D11 | PB3 | Active buzzer for the warning state. |
| `BUZZER_PASSIVE` | D2 | PD2 | Passive buzzer driven with `tone()` during emergency. |
| `SENSOR_ANALOG` | A0 | PC0 / ADC0 | Analog output from the MQ module. |
| `SENSOR_DIGITAL` | A3 | PC3 | Digital output from the module; LOW activates the alarm in the sketch. |

The basic sketch has a slightly different set of definitions: `LED_STROBE=D4`, `LED_HEART=D12`, `BUZZER=D11`, analog input `A0`, and digital input `A3`. Check the pin definitions at the top of the exact sketch you plan to use before wiring it.

**The test input shares the analog sensor input:** In MQ variants, the test button is assigned to A0 or a high A0 reading is interpreted as a test. This can interfere with the real sensor signal. Check the selected sketch and your wiring together, and never apply a voltage outside the ADC's permitted range.

### IR experiment

- `irPin = 9`: excitation output, commonly mapped to OC1A/PB1 on ATmega8 boards. Confirm the Arduino pin mapping for your MiniCore configuration and hardware.
- `sensorPin = A0`: analog sensor input.
- Serial output baud rate: `115200`.

## MQ alarm behavior

The default thresholds in the MQ sketches are:

| Condition | Typical behavior |
|---|---|
| Analog reading below `500` | Normal state; warning LED and buzzer are off. |
| `500` through below `700` | Warning state; the warning LED blinks slowly. The passive-buzzer variant also blinks its active buzzer in sync. |
| `700` or above, or digital input LOW | Emergency state; a strobe pattern and, in passive-buzzer variants, an emergency sound pattern are used. |
| Below `30` in the fault-detection variant | After several consecutive low samples, the sketch enters a sensor-fault state and displays a separate heartbeat LED pattern. |

Some sketches latch the emergency state until the microcontroller is reset. The `gas_detector_sensor_fault` variant has additional sensor-fault handling; inspect that sketch for its exact behavior. These thresholds are raw starting values and must be calibrated for the specific sensor, module, supply, and environment.

## Setup and upload

1. Install Arduino IDE and add the **MiniCore** core through Boards Manager.
2. Open the folder for the sketch you want. For example, use `gas_detector_watchdogtimer.ino` for the IR experiment or `gas_detector_sensor_fault.ino` for the MQ fault-detection variant.
3. In the Board menu, select ATmega8 and configure the clock frequency, clock source, voltage, and bootloader options to match your hardware.
4. If required, configure the bootloader/fuses with a suitable programmer. Incorrect fuse settings can prevent the microcontroller from running; choose settings for your actual hardware.
5. Wire the selected variant according to its pin definitions. The sensor, microcontroller, and output circuit should share a common ground reference.
6. Run Verify, then upload using the programming method appropriate for your board.
7. For the IR experiment, set the Serial Monitor to `115200` baud.

There is no single board configuration shared by all variants. The binary files in `build/` are pre-existing outputs and may not match your current IDE settings or source revision.

## Important: IR frequency calculation

The IR sweep sketch calculates `OCR1A` using a hard-coded **16 MHz** clock:

```cpp
OCR1A = (16000000 / (2 * freq));
```

However, the included build artifact name (`...atmega8_8000000L...`) indicates an 8 MHz build setting. On the ATmega8, Timer1's output frequency depends on the actual CPU clock. At 8 MHz, the current formula produces approximately half the requested frequency. To obtain the intended output, match the clock to the formula or update the formula to use `F_CPU`, then verify the actual frequency with suitable measurement equipment.

The IR sketch converts a relative signal value into a percentage clamped between zero and one hundred. This is not a calibrated smoke or gas concentration measurement. Using Timer1 for excitation also limits simultaneous use of other features that depend on that timer.

## Calibration and limitations

- MQ modules require initial warm-up and calibration appropriate to the sensor model and target gas. An ADC reading alone is not a ppm value.
- The `500`, `700`, and `30` thresholds are initial code values, not standardized or safety-rated limits.
- The module's digital output is often adjusted with an onboard potentiometer. Confirm whether the actual module's active level is HIGH or LOW.
- Use a suitable driver for higher-current loads in a real circuit. Do not connect loads directly to a microcontroller pin beyond its ratings.
- Evaluate behavior in a controlled environment with appropriate measurement equipment.

## Project report

The original Persian report is included at [`Gas_Detector_Project_Report.pdf`](Gas_Detector_Project_Report.pdf). Cross-check its pin numbers against the sketch you use because the repository contains multiple variants.

## Contributing

Open an issue or submit a pull request to suggest a correction or add a variant. Include the exact ATmega8 model, clock frequency, sensor type, and sketch variant so others can reproduce the result.

## License

This project is distributed under the MIT License. See [`LICENSE`](LICENSE) for the full text.
