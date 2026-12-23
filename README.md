# ESP32 Dual-Mode FPV & Autonomous Rover
![Rover Overview](photos/final_build/cool_view.jpg)
[![Platform](https://img.shields.io/badge/Platform-ESP32%20%7C%20ESP32--CAM-blue.svg)](https://www.espressif.com/)
[![Framework](https://img.shields.io/badge/Framework-Arduino%20C%2B%2B-00979D.svg)](https://www.arduino.cc/)
[![Schematic](https://img.shields.io/badge/Schematic-EasyEDA%20Standard-5588FF.svg)](#complete-electrical-schematic-easyeda-standard)
[![Flowcharts](https://img.shields.io/badge/Logic-Firmware%20Flowcharts-8B5CF6.svg)](#software-architecture--firmware-flowcharts)
[![Wokwi](https://img.shields.io/badge/Wokwi-Live%20Simulation-brightgreen.svg)](https://wokwi.com/projects/483768462810141697)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

> **Academic Project** — Postgraduate Program in Unmanned Autonomous and Remotely Controlled Systems (*Π.Μ.Σ. Μη Επανδρωμένα Αυτόνομα και Τηλεκατευθυνόμενα Συστήματα*), University of West Attica (ΠΑΔΑ), 2026–2027.

A self-contained, dual-ESP32 unmanned ground vehicle (UGV) repurposed from a compact Nikko Ackermann-steering RC chassis. Unlike setups that rely on an external laptop or Python relay server, the rover hosts its own Wi-Fi Access Point, unified Web HUD, live MJPEG FPV video feed, real-time telemetry, closed-loop steering, ultrasonic collision avoidance, and autonomous IR line-following directly onboard.

---

## Demo Video

https://github.com/user-attachments/assets/c9b86698-9525-4ac5-a8c7-4093cd567632

---

## Motivation & Objectives

Converting a legacy toy-grade RC chassis into a networked autonomous platform provides hands-on experience across embedded firmware architecture, power management, closed-loop motor control, and sensor integration.

**Core Objectives:**
* **Zero-Dependency Wireless Control:** Host an onboard SoftAP (`192.168.4.1`) and responsive Web HUD operable from any phone or PC browser without installing apps or running external servers.
* **Decoupled Dual-MCU Architecture:** Offload MJPEG video streaming to an independent AI-Thinker ESP32-CAM (`192.168.4.2:81/stream`) so video encoding never blocks the 5 ms steering control loop or safety logic on the main ESP32.
* **Closed-Loop Steering on a DC Rack:** Convert the stock Nikko steering motor and integrated potentiometer into a damped, software-limited servo with automatic boot polarity calibration.
* **Multi-Sensor Telemetry & Active Safety:** Stream live 2S Li-Ion voltage, nose-compensated ultrasonic distance, vertical-mount IMU pitch/roll, steering position, and 3-channel IR state while enforcing a `700 ms` manual-mode deadman watchdog, a `< 22.0 cm` forward auto-brake, and a `< 6.8 V` low-battery LED warning.
* **Autonomous Navigation:** Support one-click switching between Manual FPV driving and autonomous IR black-line tracking with curve-loss recovery and finish-line stopping.
* **Complete Schematic, Flowcharts & Digital Twin Verification:** Document the full electrical circuit in **EasyEDA Standard**, map both firmware architectures via logical flowcharts, and maintain a GPIO-identical **Wokwi** simulation alongside standalone hardware bench tests.

---

## Hardware Architecture & Build Gallery

| Front Sensor Stack | Top-Down Layout |
| :---: | :---: |
| ![Front View](photos/final_build/front_view.jpg) | ![Top View](photos/final_build/top_view.jpg) |

| Unified Web HUD | Wokwi Digital Twin Schematic |
| :---: | :---: |
| ![Web HUD](photos/hud_and_simulation/web_hud.jpg) | ![Wokwi Schematic](photos/hud_and_simulation/wokwi_circuit2.jpg) |

<details>
<summary><b>Click to expand: Additional Final Build Angles (Side, Rear, Underside & Alternate Top)</b></summary>
<br>

| Left Side (TB6612FNG & LM2596 Bay) | Right Side (Cooling Fan & Main ESP32) |
| :---: | :---: |
| ![Left View](photos/final_build/left_view.jpg) | ![Right View](photos/final_build/right_view.jpg) |

| Rear Elevation (Status LEDs & Buzzer) | Underside (2S 18650 Pack & Kill Switch) |
| :---: | :---: |
| ![Rear View](photos/final_build/rear_view.jpg) | ![Under View](photos/final_build/under_view.jpg) |

| Alternate Top-Down Orientation | Full Wokwi Simulation & Serial HUD |
| :---: | :---: |
| ![Top View 2](photos/final_build/top_view2.jpg) | ![Wokwi Full View](photos/hud_and_simulation/wokwi_circuit.jpg) |

</details>

<details>
<summary><b>Click to expand: Bench Prototyping & Build Progress</b></summary>
<br>

| Workbench & Tools Setup | Breadboard & Motor Bench Testing |
| :---: | :---: |
| ![Wiring Tools](photos/build_progress/wiring_tools.jpg) | ![Wiring Outside](photos/build_progress/wiring_outside.jpg) |

| Initial Internal Wiring | Powered-On Harness Verification |
| :---: | :---: |
| ![Wiring Inside](photos/build_progress/wiring_inside.jpg) | ![Wiring Inside Power On](photos/build_progress/wiring_inside_poweron.jpg) |

</details>

### Bill of Materials (BOM)

| Component | Role / Specification |
| :--- | :--- |
| **38-Pin ESP32 DevKit** | Master controller, SoftAP host (`192.168.4.1`), Web HUD server, sensor & motor control |
| **AI-Thinker ESP32-CAM (OV2640)** | Independent Wi-Fi station (`192.168.4.2`), live MJPEG FPV video & camera controls |
| **TB6612FNG Dual Motor Driver** | Drives rear propulsion DC motor (`Channel A`) and front steering DC motor (`Channel B`) |
| **HY-SRF05 Ultrasonic Sensor** | Forward obstacle ranging (`ECHO` stepped down to `3.3 V` via `1 kΩ / 2 kΩ` divider) |
| **3-Channel IR Line Tracker** | Cantilevered front optical array (`L / C / R`) with onboard sensitivity trim pot |
| **MPU-6050 6-Axis IMU** | I2C accelerometer/gyroscope (vertical edge-mount with software axis mapping) |
| **Steering Potentiometer** | Integrated inside the Nikko front steering rack for closed-loop angle feedback |
| **LM2596 Buck Converter** | Steps 2S Li-Ion pack down to regulated `5.0 V` for both ESP32 modules and sonar |
| **2x Samsung 25R 18650 Cells (2S)** | `7.4 V` nominal / `8.4 V` max (`2500 mAh`, externally charged) with master kill switch |
| **12V 1W DC Cooling Fan** | Active cooling for central perfboard, TB6612FNG, and LM2596 (currently on switched 2S rail) |
| **R / Y / G Status LEDs + KY-012 Buzzer** | Rear-deck visual diagnostics and audible startup, horn, and auto-brake alerts |

---

## Master GPIO Pinout

| Subsystem | Signal / Pin | ESP32 GPIO | Notes |
| :--- | :--- | :---: | :--- |
| **TB6612FNG** | `STBY` | `4` | Driver enable |
| **Rear Drive** | `PWMA` / `AIN1` / `AIN2` | `26` / `27` / `14` | Software-inverted (`AIN1=LOW`, `AIN2=HIGH` = Forward) |
| **Front Steer** | `PWMB` / `BIN1` / `BIN2` | `25` / `33` / `23` | Direction auto-calibrated on battery boot |
| **Steering Feedback** | Potentiometer Wiper | `34` | ADC1 (`1441–2313` physical range) |
| **Battery Monitor** | `20 kΩ / 10 kΩ` (3:1) Divider | `36 (VP)` | ADC1; separates USB mode from 2S pack (`>2200` raw) |
| **IR Line Array** | `Left` / `Center` / `Right` | `32` / `35` / `39 (VN)` | `1` = Black line, `0` = White floor |
| **HY-SRF05 Sonar** | `TRIG` / `ECHO` | `5` / `18` | `ECHO` via `1 kΩ / 2 kΩ` divider; `-4.5 cm` nose offset |
| **MPU-6050 IMU** | `SDA` / `SCL` | `21` / `22` | I2C (`0x68` / `0x69`); auto-zeroed at boot |
| **Indicators** | `Red` / `Yellow` / `Green` | `2` / `13` / `15` | Obstacle/Low-Batt/Rev, Auto/Steer, Nominal OK |
| **Audio** | Active Buzzer (`KY-012`) | `19` | Startup chirp, HUD horn, `< 22.0 cm` collision alert |
| **Thermal** | Cooling Fan Control | `16` | Reserved for future low-side MOSFET PWM control |

*Note: The ESP32-CAM shares only the regulated `5 V` and adjacent `GND` rails—no GPIO lines connect the two microcontrollers.*

---

## Wokwi Digital Twin

Run and test the full GPIO-identical control logic interactively in your browser without hardware:

**[Launch Live Wokwi Simulation](https://wokwi.com/projects/483768462810141697)**

Because free-tier Wokwi does not route browser HTTP requests into a simulated SoftAP (and represents the motor driver outputs with directional LEDs while omitting the ESP32-CAM), the digital twin replaces the Web HUD with an interactive **Serial HUD** (`115200 baud`) while preserving the exact steering loop, IMU, ultrasonic auto-brake, and IR state machine:

* **Drive:** `w` (Fwd), `s` (Rev), `a` (Left), `d` (Right), `c` (Center), `x` (E-Stop)
* **Modes & Tools:** `auto` (Line Auto), `ab` (Auto-Brake), `fan` (G16), `flip` (Flip Steer), `spd <60-180>`, `horn`, `zero` (Zero IMU), `tel` (Toggle telemetry log)

---

## Complete Electrical Schematic (EasyEDA Standard)

To document the complete physical circuit beyond Wokwi's LED motor substitutes—including power-rail isolation, dual H-bridge actuation, resistive voltage dividers, and the decoupled ESP32-CAM—a full electrical schematic was drafted in **EasyEDA Standard**:

![EasyEDA Standard Electrical Schematic](docs/schematic_easyeda.jpg)

* **Power Distribution & Isolation:** 2S `18650` pack (`7.4 V–8.4 V`) → SPST master kill switch → switched `VBAT` rail (`TB6612FNG VM`, `LM2596 IN+`, 12 V cooling fan, and battery divider). The `LM2596` regulates a dedicated `5.00 V` bus for the main ESP32, `ESP32-CAM`, and `HY-SRF05`, while the main ESP32 `3V3` pin supplies all 3.3 V logic modules.
* **Voltage Dividers & Protection:** `1 kΩ / 2 kΩ` divider stepping the 5 V `HY-SRF05 ECHO` pulse down to `3.33 V` at `GPIO 18`, and `20 kΩ / 10 kΩ` (`3:1`) divider scaling `VBAT` to `<= 2.80 V` at `GPIO 36 (VP)`.
* **Dual H-Bridge & Feedback:** `TB6612FNG` driving the rear `RC-280RA` propulsion motor (`AO1/AO2` with three `47 nF` EMI capacitors) and front steering DC motor (`BO1/BO2`), with rack potentiometer feedback to `GPIO 34`.
* **Sensors, Indicators & FPV Isolation:** `TCRT5000` 3-channel IR array (`GPIO 32/35/39`), `MPU-6050` I2C bus (`GPIO 21/22`), `KY-012` buzzer (`GPIO 19`), `R/Y/G` LEDs with `220 Ω–330 Ω` resistors (`GPIO 2/13/15`), reserved `GPIO 16` MOSFET gate pin, and the `ESP32-CAM` wired strictly to `5 V` and adjacent `GND`.

---

## Software Architecture & Firmware Flowcharts

Both microcontrollers run independent, non-blocking firmware architectures. Click any diagram below to open the full-resolution image:

* **Main ESP32 (`192.168.4.1`):** Covers boot-time battery detection and steering polarity calibration, HTTP Web HUD callbacks, the `5 ms` median-filtered closed-loop steering controller, and the `120 ms` sensor/control state machine (manual `700 ms` deadman watchdog, autonomous IR line-following with `1.2 s` line-loss recovery, `< 22.0 cm` obstacle auto-braking, and `< 6.8 V` low-battery LED indication).
* **ESP32-CAM (`192.168.4.2`):** Covers the `1800 ms` power-rail settle delay, PSRAM/DRAM frame-buffer allocation, fault auto-restart, Wi-Fi station reconnection watchdog, and the dual-port (`80` `/cmd` and `81` `/stream`) asynchronous ESP-IDF HTTP servers.

| Main 38-Pin ESP32 Flowchart (`esp32_main_firmware.ino`) | ESP32-CAM Flowchart (`esp32_cam_stream.ino`) |
| :---: | :---: |
| ![Main ESP32 Flowchart](photos/hud_and_simulation/flowchart_esp32_main_firmware_alternative_version.jpg) | ![ESP32-CAM Flowchart](photos/hud_and_simulation/flowchart_esp32_cam_stream_alternative_version.jpg) |

<details>
<summary><b>Click to expand: Vertical High-Contrast Flowchart Versions</b></summary>
<br>

| Main 38-Pin ESP32 (Vertical Layout) | ESP32-CAM (Vertical Layout) |
| :---: | :---: |
| ![Main ESP32 Vertical Flowchart](photos/hud_and_simulation/flowchart_esp32_main_firmware.jpg) | ![ESP32-CAM Vertical Flowchart](photos/hud_and_simulation/flowchart_esp32_cam_stream.jpg) |

</details>

---

## Repository Structure

```text
esp32_rc_fpv_autonomous/
├── firmware/
│   ├── esp32_main_firmware/          # Main 38-pin ESP32 SoftAP + Unified Web HUD firmware
│   └── esp32_cam_stream/             # AI-Thinker ESP32-CAM Station Mode MJPEG stream firmware
├── hardware_tests/                   # Standalone bench verification sketches per module
├── wokwi_project/                    # Digital twin source (diagram.json, sketch.ino, wokwi-project.txt)
├── docs/
│   ├── MSCDR80966110.pdf             # Final academic report (ΠΑΔΑ)
│   ├── schematic_easyeda.jpg         # Complete EasyEDA Standard electrical schematic
│   ├── ESP32_GPIO_LOCATIONS.txt      # Master wiring reference
│   ├── diagram01.txt                 # Subsystem logic & GPIO block diagram
│   └── diagram02.txt                 # Power & signal routing notes
│   └── flowchart_esp32_main_firmware.mmd # Flowchart of main firmware
│   └── flowchart_esp32_cam_stream.mmd # Flowchart of camera stream
├── photos/
│   ├── final_build/                  # Multi-angle annotated hardware photographs
│   ├── hud_and_simulation/           # Live Web HUD, Wokwi captures & firmware flowcharts
│   └── build_progress/               # Assembly and bench-testing milestones
├── .gitignore
├── LICENSE
└── README.md
```

---

## Setup, Flashing & Operation

### Safety Notice Before Flashing
> **Always flip the master battery kill switch `OFF` before connecting Micro-USB to the main ESP32** so USB `5 V` and the LM2596 buck rail do not contend. Unplug USB completely before switching back to 2S battery power, and elevate all four wheels for bench testing.

### 1. Flash Both Microcontrollers (Arduino IDE)
1. Install the **ESP32 Board Package** in Arduino IDE (only built-in `WiFi`, `WebServer`, `Wire`, `esp_camera`, and `esp_http_server` libraries are required).
2. Open `firmware/esp32_main_firmware/esp32_main_firmware.ino`, select **ESP32 Dev Module**, and upload over USB.
3. Open `firmware/esp32_cam_stream/esp32_cam_stream.ino`, select **AI Thinker ESP32-CAM** (Partition Scheme: `Huge APP`, PSRAM: `Enabled`), and upload via USB-MB programmer or FTDI adapter.

### 2. Connect & Drive
1. Insert charged 2S 18650 cells and flip the master kill switch **`ON`**. Wait 3–5 seconds for steering self-calibration and the startup beep.
2. Connect your phone or PC to Wi-Fi network **`RC_FPV_CAR`** (password: **`rcfpv2026`**).
3. Open **`http://192.168.4.1`** in Chrome, Edge, or Firefox.

### Web HUD Controls

| Input / Control | Action |
| :--- | :--- |
| **`W` / `S` / `A` / `D`** or **Arrow Keys** / Touch D-Pad | Hold-to-drive Throttle & Steering (`700 ms` deadman stop in **manual mode only**; autonomous line-following continues locally if Wi-Fi drops) |
| **`Space`** / **STOP** | Immediate E-Stop, cancels `Line Auto`, re-centers steering |
| **Speed Slider (`60–180`)** | Adjusts rear drive PWM duty cycle (default `95` for indoor control) |
| **Line Auto (`OFF`/`ON`)** | Toggles autonomous 3-channel IR black-line tracking (any manual input overrides immediately) |
| **Auto-Brake (`ON`/`OFF`)** | Blocks forward motion when `Bumper Dist < 22.0 cm` (reverse remains enabled) |
| **Zero IMU / Flip Steer / Horn** | Re-zeros Pitch/Roll baseline, software-inverts manual steering, triggers active buzzer |
| **Camera Bar** | `Rotate` (90° steps), `QVGA/VGA/SVGA`, `Flash LED`, `H-Mir`, `V-Flip`, `Reload Cam` |

---

## Calibrated Control & Safety Parameters

| Parameter | Calibrated Value | Purpose |
| :--- | :---: | :--- |
| Physical Steering Pot Range | `1441 – 2313` | Measured rack end-stops |
| Software Steering Soft-Stops | `1465` (Left) / `2290` (Right) | ~88% full lock with mechanical end-stop guard |
| Steering Center & Deadband | `1877 ± 30` | Active braking prevents motor hunting/buzzing |
| Ultrasonic Nose Offset | `4.5 cm` | Compensates for HY-SRF05 setback behind front IR PCB |
| Collision Auto-Brake Threshold | `22.0 cm` | Halts forward drive + triggers Red LED & `120 ms` buzzer beep |
| Manual Deadman Timeout | `700 ms` | Stops drive & centers steering on manual command loss (manual mode only) |
| Low-Battery Warning | `< 6.8 V` (2S pack) | Illuminates Red LED (clears Green LED) to prompt external charging; `6.4 V–8.4 V` maps to `0%–100%` HUD scale |

---

## Troubleshooting

* **Video plays on PC but not on Android phone:** The ESP32-CAM stream server handles **one active client at a time**. Close `http://192.168.4.1` on your PC first, then tap **Reload Cam** on your phone. If it still fails, turn **Mobile Data OFF** (so Android does not route `192.168.4.2` over cellular) and verify Chrome did not auto-upgrade the URL to `https://`.
* **Brownout reboot when Wi-Fi starts on USB:** Enabling the SoftAP creates a short current spike that thin USB cables may drop. Disconnect USB and boot untethered on the 2S battery pack via the LM2596 `5 V` rail.
* **False Auto-Brake triggers on a desk:** Low-angle desk clutter or edges in front of the nose can return `13–18 cm`. Test in open space (`> 30 cm` clear) or tilt the HY-SRF05 slightly upward (`~3–5°`).
* **Unprotected 18650 Cells:** Samsung `25R` cells have no onboard protection PCB—monitor the live HUD readout and Red status LED (`< 6.8 V`) and recharge externally before deep discharge.

---

## Planned Hardware Upgrades

* **Variable-RPM Cooling Fan (`GPIO 16`):** Add a 3.3 V logic-level N-channel MOSFET (`IRLZ44N` / `FQP30N06L` / `AO3400`), gate/pull-down resistors, and flyback diode to replace the constant-voltage fan rail with a `0–100%` PWM fan speed slider in the Web HUD.
* **Extended FPV Range (External Antenna):** Install a 2.4 GHz IPEX (U.FL) external antenna on the ESP32-CAM and relocate the onboard `0 Ω` RF jumper resistor from the PCB trace antenna pads to the IPEX connector pads.
* **Integrated 2S BMS:** Add a compact 2S Li-Ion BMS board for hardware over-discharge and short-circuit protection alongside the `< 6.8 V` software alert.

---

## Documentation & License

* **Full Technical Report:** [`docs/MSCDR80966110.pdf`](docs/MSCDR80966110.pdf)
* **Complete Electrical Schematic (EasyEDA Standard):** [`docs/schematic_easyeda.png`](docs/schematic_easyeda.png)
* **Firmware Flowcharts:** [`photos/hud_and_simulation/`](photos/hud_and_simulation/)
* **License:** Distributed under the [MIT License](LICENSE).