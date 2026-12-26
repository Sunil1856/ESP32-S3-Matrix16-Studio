#pragma once
#include "matrix_gfx.h"

enum GameId : uint8_t {
  GAME_SNAKE    = 0,
  GAME_TETRIS   = 1,
  GAME_BREAKOUT = 2,
  GAME_PONG     = 3,
  GAME_SHOOTER  = 4,
  GAME_FLAPPY   = 5,
  GAME_COUNT    = 6
};

enum GameBtn : uint8_t {
  BTN_NONE = 0,
  BTN_UP,
  BTN_DOWN,
  BTN_LEFT,
  BTN_RIGHT,
  BTN_A,       // Action / Rotate / Fire / Flap
  BTN_B,       // Secondary / Hard Drop
  BTN_START,   // Restart / Pause
  BTN_P2_LEFT,
  BTN_P2_RIGHT
};

struct GameStatus {
  uint8_t  currentGame = GAME_SNAKE;
  uint16_t score       = 0;
  uint16_t level       = 1;
  uint16_t highScores[GAME_COUNT] = {0, 0, 0, 0, 0, 0};
  bool     gameOver    = false;
  bool     paused      = false;
  bool     pong2P      = false;
  bool     snakeWrap   = true;
  bool     autoFire    = false;
  bool     dirtyNotify = false; // triggers WS state push on score/gameover change
};

extern GameStatus gStat;

// ---------- Circular Input Queue ----------
static GameBtn btnQ[16];
static uint8_t btnHead = 0, btnTail = 0;

inline void pushGameBtn(GameBtn b) {
  if (b == BTN_NONE) return;
  uint8_t next = (btnHead + 1) & 15;
  if (next != btnTail) {
    btnQ[btnHead] = b;
    btnHead = next;
  }
}

inline GameBtn popGameBtn() {
  if (btnTail == btnHead) return BTN_NONE;
  GameBtn b = btnQ[btnTail];
  btnTail = (btnTail + 1) & 15;
  return b;
}

inline void clearBtnQueue() {
  btnHead = btnTail = 0;
}

inline void updateHighScore() {
  if (gStat.score > gStat.highScores[gStat.currentGame]) {
    gStat.highScores[gStat.currentGame] = gStat.score;
  }
}

// =========================================================================
// 0. SNAKE (16x16)
// =========================================================================
static uint8_t  snkX[NUM_LEDS], snkY[NUM_LEDS];
static uint16_t snkLen = 3;
static int8_t   snkDx = 1, snkDy = 0;
static uint8_t  foodX = 11, foodY = 7;
static uint32_t snkLastTick = 0;

inline void spawnFood() {
  for (int tries = 0; tries < 300; tries++) {
    uint8_t fx = random(0, MATRIX_W);
    uint8_t fy = random(0, MATRIX_H);
    bool onSnake = false;
    for (uint16_t i = 0; i < snkLen; i++) {
      if (snkX[i] == fx && snkY[i] == fy) { onSnake = true; break; }
    }
    if (!onSnake) { foodX = fx; foodY = fy; return; }
  }
}

inline void initSnake() {
  snkLen = 3;
  snkX[0] = 6; snkY[0] = 8;
  snkX[1] = 5; snkY[1] = 8;
  snkX[2] = 4; snkY[2] = 8;
  snkDx = 1; snkDy = 0;
  gStat.score = 0;
  gStat.level = 1;
  gStat.gameOver = false;
  gStat.paused = false;
  gStat.dirtyNotify = true;
  spawnFood();
  snkLastTick = millis();
}

