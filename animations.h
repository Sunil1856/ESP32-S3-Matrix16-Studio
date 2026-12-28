#pragma once
#include "matrix_gfx.h"

enum AnimId : uint8_t {
  ANIM_PLASMA    = 0,
  ANIM_FIRE      = 1,
  ANIM_MATRIX    = 2,
  ANIM_AURORA    = 3,
  ANIM_DRIZZLE   = 4,
  ANIM_BREATHE   = 5,
  ANIM_STARFIELD = 6,
  ANIM_FIREFLIES = 7,
  ANIM_KALEIDO   = 8,
  ANIM_RAINBOW   = 9,
  ANIM_HEART     = 10,
  ANIM_EYES      = 11,
  ANIM_FIREWORKS = 12,
  ANIM_DVD       = 13,
  ANIM_OCEAN     = 14,
  ANIM_DROP_GOLD = 15,
  ANIM_DROP_ZEN  = 16,
  ANIM_COUNT     = 17
};

enum PaletteId : uint8_t {
  PAL_RAINBOW = 0,
  PAL_OCEAN   = 1,
  PAL_LAVA    = 2,
  PAL_FOREST  = 3,
  PAL_CYBER   = 4,
  PAL_SUNSET  = 5,
  PAL_COUNT   = 6
};

// Custom Sunset & Cyber palettes
DEFINE_GRADIENT_PALETTE( Sunset_gp ) {
  0,   255,  30,  60,
  85,  255, 115,  15,
  170, 175,  35, 190,
  255,  35,  20, 120
};

DEFINE_GRADIENT_PALETTE( Cyber_gp ) {
  0,     0, 240, 255,
  90,   30,  70, 255,
  175, 255,   0, 180,
  255,   0, 240, 255
};

inline CRGBPalette16 getSelectedPalette(uint8_t palId) {
  switch (palId) {
    case PAL_OCEAN:  return OceanColors_p;
    case PAL_LAVA:   return LavaColors_p;
    case PAL_FOREST: return ForestColors_p;
    case PAL_CYBER:  return CRGBPalette16(Cyber_gp);
    case PAL_SUNSET: return CRGBPalette16(Sunset_gp);
    case PAL_RAINBOW:
    default:         return RainbowColors_p;
  }
}

// ---------- Animation internal state ----------
static uint8_t  heatGrid[MATRIX_W][MATRIX_H];
static int8_t   rainY[MATRIX_W];
static uint8_t  rainSpeed[MATRIX_W];
static uint8_t  rainTick[MATRIX_W];
static uint8_t  drizzleX[10], drizzleY[10], drizzleLife[10];
static float    starAngle[18], starDist[18], starSpd[18];
static float    ffX[14], ffY[14], ffVx[14], ffVy[14];
static uint8_t  ffPhase[14];
static bool     animInited = false;

inline void initAnimations() {
  for (int x = 0; x < MATRIX_W; x++) {
    rainY[x]     = -(int8_t)random(0, 16);
    rainSpeed[x] = (uint8_t)random(1, 4);
    rainTick[x]  = 0;
    for (int y = 0; y < MATRIX_H; y++) heatGrid[x][y] = 0;
  }
  for (int i = 0; i < 10; i++) {
    drizzleX[i]    = random(0, MATRIX_W);
    drizzleY[i]    = random(0, MATRIX_H);
    drizzleLife[i] = random(1, 16);
  }
  for (int i = 0; i < 18; i++) {
    starAngle[i] = random(0, 628) / 100.0f;
    starDist[i]  = random(5, 95) / 10.0f;
    starSpd[i]   = 0.14f + (random(0, 22) / 100.0f);
  }
  for (int i = 0; i < 14; i++) {
    ffX[i] = random(0, 160) / 10.0f;
    ffY[i] = random(0, 160) / 10.0f;
    ffVx[i] = (random(-12, 13)) / 100.0f;
    ffVy[i] = (random(-12, 13)) / 100.0f;
    ffPhase[i] = random(0, 255);
  }
  animInited = true;
}

