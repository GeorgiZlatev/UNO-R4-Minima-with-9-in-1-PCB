from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

from embed_web_assets import render_header  # noqa: E402


class WebAssetTests(unittest.TestCase):
    def test_page_links_separate_styles_and_script(self) -> None:
        page = (ROOT / "main" / "web" / "index.html").read_text(encoding="utf-8")
        self.assertIn('href="/styles.css"', page)
        self.assertIn('src="/app.js"', page)

    def test_language_and_theme_follow_device_preferences(self) -> None:
        app = (ROOT / "main" / "web" / "app.js").read_text(encoding="utf-8")
        css = (ROOT / "main" / "web" / "styles.css").read_text(encoding="utf-8")
        self.assertIn("navigator.languages", app)
        self.assertIn('window.matchMedia("(prefers-color-scheme: dark)")', app)
        self.assertIn('readPreference("hy-language", "auto")', app)
        self.assertIn('readPreference("hy-theme", "auto")', app)
        self.assertIn(':root[data-theme="dark"]', css)

    def test_dashboard_has_rolling_ten_minute_canvas_chart(self) -> None:
        page = (ROOT / "main" / "web" / "index.html").read_text(encoding="utf-8")
        app = (ROOT / "main" / "web" / "app.js").read_text(encoding="utf-8")
        self.assertIn('<canvas id="historyChart"', page)
        self.assertIn('historyTitle: "Последните 10 минути"', app)
        self.assertIn("const HISTORY_WINDOW_MS = 10 * 60 * 1000", app)
        self.assertIn('const HISTORY_STORAGE_KEY = "hy-sensor-history-v1"', app)
        self.assertIn("historySamples.push({ timestamp, temp, hum })", app)
        self.assertIn("function loadHistory()", app)
        self.assertIn("localStorage.setItem(HISTORY_STORAGE_KEY", app)
        self.assertIn("function drawHistoryChart()", app)

    def test_temperature_is_celsius_and_displayed_at_sensor_resolution(self) -> None:
        firmware = (ROOT / "main" / "main.ino").read_text(encoding="utf-8")
        app = (ROOT / "main" / "web" / "app.js").read_text(encoding="utf-8")
        self.assertIn("TEMPERATURE_CALIBRATION_OFFSET_C = -5.0f", firmware)
        self.assertIn("dht.readTemperature(false)", firmware)
        self.assertIn("client.print(temperatureC, 1)", firmware)
        self.assertIn("temp.toFixed(1)", app)

    def test_generator_embeds_each_source_file(self) -> None:
        generated = render_header(ROOT / "main" / "web")
        self.assertIn("WEB_INDEX_HTML", generated)
        self.assertIn("WEB_STYLES_CSS", generated)
        self.assertIn("WEB_APP_JS", generated)
        self.assertIn("Sensor dashboard", generated)


if __name__ == "__main__":
    unittest.main()
