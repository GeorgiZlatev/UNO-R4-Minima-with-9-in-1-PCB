# HY-M302 9-in-1 sensor dashboard

Arduino UNO R4 WiFi project for the HY-M302 sensor board. The supported sketch is [`main/main.ino`](main/main.ino): it reads the DHT11 temperature and humidity sensor, shows the rounded temperature on the built-in LED matrix, and serves a Bulgarian-English dashboard to devices on the same Wi-Fi network. The dashboard follows the device language and light/dark theme by default, with controls to choose a fixed language or theme.

## What is in this repository

- `main/` — current dashboard sketch, separate `web/index.html`, `web/styles.css`, and `web/app.js` sources, and a safe secrets-header template.
- `HY_M302_Sensor_Serial_Test/` — serial output checks for DHT11, LM35, LDR, potentiometer, buttons, and IR receiver.
- `HY_M302_Temperature_Matrix/` — earlier DHT11 and LED matrix check.
- `MatrixCounter_0_to_9/` — standalone LED matrix counter.
- `HY_M302_WiFi_Dashboard/` — earlier feature-rich dashboard prototype. Treat it as experimental; use `main/` as the current version.
- `scripts/` and `tests/` — local credential-header generator and regression checks.
- `.agents/skills/hy-m302-arduino/` — project guidance for Codex.

Each sketch is in its own folder with a matching `.ino` filename so it can be opened independently in Arduino IDE.

## Hardware and libraries

- Board: **Arduino UNO R4 WiFi** (`arduino:renesas_uno:unor4wifi`).
- HY-M302 board seated on the headers; DHT11 data line is read on **D4**.
- `main/` uses the board's `WiFiS3` and `Arduino_LED_Matrix` libraries plus Adafruit's **DHT sensor library** (and its **Adafruit Unified Sensor** dependency).
- The serial test and experimental dashboard also use **IRremote**.

Install the DHT sensor library and Adafruit Unified Sensor through Arduino IDE's Library Manager. Install IRremote only if you build one of the sketches that includes it.

## Wi-Fi credentials

Arduino IDE does not load `.env` files itself. This project uses `.env` as the local source of Wi-Fi credentials and generates the Arduino header that the sketch includes.

1. Copy `.env.example` to `.env` and replace the two values. Keep the double quotes for names or passwords with spaces, `#`, or `=`. The password may be empty for an open network.
2. Generate the local header:

   ```sh
   python3 scripts/secrets_to_header.py --env .env
   python3 scripts/embed_web_assets.py
   ```

3. Open `main/main.ino` in Arduino IDE and upload to the UNO R4 WiFi.

The generated `main/arduino_secrets.h` and local `.env` are ignored by Git. Do not remove those ignore rules or commit either file. The example values are placeholders and are not usable Wi-Fi credentials.

On Windows, run the generators from PowerShell with `py -3` instead of `python3`:

```powershell
py -3 scripts/secrets_to_header.py --env .env
py -3 scripts/embed_web_assets.py
```

## Run the dashboard

Open Serial Monitor at **115200 baud**. After the board joins Wi-Fi, the monitor prints its local IP address, for example `http://192.168.x.x`. Open that address from a phone or computer connected to the same trusted network. The dashboard refreshes every two seconds; `/api/sensors` returns the current readings. Its JavaScript canvas chart keeps a rolling 10-minute view of temperature and humidity in that browser's local storage, so a page reload does not clear recent history. Samples older than 10 minutes are discarded and at most 310 samples are retained. The chart has no external JavaScript or CDN dependency. The UI initially follows the browser's preferred language and operating-system color scheme. Choose **Automatic** to keep following the device; fixed selections are saved in that browser.

The DHT11 has 1 °C resolution and a specified temperature accuracy of ±2 °C. The firmware requests Celsius explicitly and formats the temperature with one decimal place; the decimal does not add sensor precision. `TEMPERATURE_CALIBRATION_OFFSET_C` is set from a comparison with a reference thermometer (`reference temperature - sensor temperature`). The current `-5 °C` correction matches the reported DHT11 reading of 29 °C against a reference reading of 24 °C. Because this difference is greater than the DHT11's specified accuracy, check whether the board is warming the sensor before relying on the correction in other placements. The LED matrix displays the rounded temperature from 00 to 99. A sensor read failure is shown on the matrix and in the dashboard.

## Build and checks

From the repository root:

```sh
python3 -m unittest discover -s tests -v
python3 scripts/check_local_secrets.py
python3 scripts/secrets_to_header.py --env .env
python3 scripts/embed_web_assets.py
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi main
```

The compile command also requires the UNO R4 board core and DHT libraries installed in Arduino CLI. If Arduino CLI is not installed, use Arduino IDE's **Verify** button after generating the header. Tests are host-side regression checks; they do not replace testing the sensor and Wi-Fi connection on the actual board.

GitHub Actions runs the host-side checks and compiles every sketch for UNO R4 WiFi on pushes and pull requests. It generates the embedded UI and uses placeholder credentials from `.env.example`; it never needs the home Wi-Fi password. Dependabot checks the pinned workflow actions for updates.

## Security notes

- The dashboard uses plain HTTP and has no login. It is intended for a trusted home LAN only. Do not configure router port forwarding or expose port 80 to the public internet.
- The request line has a fixed buffer and short timeout; only `GET /` and the sensor API are handled. Unknown paths and unsupported methods are rejected.
- Keep `.env` and `main/arduino_secrets.h` private. If credentials were ever committed or pushed, remove them from the history and change the Wi-Fi password; deleting a file in a later commit is not enough.
- Enable GitHub secret scanning and push protection for the repository when available. Review every file in the Git changes list before publishing.

See [`SECURITY.md`](SECURITY.md) for reporting and additional guidance.