inline void stepSnake() {
  GameBtn b = popGameBtn();
  if (b == BTN_START || (gStat.gameOver && b == BTN_A)) { initSnake(); return; }
  if (gStat.gameOver || gStat.paused) return;

  if (b == BTN_UP    && snkDy != 1)  { snkDx = 0;  snkDy = -1; }
  if (b == BTN_DOWN  && snkDy != -1) { snkDx = 0;  snkDy = 1;  }
  if (b == BTN_LEFT  && snkDx != 1)  { snkDx = -1; snkDy = 0;  }
  if (b == BTN_RIGHT && snkDx != -1) { snkDx = 1;  snkDy = 0;  }

  uint16_t interval = max(85, 210 - (int)(gStat.score * 4));
  uint32_t now = millis();
  if (now - snkLastTick < interval) return;
  snkLastTick = now;

  int nx = (int)snkX[0] + snkDx;
  int ny = (int)snkY[0] + snkDy;

  if (gStat.snakeWrap) {
    nx = (nx + MATRIX_W) % MATRIX_W;
    ny = (ny + MATRIX_H) % MATRIX_H;
  } else {
    if (nx < 0 || nx >= MATRIX_W || ny < 0 || ny >= MATRIX_H) {
      gStat.gameOver = true;
      gStat.dirtyNotify = true;
      return;
    }
  }

  bool ate = (nx == foodX && ny == foodY);
  uint16_t checkLen = ate ? snkLen : (snkLen - 1);
  for (uint16_t i = 0; i < checkLen; i++) {
    if (snkX[i] == nx && snkY[i] == ny) {
      gStat.gameOver = true;
      gStat.dirtyNotify = true;
      return;
    }
  }

  if (ate && snkLen < NUM_LEDS) {
    snkLen++;
    gStat.score++;
    gStat.level = 1 + gStat.score / 5;
    updateHighScore();
    gStat.dirtyNotify = true;
  }

  for (int i = (int)snkLen - 1; i > 0; i--) {
    snkX[i] = snkX[i - 1];
    snkY[i] = snkY[i - 1];
  }
  snkX[0] = (uint8_t)nx;
  snkY[0] = (uint8_t)ny;

  if (ate) spawnFood();
}

inline void renderSnake() {
  clearFb(gStat.gameOver ? CRGB(24, 0, 4) : CRGB(2, 5, 10));
  // Pulsing food apple
  uint8_t pulse = beatsin8(140, 140, 255);
  pset(foodX, foodY, CRGB(pulse, 20, 40));

  for (int i = (int)snkLen - 1; i >= 0; i--) {
    if (i == 0) {
      pset(snkX[i], snkY[i], gStat.gameOver ? CRGB::Red : CRGB(235, 255, 240));
    } else {
      uint8_t hue = 96 + ((i * 5) & 0x3F); // Emerald -> Aqua gradient
      pset(snkX[i], snkY[i], CHSV(hue, 235, 215));
    }
  }
}

// =========================================================================
// 1. TETRIS (10x16 Well at x=1..10, Walls 0 & 11, Preview 12..15)
// =========================================================================
static const uint16_t TET_SHAPES[7][4] = {
  {0x0F00, 0x2222, 0x00F0, 0x4444}, // I
  {0x0660, 0x0660, 0x0660, 0x0660}, // O
  {0x4E00, 0x4640, 0x0E40, 0x4C40}, // T
  {0x6C00, 0x4620, 0x06C0, 0x8C40}, // S
  {0xC600, 0x2640, 0x0C60, 0x4C80}, // Z
  {0x8E00, 0x6440, 0x0E20, 0x44C0}, // J
  {0x2E00, 0x4460, 0x0E80, 0xC440}  // L
};
static const uint32_t TET_COLORS[7] = {
  0x00E5FF, // I Cyan
  0xFFD000, // O Yellow
  0xC400FF, // T Purple
  0x00E65A, // S Green
  0xFF2233, // Z Red
  0x2266FF, // J Blue
  0xFF7B00  // L Orange
};

static uint8_t  tetBoard[16][10]; // 0=empty, 1..7=color+1
static int8_t   tetType = 0, tetNext = 1, tetRot = 0, tetX = 3, tetY = -1;
static uint32_t tetLastDrop = 0;
static uint16_t tetLines = 0;

inline bool tetBit(int type, int rot, int r, int c) {
  return (TET_SHAPES[type][rot & 3] & (1 << (15 - (r * 4 + c)))) != 0;
}

inline bool tetFits(int type, int rot, int px, int py) {
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (!tetBit(type, rot, r, c)) continue;
      int x = px + c;
      int y = py + r;
      if (x < 0 || x >= 10 || y >= 16) return false;
      if (y >= 0 && tetBoard[y][x] != 0) return false;
    }
  }
  return true;
}

