---
name: hy-m302-arduino
description: Use when editing, reviewing, building, or testing this HY-M302 9-in-1 Arduino UNO R4 WiFi project, especially main/main.ino, its DHT11 dashboard, Wi-Fi setup, LED matrix, or repository security.
---

# HY-M302 Arduino project

## Project facts

- `main/main.ino` is the current supported sketch for the Arduino UNO R4 WiFi.
- The HY-M302 DHT11 data pin is D4. The built-in LED matrix shows the rounded temperature, and the web dashboard serves readings to the local Wi-Fi network.
- The UI source lives separately in `main/web/index.html`, `main/web/styles.css`, and `main/web/app.js`. Generate the ignored `main/web_assets.h` with `python3 scripts/embed_web_assets.py` before compiling.
- The dashboard uses a dependency-free JavaScript canvas chart for a rolling 10-minute temperature and humidity history, held in browser memory for the current page session.
- The UI follows the browser language and operating-system color scheme by default; explicit language and theme choices are stored in that browser.
- Keep each example sketch in its own folder with a matching `.ino` filename.
- `HY_M302_WiFi_Dashboard/` is an earlier experimental prototype; do not silently replace `main/` with it.

## Credentials and security

- Never put actual Wi-Fi values in tracked source, test fixtures, logs, comments, or assistant responses.
- Local credentials live in ignored `.env`; generate `main/arduino_secrets.h` with `python3 scripts/secrets_to_header.py --env .env`.
- Keep `.env` and generated `arduino_secrets.h` ignored. The tracked `.env.example` and `arduino_secrets.h.example` must contain placeholders only.
- The dashboard is plain HTTP without authentication. Keep it on a trusted LAN and do not expose it through port forwarding.
- Keep HTTP request handling bounded and reject unsupported methods and routes.

## Validation

- Run `python3 -m unittest discover -s tests -v` after changing scripts, credential handling, or security-sensitive request handling.
- Run `python3 scripts/embed_web_assets.py` after changing web UI source files.
- When Arduino CLI and the board core are installed, build with `arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi main`.
- Do not upload to hardware unless the user asks to upload.
