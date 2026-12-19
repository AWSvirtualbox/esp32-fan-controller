# ESP32 Smart PWM Fan Controller

A standalone, locally hosted Wi-Fi web application running directly on an ESP32 to control a 12V 8010 brushless cooling fan—built as an external laptop exhaust cooler—via an opto-isolated LR7843 MOSFET stage. Operates completely offline, with no router, internet, or cloud dependencies.


![Platform](https://img.shields.io/badge/Platform-ESP32-blue)
![Framework](https://img.shields.io/badge/Framework-Arduino%20(PlatformIO)-orange)
![Power](https://img.shields.io/badge/Load%20Rail-12V%20USB--C%20PD-green)

---

### Dashboard Preview

![ESP32 PWM Fan Controller web UI showing 95% speed, presets, and GPIO 26 PWM signal](docs/screenshots/dashboard-ui.png)

*Served locally from the ESP32's Wi-Fi access point—no cloud or public demo URL.*

---

## Features

- **Offline Local Web UI:** Hosted directly from ESP32 flash (`PROGMEM`) over its own Wi-Fi access point.
- **Live Speed Control:** Smooth duty-cycle adjustment from the browser.
- **Auto-Kickstart (350 ms):** Automatically pulses full power on startup from zero so the brushless fan never stalls at low duty cycles.
- **Live PWM Frequency Tuner:** Adjustable in real time from **100 Hz to 1 kHz** (defaults to **200 Hz**) to eliminate coil whine and match the fan's internal driver.
- **Breeze Mode & Countdown Timer:** Built-in dynamic airflow modulation and automatic shutoff timer.

---

## Hardware Architecture & Design Notes

Two hardware constraints dictate the electrical and firmware design of this build:

1. **2-Wire BLDC Fan + PC817 Optocoupler Switching Speed**  
   The PENGDALANTU 8010 is a 2-wire brushless DC fan containing an internal commutation driver IC, and the LR7843 module uses a PC817 optocoupler on its gate-drive input. Unlike 4-wire PC fans, this combination cannot switch cleanly at high ultrasonic frequencies (e.g., 25 kHz). Running PWM at **200 Hz** (tunable from 100 Hz–1 kHz) keeps switching losses and driver hiccups minimal, while the **350 ms kickstart** reliably overcomes startup inertia.
2. **External Flyback Protection**  
   The LR7843 breakout board does not have an onboard flyback diode. An **SR2100 Schottky diode** is wired reverse-biased directly across the `+` and `LOAD` screw terminals to clamp inductive voltage spikes when the MOSFET turns off.
3. **Galvanic Isolation**  
   The ESP32 is powered via its own 5V USB port while the fan rail runs off a 12V USB-C PD decoy. Because the LR7843 is opto-isolated, the **ESP32 `GND` and 12V `-` rails stay completely separate**.

---

## Bill of Materials

| Component | Specification / Role |
| :--- | :--- |
| **Microcontroller** | Espressif ESP32 Dev Module (powered via 5V USB) |
| **Power Stage** | LR7843 Opto-Isolated Low-Side MOSFET Module (PC817 input) |
| **12V Power Supply** | PDC004-PD 12V USB-C PD Decoy + 18W (or higher) USB-C PD charger |
| **Cooling Load** | PENGDALANTU 8010 12V 2-wire BLDC Cooling Fan |
| **Flyback Protection** | SR2100 Schottky Diode |

---

## Wiring Map

```text
  [5V USB] ──► ESP32                        [18W+ USB-C PD] ──► PDC004-PD (12V)
                │                                                 │        │
        GPIO 26 ┼──► PWM  ┌────────────────┐  +  ◄── OUT (+) ─────┘        │
            GND ┼──► GND  │     LR7843     │  +  ◄── Fan Red (+)           │
                │         │ (PC817 Opto-   │  +  ◄── SR2100 Silver Band    │
        (Isolated GND)    │   Isolated)    │         (Cathode)             │
                          │                │                               │
                          │                │ LOAD ◄─ Fan Black (-)         │
                          │                │ LOAD ◄─ SR2100 Black End      │
                          │                │         (Anode)               │
                          │                │  -  ◄── OUT (-) ──────────────┘
                          └────────────────┘
```

| Component | Pin / Wire | Connects To (LR7843) | Notes |
| :--- | :--- | :--- | :--- |
| **ESP32** | `GPIO 26` | Green `PWM` | 3.3V PWM signal (active HIGH) |
| **ESP32** | `GND` | Green `GND` | Logic ground only—do **not** tie to 12V `-` |
| **PDC004-PD (12V)** | `OUT +` (Yellow wire) | Blue `+` | Shared with Fan Red & Diode Cathode |
| **PDC004-PD (12V)** | `OUT -` | Blue `-` | 12V power ground |
| **8010 12V Fan** | Red wire (`+`) | Blue `+` | Positive fan supply |
| **8010 12V Fan** | Black wire (`-`) | Blue `LOAD` | Low-side switched by MOSFET |
| **SR2100 Diode** | Silver band (Cathode) | Blue `+` | Reverse-biased across load |
| **SR2100 Diode** | Black end (Anode) | Blue `LOAD` | Clamps inductive kickback |

> [!CAUTION]
> **Check diode polarity and voltage isolation before applying power:**
> - **SR2100 Polarity:** The **silver band (Cathode)** must go into `+` and the **plain black end (Anode)** into `LOAD`. Installing it backwards creates a dead short across the 12V rail the instant the MOSFET turns on.
> - **12V Isolation:** Never connect the PDC004-PD `12V` output to the ESP32 `VIN` or `3V3` pins—it will permanently destroy the board.

---

## Physical Assembly & Pre-Power Checklist

Complete these steps in order with power disconnected between stages:

- [ ] **1. Verify the PDC004-PD 12V output (Multimeter check)**  
  Inspect the `OUT +` and `OUT -` solder pads on the PDC004-PD to confirm clean joints with no stray strands bridging across pads. Plug an 18W+ USB-C PD charger into the decoy *before* wiring it to the MOSFET board and measure `OUT +` to `OUT -`:
  - **~12V:** Ideal.
  - **~9V:** Acceptable if your charger lacks a 12V PDO profile.
  - **5V:** Switch to a different PD charger—the LR7843 requires at least **6V** on the load rail to fully enhance the MOSFET gate.
- [ ] **2. Wire the LR7843 blue power terminals**  
  Unplug the USB-C cable from the PDC004-PD. Insert and tighten the wires into the three blue screw terminals:
  - `+`: PDC004 `OUT +`, Fan Red, and SR2100 Silver band.
  - `LOAD`: Fan Black and SR2100 Black end.
  - `-`: PDC004 `OUT -`.  
  Confirm no stray copper strands bridge adjacent terminals and gently tug each lead to verify mechanical grip.
- [ ] **3. Wire the LR7843 green logic terminals**  
  Check the underside silkscreen labels (`PWM` and `GND`) on the LR7843 so the jumper wires are not swapped. Connect `PWM` to ESP32 `GPIO 26` and `GND` to ESP32 `GND`. Keep both USB power cables unplugged until you are ready to flash.

---

## Project Structure & Firmware Setup

This project uses the built-in ESP32 `WebServer` library and stores the complete HTML/CSS/JS frontend in flash memory (`PROGMEM`). This eliminates third-party library conflicts, ensures compatibility across both **Arduino-ESP32 v2.x and v3.x**, and requires no separate LittleFS/SPIFFS filesystem upload.

```text
esp32-fan-controller/
├── platformio.ini      # Board & framework configuration
├── include/
│   └── webpage.h       # Embedded HTML/CSS/JS web UI in PROGMEM
└── src/
    └── main.cpp        # Wi-Fi AP, HTTP endpoints, PWM & kickstart logic
```

### Build & Flash (VS Code + PlatformIO)

1. Open the repository folder in **VS Code** with the **PlatformIO IDE** extension installed.
2. Confirm `platformio.ini` targets **Espressif ESP32 Dev Module** (`espressif32`) with the **Arduino** framework.
3. Connect the ESP32 to your computer via USB (leave the 12V PDC004-PD unplugged while flashing).
4. Click **PlatformIO: Upload** (or run `pio run -t upload` in the PlatformIO terminal).
5. Once flashed, plug in the USB-C PD charger to the PDC004-PD, connect your phone or laptop to the ESP32's Wi-Fi access point, and open `http://192.168.4.1` in your browser.