inline void spawnTetPiece() {
  tetType = tetNext;
  tetNext = random(0, 7);
  tetRot  = 0;
  tetX    = 3;
  tetY    = -1;
  if (!tetFits(tetType, tetRot, tetX, tetY)) {
    gStat.gameOver = true;
    gStat.dirtyNotify = true;
  }
}

inline void lockTetPiece() {
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (tetBit(tetType, tetRot, r, c)) {
        int x = tetX + c;
        int y = tetY + r;
        if (y >= 0 && y < 16 && x >= 0 && x < 10) {
          tetBoard[y][x] = tetType + 1;
        }
      }
    }
  }
  // Check full rows
  int cleared = 0;
  for (int y = 15; y >= 0; y--) {
    bool full = true;
    for (int x = 0; x < 10; x++) {
      if (tetBoard[y][x] == 0) { full = false; break; }
    }
    if (full) {
      cleared++;
      for (int yy = y; yy > 0; yy--) {
        for (int x = 0; x < 10; x++) tetBoard[yy][x] = tetBoard[yy - 1][x];
      }
      for (int x = 0; x < 10; x++) tetBoard[0][x] = 0;
      y++; // re-check same row index
    }
  }
  if (cleared > 0) {
    static const uint16_t PTS[5] = {0, 100, 300, 500, 800};
    tetLines += cleared;
    gStat.score += PTS[min(4, cleared)];
    gStat.level = 1 + (tetLines / 5);
    updateHighScore();
    gStat.dirtyNotify = true;
  }
  spawnTetPiece();
}

inline void initTetris() {
  memset(tetBoard, 0, sizeof(tetBoard));
  tetNext = random(0, 7);
  tetLines = 0;
  gStat.score = 0;
  gStat.level = 1;
  gStat.gameOver = false;
  gStat.paused = false;
  gStat.dirtyNotify = true;
  spawnTetPiece();
  tetLastDrop = millis();
}

inline void stepTetris() {
  GameBtn b = popGameBtn();
  if (b == BTN_START || (gStat.gameOver && b == BTN_A)) { initTetris(); return; }
  if (gStat.gameOver || gStat.paused) return;

  if (b == BTN_LEFT && tetFits(tetType, tetRot, tetX - 1, tetY)) tetX--;
  else if (b == BTN_RIGHT && tetFits(tetType, tetRot, tetX + 1, tetY)) tetX++;
  else if (b == BTN_UP || b == BTN_A) {
    int nr = (tetRot + 1) & 3;
    if (tetFits(tetType, nr, tetX, tetY)) tetRot = nr;
    else if (tetFits(tetType, nr, tetX - 1, tetY)) { tetX--; tetRot = nr; }
    else if (tetFits(tetType, nr, tetX + 1, tetY)) { tetX++; tetRot = nr; }
  } else if (b == BTN_DOWN) {
    if (tetFits(tetType, tetRot, tetX, tetY + 1)) {
      tetY++;
      tetLastDrop = millis();
    } else {
      lockTetPiece();
    }
  } else if (b == BTN_B) {
    while (tetFits(tetType, tetRot, tetX, tetY + 1)) tetY++;
    lockTetPiece();
    tetLastDrop = millis();
    return;
  }

  uint16_t dropMs = max(130, 560 - (int)(gStat.level - 1) * 45);
  if (millis() - tetLastDrop >= dropMs) {
    tetLastDrop = millis();
    if (tetFits(tetType, tetRot, tetX, tetY + 1)) tetY++;
    else lockTetPiece();
  }
}

