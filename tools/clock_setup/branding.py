"""Customer-facing identity shared by the desktop app and packaging tools."""
from pathlib import Path

APP_NAME = "Ammeter Clock"
APP_VERSION = "0.7.1"
# Retain the historical identity for macOS upgrades and continuity.
BUNDLE_IDENTIFIER = "cloud.glick.kn6ubf-clock-setup"
ASSETS = Path(__file__).resolve().parent / "assets"
