# SIM800L ESP32 Energy Monitor

This project reads data from two PZEM-017 DC energy meters over RS485 using an ESP32, then sends the readings to a remote HTTP endpoint over GPRS with a SIM800L modem.

## Features

- ESP32 + SIM800L based telemetry
- Reads two PZEM-017 meters using Modbus RTU
- Sends voltage, current, power, energy, and status as JSON
- Uses PlatformIO with Arduino framework
- Keeps private deployment values in a local `config.h`

## Hardware Used

- ESP32 development board
- SIM800L GSM/GPRS modem
- 2 x PZEM-017 DC energy meter
- MAX485 or equivalent RS485 transceiver
- Stable external power supply for SIM800L and ESP32

## Libraries

Defined in [platformio.ini](./platformio.ini):

- `ModbusMaster`
- `ArduinoJson`
- `TinyGSM`

## Project Structure

- `src/main.cpp` - main firmware logic
- `include/config.h` - local private configuration, not committed
- `include/config.example.h` - template for configuration
- `platformio.ini` - PlatformIO environment and library setup

## Configuration

Private values are stored in `include/config.h`.

This file is ignored by git, so it is safe to keep your real server and APN values there. A template is provided in `include/config.example.h`.

Use these values in `include/config.h`:

- `apn`
- `gprsUser`
- `gprsPass`
- `server`
- `resource`
- `port`

## First-Time Setup

1. Clone the repository.
2. Create `include/config.h` from `include/config.example.h`.
3. Fill in your real APN, server, endpoint path, and port.
4. Open the project in VS Code with the PlatformIO extension.
5. Build with `platformio run`.
6. Upload with `platformio run --target upload`.

## Wiring

Current pin mapping from [src/main.cpp](./src/main.cpp):

- `MODEM_RST` = GPIO 5
- `MODEM_PWKEY` = GPIO 4
- `MODEM_POWER_ON` = GPIO 23
- `MODEM_TX` = GPIO 27
- `MODEM_RX` = GPIO 26
- `MAX485_DE` = GPIO 33
- `MAX485_RE` = GPIO 33
- `MODBUS_RX_PIN` = GPIO 0
- `MODBUS_TX_PIN` = GPIO 15

`Serial1` is used for the SIM800L modem.

`HardwareSerial(2)` is used for Modbus communication with the PZEM-017 meters.

## Data Sent to Server

The firmware sends an HTTP `POST` request to the configured endpoint with a JSON body shaped like this:

```json
{
  "meter1": {
    "data": {
      "voltage": 0,
      "current": 0,
      "power": 0,
      "energy": 0
    },
    "status": {
      "status": "No Error"
    }
  },
  "meter2": {
    "data": {
      "voltage": 0,
      "current": 0,
      "power": 0,
      "energy": 0
    },
    "status": {
      "status": "No Error"
    }
  }
}
```

## Build

Build locally with:

```powershell
platformio run
```

Upload firmware with:

```powershell
platformio run --target upload
```

Open serial monitor with:

```powershell
platformio device monitor
```

## Notes

- The default upload/build environment is `esp32dev`.
- The update interval is currently 20 seconds.
- The project currently uses plain HTTP on port 80.
- SIM800L requires a solid power supply. Many issues come from undervoltage during network activity.

## Keeping Secrets Out of GitHub

- `include/config.h` is ignored by git.
- `include/config.example.h` is safe to commit.
- Do not place private URLs, API keys, APN passwords, or tokens directly in `src/main.cpp`.

## Troubleshooting

### Build fails with missing Python module in PlatformIO

If PlatformIO reports a missing package like `intelhex`, install it into PlatformIO's virtual environment:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" -m pip install intelhex
```

### Modem connects poorly or restarts

- Check SIM card activation and balance
- Verify APN values
- Use a strong enough power supply
- Check antenna and signal quality

### No Modbus data

- Verify RS485 A/B wiring
- Check PZEM slave addresses
- Confirm baud rate and serial pins
- Make sure RE/DE control wiring matches the code

## Future Improvements

- Add TLS/HTTPS support
- Add retries and backoff for HTTP posting
- Add serial debug output for payload and response
- Move more device settings into configuration
- Add OTA update support

## Author

**Sushant Saroch**

---

## ⭐ If you like this project

Give it a ⭐ on GitHub!
