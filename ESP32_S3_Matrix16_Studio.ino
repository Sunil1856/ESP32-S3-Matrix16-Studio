/*
 * ESP32-S3 16x16 NeoPixel (WS2812B) Ultimate Studio v2
 * --------------------------------------------------------------------
 * Hardware : ESP32-S3 (N16R8, 16MB Flash, 8MB OPI PSRAM) + 16x16 WS2812B
 * Data Pin : GPIO 5 (FastLED 3.10.3 hardware RMT5 + DMA_AUTO)
 *
 * Features :
 *   - 6 Playable Games  : Snake, Tetris, Breakout, Pong (1P/2P), Shooter, Flappy
 *   - 17 Aesthetic Vibes: Plasma, Fire, Matrix, Aurora, Drizzle, Breathe, Stars,
 *                         Fireflies, Kaleido, Rainbow, Heart Blink, Cute Eyes,
 *                         Fireworks, Neon DVD Bounce, Ocean Waves,
 *                         Gold Drop (4D Sunset Ripple), Zen Drop (4A Ocean Ripple)
 *   - Mood Light        : Solid, Gradient, Radial, Candle + Sleep Timer
 *   - Live Music Sync   : 16-band FFT via WebSocket binary frame (Song / Mic / Tap BPM)
 *                         6 Visualizers: Spectrum Bars, Mirror Wave, Bass Pulse, Fire EQ,
 *                         4D Sunset Gold Voice Drop, 4A Ocean Zen Voice Drop
 *   - Clock & DHT11     : NTP IST (+5:30) + Phone Sync + Core-0 non-blocking poller
 *                         for room DHT11 ESP (http://home-weather.local/data)
 *   - Human-Eye Color   : Precomputed Gamma LUTs (2.2 / 2.0 / 2.6 / Raw),
 *                         Warmth Balance (5500K / 4200K / 2900K), Binary Dithering
 *   - Pixel Art & Text  : Live 16x16 painter + 6 stamps + 5x7 Scrolling Marquee
 *   - Stutter-Free AP   : Pure WIFI_AP fixed channel 6 when home WiFi unavailable
 *                         (stops background STA channel-hopping completely!)
 *   - Dual OTA          : ArduinoOTA (matrix.local:3232) + Browser Web OTA (/update)
 *
 * Partition Scheme (16MB Flash): app3M_fat9M_16MB (2x 3MB OTA app slots!)
 */

#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <ArduinoOTA.h>
#include <Update.h>
#include <Preferences.h>
#include <FastLED.h>
#include <esp_wifi.h>
#include <sys/time.h>
#include <time.h>

#include "matrix_gfx.h"
#include "animations.h"
#include "games.h"
#include "web_ui.h"

// ===================== HARDWARE CONFIG =====================
#define LED_PIN     5
#define LED_TYPE    WS2812B
#define COLOR_ORDER GRB

// ===================== WIFI CONFIG =====================
// Create a local secrets.h (gitignored) from secrets.h.example to set real credentials.
#if __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef WIFI_SSID
#define WIFI_SSID "YOUR_WIFI_SSID"
#endif
#ifndef WIFI_PASS
#define WIFI_PASS "YOUR_WIFI_PASSWORD"
#endif
#ifndef FALLBACK_AP_SSID
#define FALLBACK_AP_SSID "ESP32S3-Matrix16"
#endif
#ifndef FALLBACK_AP_PASS
#define FALLBACK_AP_PASS "12345678"
#endif

const char* DEFAULT_WIFI_SSID = WIFI_SSID;
const char* DEFAULT_WIFI_PASS = WIFI_PASS;
const char* AP_SSID           = FALLBACK_AP_SSID;
const char* AP_PASS           = FALLBACK_AP_PASS;
const char* MDNS_HOST         = "matrix"; // http://matrix.local
const long  TZ_OFFSET_SEC     = 19800;    // IST UTC+5:30

String cfgWifiSsid = DEFAULT_WIFI_SSID;
String cfgWifiPass = DEFAULT_WIFI_PASS;

// ===================== RUN MODES =====================
enum RunMode : uint8_t {
  RUN_GAME  = 0,
  RUN_ANIM  = 1,
  RUN_MOOD  = 2,
  RUN_DRAW  = 3,
  RUN_TEXT  = 4,
  RUN_CALIB = 5,
  RUN_MUSIC = 6,
  RUN_INFO  = 7
};

// ===================== GLOBAL BUFFERS & STATE =====================
CRGB fb[MATRIX_H][MATRIX_W];
CRGB drawBuf[MATRIX_H][MATRIX_W];
CRGB leds[NUM_LEDS];
uint8_t wsRgbFrame[NUM_LEDS * 3];

// Live Music Sync 16-band buffer
uint8_t  musicBins[16]  = {0};
uint8_t  musicPeaks[16] = {0};
uint8_t  musicBass      = 0;
uint32_t lastMusicRxMs  = 0;

// Room DHT11 live data (updated on Core 0 without stalling animations!)
volatile bool roomOk        = false;
volatile int  roomTemp      = 0;
volatile int  roomHum       = 0;
volatile uint32_t roomRxMs  = 0;
String weatherUrl           = "http://home-weather.local/data";
SemaphoreHandle_t wxUrlMux  = nullptr;

MatrixConfig matCfg;
GameStatus   gStat;

WebServer        server(80);
WebSocketsServer ws(81);
Preferences      prefs;
bool             wsMirrorOn[WEBSOCKETS_SERVER_CLIENT_MAX] = {false};

struct StudioState {
  uint8_t  mode       = RUN_ANIM;
  bool     powerOn    = true;
  uint8_t  brightness = 65;
  uint16_t maxPowerMa = 2500;
  uint8_t  animId     = ANIM_HEART;
  uint8_t  palId      = PAL_CYBER;
  uint8_t  speed      = 50;
  bool     autoCycle  = false;
  uint8_t  moodStyle  = 1;
  uint8_t  musicStyle = 0;
  uint8_t  infoStyle  = 0;    // 0=Carousel, 1=Clock, 2=Dual T+H, 3=Big T/H, 4=Breathing Heart
  uint8_t  heartSpeed = 50;   // 10..100 for Clock Retro Pixel Step breathing heart
  bool     clock24h   = false;
  uint32_t colA       = 0xFF7B00;
  uint32_t colB       = 0x6E00FF;
  String   marqText   = "HELLO S3 MATRIX!";
};