inline void renderAnimation(uint8_t animId, uint8_t palId, uint8_t speed) {
  if (!animInited) initAnimations();
  static uint32_t lastAnimMs = 0;
  static uint32_t tAcc = 0;
  uint32_t now = millis();
  uint32_t dt = (lastAnimMs == 0) ? 20 : min((uint32_t)80, now - lastAnimMs);
  lastAnimMs = now;

  // speed: 10..100 -> scale factor 0.25 .. 2.5
  tAcc += (dt * max((uint8_t)10, speed)) / 40;
  CRGBPalette16 pal = getSelectedPalette(palId);

  switch (animId) {
    case ANIM_PLASMA: {
      uint16_t t = tAcc * 2;
      for (int y = 0; y < MATRIX_H; y++) {
        for (int x = 0; x < MATRIX_W; x++) {
          uint8_t n = inoise8(x * 36 + t, y * 36 + (t >> 1), t >> 2);
          uint8_t idx = n + sin8(x * 18 + (t >> 2)) / 2;
          fb[y][x] = ColorFromPalette(pal, idx, 255, LINEARBLEND);
        }
      }
      break;
    }

    case ANIM_FIRE: {
      static uint32_t lastFire = 0;
      uint16_t stepMs = map(constrain(speed, 10, 100), 10, 100, 75, 20);
      if (now - lastFire >= stepMs) {
        lastFire = now;
        for (int x = 0; x < MATRIX_W; x++) {
          for (int y = 0; y < MATRIX_H; y++) {
            heatGrid[x][y] = qsub8(heatGrid[x][y], random8(0, 26));
          }
          for (int y = 0; y < MATRIX_H - 1; y++) {
            int xl = (x > 0) ? x - 1 : x;
            int xr = (x < MATRIX_W - 1) ? x + 1 : x;
            uint16_t avg = (uint16_t)heatGrid[x][y + 1] * 2 + heatGrid[xl][y + 1] + heatGrid[xr][y + 1];
            heatGrid[x][y] = avg >> 2;
          }
          if (random8() < 155) {
            heatGrid[x][MATRIX_H - 1] = qadd8(heatGrid[x][MATRIX_H - 1], random8(140, 255));
          }
        }
      }
      for (int y = 0; y < MATRIX_H; y++) {
        for (int x = 0; x < MATRIX_W; x++) {
          uint8_t h = scale8(heatGrid[x][y], 195);
          fb[y][x] = HeatColor(h);
        }
      }
      break;
    }

    case ANIM_MATRIX: {
      static uint32_t lastMat = 0;
      uint16_t stepMs = map(constrain(speed, 10, 100), 10, 100, 95, 24);
      if (now - lastMat >= stepMs) {
        lastMat = now;
        fadeFb(58);
        for (int x = 0; x < MATRIX_W; x++) {
          rainTick[x]++;
          if (rainTick[x] >= rainSpeed[x]) {
            rainTick[x] = 0;
            if (rainY[x] >= 0 && rainY[x] < MATRIX_H) {
              // Fade previous head to emerald green
              fb[rainY[x]][x] = CRGB(0, 220, 65);
            }
            rainY[x]++;
            if (rainY[x] >= 0 && rainY[x] < MATRIX_H) {
              fb[rainY[x]][x] = CRGB(190, 255, 210); // Bright white-green head
            }
            if (rainY[x] > MATRIX_H + (int8_t)random(2, 10)) {
              rainY[x]     = -(int8_t)random(0, 8);
              rainSpeed[x] = (uint8_t)random(1, 4);
            }
          }
        }
      }
      break;
    }

    case ANIM_AURORA: {
      uint16_t t = tAcc;
      for (int y = 0; y < MATRIX_H; y++) {
        for (int x = 0; x < MATRIX_W; x++) {
          uint8_t wave = sin8(x * 22 + t) + sin8(y * 14 - (t >> 1));
          uint8_t n = inoise8(x * 28 + (t >> 1), y * 20, t >> 2);
          uint8_t hue = 96 + ((n + wave) >> 2); // emerald -> teal -> violet range
          uint8_t val = qsub8(255, abs(y - 7) * 18);
          val = scale8(val, 140 + (n >> 1));
          fb[y][x] = CHSV(hue, 220, val);
        }
      }
      break;
    }

    case ANIM_DRIZZLE: {
      static uint32_t lastDz = 0;
      uint16_t stepMs = map(constrain(speed, 10, 100), 10, 100, 90, 22);
      if (now - lastDz >= stepMs) {
        lastDz = now;
        fadeFb(68);
        for (int i = 0; i < 10; i++) {
          CRGB c = (i & 1) ? CRGB(0, 230, 255) : CRGB(255, 25, 195);
          pset(drizzleX[i], drizzleY[i], c);
          drizzleY[i]++;
          if (drizzleY[i] >= MATRIX_H) {
            // Tiny bottom splash
            padd(drizzleX[i] - 1, MATRIX_H - 1, CRGB(50, 90, 110));
            padd(drizzleX[i] + 1, MATRIX_H - 1, CRGB(50, 90, 110));
            drizzleX[i] = random(0, MATRIX_W);
            drizzleY[i] = 0;
          }
        }
      }
      break;
    }

    case ANIM_BREATHE: {
      uint8_t b = sin8((tAcc >> 1) & 0xFF);
      uint8_t bri = map(b, 0, 255, 50, 255);
      for (int y = 0; y < MATRIX_H; y++) {
        uint8_t idx = (y * 14) + ((tAcc >> 3) & 0xFF);
        CRGB rowC = ColorFromPalette(pal, idx, bri, LINEARBLEND);
        for (int x = 0; x < MATRIX_W; x++) fb[y][x] = rowC;
      }
      break;
    }

    case ANIM_STARFIELD: {
      static uint32_t lastSf = 0;
      if (now - lastSf >= 28) {
        lastSf = now;
        fadeFb(72);
        float mult = 0.5f + (speed / 55.0f);
        for (int i = 0; i < 18; i++) {
          starDist[i] += starSpd[i] * mult * (1.0f + starDist[i] * 0.14f);
          int sx = (int)lroundf(7.5f + cosf(starAngle[i]) * starDist[i]);
          int sy = (int)lroundf(7.5f + sinf(starAngle[i]) * starDist[i]);
          if (sx < 0 || sx >= MATRIX_W || sy < 0 || sy >= MATRIX_H) {
            starAngle[i] = random(0, 628) / 100.0f;
            starDist[i]  = 0.6f;
            starSpd[i]   = 0.12f + (random(0, 22) / 100.0f);
          } else {
            uint8_t bright = (uint8_t)constrain((int)(starDist[i] * 28.0f), 60, 255);
            CRGB col = ColorFromPalette(pal, (uint8_t)(i * 14 + (tAcc >> 2)), bright, LINEARBLEND);
            pset(sx, sy, col);
          }
        }
      }
      break;
    }

    case ANIM_FIREFLIES: {
      static uint32_t lastFf = 0;
      if (now - lastFf >= 28) {
        lastFf = now;
        clearFb(CRGB(2, 6, 18)); // Deep twilight sky
        float mult = 0.5f + (speed / 60.0f);
        for (int i = 0; i < 14; i++) {
          ffX[i] += ffVx[i] * mult;
          ffY[i] += ffVy[i] * mult;
          if (ffX[i] < 0 || ffX[i] > 15.0f) ffVx[i] = -ffVx[i];
          if (ffY[i] < 0 || ffY[i] > 15.0f) ffVy[i] = -ffVy[i];
          ffX[i] = constrain(ffX[i], 0.0f, 15.0f);
          ffY[i] = constrain(ffY[i], 0.0f, 15.0f);
          if (random8() < 12) {
            ffVx[i] = (random(-12, 13)) / 100.0f;
            ffVy[i] = (random(-12, 13)) / 100.0f;
          }
          ffPhase[i] += (uint8_t)max(2, speed / 15);
          uint8_t glow = sin8(ffPhase[i]);
          CRGB c = (i % 3 == 0) ? CRGB(180, 255, 60) : CRGB(255, 200, 45);
          c.nscale8_video(glow);
          padd((int)lroundf(ffX[i]), (int)lroundf(ffY[i]), c);
        }
      }
      break;
    }

    case ANIM_KALEIDO: {
      uint16_t t = tAcc * 2;
      for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
          uint8_t idx = sin8(x * 26 + t) + cos8(y * 26 - (t >> 1)) + inoise8(x * 32, y * 32, t >> 1);
          CRGB c = ColorFromPalette(pal, idx, 255, LINEARBLEND);
          fb[y][x] = c;
          fb[y][15 - x] = c;
          fb[15 - y][x] = c;
          fb[15 - y][15 - x] = c;
        }
      }
      break;
    }

    case ANIM_HEART: {
      // Realistic lub-dub double heartbeat with glowing sparkles
      static const uint16_t HEART_BMP[12] PROGMEM = {
        0x0E1C, 0x1F3E, 0x3FFF, 0x3FFF, 0x3FFF, 0x1FFE,
        0x0FFC, 0x07F8, 0x03F0, 0x01E0, 0x00C0, 0x0000
      };
      uint16_t phase = (uint16_t)((now * max(40, (int)speed + 20) / 70) % 1000);
      float beat = 0.25f;
      if (phase < 130)      beat = 0.25f + 0.75f * sinf(phase / 130.0f * 3.14159f);
      else if (phase > 200 && phase < 310) beat = 0.25f + 0.55f * sinf((phase - 200) / 110.0f * 3.14159f);
      else beat = 0.22f + 0.08f * sinf(phase * 0.00628f);

      clearFb(CRGB((uint8_t)(16 * beat), 0, (uint8_t)(12 * beat)));
      // Subtle radiating ring on peak beat
      if (beat > 0.65f) {
        CRGB spark = CRGB(255, 80, 140);
        spark.nscale8_video((uint8_t)(beat * 180));
        pset((now / 110) % 16, 0, spark);
        pset(15 - ((now / 130) % 16), 15, spark);
        pset(0, (now / 140) % 16, spark);
        pset(15, 15 - ((now / 120) % 16), spark);
      }
      CRGB hCol = CRGB(255, 16, 52);
      hCol.nscale8_video((uint8_t)constrain((int)(beat * 255), 75, 255));
      CRGB shine = CRGB(255, 165, 185);
      shine.nscale8_video((uint8_t)constrain((int)(beat * 255), 90, 255));
      for (int r = 0; r < 12; r++) {
        uint16_t rowBits = pgm_read_word(&HEART_BMP[r]);
        for (int c = 0; c < 14; c++) {
          if (rowBits & (1 << (13 - c))) {
            int px = c + 1, py = r + 2;
            bool isGloss = (r >= 2 && r <= 4 && c >= 3 && c <= 4);
            pset(px, py, isGloss ? shine : hCol);
          }
        }
      }
      break;
    }

    case ANIM_EYES: {
      // Cute animated blinking robot eyes looking around
      static uint32_t nextBlink = 0, blinkStart = 0, nextLook = 0;
      static int8_t lookX = 0, lookY = 0;
      static bool blinking = false;
      if (now >= nextBlink && !blinking) {
        blinking = true;
        blinkStart = now;
        nextBlink = now + random(2000, 4800);
      }
      if (now >= nextLook) {
        nextLook = now + random(1400, 3200);
        lookX = (int8_t)random(-1, 2);
        lookY = (int8_t)random(-1, 2);
      }
      float openF = 1.0f;
      if (blinking) {
        uint32_t e = now - blinkStart;
        if (e < 110) openF = 1.0f - (e / 110.0f);
        else if (e < 220) openF = (e - 110) / 110.0f;
        else { blinking = false; openF = 1.0f; }
      }
      clearFb(CRGB(2, 4, 10));
      CRGB eyeCol = ColorFromPalette(pal, (uint8_t)((tAcc >> 4) & 0xFF), 255, LINEARBLEND);
      int halfH = max(0, (int)lroundf(3.0f * openF));
      int cy = 7 + lookY;
      for (int side = 0; side < 2; side++) {
        int ex0 = (side == 0 ? 2 : 9) + lookX;
        if (halfH == 0) {
          for (int dx = 0; dx < 5; dx++) pset(ex0 + dx, cy, eyeCol);
        } else {
          for (int dy = -halfH; dy <= halfH; dy++) {
            for (int dx = 0; dx < 5; dx++) {
              // Rounded corners
              if ((dy == -halfH || dy == halfH) && (dx == 0 || dx == 4)) continue;
              pset(ex0 + dx, cy + dy, eyeCol);
            }
          }
          // Cute specular highlight
          if (halfH >= 2) pset(ex0 + 1, cy - 1, CRGB(220, 250, 255));
        }
      }
      break;
    }

    case ANIM_FIREWORKS: {
      // Launching rockets + radial Diwali bursts
      static float rkX = 8, rkY = 15, rkVy = -0.55f;
      static bool rkBurst = false;
      static uint8_t rkHue = 0;
      struct Spark { float x, y, vx, vy; uint8_t life; };
      static Spark sp[24];
      static uint32_t lastFw = 0;
      if (now - lastFw >= 28) {
        lastFw = now;
        fadeFb(56);
        if (!rkBurst) {
          pset((int)lroundf(rkX), (int)lroundf(rkY), CRGB(255, 220, 150));
          rkY += rkVy;
          rkVy += 0.025f;
          if (rkVy >= -0.05f || rkY <= 4.0f) {
            rkBurst = true;
            rkHue = random8();
            for (int i = 0; i < 24; i++) {
              float ang = (i / 24.0f) * 6.28318f + (random(-10, 10) / 100.0f);
              float v = 0.25f + (random(0, 28) / 100.0f);
              sp[i] = {rkX, rkY, cosf(ang) * v, sinf(ang) * v, (uint8_t)random(16, 28)};
            }
          }
        } else {
          bool alive = false;
          for (int i = 0; i < 24; i++) {
            if (sp[i].life == 0) continue;
            alive = true;
            sp[i].x += sp[i].vx;
            sp[i].y += sp[i].vy;
            sp[i].vy += 0.018f;
            sp[i].vx *= 0.96f;
            sp[i].life--;
            CRGB sc = CHSV(rkHue + (i * 4), 235, min(255, sp[i].life * 14));
            padd((int)lroundf(sp[i].x), (int)lroundf(sp[i].y), sc);
          }
          if (!alive) {
            rkBurst = false;
            rkX = random(3, 13);
            rkY = 15.0f;
            rkVy = -(0.45f + random(0, 18) / 100.0f);
          }
        }
      }
      break;
    }

    case ANIM_DVD: {
      static float bx = 3, by = 5, bvx = 0.14f, bvy = 0.11f;
      static uint8_t bHue = 135;
      static uint32_t lastDvd = 0;
      if (now - lastDvd >= 24) {
        lastDvd = now;
        fadeFb(62);
        float mul = 0.6f + (speed / 55.0f);
        bx += bvx * mul;
        by += bvy * mul;
        bool bounced = false;
        if (bx <= 0) { bx = 0; bvx = fabsf(bvx); bounced = true; }
        if (bx >= 12) { bx = 12; bvx = -fabsf(bvx); bounced = true; }
        if (by <= 0) { by = 0; bvy = fabsf(bvy); bounced = true; }
        if (by >= 12) { by = 12; bvy = -fabsf(bvy); bounced = true; }
        if (bounced) bHue += 47;
        CRGB c = CHSV(bHue, 245, 255);
        int ix = (int)lroundf(bx), iy = (int)lroundf(by);
        fillRectFb(ix, iy, 4, 4, c);
        pset(ix + 1, iy + 1, CRGB::White);
        pset(ix + 2, iy + 2, CRGB::White);
      }
      break;
    }

    case ANIM_OCEAN: {
      uint16_t t = tAcc;
      for (int y = 0; y < MATRIX_H; y++) {
        for (int x = 0; x < MATRIX_W; x++) {
          float w1 = sinf((x * 0.45f) + (t * 0.025f)) * 2.2f + 6.5f;
          float w2 = sinf((x * 0.35f) - (t * 0.018f)) * 1.8f + 10.5f;
          if (y < w1 - 1.0f) {
            fb[y][x] = CRGB(2, 10, 28); // night sky
          } else if (y < w1 + 0.8f) {
            fb[y][x] = CRGB(140, 245, 255); // wave crest foam
          } else if (y < w2) {
            fb[y][x] = CRGB(0, 125, 195);
          } else {
            fb[y][x] = CRGB(0, 48, 125);
          }
        }
      }
      break;
    }

    case ANIM_DROP_GOLD:
    case ANIM_DROP_ZEN: {
      // Calm auto-pulsing circular water drop ripple (4D Sunset Gold / 4A Ocean Zen)
      bool gold = (animId == ANIM_DROP_GOLD);
      uint32_t period = (uint32_t)map(constrain(speed, 10, 100), 10, 100, 3200, 650);
      uint32_t cyc = now % period;
      clearFb(gold ? CRGB(10, 3, 18) : CRGB(2, 6, 20));

      // Soft breathing center core
      if (!distReady) initDistLut();
      uint32_t coreWin = period / 9;
      if (cyc < coreWin) {
        float gl = sinf((cyc / (float)coreWin) * 3.14159f);
        CRGB c = gold
          ? CRGB((uint8_t)(gl * 255), (uint8_t)(gl * 185), (uint8_t)(gl * 75))
          : CRGB((uint8_t)(gl * 170), (uint8_t)(gl * 235), 255);
        for (int y = 6; y <= 9; y++) {
          for (int x = 6; x <= 9; x++) {
            if (distCenter[y][x] < 1.6f) padd(x, y, c);
          }
        }
      }
      // Two trailing expanding circular ripple rings (LUT dist + hoisted ring color!)
      float ringLife = period * 0.78f;
      for (int k = 0; k < 2; k++) {
        float age = (float)cyc - (k * period * 0.19f);
        if (age < 0.0f || age > ringLife) continue;
        float p = age / ringLife;
        float rr = 0.4f + p * 10.6f;
        float a = (1.0f - p) * (1.0f - p * 0.2f);
        uint8_t rC, gC, bC;
        if (gold) {
          rC = (uint8_t)constrain((int)(a * 255.0f * (1.0f - p * 0.28f)), 0, 255);
          gC = (uint8_t)constrain((int)(a * 210.0f * max(0.0f, 1.0f - p * 1.45f)), 0, 255);
          bC = (uint8_t)constrain((int)(a * (40.0f + 215.0f * p)), 0, 255);
        } else {
          rC = (uint8_t)constrain((int)(a * 100.0f * (1.0f - p * 0.35f)), 0, 255);
          gC = (uint8_t)constrain((int)(a * 225.0f), 0, 255);
          bC = (uint8_t)constrain((int)(a * 255.0f), 0, 255);
        }
        for (int y = 0; y < MATRIX_H; y++) {
          for (int x = 0; x < MATRIX_W; x++) {
            float diff = fabsf(distCenter[y][x] - rr);
            if (diff >= 0.98f) continue;
            uint8_t w = (uint8_t)((1.0f - diff * 1.0204f) * 255.0f);
            padd(x, y, CRGB(scale8(rC, w), scale8(gC, w), scale8(bC, w)));
          }
        }
      }
      break;
    }

    case ANIM_RAINBOW:
    default: {
      uint8_t baseHue = (tAcc >> 1) & 0xFF;
      for (int y = 0; y < MATRIX_H; y++) {
        for (int x = 0; x < MATRIX_W; x++) {
          fb[y][x] = CHSV(baseHue + x * 9 + y * 9, 245, 255);
        }
      }
      break;
    }
  }
}

