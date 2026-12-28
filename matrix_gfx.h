#pragma once
#include <Arduino.h>
#include <FastLED.h>

// ===================== MATRIX DIMENSIONS =====================
#define MATRIX_W   16
#define MATRIX_H   16
#define NUM_LEDS   (MATRIX_W * MATRIX_H)

// Global logical framebuffer: fb[y][x] where (0,0) is Top-Left, (15,15) Bottom-Right
extern CRGB fb[MATRIX_H][MATRIX_W];
extern CRGB leds[NUM_LEDS];

// Calibration / wiring configuration
struct MatrixConfig {
  bool     serpentine   = true;  // True for standard zigzag 16x16 WS2812B panels
  uint8_t  rotation     = 0;     // 0=0deg, 1=90deg CW, 2=180deg, 3=270deg CW
  bool     flipX        = false;
  bool     flipY        = false;
  uint8_t  colorProfile = 0;     // 0=Natural g2.2, 1=Vivid g2.0, 2=Night g2.6, 3=Raw g1.0
  uint8_t  warmth       = 0;     // 0=Neutral 5500K, 1=Soft Warm 4200K, 2=Cozy Night 2900K
};

extern MatrixConfig matCfg;

// ===================== 5x7 CRISP BITMAP FONT (ASCII 32..122) =====================
// Each character is 5 columns (LSB = top row, bit 6 = bottom row)
static const uint8_t FONT5X7[][5] PROGMEM = {
  {0x00,0x00,0x00,0x00,0x00}, // 32 ' '
  {0x00,0x00,0x5F,0x00,0x00}, // 33 '!'
  {0x00,0x07,0x00,0x07,0x00}, // 34 '"'
  {0x14,0x7F,0x14,0x7F,0x14}, // 35 '#'
  {0x24,0x2A,0x7F,0x2A,0x12}, // 36 '$'
  {0x23,0x13,0x08,0x64,0x62}, // 37 '%'
  {0x36,0x49,0x55,0x22,0x50}, // 38 '&'
  {0x00,0x05,0x03,0x00,0x00}, // 39 '''
  {0x00,0x1C,0x22,0x41,0x00}, // 40 '('
  {0x00,0x41,0x22,0x1C,0x00}, // 41 ')'
  {0x14,0x08,0x3E,0x08,0x14}, // 42 '*'
  {0x08,0x08,0x3E,0x08,0x08}, // 43 '+'
  {0x00,0x50,0x30,0x00,0x00}, // 44 ','
  {0x08,0x08,0x08,0x08,0x08}, // 45 '-'
  {0x00,0x60,0x60,0x00,0x00}, // 46 '.'
  {0x20,0x10,0x08,0x04,0x02}, // 47 '/'
  {0x3E,0x51,0x49,0x45,0x3E}, // 48 '0'
  {0x00,0x42,0x7F,0x40,0x00}, // 49 '1'
  {0x42,0x61,0x51,0x49,0x46}, // 50 '2'
  {0x21,0x41,0x45,0x4B,0x31}, // 51 '3'
  {0x18,0x14,0x12,0x7F,0x10}, // 52 '4'
  {0x27,0x45,0x45,0x45,0x39}, // 53 '5'
  {0x3C,0x4A,0x49,0x49,0x30}, // 54 '6'
  {0x01,0x71,0x09,0x05,0x03}, // 55 '7'
  {0x36,0x49,0x49,0x49,0x36}, // 56 '8'
  {0x06,0x49,0x49,0x29,0x1E}, // 57 '9'
  {0x00,0x36,0x36,0x00,0x00}, // 58 ':'
  {0x00,0x56,0x36,0x00,0x00}, // 59 ';'
  {0x08,0x14,0x22,0x41,0x00}, // 60 '<'
  {0x14,0x14,0x14,0x14,0x14}, // 61 '='
  {0x00,0x41,0x22,0x14,0x08}, // 62 '>'
  {0x02,0x01,0x51,0x09,0x06}, // 63 '?'
  {0x32,0x49,0x79,0x41,0x3E}, // 64 '@'
  {0x7E,0x11,0x11,0x11,0x7E}, // 65 'A'
  {0x7F,0x49,0x49,0x49,0x36}, // 66 'B'
  {0x3E,0x41,0x41,0x41,0x22}, // 67 'C'
  {0x7F,0x41,0x41,0x22,0x1C}, // 68 'D'
  {0x7F,0x49,0x49,0x49,0x41}, // 69 'E'
  {0x7F,0x09,0x09,0x09,0x01}, // 70 'F'
  {0x3E,0x41,0x49,0x49,0x7A}, // 71 'G'
  {0x7F,0x08,0x08,0x08,0x7F}, // 72 'H'
  {0x00,0x41,0x7F,0x41,0x00}, // 73 'I'
  {0x20,0x40,0x41,0x3F,0x01}, // 74 'J'
  {0x7F,0x08,0x14,0x22,0x41}, // 75 'K'
  {0x7F,0x40,0x40,0x40,0x40}, // 76 'L'
  {0x7F,0x02,0x0C,0x02,0x7F}, // 77 'M'
  {0x7F,0x04,0x08,0x10,0x7F}, // 78 'N'
  {0x3E,0x41,0x41,0x41,0x3E}, // 79 'O'
  {0x7F,0x09,0x09,0x09,0x06}, // 80 'P'
  {0x3E,0x41,0x51,0x21,0x5E}, // 81 'Q'
  {0x7F,0x09,0x19,0x29,0x46}, // 82 'R'
  {0x46,0x49,0x49,0x49,0x31}, // 83 'S'
  {0x01,0x01,0x7F,0x01,0x01}, // 84 'T'
  {0x3F,0x40,0x40,0x40,0x3F}, // 85 'U'
  {0x1F,0x20,0x40,0x20,0x1F}, // 86 'V'
  {0x3F,0x40,0x38,0x40,0x3F}, // 87 'W'
  {0x63,0x14,0x08,0x14,0x63}, // 88 'X'
  {0x07,0x08,0x70,0x08,0x07}, // 89 'Y'
  {0x61,0x51,0x49,0x45,0x43}, // 90 'Z'
  {0x00,0x7F,0x41,0x41,0x00}, // 91 '['
  {0x02,0x04,0x08,0x10,0x20}, // 92 '\'
  {0x00,0x41,0x41,0x7F,0x00}, // 93 ']'
  {0x04,0x02,0x01,0x02,0x04}, // 94 '^'
  {0x40,0x40,0x40,0x40,0x40}, // 95 '_'
  {0x00,0x01,0x02,0x04,0x00}, // 96 '`'
  {0x20,0x54,0x54,0x54,0x78}, // 97 'a'
  {0x7F,0x48,0x44,0x44,0x38}, // 98 'b'
  {0x38,0x44,0x44,0x44,0x20}, // 99 'c'
  {0x38,0x44,0x44,0x48,0x7F}, // 100 'd'
  {0x38,0x54,0x54,0x54,0x18}, // 101 'e'
  {0x08,0x7E,0x09,0x01,0x02}, // 102 'f'
  {0x0C,0x52,0x52,0x52,0x3E}, // 103 'g'
  {0x7F,0x08,0x04,0x04,0x78}, // 104 'h'
  {0x00,0x44,0x7D,0x40,0x00}, // 105 'i'
  {0x20,0x40,0x44,0x3D,0x00}, // 106 'j'
  {0x7F,0x10,0x28,0x44,0x00}, // 107 'k'
  {0x00,0x41,0x7F,0x40,0x00}, // 108 'l'
  {0x7C,0x04,0x18,0x04,0x78}, // 109 'm'
  {0x7C,0x08,0x04,0x04,0x78}, // 110 'n'
  {0x38,0x44,0x44,0x44,0x38}, // 111 'o'
  {0x7C,0x14,0x14,0x14,0x08}, // 112 'p'
  {0x08,0x14,0x14,0x18,0x7C}, // 113 'q'
  {0x7C,0x08,0x04,0x04,0x08}, // 114 'r'
  {0x48,0x54,0x54,0x54,0x20}, // 115 's'
  {0x04,0x3F,0x44,0x40,0x20}, // 116 't'
  {0x3C,0x40,0x40,0x20,0x7C}, // 117 'u'
  {0x1C,0x20,0x40,0x20,0x1C}, // 118 'v'
  {0x3C,0x40,0x30,0x40,0x3C}, // 119 'w'
  {0x44,0x28,0x10,0x28,0x44}, // 120 'x'
  {0x0C,0x50,0x50,0x50,0x3C}, // 121 'y'
  {0x44,0x64,0x54,0x4C,0x44}  // 122 'z'
};