inline void renderTetris() {
  clearFb(CRGB::Black);
  // Side borders at x=0 and x=11
  CRGB wall = gStat.gameOver ? CRGB(120, 10, 20) : CRGB(24, 48, 80);
  for (int y = 0; y < MATRIX_H; y++) {
    pset(0, y, wall);
    pset(11, y, wall);
  }
  // Locked blocks
  for (int y = 0; y < 16; y++) {
    for (int x = 0; x < 10; x++) {
      if (tetBoard[y][x] > 0) {
        pset(x + 1, y, hexToCrgb(TET_COLORS[tetBoard[y][x] - 1]));
      }
    }
  }
  // Ghost drop preview
  int gy = tetY;
  while (tetFits(tetType, tetRot, tetX, gy + 1)) gy++;
  CRGB pCol = hexToCrgb(TET_COLORS[tetType]);
  CRGB ghost = pCol;
  ghost.nscale8_video(36);
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (tetBit(tetType, tetRot, r, c)) {
        int x = tetX + c + 1;
        int y = gy + r;
        if (y >= 0 && y < 16 && tetBoard[y][tetX + c] == 0) pset(x, y, ghost);
      }
    }
  }
  // Active piece
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (tetBit(tetType, tetRot, r, c)) pset(tetX + c + 1, tetY + r, pCol);
    }
  }
  // Next piece preview at x=12..15, y=1..4
  CRGB nCol = hexToCrgb(TET_COLORS[tetNext]);
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (tetBit(tetNext, 0, r, c)) pset(12 + c, 1 + r, nCol);
    }
  }
  // Level bar at x=13..14 bottom
  int lvlH = min(9, (int)gStat.level);
  for (int i = 0; i < lvlH; i++) {
    pset(13, 15 - i, CRGB(0, 210, 120));
    pset(14, 15 - i, CRGB(0, 210, 120));
  }
}

// =========================================================================
// 2. BREAKOUT (Brick Breaker)
// =========================================================================
static uint8_t  brkBricks[4][16]; // 4 rows x 16 cols
static int8_t   brkPadX = 6;
static float    brkX = 7.5f, brkY = 12.0f, brkVx = 0.22f, brkVy = -0.26f;
static uint8_t  brkLives = 3;
static uint32_t brkLastTick = 0;

inline void resetBrkBricks() {
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 16; c++) brkBricks[r][c] = 1;
  }
}

inline void resetBrkBall() {
  brkX = brkPadX + 1.5f;
  brkY = 13.8f;
  brkVx = (random(0, 2) ? 0.20f : -0.20f);
  brkVy = -0.24f - min(0.14f, (gStat.level - 1) * 0.03f);
}

inline void initBreakout() {
  brkPadX = 6;
  brkLives = 3;
  gStat.score = 0;
  gStat.level = 1;
  gStat.gameOver = false;
  gStat.paused = false;
  gStat.dirtyNotify = true;
  resetBrkBricks();
  resetBrkBall();
  brkLastTick = millis();
}

inline void stepBreakout() {
  GameBtn b = popGameBtn();
  if (b == BTN_START || (gStat.gameOver && b == BTN_A)) { initBreakout(); return; }
  if (gStat.gameOver || gStat.paused) return;

  if (b == BTN_LEFT)  brkPadX = max(0, (int)brkPadX - 1);
  if (b == BTN_RIGHT) brkPadX = min(12, (int)brkPadX + 1);

  uint32_t now = millis();
  if (now - brkLastTick < 28) return;
  brkLastTick = now;

  brkX += brkVx;
  brkY += brkVy;

  if (brkX < 0.0f) { brkX = 0.0f; brkVx = fabsf(brkVx); }
  if (brkX > 15.0f) { brkX = 15.0f; brkVx = -fabsf(brkVx); }
  if (brkY < 1.0f) { brkY = 1.0f; brkVy = fabsf(brkVy); }

  // Brick collision (rows y = 1..4)
  int ix = constrain((int)lroundf(brkX), 0, 15);
  int iy = (int)lroundf(brkY);
  if (iy >= 1 && iy <= 4 && brkBricks[iy - 1][ix]) {
    brkBricks[iy - 1][ix] = 0;
    brkVy = -brkVy;
    gStat.score += 10;
    updateHighScore();
    gStat.dirtyNotify = true;

    // Check clear
    bool any = false;
    for (int r = 0; r < 4 && !any; r++)
      for (int c = 0; c < 16 && !any; c++)
        if (brkBricks[r][c]) any = true;
    if (!any) {
      gStat.level++;
      resetBrkBricks();
      resetBrkBall();
      gStat.dirtyNotify = true;
      return;
    }
  }

  // Paddle collision at y=15
  if (brkY >= 14.3f && brkVy > 0) {
    if (ix >= brkPadX - 0 && ix <= brkPadX + 3) {
      float offset = (brkX - (brkPadX + 1.5f)) / 1.8f; // -1..+1
      brkVx = constrain(offset * 0.34f, -0.36f, 0.36f);
      if (fabsf(brkVx) < 0.09f) brkVx = (brkVx >= 0) ? 0.12f : -0.12f;
      brkVy = -fabsf(brkVy);
      brkY = 14.2f;
    } else if (brkY >= 15.4f) {
      brkLives--;
      gStat.dirtyNotify = true;
      if (brkLives == 0) {
        gStat.gameOver = true;
      } else {
        resetBrkBall();
      }
    }
  }
}

