# ESP32 Self-Contained ADS-B Aircraft Tracker

A completely self-contained **ADS-B Aircraft Tracker** hosted directly on an **ESP32** with zero external JS/CSS libraries, zero API keys required, and persistent Wi-Fi + UI settings stored in ESP32 NVS flash.

## Features
- **100% Self-Contained Web App:** Entire HTML/CSS/Canvas Map & Radar engine served straight from ESP32 flash (~33% flash, ~15% RAM).
- **Full Interactive Map View:**
  - **4 Map Layers:** Dark Aviation, Google Maps, Google Hybrid (Satellite + Labels), and Esri Satellite.
  - Smooth 60 FPS pan/zoom, dead-reckoning aircraft glide between ADS-B polls, dynamic viewport-based ADS-B radius (10–250 NM), and zoom-level aircraft capping.
  - Oriented aircraft icons (airliners + top-down helicopters with spinning 4-blade rotors) with readable two-line **Callsign + Altitude (`ft` + `▲`/`▼`)** tags.
- **Polar ATC Radar View:**
  - 60 FPS polar radar scope with NM range rings, compass rose, smooth ice-blue phosphor sweep, **circular geo-aligned map overlay with 0–100% transparency slider**, and smooth 60 FPS map scrolling in **Follow** mode.
- **Full Aircraft Details & Live Routes:**
  - Instant HD aircraft photos (Planespotters.net + full-res fallback), ATC Callsign + Commercial IATA Flight ID, live **Origin → Destination** routes (`hexdb.io` + `adsbdb.com`), great-circle route arcs, airport pins, and **full historical altitude-colored breadcrumb trails** from takeoff via OpenSky Network.
- **Aircraft Category Filters + Auto-Expand:**
  - Filter by **All**, **Commercial**, **Military**, **Light Aircraft**, **Helicopters**, **Gliders**, or **Microlights** — automatically zooms out / expands radar radius if 0 matching aircraft are currently in view.
- **Captive Portal Wi-Fi Setup & Persistent Auto-Save:**
  - First boot (or holding the onboard `BOOT` button for 3 seconds) opens the **`ESP32-ADSB-Setup`** hotspot (`http://192.168.4.1/setup`).
  - Set your Home location via **Auto-Detect (IP)**, **Pick on Map**, or manual coordinates.
  - All UI settings (map style, zoom, view mode, radar map opacity, filter, and home location) auto-save to ESP32 flash.

## Hardware & Flashing
- **Board:** Standard ESP32 (e.g., ESP32-D0WD-V3 / DevKit v1, 4 MB Flash)
- **Arduino Core:** ESP32 by Espressif Systems (2.x)
- **Partition Scheme:** **Huge APP (3MB No OTA / 1MB SPIFFS)** (`esp32:esp32:esp32:PartitionScheme=huge_app`)

### Flash with `arduino-cli`
```bash
arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=huge_app .
arduino-cli upload -p COM10 --fqbn esp32:esp32:esp32:PartitionScheme=huge_app .
```

## First-Time Setup
1. Connect your phone or PC to the open Wi-Fi network **`ESP32-ADSB-Setup`**.
2. Open `http://192.168.4.1/setup` (if the captive portal doesn't pop up automatically).
3. Select your 2.4 GHz Wi-Fi network, enter the password, and click **Save & Connect**.
4. Reconnect to your Wi-Fi and open **`http://esp32-adsb.local`** (or the IP printed on Serial at `115200` baud).
5. Click **⚙ Location** to set your Home Base using **Auto-Detect** or **Pick on Map**.

## Data Sources (Free / No API Key Required)
- Live ADS-B Traffic: `api.adsb.lol` (with automatic fallback to `api.airplanes.live` & `opendata.adsb.fi`)
- Aircraft Metadata & Routes: `hexdb.io` & `api.adsbdb.com`
- Historical Flight Tracks: `opensky-network.org`
- HD Aircraft Photos: `api.planespotters.net`