// ===================== COORDINATE MAPPING =====================
inline int xyToPhysical(int x, int y) {
  x = constrain(x, 0, MATRIX_W - 1);
  y = constrain(y, 0, MATRIX_H - 1);

  int rx = x, ry = y;
  switch (matCfg.rotation & 3) {
    case 1: rx = (MATRIX_W - 1) - y; ry = x; break;                   // 90 deg CW
    case 2: rx = (MATRIX_W - 1) - x; ry = (MATRIX_H - 1) - y; break;  // 180 deg
    case 3: rx = y; ry = (MATRIX_H - 1) - x; break;                   // 270 deg CW
    default: break;
  }

  if (matCfg.flipX) rx = (MATRIX_W - 1) - rx;
  if (matCfg.flipY) ry = (MATRIX_H - 1) - ry;

  if (matCfg.serpentine && (ry & 1)) {
    rx = (MATRIX_W - 1) - rx;
  }
  return ry * MATRIX_W + rx;
}

// ===================== DRAWING PRIMITIVES =====================
inline void clearFb(CRGB c = CRGB::Black) {
  for (int y = 0; y < MATRIX_H; y++) {
    for (int x = 0; x < MATRIX_W; x++) {
      fb[y][x] = c;
    }
  }
}

inline void fadeFb(uint8_t amount) {
  for (int y = 0; y < MATRIX_H; y++) {
    for (int x = 0; x < MATRIX_W; x++) {
      fb[y][x].fadeToBlackBy(amount);
    }
  }
}

