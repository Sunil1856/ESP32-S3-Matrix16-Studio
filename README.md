# ESP32-S3 16×16 NeoPixel (WS2812B) Matrix Studio v2

All-in-one wireless **16×16 WS2812B RGB Matrix Controller** built for **ESP32-S3 (N16R8)** using **FastLED 3.10.3 (hardware RMT5 + DMA_AUTO)** and an offline, mobile-friendly **PWA Web + WebSocket Studio UI**.

---

## ✨ Features

| Category | Included |
| :--- | :--- |
| **🎮 6 Arcade Games** | Snake (wrap/wall), Tetris, Breakout, Pong (1P AI / 2P), Space Shooter (auto-fire toggle), Flappy — swipe or hold-to-repeat D-pad |
| **✨ 17 Aesthetic Vibes** | Plasma, Fire, Matrix Rain, Aurora, Drizzle, Breathe, Starfield, Fireflies, Kaleidoscope, Rainbow, Heart Blink, Cute Eyes, Fireworks, Neon DVD Bounce, Ocean Waves, **4D Sunset Gold Drop**, **4A Ocean Zen Drop** |
| **🎨 6 Color Palettes** | Rainbow, Ocean, Lava, Forest, Cyber, Sunset + Auto-Cycle Playlist (20s interval) |
| **💡 Mood Light** | Solid, Gradient, Radial, Cozy Candle Flicker + Sleep Timer (20s smooth fade-out) |
| **🎵 Live Music Sync** | Real-time 16-band FFT streamed via 17-byte binary WebSocket packet (`0x4D 'M' + b0..b15`) from Song Player, Room Mic, or Tap BPM. **6 Visualizers:** Spectrum Bars, Mirror Wave, Bass Pulse, Fire EQ, **4D Sunset Gold Voice Drop**, **4A Ocean Zen Voice Drop** |
| **🕐 Clock & Room DHT11** | NTP IST (`UTC+5:30`) + Phone Clock Sync + **Core-0 non-blocking HTTP poller** for an external room DHT11 node (`http://home-weather.local/data` returning `{"ok":true,"temp":20,"humidity":86}`) |
| **🖌️ Pixel Painter & Text** | Live 16×16 painter with 6 built-in stamps (Heart, Smiley, Alien, Star, Music Note, Rocket) + crisp `5×7` scrolling marquee |
| **👁️ Human-Eye Color Calibration** | Precomputed Gamma LUTs (`γ2.2 Natural`, `γ2.0 Vivid`, `γ2.6 Night`, `γ1.0 Raw`), Color Temperature balance (`5500K`, `4200K`, `2900K`), and FastLED `BINARY_DITHER` — browser mirror stays linear sRGB |
| **📶 Stutter-Free WiFi / AP Fallback** | Tries saved 2.4 GHz WiFi for 8s; if unavailable, disables STA auto-reconnect and switches to pure `WIFI_AP` on fixed Channel 6 (no background channel-hop stutter) |
| **🔄 Dual Wireless OTA** | Browser Web OTA (`POST /update`) + `ArduinoOTA` (`matrix.local:3232`) with live matrix progress bar |
| **💾 Persistent Settings** | ESP32 NVS (`Preferences`) stores WiFi, mode, animation, palette, brightness, power limit, calibration, DHT11 URL, custom drawing, and high scores |

---

## 🛠️ Hardware & Wiring

### Components
- **MCU:** ESP32-S3-DevKitC-1 (`N16R8` — 16 MB Flash, 8 MB OPI PSRAM)
- **Display:** 16×16 WS2812B Flexible/PCB NeoPixel Matrix (256 LEDs, `GRB`, serpentine/zigzag layout)
- **Power Supply:** External **5V 4A–5A** regulated supply recommended *(default USB-safe software cap in code is `2500 mA`, adjustable in UI)*
- **Recommended Protection:** `330 Ω–470 Ω` resistor in series on Data line + `1000 µF` (6.3V/10V) electrolytic capacitor across matrix `5V`/`GND`