inline void renderBreakout() {
  clearFb(gStat.gameOver ? CRGB(24, 0, 4) : CRGB(2, 4, 10));
  // Lives dots at top-left
  for (int i = 0; i < brkLives; i++) pset(i * 2, 0, CRGB(255, 60, 80));

  static const uint32_t ROW_COL[4] = {0xFF2848, 0xFF8C00, 0xFFE000, 0x00E676};
  for (int r = 0; r < 4; r++) {
    CRGB c = hexToCrgb(ROW_COL[r]);
    for (int x = 0; x < 16; x++) {
      if (brkBricks[r][x]) pset(x, r + 1, c);
    }
  }

  // 4px paddle
  for (int i = 0; i < 4; i++) {
    pset(brkPadX + i, 15, (i == 0 || i == 3) ? CRGB::White : CRGB(0, 220, 255));
  }
  // Ball
  pset((int)lroundf(brkX), (int)lroundf(brkY), CRGB(255, 255, 220));
}

// =========================================================================
// 3. PONG (Vertical 16x16: Bottom=P1, Top=AI or P2)
// =========================================================================
static int8_t   pngP1X = 6, pngP2X = 6;
static float    pngBx = 7.5f, pngBy = 7.5f, pngVx = 0.20f, pngVy = 0.24f;
static uint8_t  pngAiScore = 0;
static uint32_t pngLastTick = 0;

inline void resetPongBall(bool down) {
  pngBx = 7.5f;
  pngBy = 7.5f;
  pngVx = (random(0, 2) ? 0.18f : -0.18f);
  pngVy = down ? 0.23f : -0.23f;
}

inline void initPong() {
  pngP1X = 6; pngP2X = 6;
  gStat.score = 0;
  pngAiScore = 0;
  gStat.level = 1;
  gStat.gameOver = false;
  gStat.paused = false;
  gStat.dirtyNotify = true;
  resetPongBall(true);
  pngLastTick = millis();
}

inline void stepPong() {
  GameBtn b = popGameBtn();
  if (b == BTN_START || (gStat.gameOver && b == BTN_A)) { initPong(); return; }
  if (gStat.gameOver || gStat.paused) return;

  if (b == BTN_LEFT)     pngP1X = max(0, (int)pngP1X - 1);
  if (b == BTN_RIGHT)    pngP1X = min(12, (int)pngP1X + 1);
  if (gStat.pong2P) {
    if (b == BTN_P2_LEFT)  pngP2X = max(0, (int)pngP2X - 1);
    if (b == BTN_P2_RIGHT) pngP2X = min(12, (int)pngP2X + 1);
  }

  uint32_t now = millis();
  if (now - pngLastTick < 28) return;
  pngLastTick = now;

  // Smart fair AI for Top Paddle if 1P mode
  if (!gStat.pong2P) {
    static uint8_t aiSub = 0;
    aiSub++;
    if ((aiSub % 3) != 0) { // slightly slower than instant so player can outsmart it
      float center = pngP2X + 1.5f;
      if (pngBx > center + 0.6f && pngP2X < 12) pngP2X++;
      else if (pngBx < center - 0.6f && pngP2X > 0) pngP2X--;
    }
  }

  pngBx += pngVx;
  pngBy += pngVy;

  if (pngBx < 0.0f) { pngBx = 0.0f; pngVx = fabsf(pngVx); }
  if (pngBx > 15.0f) { pngBx = 15.0f; pngVx = -fabsf(pngVx); }

  int ix = constrain((int)lroundf(pngBx), 0, 15);
  // P1 paddle (bottom y=15)
  if (pngBy >= 14.3f && pngVy > 0) {
    if (ix >= pngP1X && ix <= pngP1X + 3) {
      float off = (pngBx - (pngP1X + 1.5f)) / 1.6f;
      pngVx = constrain(off * 0.36f, -0.38f, 0.38f);
      pngVy = -min(0.42f, fabsf(pngVy) * 1.04f);
      pngBy = 14.2f;
    } else if (pngBy >= 15.5f) {
      pngAiScore++;
      if (pngAiScore >= 9) { gStat.gameOver = true; }
      else resetPongBall(false);
      gStat.dirtyNotify = true;
    }
  }
  // P2 / AI paddle (top y=0)
  if (pngBy <= 0.7f && pngVy < 0) {
    if (ix >= pngP2X && ix <= pngP2X + 3) {
      float off = (pngBx - (pngP2X + 1.5f)) / 1.6f;
      pngVx = constrain(off * 0.36f, -0.38f, 0.38f);
      pngVy = min(0.42f, fabsf(pngVy) * 1.04f);
      pngBy = 0.8f;
    } else if (pngBy <= -0.4f) {
      gStat.score++;
      updateHighScore();
      if (gStat.score >= 9) { gStat.gameOver = true; }
      else resetPongBall(true);
      gStat.dirtyNotify = true;
    }
  }
}