StudioState st;
bool     isApMode       = false;
bool     otaActive      = false;
uint32_t otaLastChunkMs = 0;
bool     timeSynced     = false;
uint32_t estCurrentMa   = 0;
uint32_t sleepEndMs     = 0;
uint32_t lastCycleMs    = 0;
uint32_t lastRenderMs   = 0;
uint32_t lastWsFrameMs  = 0;
uint32_t lastMusicDecay = 0;
int      textScrollPx   = 0;
uint32_t lastTextStepMs = 0;
uint32_t lastFrameUs    = 0;
uint32_t bootCount      = 0;
uint8_t  lastResetCode  = 0;
bool     blackPushed    = false;
volatile bool wifiGotIpFlag = false;
volatile uint32_t wifiDiscMs = 0;
uint32_t lastWifiRetryMs = 0;
static volatile uint8_t lastWifiDiscReason = 0;

// ===================== HELPERS =====================
String urlDecode(const String &src) {
  String out;
  out.reserve(src.length());
  for (size_t i = 0; i < src.length(); i++) {
    char c = src[i];
    if (c == '+') out += ' ';
    else if (c == '%' && i + 2 < src.length()) {
      char hex[3] = { src[i + 1], src[i + 2], 0 };
      out += (char)strtoul(hex, nullptr, 16);
      i += 2;
    } else {
      out += c;
    }
  }
  return out;
}

uint32_t parseHex(String s, uint32_t fallback) {
  s.trim();
  if (s.startsWith("#")) s = s.substring(1);
  if (s.length() != 6) return fallback;
  return (uint32_t)strtoul(s.c_str(), nullptr, 16);
}

String modeStr(uint8_t m) {
  switch (m) {
    case RUN_GAME:  return "game";
    case RUN_ANIM:  return "anim";
    case RUN_MOOD:  return "mood";
    case RUN_DRAW:  return "draw";
    case RUN_TEXT:  return "text";
    case RUN_CALIB: return "calib";
    case RUN_MUSIC: return "music";
    case RUN_INFO:  return "info";
    default:        return "anim";
  }
}

uint8_t strToRunMode(const String &s) {
  if (s == "game")  return RUN_GAME;
  if (s == "anim")  return RUN_ANIM;
  if (s == "mood")  return RUN_MOOD;
  if (s == "draw")  return RUN_DRAW;
  if (s == "text")  return RUN_TEXT;
  if (s == "calib") return RUN_CALIB;
  if (s == "music") return RUN_MUSIC;
  if (s == "info")  return RUN_INFO;
  return RUN_ANIM;
}

String jsonEscape(const String &s) {
  String o;
  o.reserve(s.length() + 4);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '\"' || c == '\\') { o += '\\'; o += c; }
    else if (c >= 32) o += c;
  }
  return o;
}

void getCurrentTimeFields(int &hh, int &mm, int &ss, bool &valid) {
  time_t nowSec = time(nullptr);
  if (nowSec > 1700000000) {
    struct tm tInfo;
    localtime_r(&nowSec, &tInfo);
    hh = tInfo.tm_hour;
    mm = tInfo.tm_min;
    ss = tInfo.tm_sec;
    valid = true;
    timeSynced = true;
  } else {
    uint32_t up = millis() / 1000;
    hh = (up / 3600) % 24;
    mm = (up / 60) % 60;
    ss = up % 60;
    valid = false;
  }
}

String getWeatherUrlCopy() {
  String u;
  if (wxUrlMux && xSemaphoreTake(wxUrlMux, pdMS_TO_TICKS(50)) == pdTRUE) {
    u = weatherUrl;
    xSemaphoreGive(wxUrlMux);
  } else {
    u = weatherUrl;
  }
  return u;
}

String buildStateJson(bool savedFlag = false) {
  char hexA[8], hexB[8], tStr[16];
  snprintf(hexA, sizeof(hexA), "%06lX", (unsigned long)(st.colA & 0xFFFFFF));
  snprintf(hexB, sizeof(hexB), "%06lX", (unsigned long)(st.colB & 0xFFFFFF));

  int hh, mm, ss; bool tOk;
  getCurrentTimeFields(hh, mm, ss, tOk);
  snprintf(tStr, sizeof(tStr), "%02d:%02d:%02d%s", hh, mm, ss, tOk ? "" : " (up)");

  String ipStr = isApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
  int rssi = isApMode ? 0 : WiFi.RSSI();
  uint32_t sleepLeft = (sleepEndMs > 0 && sleepEndMs > millis()) ? ((sleepEndMs - millis()) / 1000) : 0;
  bool rOk = roomOk && (roomRxMs > 0 && (millis() - roomRxMs < 90000UL));

  String j;
  j.reserve(780);
  j += "{";
  j += "\"mode\":\"" + modeStr(st.mode) + "\"";
  j += ",\"powerOn\":" + String(st.powerOn ? "true" : "false");
  j += ",\"brightness\":" + String(st.brightness);
  j += ",\"maxPowerMa\":" + String(st.maxPowerMa);
  j += ",\"estMa\":" + String(estCurrentMa);
  j += ",\"game\":" + String(gStat.currentGame);
  j += ",\"score\":" + String(gStat.score);
  j += ",\"highScore\":" + String(gStat.highScores[gStat.currentGame]);
  j += ",\"level\":" + String(gStat.level);
  j += ",\"gameOver\":" + String(gStat.gameOver ? "true" : "false");
  j += ",\"paused\":" + String(gStat.paused ? "true" : "false");
  j += ",\"snakeWrap\":" + String(gStat.snakeWrap ? "true" : "false");
  j += ",\"autoFire\":" + String(gStat.autoFire ? "true" : "false");
  j += ",\"pong2P\":" + String(gStat.pong2P ? "true" : "false");
  j += ",\"anim\":" + String(st.animId);
  j += ",\"palette\":" + String(st.palId);
  j += ",\"speed\":" + String(st.speed);
  j += ",\"autoCycle\":" + String(st.autoCycle ? "true" : "false");
  j += ",\"moodStyle\":" + String(st.moodStyle);
  j += ",\"musicStyle\":" + String(st.musicStyle);
  j += ",\"infoStyle\":" + String(st.infoStyle);
  j += ",\"heartSpeed\":" + String(st.heartSpeed);
  j += ",\"clock24h\":" + String(st.clock24h ? "true" : "false");
  j += ",\"espTime\":\"" + String(tStr) + "\"";
  j += ",\"roomOk\":" + String(rOk ? "true" : "false");
  j += ",\"roomTemp\":" + String((int)roomTemp);
  j += ",\"roomHum\":" + String((int)roomHum);
  j += ",\"weatherUrl\":\"" + jsonEscape(getWeatherUrlCopy()) + "\"";
  j += ",\"colA\":\"" + String(hexA) + "\"";
  j += ",\"colB\":\"" + String(hexB) + "\"";
  j += ",\"sleepLeft\":" + String(sleepLeft);
  j += ",\"serpentine\":" + String(matCfg.serpentine ? "true" : "false");
  j += ",\"rotation\":" + String(matCfg.rotation);
  j += ",\"flipX\":" + String(matCfg.flipX ? "true" : "false");
  j += ",\"flipY\":" + String(matCfg.flipY ? "true" : "false");
  j += ",\"colorProfile\":" + String(matCfg.colorProfile);
  j += ",\"warmth\":" + String(matCfg.warmth);
  j += ",\"text\":\"" + jsonEscape(st.marqText) + "\"";
  j += ",\"wifiMode\":\"" + String(isApMode ? "AP" : "STA") + "\"";
  j += ",\"wifiSsid\":\"" + jsonEscape(cfgWifiSsid) + "\"";
  j += ",\"ip\":\"" + ipStr + "\"";
  j += ",\"rssi\":" + String(rssi);
  j += ",\"uptime\":" + String(millis() / 1000);
  j += ",\"freeHeap\":" + String(ESP.getFreeHeap());
  j += ",\"frameUs\":" + String(lastFrameUs);
  j += ",\"boot\":" + String(bootCount);
  j += ",\"rst\":" + String(lastResetCode);
  if (savedFlag) j += ",\"saved\":true";
  j += "}";
  return j;
}