### Wiring Table

| ESP32-S3 Pin | Matrix / Power | Notes |
| :--- | :--- | :--- |
| **GPIO 5** | `DIN` (Data In) | Put `330 Ω` resistor inline near matrix input |
| **GND** | `GND` + PSU `GND` | **Common ground is mandatory** |
| External **5V PSU `+5V`** | Matrix `+5V` | Do **not** pull full white (256×60 mA ≈ 15 A) through the ESP32 USB pin |

> Tip: If your matrix orientation or wiring order differs, open **`⚙️ Setup → Matrix Calibration`** in the web UI to toggle Serpentine, Rotation (`0°/90°/180°/270°`), Flip X/Y, Gamma, and Warmth live.

---

## 📦 Software Requirements

- **Arduino Core:** `esp32:esp32` **3.3.6**
- **Libraries:**
  - `FastLED` **3.10.3** *(uses hardware `RMT5 + DMA_AUTO` on ESP32-S3)*
  - `WebSockets` (links2004) **2.7.2**
  - Built-in ESP32 core libraries: `WiFi`, `WebServer`, `ESPmDNS`, `HTTPClient`, `ArduinoOTA`, `Update`, `Preferences`

### Exact Partition Scheme & Build Settings (16 MB Flash)
Because the firmware uses ~1.30 MB (with Dual OTA enabled), use **`app3M_fat9M_16MB`** (two 3 MB OTA app slots):

- **Board:** `ESP32S3 Dev Module`
- **Flash Mode:** `DIO`
- **Flash Size:** `16MB (128Mb)`
- **PSRAM:** `OPI PSRAM`
- **Partition Scheme:** `app3M_fat9M_16MB` (`16M Flash (3MB APP/9.9MB FATFS)`)

---

## 🚀 Setup & Flashing

### 1. Configure WiFi Credentials
Copy the template file and edit it locally (do **not** commit `secrets.h`):

```bash
cp secrets.h.example secrets.h
```

Edit `secrets.h`:
```cpp
#define WIFI_SSID        "YOUR_2.4GHZ_WIFI"
#define WIFI_PASS        "YOUR_PASSWORD"
#define FALLBACK_AP_SSID "ESP32S3-Matrix16"
#define FALLBACK_AP_PASS "12345678"
```

*(You can also change WiFi credentials later straight from the Web UI under **`⚙️ Setup → WiFi`**, which saves them to NVS.)*

### 2. Compile & Upload via `arduino-cli`
```bash
arduino-cli compile \
  --fqbn esp32:esp32:esp32s3:FlashMode=dio,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB \
  .

arduino-cli upload \
  -p COM10 \
  --fqbn esp32:esp32:esp32s3:FlashMode=dio,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB \
  .
```

### 3. Wireless OTA Updates (after first USB flash)
- **Recommended — HTTP Web OTA** (works reliably even behind Windows Firewall on Public/Hotspot networks):
  - Open `http://<ESP_IP>/` → **`⚙️ Setup → Wireless OTA Firmware Update`**, select `.ino.bin`, and click Upload.
  - Or via CLI (`curl`):
    ```bash
    curl --fail --max-time 90 -F "update=@ESP32_S3_Matrix16_Studio.ino.bin" http://<ESP_IP>/update
    ```
- **Alternative — `ArduinoOTA`:** Upload to `matrix.local` (port `3232`) from Arduino IDE or `espota.py`.

---

## 🌐 Network & API Reference

- **Web UI:** `http://<ESP_IP>/` or `http://matrix.local/`
- **Fallback Hotspot:** SSID `ESP32S3-Matrix16` • IP `http://192.168.4.1/`
- **WebSocket Server:** `ws://<ESP_IP>:81`

