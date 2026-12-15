# Low-Power Automatic Irrigation System

A wireless automatic irrigation system designed to monitor soil moisture, control a water pump, and provide remote visibility of its status. The system combines a battery-powered bare ATmega328P microcontroller with an ESP32-based monitoring station, using nRF24L01 modules for wireless communication.

The main engineering objective is to reduce the power consumption of the irrigation node and extend its battery life without sacrificing autonomous operation.

## Key Features

- Automatic irrigation based on the digital output of a soil moisture sensor.
- Autonomous water pump control using a bare ATmega328P microcontroller.
- Event-driven operation using pin-change interrupts.
- Low-power sleep modes and selective peripheral shutdown.
- Wireless status transmission using nRF24L01 transceivers.
- Local status display on a 16×2 LCD.
- Wi-Fi-based status monitoring through an ESP32-hosted web page.
- Custom transmitter and receiver circuits and PCB layouts designed in KiCad.

## System Architecture

The system consists of two independent units: an irrigation node and a monitoring station.

```mermaid
flowchart LR
    subgraph TX["Battery-Powered Irrigation Node"]
        S["Soil Moisture Sensor"] -->|Digital input| MCU["ATmega328P"]
        MCU -->|Pump control| P["Transistor Driver + Water Pump"]
        MCU -->|SPI| RF1["nRF24L01 Transmitter"]
    end
    subgraph RX["Monitoring Station"]
        RF2["nRF24L01 Receiver"] -->|SPI| ESP["ESP32"]
        ESP --> LCD["16×2 LCD"]
        ESP -->|Wi-Fi| WEB["Web Browser"]
    end
    RF1 -. "2.4 GHz wireless status" .-> RF2
```

### 1. Irrigation Node — ATmega328P

The irrigation node is responsible for monitoring the soil moisture sensor and automatically controlling the water pump.

- The soil moisture sensor provides a digital signal to the ATmega328P.
- A pin-change interrupt detects changes in the sensor output.
- The microcontroller updates the pump-control output according to the sensor state.
- A transistor-based driver switches the pump, with a flyback diode for inductive-load protection.
- The updated state is sent wirelessly to the ESP32 monitoring station.
- The microcontroller returns to power-down sleep until the next sensor-state change.

The irrigation logic runs locally and does not depend on Wi-Fi or the ESP32 to control the pump.

### 2. Monitoring Station — ESP32

The ESP32 receives status updates from the irrigation node through an nRF24L01 transceiver. It displays the latest received state on a 16×2 LCD and exposes it through a lightweight HTTP web server.

The browser interface automatically refreshes the displayed state every 200 ms. It can be accessed by entering the ESP32's IP address in a browser on the same network. Access from outside the local network requires an additional secure remote-access solution.

## Low-Power Design

Power efficiency is a central design consideration, especially for the battery-powered irrigation node. Instead of continuously running and polling the sensor, the ATmega328P uses an interrupt-driven architecture.

| Optimization | Purpose |
| --- | --- |
| Bare ATmega328P | Avoids the additional power overhead of a development board. |
| Power-down sleep mode | Reduces MCU energy consumption between events. |
| Pin-change interrupt (PCINT0) | Wakes the MCU when the digital sensor state changes. |
| ADC disabled | Avoids unnecessary ADC power consumption because the firmware uses a digital sensor input. |
| TWI, Timer1 and Timer2 disabled | Reduces power consumption from unused peripherals. |
| Brown-out detection disabled during sleep | Further reduces MCU sleep current. |
| Event-triggered RF transmissions | Avoids continuous or unnecessary status transmissions. |
| nRF24L01 power-down after transmission | Minimizes radio standby consumption between updates. |
| RF24_PA_MIN | Reduces transmit power when the required communication range permits it. |
| Dedicated 3.3 V radio supply | Uses an MCP1700-series regulator for the nRF24L01 module. |

The hardware includes an external 16 MHz crystal option; the firmware's actual clock frequency depends on the programmed fuse and board configuration.

The overall battery life depends on the sleep and active currents of the complete node, sensor consumption, pump current, irrigation duration, battery capacity, and transmission frequency. No measured battery-life or current-consumption figures are claimed here.

## Hardware Design

Both units have custom PCB designs developed in KiCad, integrating the required power, control, communication, and peripheral connections.

### Irrigation Node Schematic

The schematic includes the ATmega328P, 3.3 V radio regulator, nRF24L01 connection, sensor interface, transistor-based pump driver, reset circuit, and expansion headers.

![ATmega328P irrigation node schematic](docs/images/transmitter-schematic.png)

### Irrigation Node PCB

![ATmega328P irrigation node PCB layout](docs/images/transmitter-pcb.png)