// ===================== LIVE MUSIC VISUALIZER =====================
inline void renderMusicViz(uint8_t style, const uint8_t bins[16], const uint8_t peaks[16], uint8_t bass, bool active) {
  if (!active) {
    // Calm idle soundwave breathing line while waiting for audio
    clearFb(CRGB(2, 4, 12));
    uint32_t t = millis();
    for (int x = 0; x < MATRIX_W; x++) {
      int y = 7 + (int)lroundf(sinf(x * 0.55f + t * 0.005f) * 2.2f);
      pset(x, y, CHSV(140 + x * 6, 220, 175));
      pset(x, y + 1, CHSV(140 + x * 6, 240, 75));
    }
    return;
  }

  switch (style) {
    case 1: { // Center Mirror Neon Wave
      fadeFb(70);
      for (int x = 0; x < 16; x++) {
        int h = (bins[x] * 8) / 255;
        CRGB col = CHSV(128 + x * 8 + (bass >> 2), 245, 255);
        for (int d = 0; d <= h; d++) {
          CRGB c = col;
          if (d == h) c = CRGB(255, 255, 255);
          pset(x, 7 - d, c);
          pset(x, 8 + d, c);
        }
      }
      break;
    }

    case 2: { // Bass Beat Radial Pulse (precomputed distCenter LUT)
      if (!distReady) initDistLut();
      clearFb(CRGB(3, 2, 10));
      float rMax = 1.2f + (bass / 255.0f) * 9.5f;
      float invR = 1.0f / max(1.0f, rMax);
      uint8_t hueBase = (uint8_t)((millis() / 22) & 0xFF);
      for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
          float d = distCenter[y][x];
          if (d <= rMax) {
            uint8_t val = (uint8_t)constrain((int)(255 - (d * invR) * 120), 40, 255);
            fb[y][x] = CHSV(hueBase + (uint8_t)(d * 20), 240, val);
          } else if (d <= rMax + 1.1f) {
            fb[y][x] = CRGB(255, 255, 255);
          }
        }
      }
      break;
    }

    case 3: { // Fire EQ Bars
      fadeFb(60);
      for (int x = 0; x < 16; x++) {
        int h = (bins[x] * 16) / 255;
        for (int i = 0; i < h; i++) {
          uint8_t heat = (uint8_t)constrain(60 + i * 14, 0, 255);
          pset(x, 15 - i, HeatColor(heat));
        }
        int py = 15 - (peaks[x] * 15) / 255;
        pset(x, py, CRGB(255, 240, 180));
      }
      break;
    }

    case 4:
    case 5: { // Voice / Music Ripple Drop (4 = 4D Sunset Gold, 5 = 4A Ocean Zen)
      bool gold = (style == 4);
      struct VoiceRipple { uint32_t bornMs; float pow; bool used; };
      static VoiceRipple vr[7];
      static uint8_t prevBass = 0;
      static uint32_t lastSpawn = 0;
      static uint32_t lastDrawT = 0;
      uint32_t now = millis();
      (void)lastDrawT; lastDrawT = now;

      // Energy metric combines bass + full spectrum peak
      uint16_t sumAll = 0;
      for (int i = 0; i < 16; i++) sumAll += bins[i];
      uint8_t energy = (uint8_t)max((int)bass, (int)(sumAll / 12));
      float lvl = energy / 255.0f;

      // Detect syllable / beat onset and spawn a new expanding drop ring
      bool onset = (energy > 42 && (energy > prevBass + 14 || (now - lastSpawn > 420 && energy > 80)));
      if (onset && (now - lastSpawn > 210)) {
        lastSpawn = now;
        int slot = 0;
        uint32_t oldest = vr[0].bornMs;
        for (int i = 0; i < 7; i++) {
          if (!vr[i].used) { slot = i; break; }
          if (vr[i].bornMs < oldest) { oldest = vr[i].bornMs; slot = i; }
        }
        vr[slot] = { now, constrain(0.45f + lvl * 0.55f, 0.45f, 1.0f), true };
      }
      prevBass = energy;

      clearFb(gold ? CRGB(10, 3, 18) : CRGB(2, 6, 20));
      // Soft breathing center core that brightens with voice level
      float breath = 0.20f + 0.12f * sinf(now * 0.004f) + 0.68f * lvl;
      for (int y = 7; y <= 8; y++) {
        for (int x = 7; x <= 8; x++) {
          CRGB c = gold
            ? CRGB((uint8_t)(breath * 255), (uint8_t)(breath * 185), (uint8_t)(breath * 75))
            : CRGB((uint8_t)(breath * 165), (uint8_t)(breath * 235), 255);
          padd(x, y, c);
        }
      }

      // Draw active expanding circular ripples (LUT dist + hoisted ring color!)
      if (!distReady) initDistLut();
      const float maxAge = 1250.0f;
      for (int i = 0; i < 7; i++) {
        if (!vr[i].used) continue;
        float age = (float)(now - vr[i].bornMs);
        if (age >= maxAge) { vr[i].used = false; continue; }
        float p = age / maxAge;
        float rr = 0.4f + p * 10.6f;
        float a = (1.0f - p) * (1.0f - p * 0.18f) * (0.45f + 0.55f * vr[i].pow);
        uint8_t rC, gC, bC;
        if (gold) {
          rC = (uint8_t)constrain((int)(a * 255.0f * (1.0f - p * 0.28f)), 0, 255);
          gC = (uint8_t)constrain((int)(a * 210.0f * max(0.0f, 1.0f - p * 1.45f)), 0, 255);
          bC = (uint8_t)constrain((int)(a * (40.0f + 215.0f * p)), 0, 255);
        } else {
          rC = (uint8_t)constrain((int)(a * 95.0f * (1.0f - p * 0.4f)), 0, 255);
          gC = (uint8_t)constrain((int)(a * 225.0f), 0, 255);
          bC = (uint8_t)constrain((int)(a * 255.0f), 0, 255);
        }
        for (int y = 0; y < MATRIX_H; y++) {
          for (int x = 0; x < MATRIX_W; x++) {
            float diff = fabsf(distCenter[y][x] - rr);
            if (diff >= 0.95f) continue;
            uint8_t w = (uint8_t)((1.0f - diff * 1.0526f) * 255.0f);
            padd(x, y, CRGB(scale8(rC, w), scale8(gC, w), scale8(bC, w)));
          }
        }
      }
      break;
    }

    case 0:
    default: { // Classic 16-Band Spectrum Bars + White Peak Hold
      clearFb(CRGB(2, 3, 8));
      for (int x = 0; x < 16; x++) {
        int h = (bins[x] * 16) / 255;
        for (int i = 0; i < h; i++) {
          // Green/Cyan low -> Yellow mid -> Red high
          uint8_t hue = (i < 6) ? (128 - i * 8) : (i < 11 ? (80 - (i - 6) * 10) : max(0, 28 - (i - 11) * 7));
          pset(x, 15 - i, CHSV(hue, 245, 255));
        }
        int py = 15 - (peaks[x] * 15) / 255;
        if (peaks[x] > 8) pset(x, py, CRGB::White);
      }
      break;
    }
  }
}