inline void renderPong() {
  clearFb(CRGB(2, 4, 12));
  // Center net
  for (int x = 0; x < 16; x += 2) pset(x, 7, CRGB(18, 28, 48));
  // Score bars on side edges (left: AI/P2, right: P1)
  for (int i = 0; i < min((int)pngAiScore, 6); i++) pset(0, 1 + i, CRGB(255, 50, 90));
  for (int i = 0; i < min((int)gStat.score, 6); i++) pset(15, 14 - i, CRGB(0, 230, 130));

  for (int i = 0; i < 4; i++) {
    pset(pngP2X + i, 0, CRGB(255, 50, 90));
    pset(pngP1X + i, 15, CRGB(0, 230, 255));
  }
  pset((int)lroundf(pngBx), (int)lroundf(pngBy), CRGB::White);
}

// =========================================================================
// 4. SPACE SHOOTER (Galaga-style Wave Defense)
// =========================================================================
struct Bullet { int8_t x, y; bool active; bool enemy; };
static Bullet   shBullets[10];
static uint8_t  shEnemies[4][12]; // rows y=1..4, cols x=2..13
static int8_t   shShipX = 7;
static int8_t   shEnOffset = 2, shEnDir = 1;
static uint32_t shLastMove = 0, shLastEn = 0, shLastAuto = 0;

inline void spawnShooterWave() {
  memset(shEnemies, 0, sizeof(shEnemies));
  int rows = min(4, 2 + (int)(gStat.level / 2));
  for (int r = 0; r < rows; r++) {
    for (int c = 0; c < 10; c += 2) shEnemies[r][c] = 1;
  }
  shEnOffset = 2;
  shEnDir = 1;
}

inline void firePlayerBullet() {
  for (int i = 0; i < 6; i++) {
    if (!shBullets[i].active) {
      shBullets[i] = {shShipX, 13, true, false};
      return;
    }
  }
}

inline void initShooter() {
  shShipX = 7;
  for (int i = 0; i < 10; i++) shBullets[i].active = false;
  gStat.score = 0;
  gStat.level = 1;
  gStat.gameOver = false;
  gStat.paused = false;
  gStat.dirtyNotify = true;
  spawnShooterWave();
  shLastMove = shLastEn = shLastAuto = millis();
}

