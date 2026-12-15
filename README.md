# Low-Power Automatic Irrigation System

A wireless automatic irrigation system designed to monitor soil moisture, control a water pump, and provide remote visibility of its status. The system combines a battery-powered bare ATmega328P microcontroller with an ESP32-based monitoring station, using nRF24L01 modules for wireless communication.

The main engineering objective is to extend the battery life of the irrigation node through low-power hardware design and event-driven firmware. The measured current consumption is **3.15 mA with the pump off** and approximately **115 mA during irrigation**.

## Key Features

- Automatic irrigation based on the digital output of a soil moisture sensor.
- Autonomous water pump control using a bare ATmega328P microcontroller.
- Event-driven operation using pin-change interrupts.
- Low-power sleep modes and selective peripheral shutdown.
- Measured pump-off current of 3.15 mA.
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

## Breadboard Prototypes

The initial hardware was assembled on breadboards to develop and evaluate the irrigation controller, wireless communication, pump switching, and status monitoring before transitioning to custom PCB designs.

### ATmega328P Irrigation Node

![Battery-powered ATmega328P breadboard with soil moisture sensor, nRF24L01 module, DC pump, and battery](docs/images/transmitter-breadboard.jpeg)

*Battery-powered transmitter prototype with a bare ATmega328P, digital soil moisture sensor, radio, pump driver, and DC water pump.*

### ESP32 Monitoring Station

![ESP32 receiver breadboard with external-antenna nRF24L01 and LCD displaying HIGH](docs/images/receiver-breadboard.jpeg)

*Receiver prototype displaying a received HIGH state on the 16×2 LCD.*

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

### Measured Power Consumption

| Operating mode | Measured irrigation-node current |
| --- | ---: |
| Pump OFF (normal operation) | **3.15 mA** |
| Pump ON (irrigation) | **Approximately 115 mA** |

Although irrigation increases the instantaneous current, the pump is active for only a few minutes every few days. Consequently, the node spends the vast majority of its operating time in its lower-current, pump-off state.

### Estimated Average Current and Battery Life

For illustration, consider a pump operating for 5 minutes every 3 days (4,320 minutes). Assuming 115 mA is the total node current during irrigation:

- Pump-off time: 4,315 minutes
- Average current: (3.15 × 4,315 + 115 × 5) / 4,320 ≈ **3.28 mA**
- Nominal battery capacity shown in the prototype: 4,000 mAh at 3.7 V
- Estimated operating time: 4,000 mAh / 3.28 mA / 24 h/day ≈ **50.8 days**

This duty cycle is an illustrative assumption, not a measured watering schedule. The battery-life calculation is theoretical, assumes full usable nominal capacity, and does not include additional losses or degradation. Actual runtime depends on irrigation frequency, battery condition, RF activity, temperature, and other operating conditions.

## Hardware Design

Both units have custom PCB designs developed in KiCad, integrating the required power, control, communication, and peripheral connections.

### Irrigation Node Schematic

The schematic includes the ATmega328P, 3.3 V radio regulator, nRF24L01 connection, sensor interface, transistor-based pump driver, reset circuit, and expansion headers.

![ATmega328P irrigation node schematic](docs/images/transmitter-schematic.png)

### Irrigation Node PCB

![ATmega328P irrigation node PCB layout](docs/images/transmitter-pcb.png)

### Irrigation Node — 3D PCB Model

![KiCad 3D render of the irrigation node PCB](docs/images/transmitter-3d.png)

*3D design preview showing the battery holder, ATmega328P, pump driver, sensor interface, and nRF24L01 module.*

### Monitoring Station Schematic

The monitoring station integrates the ESP32, nRF24L01 module, and a parallel-interface 16×2 LCD.

![ESP32 monitoring station schematic](docs/images/receiver-schematic.png)

### Monitoring Station PCB

![ESP32 monitoring station PCB layout](docs/images/receiver-pcb.png)

### Monitoring Station — 3D PCB Model

![KiCad 3D render of the monitoring station PCB](docs/images/receiver-3d.png)

*3D design preview showing the LCD, nRF24L01 module, and ESP32 mounting headers.*

The 3D images are KiCad design renders, not photographs of manufactured and assembled PCBs.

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

- Characterize radio transmission current and validate the estimated battery life through long-duration testing.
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