// ===================== CLOCK + ROOM DHT11 INFO DISPLAY =====================
inline CRGB tempToColor(int tempC) {
  if (tempC < 18) return CRGB(0, 210, 255);   // cool cyan
  if (tempC < 24) return CRGB(60, 255, 175);  // fresh mint
  if (tempC < 29) return CRGB(255, 215, 70);  // warm gold
  if (tempC < 34) return CRGB(255, 120, 25);  // hot orange
  return CRGB(255, 35, 50);                   // very hot red
}

inline void renderClockFace(int hour, int minute, int second, bool clock24h, CRGB colMain) {
  clearFb(CRGB(2, 4, 12));
  int dispH = hour;
  bool isPm = (hour >= 12);
  if (!clock24h) {
    dispH = hour % 12;
    if (dispH == 0) dispH = 12;
  }
  char hBuf[4], mBuf[4];
  snprintf(hBuf, sizeof(hBuf), "%02d", dispH);
  snprintf(mBuf, sizeof(mBuf), "%02d", minute);

  // Stacked crisp 3x5 digits centered: HH top, MM bottom
  drawStr3x5Centered(1, hBuf, colMain);
  drawStr3x5Centered(8, mBuf, CRGB(235, 245, 255));

  // Pulsing second dots between HH & MM
  if ((second & 1) == 0) {
    pset(7, 6, CRGB(255, 190, 40));
    pset(8, 6, CRGB(255, 190, 40));
  }
  // Tiny AM/PM indicator dot top-right in 12H mode
  if (!clock24h) {
    pset(15, 0, isPm ? CRGB(255, 90, 40) : CRGB(0, 200, 255));
  }
  // 60-second progress bar along bottom row (y=15)
  int secPx = (second * 16) / 60;
  for (int x = 0; x < secPx; x++) {
    pset(x, 15, CHSV(130 + x * 6, 230, 210));
  }
}

