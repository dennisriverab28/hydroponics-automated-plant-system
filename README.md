<p align="center">
  <img src="docs/banner.svg" alt="Self-Watering Smart Garden" width="100%">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/STM32L476-03234B?logo=stmicroelectronics&logoColor=white" alt="STM32">
  <img src="https://img.shields.io/badge/ESP32-E7352C?logo=espressif&logoColor=white" alt="ESP32">
  <img src="https://img.shields.io/badge/Scheduler-Custom%20Cooperative-2BA94A" alt="Custom cooperative scheduler">
  <img src="https://img.shields.io/badge/C-A8B9CC?logo=c&logoColor=black" alt="C">
  <img src="https://img.shields.io/badge/INA219-555" alt="INA219">
  <img src="https://img.shields.io/badge/status-complete-22c55e" alt="Status">
</p>

<p align="center">
  A two-board smart garden. An <b>STM32L476</b> reads the sensors and runs the pump and grow lights. An
  <b>ESP32</b> hosts a live web dashboard. They talk to each other over UART.
</p>

<p align="center">
  <i>ECE 4380 — Embedded Systems, Texas Tech University · Alex Roberts · Dennis Rivera · Kohen Yoakum</i>
</p>

---

## What it does

- **Automatic watering:** when the soil reads dry, the pump runs for 2 seconds, then waits 30 seconds for the water to soak in.
- **Grow lights:** 20 addressable WS2812B LEDs. A timer and DMA generate the 800 kHz signal, so the CPU doesn't time each bit.
- **Power monitoring:** an INA219 measures the lights' voltage, current and power. Over 800 mA the lights dim, and over 1.5 A they flash red and watering stops.
- **Dashboard:** live moisture and power graphs, a watering log, and buttons for the pump and lights.
- **Scheduler:** a small cooperative scheduler runs each task on a timer. Each task has to finish before the next one starts.

```mermaid
flowchart LR
    MS[Soil moisture] --> STM[STM32L476]
    INA[INA219 power sensor] --> STM
    STM --> PUMP[Relay and water pump]
    STM --> LED[WS2812B grow lights]
    STM <-->|UART| ESP[ESP32]
    ESP <-->|WebSocket| UI[Web dashboard]
```

## Status

This was a bench-tested class project. It wasn't run on live plants.

In December 2026 the code was reviewed again, and the problems below were fixed.
**The fixes build and pass simulated tests, but have not been run on the hardware.**

- Commands that arrive close together no longer merge. Before, a lost `PUMP_OFF` could leave the pump running.
- The pump turns itself off after 5 seconds if no "off" command arrives, and it no longer pauses everything else.
- The moisture graph gets real percentages. Before, it was sent the wrong data.
- The power sensor now reads up to 3.2 A. Its old setting stopped at 400 mA, so the current limits could never trigger.

**Known limits**

- The wet and dry readings are only 10 ADC counts apart, so the sensor needs recalibrating for a new setup
  (`wet_adc` and `dry_adc` in `moisture_sensor.c`).
- The STM32 has a manual mode, but the dashboard has no button for it.
- The dashboard doesn't reload old graph data after a page refresh.

## Commands (ESP32 to STM32)

`PUMP_ON` · `PUMP_OFF` · `PUMP_2S` · `LED_FULL` · `LED_OFF` · `LED_PURPLE` · `LED_DIM <0-255>` ·
`MODE_AUTO` · `MODE_MANUAL` · `REQ_MOIST` · `REQ_POWER`

## Team

| Who | What |
|---|---|
| **Dennis Rivera** | STM32 firmware, LED driver, sensor calibration, wiring and soldering (LED strips, pump, relay, battery, buck converters) |
| **Alex Roberts** | ESP32 firmware and web dashboard |
| **Kohen Yoakum** | Project team member |

## Setup

**STM32:** open `src/STM32` in STM32CubeIDE, build for the STM32L476RGTx, and flash over ST-Link.

**ESP32:** open `src/ESP32/PlantWatering` in the Arduino IDE, install AsyncTCP, ESPAsyncWebServer and
ArduinoJson, add your WiFi details to `data/auth.json`, upload the `data` folder to SPIFFS, then flash.
Open the IP address it prints in a browser.

Connect the two boards' UART lines (TX to RX) and share a ground.