inline void pset(int x, int y, CRGB c) {
  if (x >= 0 && x < MATRIX_W && y >= 0 && y < MATRIX_H) {
    fb[y][x] = c;
  }
}

inline void padd(int x, int y, CRGB c) {
  if (x >= 0 && x < MATRIX_W && y >= 0 && y < MATRIX_H) {
    fb[y][x] += c;
  }
}

inline void fillRectFb(int x0, int y0, int w, int h, CRGB c) {
  for (int y = y0; y < y0 + h; y++) {
    for (int x = x0; x < x0 + w; x++) {
      pset(x, y, c);
    }
  }
}

inline void drawChar5x7(int x0, int y0, char ch, CRGB col) {
  if (ch < 32 || ch > 122) ch = ' ';
  uint8_t idx = (uint8_t)(ch - 32);
  for (int c = 0; c < 5; c++) {
    uint8_t colBits = pgm_read_byte(&FONT5X7[idx][c]);
    for (int r = 0; r < 7; r++) {
      if (colBits & (1 << r)) {
        pset(x0 + c, y0 + r, col);
      }
    }
  }
}

inline void drawScrollText(const String &txt, int scrollOffsetPx, int y0, CRGB fg, CRGB bg) {
  clearFb(bg);
  int x = MATRIX_W - scrollOffsetPx;
  for (size_t i = 0; i < txt.length(); i++) {
    if (x > MATRIX_W) break;
    if (x + 6 >= 0) {
      drawChar5x7(x, y0, txt[i], fg);
    }
    x += 6;
  }
}