inline void renderTempFace(int tempC, bool ok) {
  clearFb(CRGB(3, 4, 10));
  if (!ok) {
    drawStr3x5Centered(5, "--", CRGB(140, 140, 160));
    pset(7, 13, CRGB::Red); pset(8, 13, CRGB::Red);
    return;
  }
  CRGB tc = tempToColor(tempC);
  char buf[8];
  snprintf(buf, sizeof(buf), "%ddC", tempC);
  // Thermometer tiny accent bar at top
  int barW = constrain(map(tempC, 10, 42, 2, 16), 2, 16);
  for (int x = 0; x < barW; x++) pset(x, 1, tempToColor(10 + x * 2));
  // Big value centered
  drawStr3x5Centered(5, buf, tc);
  // Bottom subtle glow line
  for (int x = 2; x < 14; x++) pset(x, 13, CRGB(tc.r / 3, tc.g / 3, tc.b / 3));
}

inline void renderHumFace(int humPct, bool ok) {
  clearFb(CRGB(2, 6, 16));
  if (!ok) {
    drawStr3x5Centered(6, "--%", CRGB(120, 140, 170));
    return;
  }
  // Tiny water droplet icon at top center (y=0..4)
  pset(7, 0, CRGB(120, 235, 255));
  pset(6, 1, CRGB(0, 195, 255)); pset(7, 1, CRGB::White); pset(8, 1, CRGB(0, 195, 255));
  pset(5, 2, CRGB(0, 160, 255)); pset(6, 2, CRGB(0, 210, 255)); pset(7, 2, CRGB(0, 190, 255)); pset(8, 2, CRGB(0, 160, 255));
  pset(6, 3, CRGB(0, 140, 240)); pset(7, 3, CRGB(0, 170, 255)); pset(8, 3, CRGB(0, 140, 240));

  char buf[8];
  snprintf(buf, sizeof(buf), "%d%%", humPct);
  drawStr3x5Centered(6, buf, CRGB(80, 235, 255));

  // Bottom humidity level fill bar
  int w = constrain((humPct * 16) / 100, 1, 16);
  for (int x = 0; x < w; x++) pset(x, 14, CRGB(0, 180, 255));
  for (int x = 0; x < w; x++) pset(x, 15, CRGB(0, 95, 210));
}

