from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

from secrets_to_header import parse_env, render_header  # noqa: E402


class SecretsHeaderTests(unittest.TestCase):
    def test_parse_quoted_wifi_values_and_empty_password(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            env_file = Path(temp_dir) / ".env"
            env_file.write_text('WIFI_SSID="Home WiFi"\nWIFI_PASSWORD=""\n', encoding="utf-8")
            self.assertEqual(
                parse_env(env_file),
                {"WIFI_SSID": "Home WiFi", "WIFI_PASSWORD": ""},
            )

    def test_header_escapes_quotes_and_backslashes(self) -> None:
        header = render_header({"WIFI_SSID": 'room "A"', "WIFI_PASSWORD": "a\\b"})
        self.assertIn('#define WIFI_SECRET_SSID "room \\"A\\""', header)
        self.assertIn('#define WIFI_SECRET_PASSWORD "a\\\\b"', header)

    def test_missing_values_fail_without_echoing_secret(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            env_file = Path(temp_dir) / ".env"
            env_file.write_text("WIFI_SSID=Home\n", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "Missing required"):
                parse_env(env_file)

    def test_duplicate_keys_are_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            env_file = Path(temp_dir) / ".env"
            env_file.write_text(
                'WIFI_SSID="Home"\nWIFI_SSID="Other"\nWIFI_PASSWORD="secret"\n',
                encoding="utf-8",
            )
            with self.assertRaisesRegex(ValueError, "Duplicate"):
                parse_env(env_file)


if __name__ == "__main__":
    unittest.main()
