# Security System (ESP32 Hub + Nano Periphery)

Laser barrier security project with radio reporting.

- Hub node: **ESP32** + **0.96 OLED (I2C)** + **NRF24L01**
- Periphery node: **Arduino Nano** + **LDR laser barrier** + **NRF24L01**
- Radio link: **RF24**, pipe `"00001"`, data rate `250kbps`

## Project Layout

- `ESP_hub/Part_ESP` - PlatformIO project for ESP32 control terminal
- `Nano_periphery` - PlatformIO project for Nano sensor node

## Hardware

### Node A: ESP32 Hub

| Module | Signal | ESP32 Pin |
|---|---|---|
| OLED 0.96 (I2C) | SDA | GPIO21 |
| OLED 0.96 (I2C) | SCL | GPIO22 |
| OLED 0.96 (I2C) | VCC | 3.3V |
| OLED 0.96 (I2C) | GND | GND |
| NRF24L01 | CE | GPIO4 |
| NRF24L01 | CSN | GPIO5 |
| NRF24L01 | SCK | GPIO18 |
| NRF24L01 | MOSI | GPIO23 |
| NRF24L01 | MISO | GPIO19 |
| NRF24L01 | VCC | 3.3V |
| NRF24L01 | GND | GND |

### Node B: Nano Periphery (current build without NFC)

| Module | Signal | Nano Pin |
|---|---|---|
| NRF24L01 | CE | D9 |
| NRF24L01 | CSN | D10 |
| NRF24L01 | SCK | D13 |
| NRF24L01 | MOSI | D11 |
| NRF24L01 | MISO | D12 |
| NRF24L01 | VCC | 3.3V (or 5V to NRF adapter input) |
| NRF24L01 | GND | GND |
| LDR divider | OUT | A0 |
| LDR divider | VCC | 5V |
| LDR divider | GND | GND |

### LDR Divider (10k)

```text
+5V ----[ LDR ]----+---- A0 (Nano)
                   |
                 [10k]
                   |
                  GND
```

When laser light hits LDR, ADC value is usually higher. When the beam is blocked, ADC value drops and alarm is sent.

## Electrical Notes

- Common GND between all modules is mandatory.
- Put decoupling near each NRF24L01: `10-47uF + 0.1uF` between VCC and GND.
- If you use an NRF adapter board, verify whether its input pin expects 5V (with onboard regulator) or 3.3V.
- PN5180 support is temporarily disabled in current Nano build due to power stability during tests.

## Firmware Behavior

### Nano

- Calibrates LDR on startup (laser must be ON and aligned).
- Sends packet types:
  - `0` = SYSTEM_OK (periodic heartbeat)
  - `1` = ALARM (beam lost)
  - `3` = BEAM_RESTORED

### ESP32

- Receives packets over NRF24L01.
- Shows status on OLED and prints diagnostics to Serial monitor.

## Build and Upload

### ESP32

```bash
cd projects/security_system/ESP_hub/Part_ESP
pio run -t upload
pio device monitor
```

### Nano

```bash
cd projects/security_system/Nano_periphery
pio run -t upload
pio device monitor
```

## Planned

- Re-enable PN5180 RFID after separate power/level-shifting validation.
- Add event logging format and alarm arming modes.