inline void renderDualWeatherFace(int tempC, int humPct, bool ok) {
  clearFb(CRGB(2, 4, 12));
  if (!ok) {
    drawStr3x5Centered(2, "--d", CRGB(130, 130, 150));
    drawStr3x5Centered(9, "--%", CRGB(100, 120, 150));
    return;
  }
  char tBuf[8], hBuf[8];
  snprintf(tBuf, sizeof(tBuf), "%ddC", tempC);
  snprintf(hBuf, sizeof(hBuf), "%d%%", humPct);
  drawStr3x5Centered(2, tBuf, tempToColor(tempC));
  drawStr3x5Centered(9, hBuf, CRGB(0, 215, 255));
}

// Retro Pixel Step Breathing Heart (4 crisp sizes: XS -> S -> M -> L -> M -> S)
inline void renderRetroPixelHeart(uint8_t heartSpd) {
  static const uint16_t RETRO_HEART[4][16] PROGMEM = {
    { 0,0,0,0,0, 0x0660,0x0FF0,0x0FF0,0x07E0,0x03C0,0x0180, 0,0,0,0,0 },             // XS
    { 0,0,0,0, 0x0E70,0x1FF8,0x1FF8,0x1FF8,0x0FF0,0x07E0,0x03C0,0x0180, 0,0,0,0 },    // S
    { 0,0, 0x1C38,0x3E7C,0x7FFE,0x7FFE,0x7FFE,0x3FFC,0x1FF8,0x0FF0,0x07E0,0x03C0,0x0180, 0,0,0 }, // M
    { 0, 0x3C3C,0x7E7E,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0x7FFE,0x3FFC,0x1FF8,0x0FF0,0x07E0,0x03C0,0x0180, 0,0 } // L
  };
  static const uint8_t SEQ[8] = { 0, 1, 2, 3, 3, 2, 1, 0 };

  uint8_t spd = constrain(heartSpd, (uint8_t)10, (uint8_t)100);
  float freq = 0.22f + (spd / 100.0f) * 1.45f; // 10 -> ~2.7s/breath, 100 -> ~0.6s/beat
  uint32_t periodMs = max((uint32_t)250, (uint32_t)(1000.0f / freq));
  uint8_t step = (uint8_t)(((millis() % periodMs) * 8UL) / periodMs);
  uint8_t idx = SEQ[step & 7];

  uint8_t wave = (uint8_t)((idx * 255) / 3);
  clearFb(CRGB((uint8_t)(4 + (wave * 14) / 255), 0, (uint8_t)(8 + (wave * 8) / 255)));

  uint8_t bri = (uint8_t)(140 + (wave * 115) / 255); // 0.55 .. 1.0
  CRGB fillCol = CRGB(bri, scale8(18, bri), scale8(52, bri));
  CRGB glossCol = CRGB(255, scale8(180, bri), scale8(200, bri));

  for (int y = 0; y < MATRIX_H; y++) {
    uint16_t rowBits = pgm_read_word(&RETRO_HEART[idx][y]);
    if (rowBits == 0) continue;
    for (int x = 0; x < MATRIX_W; x++) {
      if (rowBits & (1U << (15 - x))) {
        bool gloss = (idx >= 2 && y >= 3 && y <= 5 && x >= 3 && x <= 5);
        fb[y][x] = gloss ? glossCol : fillCol;
      }
    }
  }
}