void broadcastState(bool savedFlag = false) {
  if (ws.connectedClients(false) > 0) {
    String j = buildStateJson(savedFlag);
    ws.broadcastTXT(j);
  }
}

// ===================== CORE-0 NON-BLOCKING DHT11 POLLER =====================
int extractJsonInt(const String &body, const char *key, bool &found) {
  String pat = String("\"") + key + "\":";
  int p = body.indexOf(pat);
  if (p < 0) { found = false; return 0; }
  p += pat.length();
  while (p < (int)body.length() && (body[p] == ' ' || body[p] == '\t')) p++;
  found = true;
  return body.substring(p).toInt();
}

void weatherTask(void *param) {
  (void)param;
  IPAddress cachedWxIp;
  String cachedWxHost;
  bool hasCachedIp = false;
  vTaskDelay(pdMS_TO_TICKS(2500));
  for (;;) {
    if (!otaActive && !isApMode && WiFi.status() == WL_CONNECTED) {
      String url = getWeatherUrlCopy();
      if (url.startsWith("http://")) {
        String rest = url.substring(7);
        int slash = rest.indexOf('/');
        String host = (slash > 0) ? rest.substring(0, slash) : rest;
        String path = (slash > 0) ? rest.substring(slash) : "/data";
        String targetUrl = url;
        if (host.endsWith(".local")) {
          if (!hasCachedIp || cachedWxHost != host) {
            String mdnsName = host.substring(0, host.length() - 6);
            IPAddress res = MDNS.queryHost(mdnsName.c_str(), 1500);
            if (res != IPAddress(0, 0, 0, 0)) {
              cachedWxIp = res;
              cachedWxHost = host;
              hasCachedIp = true;
            }
          }
          if (hasCachedIp && cachedWxHost == host) {
            targetUrl = "http://" + cachedWxIp.toString() + path;
          }
        }
        HTTPClient http;
        http.setConnectTimeout(1500);
        http.setTimeout(1500);
        bool okFetch = false;
        if (http.begin(targetUrl)) {
          if (http.GET() == 200) {
            okFetch = true;
            String body = http.getString();
            if (body.indexOf("\"ok\":true") >= 0) {
              bool fT = false, fH = false;
              int t = extractJsonInt(body, "temp", fT);
              int h = extractJsonInt(body, "humidity", fH);
              if (fT && fH) {
                roomTemp = t;
                roomHum  = h;
                roomOk   = true;
                roomRxMs = millis();
              }
            }
          }
          http.end();
        }
        if (!okFetch) hasCachedIp = false; // Force fresh mDNS lookup next cycle if IP changed
      } else if (url.startsWith("https://")) {
        HTTPClient http;
        http.setConnectTimeout(1500);
        http.setTimeout(1500);
        if (http.begin(url)) {
          if (http.GET() == 200) {
            String body = http.getString();
            if (body.indexOf("\"ok\":true") >= 0) {
              bool fT = false, fH = false;
              int t = extractJsonInt(body, "temp", fT);
              int h = extractJsonInt(body, "humidity", fH);
              if (fT && fH) { roomTemp = t; roomHum = h; roomOk = true; roomRxMs = millis(); }
            }
          }
          http.end();
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(15000)); // Cached IP + 15s poll prevents mDNS stall & Core-0 jitter
  }
}

// ===================== NVS STORAGE =====================
void saveAllPrefs() {
  prefs.begin("mat16", false);
  prefs.putBool("ok", true);
  prefs.putUChar("mode", st.mode);
  prefs.putUChar("bri", st.brightness);
  prefs.putUShort("mamp", st.maxPowerMa);
  prefs.putUChar("anim", st.animId);
  prefs.putUChar("pal", st.palId);
  prefs.putUChar("spd", st.speed);
  prefs.putBool("cyc", st.autoCycle);
  prefs.putUChar("mst", st.moodStyle);
  prefs.putUChar("must", st.musicStyle);
  prefs.putUChar("ist", st.infoStyle);
  prefs.putUChar("hspd", st.heartSpeed);
  prefs.putBool("c24", st.clock24h);
  prefs.putString("wxurl", getWeatherUrlCopy());
  prefs.putUInt("ca", st.colA);
  prefs.putUInt("cb", st.colB);
  prefs.putString("txt", st.marqText);
  prefs.putBool("serp", matCfg.serpentine);
  prefs.putUChar("rot", matCfg.rotation);
  prefs.putBool("fx", matCfg.flipX);
  prefs.putBool("fy", matCfg.flipY);
  prefs.putUChar("cprof", matCfg.colorProfile);
  prefs.putUChar("warm", matCfg.warmth);
  prefs.putBool("swrp", gStat.snakeWrap);
  prefs.putBool("afir", gStat.autoFire);
  prefs.putBool("p2p", gStat.pong2P);
  prefs.putBytes("hi", gStat.highScores, sizeof(gStat.highScores));
  prefs.end();
}

void loadAllPrefs() {
  prefs.begin("mat16", true);
  cfgWifiSsid = prefs.getString("wssid", DEFAULT_WIFI_SSID);
  cfgWifiPass = prefs.getString("wpass", DEFAULT_WIFI_PASS);
  if (cfgWifiSsid.length() == 0) {
    cfgWifiSsid = DEFAULT_WIFI_SSID;
    cfgWifiPass = DEFAULT_WIFI_PASS;
  } else if (cfgWifiSsid == DEFAULT_WIFI_SSID && cfgWifiPass.length() == 0) {
    cfgWifiPass = DEFAULT_WIFI_PASS;
  }
  if (prefs.getBool("ok", false)) {
    st.mode       = prefs.getUChar("mode", RUN_ANIM);
    st.brightness = prefs.getUChar("bri", 65);
    st.maxPowerMa = prefs.getUShort("mamp", 2500);
    st.animId     = prefs.getUChar("anim", ANIM_HEART);
    if (st.animId >= ANIM_COUNT) st.animId = ANIM_HEART;
    st.palId      = prefs.getUChar("pal", PAL_CYBER);
    st.speed      = prefs.getUChar("spd", 50);
    st.autoCycle  = prefs.getBool("cyc", false);
    st.moodStyle  = prefs.getUChar("mst", 1);
    st.musicStyle = prefs.getUChar("must", 0);
    st.infoStyle  = prefs.getUChar("ist", 0);
    st.heartSpeed = prefs.getUChar("hspd", 50);
    st.clock24h   = prefs.getBool("c24", false);
    String wx     = prefs.getString("wxurl", "http://home-weather.local/data");
    if (wx.length() > 6) weatherUrl = wx;
    st.colA       = prefs.getUInt("ca", 0xFF7B00);
    st.colB       = prefs.getUInt("cb", 0x6E00FF);
    st.marqText   = prefs.getString("txt", "HELLO S3 MATRIX!");
    matCfg.serpentine = prefs.getBool("serp", true);
    matCfg.rotation   = prefs.getUChar("rot", 0);
    matCfg.flipX      = prefs.getBool("fx", false);
    matCfg.flipY      = prefs.getBool("fy", false);
    matCfg.colorProfile = prefs.getUChar("cprof", 0);
    matCfg.warmth       = prefs.getUChar("warm", 0);
    gStat.snakeWrap   = prefs.getBool("swrp", true);
    gStat.autoFire    = prefs.getBool("afir", false);
    gStat.pong2P      = prefs.getBool("p2p", false);
    prefs.getBytes("hi", gStat.highScores, sizeof(gStat.highScores));
  }
  if (prefs.getBytesLength("draw") == sizeof(drawBuf)) {
    prefs.getBytes("draw", drawBuf, sizeof(drawBuf));
  } else {
    loadPixelPreset(0, drawBuf);
  }
  prefs.end();
}

void saveDrawBuf() {
  prefs.begin("mat16", false);
  prefs.putBytes("draw", drawBuf, sizeof(drawBuf));
  prefs.end();
}

// ===================== PARAM & ACTION PARSERS =====================
void applyKeyVal(const String &k, const String &vRaw) {
  String v = urlDecode(vRaw);
  if (k == "mode") {
    uint8_t nm = strToRunMode(v);
    bool changed = (nm != st.mode);
    st.mode = nm;
    st.powerOn = true;
    if (st.mode == RUN_GAME && changed) initSelectedGame(gStat.currentGame);
    if (st.mode == RUN_TEXT) textScrollPx = 0;
  }
  else if (k == "powerOn")    { st.powerOn = (v.toInt() != 0); }
  else if (k == "brightness") { st.brightness = (uint8_t)constrain(v.toInt(), 5, 255); }
  else if (k == "maxPowerMa") { st.maxPowerMa = (uint16_t)constrain(v.toInt(), 500, 12000); FastLED.setMaxPowerInVoltsAndMilliamps(5, st.maxPowerMa); }
  else if (k == "game")       { st.mode = RUN_GAME; st.powerOn = true; initSelectedGame((uint8_t)v.toInt()); }
  else if (k == "snakeWrap")  { gStat.snakeWrap = (v.toInt() != 0); }
  else if (k == "autoFire")   { gStat.autoFire = (v.toInt() != 0); }
  else if (k == "pong2P")     { gStat.pong2P = (v.toInt() != 0); }
  else if (k == "anim")       { st.animId = (uint8_t)(v.toInt() % ANIM_COUNT); st.mode = RUN_ANIM; st.powerOn = true; lastCycleMs = millis(); }
  else if (k == "palette")    { st.palId = (uint8_t)(v.toInt() % PAL_COUNT); }
  else if (k == "speed")      { st.speed = (uint8_t)constrain(v.toInt(), 10, 100); }
  else if (k == "autoCycle")  { st.autoCycle = (v.toInt() != 0); lastCycleMs = millis(); }
  else if (k == "moodStyle")  { st.moodStyle = (uint8_t)constrain(v.toInt(), 0, 3); st.mode = RUN_MOOD; st.powerOn = true; }
  else if (k == "musicStyle") { st.musicStyle = (uint8_t)constrain(v.toInt(), 0, 5); st.mode = RUN_MUSIC; st.powerOn = true; }
  else if (k == "infoStyle")  { st.infoStyle = (uint8_t)constrain(v.toInt(), 0, 4); st.mode = RUN_INFO; st.powerOn = true; }
  else if (k == "heartSpeed") { st.heartSpeed = (uint8_t)constrain(v.toInt(), 10, 100); }
  else if (k == "clock24h")   { st.clock24h = (v.toInt() != 0); }
  else if (k == "epoch") {
    long ep = v.toInt();
    if (ep > 1700000000L) {
      struct timeval tv = { (time_t)ep, 0 };
      settimeofday(&tv, nullptr);
      setenv("TZ", "IST-5:30", 1);
      tzset();
      timeSynced = true;
    }
  }
  else if (k == "weatherUrl") {
    if (wxUrlMux && xSemaphoreTake(wxUrlMux, pdMS_TO_TICKS(50)) == pdTRUE) {
      weatherUrl = v.substring(0, 90);
      xSemaphoreGive(wxUrlMux);
    }
    prefs.begin("mat16", false);
    prefs.putString("wxurl", v.substring(0, 90));
    prefs.end();
  }
  else if (k == "colA")       { st.colA = parseHex(v, st.colA); }
  else if (k == "colB")       { st.colB = parseHex(v, st.colB); }
  else if (k == "sleepMin")   { int m = v.toInt(); sleepEndMs = (m > 0) ? (millis() + (uint32_t)m * 60000UL) : 0; }
  else if (k == "serpentine") { matCfg.serpentine = (v.toInt() != 0); }
  else if (k == "rotation")   { matCfg.rotation = (uint8_t)(v.toInt() & 3); }
  else if (k == "flipX")        { matCfg.flipX = (v.toInt() != 0); }
  else if (k == "flipY")        { matCfg.flipY = (v.toInt() != 0); }
  else if (k == "colorProfile") { matCfg.colorProfile = (uint8_t)constrain(v.toInt(), 0, 3); }
  else if (k == "warmth")       { matCfg.warmth = (uint8_t)constrain(v.toInt(), 0, 2); }
  else if (k == "text")       { st.marqText = v.substring(0, 60); textScrollPx = 0; }
}

void applyQueryString(const String &qs) {
  int start = 0;
  while (start < (int)qs.length()) {
    int amp = qs.indexOf('&', start);
    if (amp < 0) amp = qs.length();
    String pair = qs.substring(start, amp);
    int eq = pair.indexOf('=');
    if (eq > 0) applyKeyVal(pair.substring(0, eq), pair.substring(eq + 1));
    start = amp + 1;
  }
}

bool handleAction(const String &act) {
  if (act == "togglePower") { st.powerOn = !st.powerOn; return false; }
  if (act == "togglePause") { gStat.paused = !gStat.paused; return false; }
  if (act == "savePrefs")   { saveAllPrefs(); return true; }
  if (act == "saveDraw")    { saveDrawBuf(); return true; }
  return false;
}

GameBtn parseBtnCode(const String &c) {
  if (c == "U")  return BTN_UP;
  if (c == "D")  return BTN_DOWN;
  if (c == "L")  return BTN_LEFT;
  if (c == "R")  return BTN_RIGHT;
  if (c == "A")  return BTN_A;
  if (c == "B")  return BTN_B;
  if (c == "S")  return BTN_START;
  if (c == "2L") return BTN_P2_LEFT;
  if (c == "2R") return BTN_P2_RIGHT;
  return BTN_NONE;
}

// ===================== WEBSOCKET EVENTS (PORT 81) =====================
void onWsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
  if (type == WStype_CONNECTED) {
    if (num < WEBSOCKETS_SERVER_CLIENT_MAX) wsMirrorOn[num] = true;
    String j = buildStateJson();
    ws.sendTXT(num, j);
    return;
  }
  if (type == WStype_DISCONNECTED) {
    if (num < WEBSOCKETS_SERVER_CLIENT_MAX) wsMirrorOn[num] = false;
    return;
  }
  // Ultra-fast 17-byte binary FFT Music packet: [0x4D 'M', b0..b15]
  if (type == WStype_BIN) {
    if (length == 17 && payload[0] == 0x4D) {
      uint32_t bassSum = 0;
      for (int i = 0; i < 16; i++) {
        uint8_t v = payload[i + 1];
        if (v > musicBins[i]) musicBins[i] = v;
        else musicBins[i] = (uint8_t)((musicBins[i] * 3 + v) >> 2);
        if (musicBins[i] > musicPeaks[i]) musicPeaks[i] = musicBins[i];
        if (i < 4) bassSum += musicBins[i];
      }
      musicBass = (uint8_t)(bassSum >> 2);
      lastMusicRxMs = millis();
      if (st.mode != RUN_MUSIC) {
        st.mode = RUN_MUSIC;
        st.powerOn = true;
      }
    }
    return;
  }
  if (type != WStype_TEXT) return;

  String msg((char*)payload, length);

  if (msg.startsWith("g:")) {
    if (st.mode != RUN_GAME) {
      st.mode = RUN_GAME; st.powerOn = true;
      initSelectedGame(gStat.currentGame);
      broadcastState();
    }
    pushGameBtn(parseBtnCode(msg.substring(2)));
    return;
  }
  if (msg.startsWith("px:")) {
    int c1 = msg.indexOf(',', 3);
    int c2 = msg.indexOf(',', c1 + 1);
    if (c1 > 3 && c2 > c1) {
      int x = constrain(msg.substring(3, c1).toInt(), 0, MATRIX_W - 1);
      int y = constrain(msg.substring(c1 + 1, c2).toInt(), 0, MATRIX_H - 1);
      drawBuf[y][x] = hexToCrgb(parseHex(msg.substring(c2 + 1), 0x000000));
      if (st.mode != RUN_DRAW) { st.mode = RUN_DRAW; st.powerOn = true; broadcastState(); }
    }
    return;
  }
  if (msg.startsWith("fill:")) {
    CRGB col = hexToCrgb(parseHex(msg.substring(5), 0x00E5FF));
    for (int y = 0; y < MATRIX_H; y++)
      for (int x = 0; x < MATRIX_W; x++)
        drawBuf[y][x] = col;
    st.mode = RUN_DRAW; st.powerOn = true; broadcastState();
    return;
  }
  if (msg == "clear") {
    for (int y = 0; y < MATRIX_H; y++)
      for (int x = 0; x < MATRIX_W; x++)
        drawBuf[y][x] = CRGB::Black;
    st.mode = RUN_DRAW; broadcastState();
    return;
  }
  if (msg.startsWith("preset:")) {
    loadPixelPreset((uint8_t)msg.substring(7).toInt(), drawBuf);
    st.mode = RUN_DRAW; st.powerOn = true; broadcastState();
    return;
  }
  if (msg == "state") {
    String j = buildStateJson();
    ws.sendTXT(num, j);
    return;
  }
  if (msg == "vis:0") {
    if (num < WEBSOCKETS_SERVER_CLIENT_MAX) wsMirrorOn[num] = false;
    return;
  }
  if (msg == "vis:1") {
    if (num < WEBSOCKETS_SERVER_CLIENT_MAX) wsMirrorOn[num] = true;
    String j = buildStateJson();
    ws.sendTXT(num, j);
    return;
  }
  if (msg.startsWith("set:")) { applyQueryString(msg.substring(4)); broadcastState(); return; }
  if (msg.startsWith("act:")) { bool saved = handleAction(msg.substring(4)); broadcastState(saved); return; }
}

// ===================== OTA PROGRESS DISPLAY ON MATRIX =====================
void showOtaBar(uint8_t pct) {
  clearFb(CRGB(2, 6, 16));
  int totalPx = (pct * NUM_LEDS) / 100;
  for (int i = 0; i < totalPx; i++) {
    int y = i / 16, x = i % 16;
    pset(x, y, CHSV(128 + (i / 3), 240, 220));
  }
  syncFbToLeds();
  FastLED.setBrightness(45);
  FastLED.show();
}

void setupOTA() {
  ArduinoOTA.setHostname(MDNS_HOST);
  ArduinoOTA.onStart([]() {
    otaActive = true;
    showOtaBar(0);
    Serial.println("OTA Start...");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    if (total > 0) showOtaBar((uint8_t)((progress * 100) / total));
  });
  ArduinoOTA.onEnd([]() {
    showOtaBar(100);
    Serial.println("\nOTA Complete! Rebooting...");
  });
  ArduinoOTA.onError([](ota_error_t err) {
    otaActive = false;
    Serial.printf("OTA Error[%u]\n", err);
  });
  ArduinoOTA.begin();
}

// ===================== HTTP ROUTES (PORT 80) =====================
void handleRoot()     { server.send_P(200, "text/html; charset=utf-8", INDEX_HTML); }
void handleManifest() { server.send_P(200, "application/manifest+json", MANIFEST_JSON); }
void handleIcon()     { server.send_P(200, "image/svg+xml", ICON_SVG); }
void handleState()    { server.send(200, "application/json", buildStateJson()); }

void handleHttpSet() {
  for (int i = 0; i < server.args(); i++) applyKeyVal(server.argName(i), server.arg(i));
  broadcastState();
  server.send(200, "application/json", buildStateJson());
}

void handleHttpCmd() {
  bool saved = handleAction(server.arg("action"));
  broadcastState(saved);
  server.send(200, "application/json", buildStateJson(saved));
}

void handleWifiScan() {
  // Temporarily enable STA radio ONLY during explicit user scan, then restore pure WIFI_AP!
  if (isApMode) {
    WiFi.mode(WIFI_AP_STA);
    delay(80);
  }
  int n = WiFi.scanNetworks(false, false);
  String j = "[";
  int added = 0;
  for (int i = 0; i < n && added < 15; i++) {
    String ss = WiFi.SSID(i);
    if (ss.length() == 0) continue;
    bool dup = false;
    for (int k = 0; k < i; k++) if (WiFi.SSID(k) == ss) { dup = true; break; }
    if (dup) continue;
    if (added > 0) j += ",";
    j += "{\"ssid\":\"" + jsonEscape(ss) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
    added++;
  }
  j += "]";
  WiFi.scanDelete();
  if (isApMode) {
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false, false);
    WiFi.mode(WIFI_AP); // Restore stutter-free dedicated AP mode!
  }
  server.send(200, "application/json", j);
}