### Monitoring Station Schematic

The monitoring station integrates the ESP32, nRF24L01 module, and a parallel-interface 16×2 LCD.

![ESP32 monitoring station schematic](docs/images/receiver-schematic.png)

### Monitoring Station PCB

![ESP32 monitoring station PCB layout](docs/images/receiver-pcb.png)

## Components

| Component | Function |
| --- | --- |
| ATmega328P | Low-power irrigation controller |
| Digital soil moisture sensor | Soil moisture threshold detection |
| DC water pump | Plant irrigation |
| Transistor and flyback diode | Pump switching and inductive-load protection |
| MCP1700-series 3.3 V regulator | Radio power supply |
| 2 × nRF24L01 | Wireless status communication |
| ESP32 | RF reception and Wi-Fi web server |
| 16×2 LCD | Local status display |
| Battery | Irrigation node power source |
| Custom PCBs | Hardware integration |

## Firmware

Both firmware programs are written in C/C++ using the Arduino framework.

### ATmega328P — Transmitter

**File:** `ATMEGA328_side.ino`

The transmitter initializes the sensor input and pump output, configures the RF module, enables the pin-change interrupt, and enters power-down sleep. When a sensor transition occurs, it updates the pump output and transmits a one-byte state.

| Signal | ATmega328P port | Arduino pin |
| --- | --- | --- |
| Soil moisture digital output | PB0 | D8 |
| Pump control | PD7 | D7 |
| nRF24L01 CE | PB1 | D9 |
| nRF24L01 CSN | PB2 | D10 |
| SPI MOSI | PB3 | D11 |
| SPI MISO | PB4 | D12 |
| SPI SCK | PB5 | D13 |

### ESP32 — Receiver

**File:** `ESP32_Side.ino`

| Signal | ESP32 GPIO |
| --- | --- |
| nRF24L01 CE | 16 |
| nRF24L01 CSN | 17 |
| SPI SCK | 18 |
| SPI MISO | 19 |
| SPI MOSI | 23 |
| LCD RS | 25 |
| LCD EN | 26 |
| LCD D4 | 27 |
| LCD D5 | 14 |
| LCD D6 | 32 |
| LCD D7 | 13 |

The nRF24L01 modules use the same radio address (`00001`). The transmitted payload is a single `uint8_t` representing the irrigation node's digital input and commanded pump state.

| Payload | Displayed status | Pump-control output |
| --- | --- | --- |
| `0` | LOW | LOW |
| `1` | HIGH | HIGH |

The status represents the commanded output, not independent feedback confirming that water is flowing.

## Setup and Usage

1. Assemble the transmitter and receiver hardware according to the schematics.
2. Install the Arduino IDE, appropriate board support for the bare ATmega328P and ESP32, and the required libraries:
   - RF24 by TMRh20
   - LowPower (AVR)
   - LiquidCrystal
   - SPI and WiFi (provided by the applicable board cores)
3. Configure the ATmega328P board settings to match its actual clock and fuse configuration, then upload `ATMEGA328_side.ino` using the appropriate programmer.
4. Open `ESP32_Side.ino` and configure the local Wi-Fi credentials:

   ```cpp
   const char* ssid = "YOUR_WIFI_SSID";
   const char* password = "YOUR_WIFI_PASSWORD";
   ```

5. Upload the receiver firmware to the ESP32.
6. Power the monitoring station and note the IP address shown on the LCD or Serial Monitor.
7. Power the irrigation node and trigger a soil moisture state change to verify pump control, RF communication, LCD updates, and browser status.
8. Open `http://<ESP32-IP-address>/` in a browser connected to the same network.

### HTTP Interface

| Endpoint | Description |
| --- | --- |
| `/` | Web page displaying the latest received state. |
| `/state` | Plain-text endpoint returning `HIGH`, `LOW`, or `No data yet`. |

## Future Improvements

- Measure sleep, transmission, and irrigation currents to estimate real battery life.
- Send the initial pump state at startup and add periodic status synchronization.
- Move RF communication out of the interrupt service routine into the main execution flow for better interrupt reliability.
- Explicitly power down the RF module after initialization, before the first sleep period.
- Add a secure remote-access mechanism for monitoring outside the local network.
- Add battery-voltage monitoring and low-battery alerts.

## Technologies

Embedded C/C++ · ATmega328P · ESP32 · nRF24L01 · SPI · Wi-Fi · Low-Power Embedded Systems · Interrupts · KiCad · PCB Design · Hardware/Firmware Integration

## Author

**Aram Khater**

Computer Engineering student at Ben-Gurion University of the Negev.

[LinkedIn](https://www.linkedin.com/in/aramkhater/) · [GitHub](https://github.com/aramkhater)