inline void stepShooter() {
  GameBtn b = popGameBtn();
  if (b == BTN_START || (gStat.gameOver && b == BTN_A)) { initShooter(); return; }
  if (gStat.gameOver || gStat.paused) return;

  if (b == BTN_LEFT)  shShipX = max(1, (int)shShipX - 1);
  if (b == BTN_RIGHT) shShipX = min(14, (int)shShipX + 1);
  if (b == BTN_A || b == BTN_UP) firePlayerBullet();

  uint32_t now = millis();
  if (gStat.autoFire && (now - shLastAuto >= 340)) {
    shLastAuto = now;
    firePlayerBullet();
  }

  // Bullets tick
  if (now - shLastMove >= 55) {
    shLastMove = now;
    for (int i = 0; i < 10; i++) {
      if (!shBullets[i].active) continue;
      shBullets[i].y += shBullets[i].enemy ? 1 : -1;
      if (shBullets[i].y < 0 || shBullets[i].y >= 16) {
        shBullets[i].active = false;
        continue;
      }
      if (!shBullets[i].enemy) {
        // Check hit enemy
        for (int r = 0; r < 4; r++) {
          for (int c = 0; c < 12; c++) {
            if (shEnemies[r][c] && shBullets[i].x == (shEnOffset + c) && shBullets[i].y == (1 + r)) {
              shEnemies[r][c] = 0;
              shBullets[i].active = false;
              gStat.score += 10;
              updateHighScore();
              gStat.dirtyNotify = true;
              break;
            }
          }
          if (!shBullets[i].active) break;
        }
      } else {
        // Enemy bomb hitting ship
        if (shBullets[i].y == 14 && shBullets[i].x == shShipX) {
          gStat.gameOver = true; gStat.dirtyNotify = true; return;
        }
        if (shBullets[i].y == 15 && abs(shBullets[i].x - shShipX) <= 1) {
          gStat.gameOver = true; gStat.dirtyNotify = true; return;
        }
      }
    }

    // Wave cleared?
    bool any = false;
    for (int r = 0; r < 4 && !any; r++)
      for (int c = 0; c < 12 && !any; c++)
        if (shEnemies[r][c]) any = true;
    if (!any) {
      gStat.level++;
      spawnShooterWave();
      gStat.dirtyNotify = true;
    }
  }

  // Enemy march & fire
  uint16_t enMs = max(220, 560 - (int)(gStat.level - 1) * 45);
  if (now - shLastEn >= enMs) {
    shLastEn = now;
    shEnOffset += shEnDir;
    if (shEnOffset >= 5 || shEnOffset <= 0) shEnDir = -shEnDir;
    // Random enemy shot
    if (random8() < 110) {
      for (int tries = 0; tries < 8; tries++) {
        int r = random(0, 4), c = random(0, 12);
        if (shEnemies[r][c]) {
          for (int k = 6; k < 10; k++) {
            if (!shBullets[k].active) {
              shBullets[k] = {(int8_t)(shEnOffset + c), (int8_t)(2 + r), true, true};
              break;
            }
          }
          break;
        }
      }
    }
  }
}

inline void renderShooter() {
  clearFb(CRGB(1, 2, 10));
  // Subtle star dots
  pset(2, 6, CRGB(20, 25, 45)); pset(13, 9, CRGB(20, 25, 45)); pset(8, 3, CRGB(20, 25, 45));

  // Enemies
  for (int r = 0; r < 4; r++) {
    CRGB ec = (r & 1) ? CRGB(255, 45, 160) : CRGB(255, 160, 0);
    for (int c = 0; c < 12; c++) {
      if (shEnemies[r][c]) pset(shEnOffset + c, 1 + r, ec);
    }
  }
  // Bullets
  for (int i = 0; i < 10; i++) {
    if (shBullets[i].active) {
      pset(shBullets[i].x, shBullets[i].y, shBullets[i].enemy ? CRGB(255, 40, 40) : CRGB(0, 255, 255));
    }
  }
  // Player ship
  CRGB sc = gStat.gameOver ? CRGB::Red : CRGB(0, 240, 120);
  pset(shShipX, 14, CRGB::White);
  pset(shShipX - 1, 15, sc);
  pset(shShipX,     15, sc);
  pset(shShipX + 1, 15, sc);
}

// =========================================================================
// 5. FLAPPY PIXEL (Tap to Flap)
// =========================================================================
static float    flpY = 7.0f, flpVy = 0.0f;
static int8_t   flpPipeX[2] = {15, 24};
static uint8_t  flpGapY[2] = {6, 8};
static uint32_t flpLastTick = 0, flpLastPipe = 0;
static bool     flpStarted = false;