### HTTP Endpoints
| Method | Endpoint | Description |
| :--- | :--- | :--- |
| `GET` | `/` | Single-page offline Web UI |
| `GET` | `/api/state` | Current state JSON (mode, brightness, estMa, room weather, IP, RSSI, uptime) |
| `GET` | `/api/set?key=val` | Update any setting (`mode`, `anim`, `palette`, `speed`, `brightness`, `maxPowerMa`, `musicStyle`, `moodStyle`, `colorProfile`, `warmth`, `epoch`, `weatherUrl`, etc.) |
| `GET` | `/api/cmd?action=...` | `togglePower`, `togglePause`, `savePrefs`, `saveDraw` |
| `GET` | `/api/wifi/scan` | Scan nearby 2.4 GHz WiFi networks (temporarily toggles AP→AP_STA→AP) |
| `GET` | `/api/wifi/save?ssid=...&pass=...` | Save WiFi credentials to NVS and reboot |
| `POST` | `/update` | Multipart firmware `.bin` upload (`field name: update`) |

### WebSocket Protocol (Port `81`)
- **Text Commands (Client → ESP):** `state`, `set:k=v&...`, `act:savePrefs`, `g:U|D|L|R|A|B|S|2L|2R`, `px:x,y,RRGGBB`, `fill:RRGGBB`, `clear`, `preset:0..5`
- **Binary FFT Packet (Client → ESP, 17 bytes):** `[0x4D, bin0, ..., bin15]`
- **Binary Live Mirror (ESP → Client, 768 bytes):** Raw linear RGB framebuffer `16×16×3` (~15 FPS while connected)

---

## 🧠 Project Structure

```text
ESP32_S3_Matrix16_Studio/
├── ESP32_S3_Matrix16_Studio.ino   # Main firmware, WiFi/AP, OTA, HTTP/WS server, Core-0 DHT11 poller
├── matrix_gfx.h                   # Framebuffer, 5x7/3x5 fonts, coordinate mapping, Human-Eye gamma LUTs
├── animations.h                   # 17 animations, 6 palettes, 6 music visualizers, clock/DHT11 faces, mood light, presets
├── games.h                        # 6 playable 16x16 arcade games
├── web_ui.h                       # Embedded offline HTML/CSS/JS PWA Studio UI
├── secrets.h.example              # Safe WiFi credentials template
├── .gitignore                     # Excludes secrets.h and build artifacts
├── LICENSE                        # MIT License
└── README.md
```

---

## ⚡ Resource Usage (ESP32-S3 Build)
- **Flash:** ~`1,303 KB` (`41%` of `3 MB` OTA slot in `app3M_fat9M_16MB`)
- **RAM (Globals):** ~`59 KB` (`17%` of `327 KB` internal SRAM; PSRAM not required)

---

## 🔧 Known Notes & Tips
- **Putting phone aside / locking screen:**
  - In **Music/Voice Drop** mode, browsers suspend JS/mic capture when the screen locks, so the matrix switches back to its calm idle wave after ~2.2 seconds.
  - On mobile hotspot setups (`Android Doze`), locking the phone can throttle the open WebSocket tab and briefly stall TCP mirror packets (`broadcastBIN`). Closing the browser tab (or disabling WebSocket when idle) keeps animations at full speed.
- **Classic ESP32 Compatibility:** This codebase uses zero S3-only APIs or PSRAM, so it also compiles for **ESP32 DevKit V1 / ESP32 Dev Module** (4 MB Flash) using the **`Minimal SPIFFS (1.9MB APP with OTA)`** partition scheme. *(Do not flash the S3 `.bin` directly onto a classic ESP32 — recompile for the target board.)*
- **Room Mic over HTTP:** Modern browsers require HTTPS or `chrome://flags/#unsafely-treat-insecure-origin-as-secure` for microphone access on local IPs; Song Player & Tap BPM work over plain HTTP everywhere.
- **Harmless boot log:** `E mdns: Service already exists` may appear once at boot because `ArduinoOTA.begin()` registers `_arduino._tcp` before `MDNS.addService("arduino", ...)`. Safe to ignore.

---

## 📜 License
Released under the [MIT License](LICENSE).