inline CRGB hexToCrgb(uint32_t hex) {
  return CRGB((hex >> 16) & 0xFF, (hex >> 8) & 0xFF, hex & 0xFF);
}

// ===================== 3x5 COMPACT FONT (Clock & DHT11) =====================
// 3 columns per char, bits 0..4 = top..bottom
static const uint8_t FONT3X5_DIGITS[10][3] PROGMEM = {
  {0x1F,0x11,0x1F}, // 0
  {0x12,0x1F,0x10}, // 1
  {0x1D,0x15,0x17}, // 2
  {0x15,0x15,0x1F}, // 3
  {0x07,0x04,0x1F}, // 4
  {0x17,0x15,0x1D}, // 5
  {0x1F,0x15,0x1D}, // 6
  {0x01,0x19,0x07}, // 7
  {0x1F,0x15,0x1F}, // 8
  {0x17,0x15,0x1F}  // 9
};

inline void drawChar3x5(int x0, int y0, char ch, CRGB col) {
  if (ch >= '0' && ch <= '9') {
    uint8_t idx = (uint8_t)(ch - '0');
    for (int c = 0; c < 3; c++) {
      uint8_t bits = pgm_read_byte(&FONT3X5_DIGITS[idx][c]);
      for (int r = 0; r < 5; r++) {
        if (bits & (1 << r)) pset(x0 + c, y0 + r, col);
      }
    }
  } else if (ch == 'C' || ch == 'c') {
    const uint8_t b[3] = {0x1F, 0x11, 0x11};
    for (int c = 0; c < 3; c++)
      for (int r = 0; r < 5; r++)
        if (b[c] & (1 << r)) pset(x0 + c, y0 + r, col);
  } else if (ch == '%') {
    const uint8_t b[3] = {0x19, 0x04, 0x13};
    for (int c = 0; c < 3; c++)
      for (int r = 0; r < 5; r++)
        if (b[c] & (1 << r)) pset(x0 + c, y0 + r, col);
  } else if (ch == 'd') { // tiny degree symbol (2x2 ring)
    pset(x0, y0, col); pset(x0 + 1, y0, col);
    pset(x0, y0 + 1, col); pset(x0 + 1, y0 + 1, col);
  } else if (ch == '-') {
    pset(x0, y0 + 2, col); pset(x0 + 1, y0 + 2, col); pset(x0 + 2, y0 + 2, col);
  } else if (ch == ':') {
    pset(x0, y0 + 1, col); pset(x0, y0 + 3, col);
  }
}

inline int char3x5Width(char ch) {
  if (ch == 'd') return 2;
  if (ch == ':') return 1;
  if (ch == ' ') return 2;
  return 3;
}

inline int str3x5Width(const char *s) {
  int w = 0;
  for (int i = 0; s[i]; i++) {
    w += char3x5Width(s[i]);
    if (s[i + 1]) w += 1;
  }
  return w;
}

inline void drawStr3x5(int x0, int y0, const char *s, CRGB col) {
  int x = x0;
  for (int i = 0; s[i]; i++) {
    drawChar3x5(x, y0, s[i], col);
    x += char3x5Width(s[i]) + 1;
  }
}

inline void drawStr3x5Centered(int y0, const char *s, CRGB col) {
  int w = str3x5Width(s);
  int x0 = (MATRIX_W - w) / 2;
  drawStr3x5(x0, y0, s, col);
}

// ===================== HUMAN-EYE PERCEPTUAL GAMMA LUTs =====================
// Precomputed once in RAM for zero-cost per-pixel lookup in syncFbToLeds()
// Precomputed lookup tables for butter-smooth Classic ESP32 rendering (zero per-pixel hypotf/switch)
static uint8_t gammaLut[3][256]; // [0]=g2.2 Natural, [1]=g2.0 Vivid, [2]=g2.6 Night
static bool    gammaReady = false;
static uint8_t physMap[MATRIX_H][MATRIX_W];
static uint8_t physMapKey = 0xFF;
static float   distCenter[MATRIX_H][MATRIX_W];
static bool    distReady = false;