inline void initFlappy() {
  flpY = 7.0f;
  flpVy = 0.0f;
  flpPipeX[0] = 15; flpGapY[0] = random(3, 10);
  flpPipeX[1] = 24; flpGapY[1] = random(3, 10);
  flpStarted = false;
  gStat.score = 0;
  gStat.level = 1;
  gStat.gameOver = false;
  gStat.paused = false;
  gStat.dirtyNotify = true;
  flpLastTick = flpLastPipe = millis();
}

inline void stepFlappy() {
  GameBtn b = popGameBtn();
  if (b == BTN_START || (gStat.gameOver && b == BTN_A)) { initFlappy(); return; }
  if (gStat.gameOver || gStat.paused) return;

  if (b == BTN_UP || b == BTN_A || b == BTN_B) {
    flpStarted = true;
    flpVy = -0.34f;
  }

  uint32_t now = millis();
  if (!flpStarted) return;

  if (now - flpLastTick >= 35) {
    flpLastTick = now;
    flpVy += 0.042f;
    flpY  += flpVy;
    if (flpY < 0.0f) { flpY = 0.0f; flpVy = 0.0f; }
    if (flpY >= 15.3f) { gStat.gameOver = true; gStat.dirtyNotify = true; return; }
  }

  uint16_t pMs = max(95, 175 - (int)(gStat.score * 3));
  if (now - flpLastPipe >= pMs) {
    flpLastPipe = now;
    int gapH = (gStat.score >= 10) ? 4 : 5;
    for (int i = 0; i < 2; i++) {
      flpPipeX[i]--;
      if (flpPipeX[i] == 3) {
        int by = (int)lroundf(flpY);
        if (by < flpGapY[i] || by >= flpGapY[i] + gapH) {
          gStat.gameOver = true; gStat.dirtyNotify = true; return;
        } else {
          gStat.score++;
          gStat.level = 1 + gStat.score / 5;
          updateHighScore();
          gStat.dirtyNotify = true;
        }
      }
      if (flpPipeX[i] < -1) {
        flpPipeX[i] = 16;
        flpGapY[i] = random(2, 16 - gapH - 1);
      }
    }
  }
}

inline void renderFlappy() {
  clearFb(CRGB(4, 12, 26));
  int gapH = (gStat.score >= 10) ? 4 : 5;
  for (int i = 0; i < 2; i++) {
    int px = flpPipeX[i];
    if (px >= 0 && px < 16) {
      for (int y = 0; y < 16; y++) {
        if (y < flpGapY[i] || y >= flpGapY[i] + gapH) {
          pset(px, y, CRGB(0, 210, 75));
        }
      }
    }
  }
  int by = constrain((int)lroundf(flpY), 0, 15);
  pset(3, by, gStat.gameOver ? CRGB::Red : CRGB(255, 220, 0));
  if (by > 0) pset(2, by, CRGB(255, 130, 0)); // tiny wing
}

// =========================================================================
// DISPATCHER
// =========================================================================
inline void initSelectedGame(uint8_t gid) {
  gStat.currentGame = gid % GAME_COUNT;
  clearBtnQueue();
  switch (gStat.currentGame) {
    case GAME_SNAKE:    initSnake();    break;
    case GAME_TETRIS:   initTetris();   break;
    case GAME_BREAKOUT: initBreakout(); break;
    case GAME_PONG:     initPong();     break;
    case GAME_SHOOTER:  initShooter();  break;
    case GAME_FLAPPY:   initFlappy();   break;
  }
}

inline void stepAndRenderGame() {
  switch (gStat.currentGame) {
    case GAME_SNAKE:    stepSnake();    renderSnake();    break;
    case GAME_TETRIS:   stepTetris();   renderTetris();   break;
    case GAME_BREAKOUT: stepBreakout(); renderBreakout(); break;
    case GAME_PONG:     stepPong();     renderPong();     break;
    case GAME_SHOOTER:  stepShooter();  renderShooter();  break;
    case GAME_FLAPPY:   stepFlappy();   renderFlappy();   break;
  }
}