void handleWifiSave() {
  if (!server.hasArg("ssid") || server.arg("ssid").length() == 0) {
    server.send(400, "application/json", "{\"error\":\"missing ssid\"}");
    return;
  }
  String newSsid = urlDecode(server.arg("ssid"));
  newSsid.trim();
  String newPass = server.hasArg("pass") ? urlDecode(server.arg("pass")) : "";
  bool isOpen = (server.hasArg("open") && server.arg("open") == "1");
  if (!isOpen && newPass.length() == 0 && newSsid == cfgWifiSsid && cfgWifiPass.length() > 0) {
    newPass = cfgWifiPass;
  } else if (!isOpen && newPass.length() == 0 && newSsid == DEFAULT_WIFI_SSID) {
    newPass = DEFAULT_WIFI_PASS;
  }
  prefs.begin("mat16", false);
  prefs.putString("wssid", newSsid);
  prefs.putString("wpass", newPass);
  prefs.end();
  server.send(200, "application/json", "{\"ok\":true,\"restarting\":true}");
  delay(400);
  ESP.restart();
}

// ===================== STUTTER-FREE WIFI CONNECT =====================
void connectWiFi() {
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false); // Prevent background channel-hopping during initial probe
  WiFi.onEvent([](WiFiEvent_t ev, WiFiEventInfo_t info) {
    if (ev == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
      lastWifiDiscReason = info.wifi_sta_disconnected.reason;
      if (wifiDiscMs == 0) wifiDiscMs = millis();
    } else if (ev == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
      wifiDiscMs = 0;
      wifiGotIpFlag = true;
    }
  });
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(false, false);
  delay(60);
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
  lastWifiDiscReason = 0;
  WiFi.begin(cfgWifiSsid.c_str(), cfgWifiPass.c_str());

  Serial.printf("Connecting WiFi: %s (passLen=%u)\n", cfgWifiSsid.c_str(), (unsigned)cfgWifiPass.length());

  int tries = 0;
  bool blink = false;
  while (WiFi.status() != WL_CONNECTED && tries < 24) { // 12 seconds max
    delay(500);
    Serial.print(".");
    clearFb(CRGB::Black);
    pset(7, 7, blink ? CRGB(0, 120, 255) : CRGB::Black);
    pset(8, 7, blink ? CRGB(0, 120, 255) : CRGB::Black);
    pset(7, 8, blink ? CRGB(0, 120, 255) : CRGB::Black);
    pset(8, 8, blink ? CRGB(0, 120, 255) : CRGB::Black);
    syncFbToLeds();
    FastLED.setBrightness(55);
    FastLED.show();
    blink = !blink;
    tries++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    isApMode = false;
    WiFi.setAutoReconnect(true);
    esp_wifi_set_ps(WIFI_PS_NONE);
    configTime(TZ_OFFSET_SEC, 0, "pool.ntp.org", "time.nist.gov");
    Serial.print("WiFi Connected! Open: http://");
    Serial.println(WiFi.localIP());
  } else {
    // CRITICAL STUTTER FIX: fully stop STA scanning and run pure dedicated SoftAP on fixed Channel 6!
    isApMode = true;
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(true, false);
    delay(60);
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS, 6, 0, 4);
    WiFi.setSleep(false);
    esp_wifi_set_ps(WIFI_PS_NONE);
    Serial.println("Hotspot Mode (Stutter-Free AP) Started!");
    Serial.print("SSID: "); Serial.println(AP_SSID);
    Serial.print("Open: http://"); Serial.println(WiFi.softAPIP());
  }

  if (MDNS.begin(MDNS_HOST)) {
    MDNS.addService("http", "tcp", 80);
    MDNS.addService("arduino", "tcp", 3232);
    Serial.println("mDNS Ready: http://matrix.local");
  }
}

