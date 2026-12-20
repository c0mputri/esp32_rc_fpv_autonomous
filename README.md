# ESP32 Dual-Mode FPV & Autonomous RC Car Drone
![Cool View](photos/final_build/cool_view.jpg)
[![Platform](https://img.shields.io/badge/Platform-ESP32%20%7C%20ESP32--CAM-blue.svg)](https://www.espressif.com/)
[![Framework](https://img.shields.io/badge/Framework-Arduino%20C%2B%2B-00979D.svg)](https://www.arduino.cc/)
[![Wokwi](https://img.shields.io/badge/Wokwi-Live%20Simulation-brightgreen.svg)](https://wokwi.com/projects/483768462810141697)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

> **Academic Project** — Postgraduate Program in Unmanned Autonomous and Remotely Controlled Systems (*Π.Μ.Σ. Μη Επανδρωμένα Αυτόνομα και Τηλεκατευθυνόμενα Συστήματα*), University of West Attica (ΠΑΔΑ), 2026–2027.

A self-contained, dual-ESP32 unmanned ground vehicle repurposed from a compact Nikko RC chassis. Unlike setups that rely on an external laptop or Python relay server, the drone hosts its own Wi-Fi Access Point, unified Web HUD, live MJPEG FPV video feed, real-time telemetry, closed-loop Ackermann steering, ultrasonic collision avoidance, and autonomous IR line-following directly onboard.
Dual-mode autonomous and remote-controlled unmanned vehicle built with an Arduino-programmed ESP32 (Wi-Fi/Bluetooth) for embedded systems. In autonomous mode, it follows a black floor line via IR sensors and stops or avoids obstacles. In RC mode, it is wirelessly controlled from a phone or PC while streaming live telemetry.
---

## Demo Video

> **TODO (Phase C — before making repo Public):** Open `README.md` on GitHub (`Edit` / pencil icon), delete this note, and drag-and-drop your `<10 MB` demo `.mp4` (Manual FPV + Ultrasonic Auto-Brake + Autonomous Line-Following) directly here for inline HTML5 playback.

---

## Motivation & Objectives

Converting a legacy toy-grade RC chassis into a networked autonomous platform provides hands-on experience across embedded firmware architecture, power management, closed-loop motor control, and sensor fusion.

**Core Objectives:**
* **Zero-Dependency Wireless Control:** Host an onboard SoftAP (`192.168.4.1`) and responsive Web HUD playable from any phone or PC browser without installing apps or running external servers.
* **Decoupled Dual-MCU Architecture:** Offload MJPEG video streaming to an independent AI-Thinker ESP32-CAM (`192.168.4.2:81/stream`) so video encoding never blocks the 5 ms steering control loop or safety watchdog on the main ESP32.
* **Closed-Loop Steering on a DC Rack:** Convert the stock Nikko steering motor and integrated potentiometer into a damped, software-limited servo with automatic boot polarity calibration.
* **Multi-Sensor Telemetry & Active Safety:** Stream live 2S Li-Ion voltage, nose-compensated ultrasonic distance, vertical-mount IMU pitch/roll, steering position, and 3-channel IR state while enforcing a 700 ms deadman watchdog and `< 22 cm` forward auto-brake.
* **Autonomous Navigation:** Support one-click switching between Manual FPV driving and autonomous IR black-line tracking with curve-loss recovery and finish-line stopping.
* **Digital Twin Verification:** Maintain a GPIO-identical Wokwi simulation alongside individual hardware bench tests for reproducible verification.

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
| **HY-SRF05 Ultrasonic Sensor** | Forward obstacle ranging (Echo stepped down to 3.3V via resistor divider) |
| **3-Channel IR Line Tracker** | Cantilevered front optical array (`L / C / R`) with onboard sensitivity trim pot |
| **MPU-6050 6-Axis IMU** | I2C accelerometer/gyroscope (vertical edge-mount with software axis mapping) |
| **Steering Potentiometer** | Integrated inside the Nikko front steering rack for closed-loop angle feedback |
| **LM2596 Buck Converter** | Steps 2S Li-Ion pack down to regulated `5V` for both ESP32 modules and sensors |
| **2x Samsung 25R 18650 Cells (2S)** | `7.4V` nominal / `8.4V` max (`2500 mAh`, externally charged) with physical master kill switch |
| **12V 1W DC Cooling Fan** | Active cooling for central perfboard, TB6612FNG, and LM2596 (currently on constant 2S rail) |
| **R / Y / G Status LEDs + KY-012 Buzzer** | Rear-deck visual diagnostics and audible startup, horn, and auto-brake alerts |

---

## Master GPIO Pinout

| Subsystem | Signal / Pin | ESP32 GPIO | Notes |
| :--- | :--- | :---: | :--- |
| **TB6612FNG** | `STBY` | `4` | Driver enable |
| **Rear Drive** | `PWMA` / `AIN1` / `AIN2` | `26` / `27` / `14` | Software-inverted (`AIN1=LOW`, `AIN2=HIGH` = Forward) |
| **Front Steer** | `PWMB` / `BIN1` / `BIN2` | `25` / `33` / `23` | Direction auto-calibrated on battery boot |
| **Steering Feedback** | Potentiometer Wiper | `34` | ADC1 (`1441–2313` physical range) |
| **Battery Monitor** | 3:1 Voltage Divider | `36 (VP)` | ADC1; separates USB mode from 2S pack (`>2200` raw) |
| **IR Line Array** | `Left` / `Center` / `Right` | `32` / `35` / `39 (VN)` | `1` = Black line, `0` = White floor |
| **HY-SRF05 Sonar** | `TRIG` / `ECHO` | `5` / `18` | `ECHO` via 5V-to-3.3V divider; `-4.5 cm` nose offset |
| **MPU-6050 IMU** | `SDA` / `SCL` | `21` / `22` | I2C (`0x68` / `0x69`); auto-zeroed at boot |
| **Indicators** | `Red` / `Yellow` / `Green` | `2` / `13` / `15` | Obstacle/Low-Batt/Rev, Auto/Steer, Nominal OK |
| **Audio** | Active Buzzer (`KY-012`) | `19` | Startup chirp, HUD horn, collision warning |
| **Thermal** | Cooling Fan Control | `16` | Reserved for future low-side MOSFET PWM control |

*Note: The ESP32-CAM shares only the regulated `5V` and `GND` rails—no GPIO lines connect the two microcontrollers.*

---

## Wokwi Digital Twin

Run and test the full GPIO-identical control logic interactively in your browser without hardware:

**[Launch Live Wokwi Simulation](https://wokwi.com/projects/483768462810141697)**

Because free-tier Wokwi does not route browser HTTP requests into a simulated SoftAP, the digital twin replaces the Web HUD with an interactive **Serial HUD** (`115200 baud`) while preserving the exact steering loop, IMU, ultrasonic auto-brake, and IR state machine:

* **Drive:** `w` (Fwd), `s` (Rev), `a` (Left), `d` (Right), `c` (Center), `x` (E-Stop)
* **Modes & Tools:** `auto` (Line Auto), `ab` (Auto-Brake), `fan` (G16), `flip` (Flip Steer), `spd <60-180>`, `horn`, `zero` (Zero IMU), `tel` (Toggle telemetry log)

---

## Repository Structure

```text
esp32_rc_fpv_autonomous/
├── firmware/
│   ├── esp32_main_firmware/          # Main 38-pin ESP32 SoftAP + Unified Web HUD firmware
│   └── esp32_cam_stream/        # AI-Thinker ESP32-CAM Station Mode MJPEG stream firmware
├── hardware_tests/              # Standalone bench verification sketches per module
├── wokwi_project/               # Digital twin source (diagram.json, sketch.ino, wokwi-project.txt)
├── docs/
│   ├── esp32_final_MSCDR80966110.pdf   # Final academic report (uploading soon)
│   ├── ESP32_GPIO_LOCATIONS.txt        # Master wiring reference
│   ├── diagram01.txt                   # Subsystem architecture notes
│   └── diagram02.txt                   # Power & signal routing notes
├── photos/
│   ├── final_build/             # Multi-angle annotated hardware photographs
│   ├── hud_and_simulation/      # Live Web HUD & Wokwi captures
│   └── build_progress/          # Assembly and bench-testing milestones
├── .gitignore
├── LICENSE
└── README.md
```

---

## Setup, Flashing & Operation

### Safety Notice Before Flashing
> **Always flip the master battery kill switch `OFF` before connecting Micro-USB to the main ESP32** so USB `5V` and the LM2596 buck rail do not contend. Unplug USB completely before switching back to 2S battery power, and elevate all four wheels for bench testing.

### 1. Flash Both Microcontrollers (Arduino IDE)
1. Install the **ESP32 Board Package** in Arduino IDE (no external third-party libraries are required; only built-in `WiFi`, `WebServer`, `Wire`, and `esp_camera` are used).
2. Open `firmware/esp32_main_firmware/esp32_main_firmware.ino`, select **ESP32 Dev Module**, and upload over USB.
3. Open `firmware/esp32_cam_stream/esp32_cam_stream.ino`, select **AI Thinker ESP32-CAM**, and upload via FTDI/USB-TTL adapter (ensure it targets SSID `RC_FPV_CAR` and static IP `192.168.4.2`).

### 2. Connect & Drive
1. Insert charged 2S 18650 cells and flip the master kill switch **`ON`**. Wait 3–5 seconds for steering self-calibration and the startup beep.
2. Connect your phone or PC to Wi-Fi network **`RC_FPV_CAR`** (password: **`rcfpv2026`**).
3. Open **`http://192.168.4.1`** in Chrome, Edge, or Firefox.

### Web HUD Controls

| Input / Control | Action |
| :--- | :--- |
| **`W` / `S` / `A` / `D`** or **Arrow Keys** / Touch D-Pad | Hold-to-drive Throttle & Steering (700 ms deadman stop on release/disconnect) |
| **`Space`** / **STOP** | Immediate E-Stop, cancels `Line Auto`, re-centers steering |
| **Speed Slider (`60–180`)** | Adjusts rear drive PWM duty cycle (default `95` for indoor control) |
| **Line Auto (`OFF`/`ON`)** | Toggles autonomous 3-channel IR black-line tracking (any manual input overrides immediately) |
| **Auto-Brake (`ON`/`OFF`)** | Blocks forward motion when `Bumper Dist < 22.0 cm` (reverse remains enabled) |
| **Zero IMU / Flip Steer / Horn** | Re-zeros Pitch/Roll baseline, software-inverts steering direction, triggers active buzzer |
| **Camera Bar** | `Rotate` (90° steps), `QVGA/VGA/SVGA`, `Flash LED`, `H-Mir`, `V-Flip`, `Reload Cam` |

---

## Calibrated Control & Safety Parameters

| Parameter | Calibrated Value | Purpose |
| :--- | :---: | :--- |
| Physical Steering Pot Range | `1441 – 2313` | Measured rack end-stops |
| Software Steering Soft-Stops | `1465` (Left) / `2290` (Right) | ~88% full lock with mechanical end-stop guard |
| Steering Center & Deadband | `1877 ± 30` | Active braking prevents motor hunting/buzzing |
| Ultrasonic Nose Offset | `4.5 cm` | Compensates for HY-SRF05 setback behind front IR PCB |
| Collision Auto-Brake Threshold | `22.0 cm` | Halts forward drive + triggers Red LED & buzzer |
| Low-Battery Warning | `< 6.8V` (2S pack) | Alerts user to pull unprotected `25R` cells for charging |

---

## Troubleshooting

* **Video plays on PC but not on Android phone:** The ESP32-CAM stream server supports **one active client at a time**. Close `http://192.168.4.1` on your PC first, then tap **Reload Cam** on your phone. If it still fails, turn **Mobile Data OFF** (so Android does not route `192.168.4.2` over cellular) and verify Chrome did not auto-upgrade the URL to `https://`.
* **Brownout reboot when Wi-Fi starts on USB:** Enabling the SoftAP creates a short current spike that thin USB cables may drop. Disconnect USB and boot untethered on the 2S battery pack via the LM2596 `5V` rail.
* **False Auto-Brake triggers on a desk:** Low-angle desk clutter or edges in front of the nose can return `13–18 cm`. Test in open space (`>30 cm` clear) or tilt the HY-SRF05 slightly upward (`~3–5°`).
* **Unprotected 18650 Cells:** Samsung `25R` cells have no onboard protection PCB—monitor the live HUD battery readout and recharge externally before the pack drops below `6.6V`.

---

## Planned Hardware Upgrades

* **Variable-RPM Cooling Fan (`GPIO 16`):** Add a logic-level N-channel MOSFET (`IRLZ44N` / `FQP30N06L` / `AO3400`) to replace the constant-voltage fan rail with a `0–100%` PWM fan speed slider in the Web HUD.
* **Extended FPV Range (External Antenna):** Install a 2.4 GHz IPEX (U.FL) external antenna on the ESP32-CAM and relocate the onboard `0Ω` RF jumper resistor from the PCB trace antenna pads to the IPEX connector pads.

---

## Documentation & License

* **Full Technical Report:** [`docs/esp32_final_MSCDR80966110.pdf`](docs/esp32_final_MSCDR80966110.pdf) *(coming soon — currently finalizing)*
* **License:** Distributed under the [MIT License](LICENSE).