// ===================== MOOD LIGHT RENDERER =====================
inline void renderMoodLight(uint8_t style, uint32_t hexA, uint32_t hexB) {
  CRGB colA = hexToCrgb(hexA);
  CRGB colB = hexToCrgb(hexB);
  if (style == 0) {
    clearFb(colA);
  } else if (style == 1) {
    for (int y = 0; y < MATRIX_H; y++) {
      uint8_t amt = (uint8_t)((y * 255) / (MATRIX_H - 1));
      CRGB c = blend(colA, colB, amt);
      for (int x = 0; x < MATRIX_W; x++) fb[y][x] = c;
    }
  } else if (style == 2) {
    if (!distReady) initDistLut();
    for (int y = 0; y < MATRIX_H; y++) {
      for (int x = 0; x < MATRIX_W; x++) {
        uint8_t amt = (uint8_t)constrain((int)(distCenter[y][x] * 24.05f), 0, 255);
        fb[y][x] = blend(colA, colB, amt);
      }
    }
  } else {
    // Cozy warm candle flicker
    static uint32_t lastC = 0;
    static uint8_t targetScale = 220;
    if (millis() - lastC > 70) {
      lastC = millis();
      targetScale = random8(145, 255);
    }
    for (int y = 0; y < MATRIX_H; y++) {
      for (int x = 0; x < MATRIX_W; x++) {
        uint8_t n = inoise8(x * 30, y * 30, millis() / 4);
        CRGB c = colA;
        c.nscale8_video(scale8(targetScale, 170 + (n >> 2)));
        fb[y][x] = c;
      }
    }
  }
}