// ===================== SETUP & LOOP =====================
void setup() {
  Serial.begin(115200);
  delay(150);
  lastResetCode = (uint8_t)esp_reset_reason();
  prefs.begin("mat16", false);
  bootCount = prefs.getUInt("bcnt", 0) + 1;
  prefs.putUInt("bcnt", bootCount);
  prefs.end();
  Serial.printf("\n=== ESP32-S3 16x16 Matrix Studio v2 === (boot=%u, rst=%u)\n",
                (unsigned)bootCount, (unsigned)lastResetCode);

  wxUrlMux = xSemaphoreCreateMutex();
  initGammaLuts();
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
  FastLED.setDither(BINARY_DITHER); // Smooth low-brightness gradients without banding
  loadAllPrefs();
  FastLED.setMaxPowerInVoltsAndMilliamps(5, st.maxPowerMa);
  FastLED.clear(true);

  initAnimations();
  initSelectedGame(gStat.currentGame);
  connectWiFi();
  setupOTA();

  // Set default IST timezone even offline so phone epoch sync displays IST cleanly
  setenv("TZ", "IST-5:30", 1);
  tzset();

  server.on("/",              HTTP_GET, handleRoot);
  server.on("/manifest.json", HTTP_GET, handleManifest);
  server.on("/icon.svg",      HTTP_GET, handleIcon);
  server.on("/api/state",     HTTP_GET, handleState);
  server.on("/api/set",       HTTP_GET, handleHttpSet);
  server.on("/api/cmd",       HTTP_GET, handleHttpCmd);
  server.on("/api/wifi/scan", HTTP_GET, handleWifiScan);
  server.on("/api/wifi/save", HTTP_GET, handleWifiSave);

  // Built-in Browser Web OTA (.bin upload)
  server.on("/update", HTTP_POST,
    []() {
      bool ok = !Update.hasError();
      server.send(ok ? 200 : 500, "text/plain", ok ? "OK" : Update.errorString());
      otaActive = false;
      if (ok) { delay(500); ESP.restart(); }
    },
    []() {
      HTTPUpload &up = server.upload();
      if (up.status == UPLOAD_FILE_START) {
        otaActive = true;
        otaLastChunkMs = millis();
        Serial.printf("Web OTA Start: %s\n", up.filename.c_str());
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) { Update.printError(Serial); otaActive = false; }
      } else if (up.status == UPLOAD_FILE_WRITE) {
        otaLastChunkMs = millis();
        if (Update.write(up.buf, up.currentSize) != up.currentSize) Update.printError(Serial);
      } else if (up.status == UPLOAD_FILE_END) {
        if (Update.end(true)) Serial.printf("Web OTA Success: %u bytes\n", up.totalSize);
        else { Update.printError(Serial); otaActive = false; }
      } else if (up.status == UPLOAD_FILE_ABORTED) {
        Update.abort();
        otaActive = false;
        Serial.println("Web OTA Aborted!");
      }
    }
  );

  server.onNotFound([]() {
    server.sendHeader("Location", "/", true);
    server.send(302, "text/plain", "");
  });
  server.begin();

  ws.begin();
  ws.onEvent(onWsEvent);
  ws.enableHeartbeat(10000, 3000, 2); // Drop sleeping/dead phone sockets so Core 1 never wedges!

  // Start non-blocking DHT11 room weather poller pinned to Core 0 (8KB stack)
  xTaskCreatePinnedToCore(weatherTask, "wx_poll", 8192, nullptr, 1, nullptr, 0);

  Serial.println("HTTP (80), WebSocket (81), ArduinoOTA (3232), Web OTA (/update) Ready!");
  lastCycleMs = millis();
}