inline void initDistLut() {
  for (int y = 0; y < MATRIX_H; y++) {
    for (int x = 0; x < MATRIX_W; x++) {
      distCenter[y][x] = hypotf(x - 7.5f, y - 7.5f);
    }
  }
  distReady = true;
}

inline void ensurePhysMap() {
  uint8_t key = (uint8_t)((matCfg.rotation & 3) | (matCfg.flipX ? 4 : 0) |
                          (matCfg.flipY ? 8 : 0) | (matCfg.serpentine ? 16 : 0));
  if (key == physMapKey) return;
  physMapKey = key;
  for (int y = 0; y < MATRIX_H; y++) {
    for (int x = 0; x < MATRIX_W; x++) {
      physMap[y][x] = (uint8_t)xyToPhysical(x, y);
    }
  }
}

inline void initGammaLuts() {
  const float gammas[3] = { 2.2f, 2.0f, 2.6f };
  for (int p = 0; p < 3; p++) {
    gammaLut[p][0] = 0;
    for (int i = 1; i < 256; i++) {
      float v = powf((float)i / 255.0f, gammas[p]) * 255.0f;
      int iv = (int)lroundf(v);
      // Gentle toe-lift so subtle details (e.g. Tetris ghost, Pong net) never crush to pure black
      if (iv < 1 && i >= 6) iv = 1;
      gammaLut[p][i] = (uint8_t)constrain(iv, 0, 255);
    }
  }
  gammaReady = true;
  if (!distReady) initDistLut();
  ensurePhysMap();
}

inline CRGB applyEyeCalibration(CRGB c) {
  if (!gammaReady) initGammaLuts();
  uint8_t r = c.r, g = c.g, b = c.b;

  // 1. Perceptual Gamma (human eye logarithmic brightness response)
  if (matCfg.colorProfile < 3) {
    const uint8_t *lut = gammaLut[matCfg.colorProfile];
    r = lut[r];
    g = lut[g];
    b = lut[b];
  }

  // 2. Warmth / Color Temperature balance (reduces WS2812B harsh blue-green eye strain)
  if (matCfg.warmth == 1) {
    // Soft Warm (~4200K)
    g = scale8(g, 226);
    b = scale8(b, 185);
  } else if (matCfg.warmth == 2) {
    // Cozy Night (~2900K)
    g = scale8(g, 192);
    b = scale8(b, 128);
  }
  return CRGB(r, g, b);
}

// Copy logical fb[16][16] into physical leds[256] using cached physMap + gamma LUTs
// (fb stays linear/sRGB for the browser mirror canvas so colors stay accurate on both!)
inline void syncFbToLeds() {
  ensurePhysMap();
  if (!gammaReady) initGammaLuts();
  const uint8_t *lut = (matCfg.colorProfile < 3) ? gammaLut[matCfg.colorProfile] : nullptr;
  const uint8_t wG = (matCfg.warmth == 1) ? 226 : (matCfg.warmth == 2 ? 192 : 255);
  const uint8_t wB = (matCfg.warmth == 1) ? 185 : (matCfg.warmth == 2 ? 128 : 255);
  for (int y = 0; y < MATRIX_H; y++) {
    for (int x = 0; x < MATRIX_W; x++) {
      CRGB c = fb[y][x];
      if (lut) { c.r = lut[c.r]; c.g = lut[c.g]; c.b = lut[c.b]; }
      if (wG != 255) { c.g = scale8(c.g, wG); c.b = scale8(c.b, wB); }
      leds[physMap[y][x]] = c;
    }
  }
}