// ===================== BUILT-IN 16x16 PIXEL ART PRESETS =====================
// Compact 16x16 color code strings ('.'=off, R=red, G=green, B=blue, Y=yellow, W=white, C=cyan, P=pink, O=orange, M=magenta)
inline CRGB presetCharColor(char ch) {
  switch (ch) {
    case 'R': return CRGB(255, 28, 45);
    case 'G': return CRGB(0, 230, 80);
    case 'B': return CRGB(30, 120, 255);
    case 'Y': return CRGB(255, 210, 0);
    case 'W': return CRGB(245, 245, 255);
    case 'C': return CRGB(0, 230, 255);
    case 'P': return CRGB(255, 105, 180);
    case 'O': return CRGB(255, 120, 0);
    case 'M': return CRGB(200, 30, 255);
    default:  return CRGB::Black;
  }
}

inline void loadPixelPreset(uint8_t id, CRGB dst[MATRIX_H][MATRIX_W]) {
  static const char* const PRESETS[6][16] = {
    // 0: Heart
    {
      "................",
      "..RRRR....RRRR..",
      ".RRRRRR..RRRRRR.",
      "RRRWWWRRRRRRRRRR",
      "RRWWWRRRRRRRRRRR",
      "RRWRRRRRRRRRRRRR",
      "RRRRRRRRRRRRRRRR",
      ".RRRRRRRRRRRRRR.",
      "..RRRRRRRRRRRR..",
      "...RRRRRRRRRR...",
      "....RRRRRRRR....",
      ".....RRRRRR.....",
      "......RRRR......",
      ".......RR.......",
      "................",
      "................"
    },
    // 1: Smiley
    {
      "....YYYYYYYY....",
      "..YYYYYYYYYYYY..",
      ".YYYYYYYYYYYYYY.",
      ".YYYYYYYYYYYYYY.",
      "YYYY..YYYY..YYYY",
      "YYYY..YYYY..YYYY",
      "YYYYYYYYYYYYYYYY",
      "YYYYYYYYYYYYYYYY",
      "YYYYYYYYYYYYYYYY",
      "YYY.YYYYYYYY.YYY",
      "YYYY.YYYYYY.YYYY",
      ".YYYY......YYYY.",
      ".YYYYYYYYYYYYYY.",
      "..YYYYYYYYYYYY..",
      "....YYYYYYYY....",
      "................"
    },
    // 2: Space Alien
    {
      "....G......G....",
      ".....G....G.....",
      "....GGGGGGGG....",
      "...GGGGGGGGGG...",
      "..GGWWGGGGWWGG..",
      "..GWWBGGGGWWBG..",
      ".GGGGGGGGGGGGGG.",
      ".GGGGGGGGGGGGGG.",
      ".G.GGGGGGGGGG.G.",
      ".G.G........G.G.",
      "...GG..GG..GG...",
      "................",
      "....CC....CC....",
      "...CCCC..CCCC...",
      "................",
      "................"
    },
    // 3: Star
    {
      ".......YY.......",
      "......YYYY......",
      "......YYYY......",
      ".....YYYYYY.....",
      "YYYYYYYYYYYYYYYY",
      ".YYYYYYWWYYYYYY.",
      "..YYYYWWWWYYYY..",
      "...YYYYWWYYYY...",
      "...YYYYYYYYYY...",
      "..YYYYYYYYYYYY..",
      "..YYYY....YYYY..",
      ".YYY........YYY.",
      ".YY..........YY.",
      "................",
      "................",
      "................"
    },
    // 4: Music Note
    {
      "......CCCCCCCC..",
      "......CCCCCCCC..",
      "......CC....CC..",
      "......CC....CC..",
      "......CC....CC..",
      "......CC....CC..",
      "......CC....CC..",
      "....CCCC....CC..",
      "..CCCCCC..CCCC..",
      ".CCCCCCC.CCCCC..",
      ".CCCCCCC.CCCCC..",
      "..CCCCC...CCCC..",
      "................",
      "..MM..CC..MM.C..",
      ".MMMMCCCCMMMMCC.",
      "................"
    },
    // 5: Rocket
    {
      ".......WW.......",
      "......WWWW......",
      ".....WWCCWW.....",
      ".....WCCCCW.....",
      "....WWWWWWWW....",
      "....WWBBBBWW....",
      "....WWBBBBWW....",
      "...RWWWWWWWWR...",
      "..RRWWWWWWWWRR..",
      "..R.WWWWWWWW.R..",
      "....RRRRRRRR....",
      ".....OOYYOO.....",
      ".....OYYYYO.....",
      "......OYYO......",
      ".......OO.......",
      "................"
    }
  };

  uint8_t idx = id % 6;
  for (int y = 0; y < MATRIX_H; y++) {
    for (int x = 0; x < MATRIX_W; x++) {
      dst[y][x] = presetCharColor(PRESETS[idx][y][x]);
    }
  }
}

// Calibration Test Pattern:
// Top-Left = RED, Top-Right = GREEN, Bottom-Left = BLUE, White Arrow pointing UP!
inline void renderCalibrationPattern() {
  clearFb(CRGB(4, 6, 12));
  // Corner markers (2x2)
  fillRectFb(0, 0, 2, 2, CRGB::Red);
  fillRectFb(14, 0, 2, 2, CRGB::Green);
  fillRectFb(0, 14, 2, 2, CRGB::Blue);
  fillRectFb(14, 14, 2, 2, CRGB::Yellow);

  // White Upward Arrow in center
  for (int y = 3; y <= 12; y++) pset(7, y, CRGB::White), pset(8, y, CRGB::White);
  pset(6, 4, CRGB::White); pset(9, 4, CRGB::White);
  pset(5, 5, CRGB::White); pset(10, 5, CRGB::White);
  pset(4, 6, CRGB::White); pset(11, 6, CRGB::White);
}
