from __future__ import annotations

import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class FirmwareSecurityTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.firmware = (ROOT / "main" / "main.ino").read_text(encoding="utf-8")
        cls.gitignore = (ROOT / ".gitignore").read_text(encoding="utf-8")

    def test_firmware_loads_credentials_from_local_header(self) -> None:
        self.assertIn('#include "arduino_secrets.h"', self.firmware)
        self.assertIn("WIFI_SECRET_SSID", self.firmware)
        self.assertIn("WIFI_SECRET_PASSWORD", self.firmware)
        self.assertNotRegex(self.firmware, r'WIFI_(?:SSID|PASSWORD)\[\]\s*=\s*"')

    def test_git_ignores_local_credentials_and_generated_header(self) -> None:
        self.assertIn(".env", self.gitignore)
        self.assertIn("arduino_secrets.h", self.gitignore)
        self.assertIn("web_assets.h", self.gitignore)
        self.assertIn("!.env.example", self.gitignore)

    def test_http_request_line_is_bounded_and_only_get_routes_are_served(self) -> None:
        self.assertIn("char requestLine[96]", self.firmware)
        self.assertIn("readBytesUntil", self.firmware)
        self.assertIn("client.setTimeout(500)", self.firmware)
        self.assertIn('strcmp(method, "GET") != 0', self.firmware)
        self.assertIn('"404 Not Found"', self.firmware)
        self.assertIn('strcmp(path, "/styles.css") == 0', self.firmware)
        self.assertIn('strcmp(path, "/app.js") == 0', self.firmware)
        self.assertNotIn("readStringUntil", self.firmware)


if __name__ == "__main__":
    unittest.main()