void loop() {
  ArduinoOTA.handle();
  if (otaActive) {
    server.handleClient();
    if (millis() - otaLastChunkMs > 15000UL) {
      Update.abort();
      otaActive = false;
    }
    return;
  }

  server.handleClient();
  ws.loop();

  uint32_t now = millis();

  // Non-blocking WiFi Auto-Reconnect Watchdog (recovers automatically when Android hotspot rotates BSSID/channel!)
  if (wifiGotIpFlag) {
    wifiGotIpFlag = false;
    esp_wifi_set_ps(WIFI_PS_NONE);
    configTime(TZ_OFFSET_SEC, 0, "pool.ntp.org", "time.nist.gov");
    Serial.print("WiFi Reconnected! IP: http://");
    Serial.println(WiFi.localIP());
  }
  if (!isApMode && !otaActive && WiFi.status() != WL_CONNECTED) {
    if (wifiDiscMs == 0) wifiDiscMs = now;
    if ((now - wifiDiscMs >= 10000UL) && (now - lastWifiRetryMs >= 15000UL)) {
      lastWifiRetryMs = now;
      Serial.printf("WiFi Watchdog: retrying full scan for %s (lastReason=%u)\n",
                    cfgWifiSsid.c_str(), (unsigned)lastWifiDiscReason);
      WiFi.disconnect(false, false);
      WiFi.begin(cfgWifiSsid.c_str(), cfgWifiPass.c_str());
    }
  }

  // Smooth Music Decay & Peak-Hold Dropoff
  if (now - lastMusicDecay >= 24) {
    lastMusicDecay = now;
    for (int i = 0; i < 16; i++) {
      musicBins[i] = (musicBins[i] > 5) ? (musicBins[i] - 5) : 0;
      if (musicPeaks[i] > musicBins[i]) musicPeaks[i] = (musicPeaks[i] > 2) ? (musicPeaks[i] - 2) : 0;
    }
    musicBass = (musicBass > 6) ? (musicBass - 6) : 0;
  }

  // Sleep timer (20s smooth fade-out)
  uint8_t activeBri = st.brightness;
  if (sleepEndMs > 0) {
    if (now >= sleepEndMs) {
      sleepEndMs = 0;
      st.powerOn = false;
      broadcastState();
    } else if (sleepEndMs - now < 20000UL) {
      activeBri = (uint8_t)((st.brightness * (sleepEndMs - now)) / 20000UL);
    }
  }

  // Auto-cycle playlist in Animation mode
  if (st.powerOn && st.mode == RUN_ANIM && st.autoCycle && (now - lastCycleMs >= 20000UL)) {
    lastCycleMs = now;
    st.animId = (st.animId + 1) % ANIM_COUNT;
    broadcastState();
  }

  // Render at ~50 FPS (every 20ms) — non-blocking RMT5 + LUTs
  if (now - lastRenderMs >= 20) {
    uint32_t t0Us = micros();
    lastRenderMs = now;
    bool needShow = true;

    if (!st.powerOn) {
      estCurrentMa = 0;
      if (!blackPushed) {
        clearFb(CRGB::Black);
        FastLED.setBrightness(0);
        blackPushed = true;
      } else {
        needShow = false;
      }
    } else {
      blackPushed = false;
      switch (st.mode) {
        case RUN_GAME:
          stepAndRenderGame();
          if (gStat.dirtyNotify) { gStat.dirtyNotify = false; broadcastState(); }
          break;

        case RUN_ANIM:
          renderAnimation(st.animId, st.palId, st.speed);
          break;

        case RUN_MOOD:
          renderMoodLight(st.moodStyle, st.colA, st.colB);
          break;

        case RUN_MUSIC:
          renderMusicViz(st.musicStyle, musicBins, musicPeaks, musicBass, (now - lastMusicRxMs < 2200UL));
          break;

        case RUN_INFO: {
          int hh, mm, ss; bool tOk;
          getCurrentTimeFields(hh, mm, ss, tOk);
          bool rOk = roomOk && (roomRxMs > 0 && (now - roomRxMs < 90000UL));
          if (st.infoStyle == 1) {
            renderClockFace(hh, mm, ss, st.clock24h, hexToCrgb(st.colA));
          } else if (st.infoStyle == 2) {
            renderDualWeatherFace((int)roomTemp, (int)roomHum, rOk);
          } else if (st.infoStyle == 3) {
            if (((now / 4500UL) & 1) == 0) renderTempFace((int)roomTemp, rOk);
            else renderHumFace((int)roomHum, rOk);
          } else if (st.infoStyle == 4) {
            renderRetroPixelHeart(st.heartSpeed);
          } else {
            // Carousel: Time (6s) -> Temp (4s) -> Humidity (4s) -> Retro Breathing Heart (4s)
            uint32_t slot = (now / 1000UL) % 18;
            if (slot < 6)       renderClockFace(hh, mm, ss, st.clock24h, hexToCrgb(st.colA));
            else if (slot < 10) renderTempFace((int)roomTemp, rOk);
            else if (slot < 14) renderHumFace((int)roomHum, rOk);
            else                renderRetroPixelHeart(st.heartSpeed);
          }
          break;
        }

        case RUN_DRAW:
          memcpy(fb, drawBuf, sizeof(fb));
          break;

        case RUN_TEXT: {
          uint16_t stepMs = map(constrain(st.speed, 10, 100), 10, 100, 110, 26);
          if (now - lastTextStepMs >= stepMs) {
            lastTextStepMs = now;
            int totalW = (int)st.marqText.length() * 6 + MATRIX_W;
            textScrollPx++;
            if (textScrollPx > totalW) textScrollPx = 0;
          }
          drawScrollText(st.marqText, textScrollPx, 4, hexToCrgb(st.colA), hexToCrgb(st.colB));
          break;
        }

        case RUN_CALIB:
        default:
          renderCalibrationPattern();
          break;
      }

      FastLED.setBrightness(activeBri);

      uint32_t sumRgb = 0;
      for (int y = 0; y < MATRIX_H; y++)
        for (int x = 0; x < MATRIX_W; x++)
          sumRgb += fb[y][x].r + fb[y][x].g + fb[y][x].b;
      float ma = (sumRgb / 255.0f) * 20.0f * (activeBri / 255.0f) + (NUM_LEDS * 0.5f);
      estCurrentMa = (uint32_t)min((float)st.maxPowerMa, ma + 0.5f);
    }

    if (needShow) {
      syncFbToLeds();
      FastLED.show();
    }
    lastFrameUs = micros() - t0Us;

    // Stream live 16x16 mirror (~10 FPS) ONLY to awake, active browser clients
    if (now - lastWsFrameMs >= 100) {
      bool anyAwake = false;
      for (uint8_t c = 0; c < WEBSOCKETS_SERVER_CLIENT_MAX; c++) {
        if (wsMirrorOn[c] && ws.clientIsConnected(c)) { anyAwake = true; break; }
      }
      if (anyAwake) {
        lastWsFrameMs = now;
        size_t p = 0;
        for (int y = 0; y < MATRIX_H; y++) {
          for (int x = 0; x < MATRIX_W; x++) {
            wsRgbFrame[p++] = fb[y][x].r;
            wsRgbFrame[p++] = fb[y][x].g;
            wsRgbFrame[p++] = fb[y][x].b;
          }
        }
        for (uint8_t c = 0; c < WEBSOCKETS_SERVER_CLIENT_MAX; c++) {
          if (wsMirrorOn[c] && ws.clientIsConnected(c)) {
            ws.sendBIN(c, wsRgbFrame, sizeof(wsRgbFrame));
          }
        }
      }
    }
  }
}
