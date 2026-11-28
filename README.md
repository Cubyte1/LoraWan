# Oceanus-I LoRaWan GPS Demo

A PlatformIO example for the Würth Elektronik Oceanus-I evaluation board. It joins a LoRaWAN network using OTAA, reads coordinates from a UART GPS receiver, sends an 8-byte location payload, and accepts simple LED control downlinks.

## Features

- Oceanus-I / STM32WLE5CCU6 target using PlatformIO and the Arduino framework
- EU868 LoRaWAN OTAA join using credentials supplied locally in `src/secrets.h`
- GPS receiver on the board's PA10/PA9 UART at 9600 baud
- 10-second GPS collection window, then an uplink every 120 seconds
- Real GPS fix sent on FPort 2; fallback coordinates sent on FPort 1
- DR0 selected with ADR disabled; current source requests 22 dBm transmit power
- Downlinks to switch the two evaluation-board LEDs or reset the MCU

The repository includes a small GitHub Pages site in [`docs/`](docs/) describing the demo and its packet format.

## Hardware and wiring

- Würth Elektronik Oceanus-I evaluation board
- UART GPS receiver: GPS TX to PA10 (MCU RX); GPS RX from PA9 (optional MCU TX)
- GPS UART settings: 9600 baud, 8 data bits, no parity, 1 stop bit
- LoRaWAN gateway and network server configured for the device's regional plan

Confirm the connector pinout and electrical levels against the exact board revision and GPS module before wiring. Ensure the antenna and RF setup are appropriate for the region.

## Build and upload

1. Install [Visual Studio Code](https://code.visualstudio.com/) and the PlatformIO IDE extension.
2. Clone or download this repository and open its root folder in VS Code.
3. Create your local credentials file by copying `src/secrets.h.example` to `src/secrets.h`.
4. Enter the OTAA application EUI and application key issued by your network server in `src/secrets.h`.
5. Connect a supported debug probe, such as J-Link, and check `platformio.ini` for the correct upload/debug protocol.
6. Build the `we_oceanus1` environment, then upload to the board.
7. Open the PlatformIO serial monitor at 115200 baud.

`src/secrets.h` is ignored by Git. Never commit real LoRaWAN keys. If credentials have already been exposed in a public repository, revoke or rotate them in the network server.

## Uplink payload

Each uplink contains two signed 32-bit integers in big-endian byte order:

| Bytes | Meaning | Decode |
|---|---|---|
| 0–3 | Latitude | signed int32 ÷ 1,000,000 = degrees |
| 4–7 | Longitude | signed int32 ÷ 1,000,000 = degrees |

For example, latitude `51.507351` is transmitted as the signed integer `51507351`. The website in `docs/` includes a small decoder you can use to inspect a hex payload.

## Downlink commands

Send a one-byte payload on a downlink. The firmware uses the first byte:

| Hex | Action |
|---|---|
| `AA` | LED 1 on, LED 2 off |
| `BB` | LED 2 on, LED 1 off |
| `CC` | Both LEDs on |
| `DD` | Both LEDs off |
| `EE` | Reboot the MCU |

The firmware also prints received bytes, FPort, RSSI, and SNR to the serial monitor.

## Configuration notes

- The example fallback position is set to London. Change `DEFAULT_LAT` and `DEFAULT_LON` in `src/main.cpp` if needed.
- `APP_TX_DUTYCYCLE` is 120,000 ms (2 minutes); the source comment has been aligned with this value.
- The source currently requests 22 dBm and forces DR0 with ADR disabled. Check regional regulations, module limits, network settings, antenna gain, and duty-cycle constraints before operating. These settings are example choices, not a compliance determination.
- FPort 1 and FPort 2 are used to distinguish fallback and valid GPS reports. Confirm that this matches your network-server decoder and application configuration.

## Project structure

```text
boards/       PlatformIO board definitions for Oceanus-I
src/          Firmware and local credential template
platformio.ini PlatformIO toolchain and dependencies
docs/         Static project website for GitHub Pages
```

## License and attribution

The source file identifies FAB Controls Ltd. copyright. No open-source license was included with the supplied project, so this repository does not grant permission to reuse or redistribute the firmware. Confirm that you have the right to publish the code and choose a license before making the repository public. Third-party libraries remain under their own licenses.
