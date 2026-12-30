#include "wled.h"

// ============================================================================
// STOCK HELPERS (from original user_fx.cpp)
// ============================================================================

// for information how FX metadata strings work see https://kno.wled.ge/interfaces/json-api/#effect-metadata

// paletteBlend: 0 - wrap when moving, 1 - always wrap, 2 - never wrap, 3 - none (undefined)
#define PALETTE_SOLID_WRAP   (paletteBlend == 1 || paletteBlend == 3)

#define indexToVStrip(index, stripNr) ((index) | (int((stripNr)+1)<<16))

// static effect, used if an effect fails to initialize
static void mode_static(void) {
  SEGMENT.fill(SEGCOLOR(0));
}

#define FX_FALLBACK_STATIC { mode_static(); return; }
#define FX_FALLBACK_STATIC_RET { mode_static(); return FRAMETIME; }

// ============================================================================
// CUSTOM HELPER (from 6. Вариант для wled.txt)
// ============================================================================

// Рисует симметричную четверть (x, y) в четырёх квадрантах матрицы.
static void drawSym(uint8_t x, uint8_t y, uint32_t color) {
  const int cols = SEG_W;
  const int rows = SEG_H;
  if (x >= cols / 2 || y >= rows / 2) return;
  SEGMENT.setPixelColorXY(x, y, color);
  SEGMENT.setPixelColorXY(cols - 1 - x, y, color);
  SEGMENT.setPixelColorXY(x, rows - 1 - y, color);
  SEGMENT.setPixelColorXY(cols - 1 - x, rows - 1 - y, color);
}

// ============================================================================
// STOCK EFFECTS (8 effects, verbatim from original user_fx.cpp)
// ============================================================================

static void mode_diffusionfire(void) {
  if (!strip.isMatrix || !SEGMENT.is2D())
    FX_FALLBACK_STATIC;  // not a 2D set-up

  const int cols = SEG_W;
  const int rows = SEG_H;
  const auto XY = [&](int x, int y) { return x + y * cols; };

  const uint8_t refresh_hz = map(SEGMENT.speed, 0, 255, 20, 80);
  const unsigned refresh_ms = 1000 / refresh_hz;
  const int16_t diffusion = map(SEGMENT.custom1, 0, 255, 0, 100);
  const uint8_t spark_rate = SEGMENT.intensity;
  const uint8_t turbulence = SEGMENT.custom2;

  unsigned dataSize = cols * rows;
  if (!SEGENV.allocateData(dataSize))
    FX_FALLBACK_STATIC;

  if (SEGENV.call == 0) {
    SEGMENT.fill(BLACK);
    SEGENV.step = 0;
  }

  if ((strip.now - SEGENV.step) >= refresh_ms) {
    uint8_t tmp_row[cols];
    SEGENV.step = strip.now;
    for (unsigned y = 1; y < rows; y++)
      for (unsigned x = 0; x < cols; x++) {
        unsigned src = XY(x, y);
        unsigned dst = XY(x, y - 1);
        SEGENV.data[dst] = SEGENV.data[src];
      }

    if (hw_random8() > turbulence) {
      for (unsigned x = 0; x < cols; x++) {
        uint8_t p = hw_random8();
        if (p < spark_rate) {
          unsigned dst = XY(x, rows - 1);
          SEGENV.data[dst] = 255;
        }
      }
    }

    for (unsigned y = 0; y < rows; y++) {
      for (unsigned x = 0; x < cols; x++) {
        unsigned v = SEGENV.data[XY(x, y)];
        if (x > 0) v += SEGENV.data[XY(x - 1, y)];
        if (x < (cols - 1)) v += SEGENV.data[XY(x + 1, y)];
        tmp_row[x] = min(255, (int)(v * 100 / (300 + diffusion)));
      }
      for (unsigned x = 0; x < cols; x++) {
        SEGENV.data[XY(x, y)] = tmp_row[x];
        if (SEGMENT.check1) {
          uint32_t color = SEGMENT.color_from_palette(tmp_row[x], true, false, 0);
          SEGMENT.setPixelColorXY(x, y, color);
        } else {
          uint32_t base = SEGCOLOR(0);
          SEGMENT.setPixelColorXY(x, y, color_fade(base, tmp_row[x]));
        }
      }
    }
  }
}
static constexpr const char* _data_FX_MODE_DIFFUSIONFIRE = "Diffusion Fire@!,Spark rate,Diffusion Speed,Turbulence,,Use palette;;Color;;2;pal=35";

static void mode_spinning_wheel(void) {
  if (SEGLEN < 1) FX_FALLBACK_STATIC;

  unsigned strips = SEGMENT.nrOfVStrips();
  if (strips == 0) FX_FALLBACK_STATIC;

  constexpr unsigned stateVarsPerStrip = 8;
  unsigned dataSize = sizeof(uint32_t) * stateVarsPerStrip;
  if (!SEGENV.allocateData(dataSize * strips)) FX_FALLBACK_STATIC;
  uint32_t* state = reinterpret_cast<uint32_t*>(SEGENV.data);

  constexpr unsigned CUR_POS_IDX       = 0;
  constexpr unsigned VELOCITY_IDX      = 1;
  constexpr unsigned PHASE_IDX         = 2;
  constexpr unsigned STOP_TIME_IDX     = 3;
  constexpr unsigned WOBBLE_STEP_IDX   = 4;
  constexpr unsigned SLOWDOWN_TIME_IDX = 5;
  constexpr unsigned WOBBLE_TIME_IDX   = 6;
  constexpr unsigned STOP_POS_IDX      = 7;

  SEGMENT.fill(SEGCOLOR(1));

  if (SEGENV.call == 0) {
    SEGENV.aux1 = (255 << 8) / SEGLEN;
  }

  uint32_t settingssum = SEGMENT.speed + SEGMENT.intensity + SEGMENT.custom1 + SEGMENT.custom3 + SEGMENT.check1 + SEGMENT.check3;
  bool settingsChanged = (SEGENV.aux0 != settingssum);
  if (settingsChanged) SEGENV.aux0 = settingssum;

  bool allReadyToRestart = true;
  if (SEGMENT.check3) {
    uint8_t spinnerSize = map(SEGMENT.custom1, 0, 255, 1, 10);
    uint16_t spin_delay = map(SEGMENT.custom3, 0, 31, 2000, 15000);
    uint32_t now = strip.now;

    for (unsigned stripNr = 0; stripNr < strips; stripNr += spinnerSize) {
      uint32_t* stripState = &state[stripNr * stateVarsPerStrip];
      if (stripState[PHASE_IDX] != 3 || stripState[STOP_TIME_IDX] == 0) {
        allReadyToRestart = false;
        break;
      }
      if ((now - stripState[STOP_TIME_IDX]) < spin_delay) {
        allReadyToRestart = false;
        break;
      }
    }
  }

  struct virtualStrip {
    static void runStrip(uint16_t stripNr, uint32_t* state, bool settingsChanged, bool allReadyToRestart, unsigned strips) {
      uint8_t phase = state[PHASE_IDX];
      uint32_t now = strip.now;

      bool needsReset = false;
      if (SEGENV.call == 0) {
        needsReset = true;
      } else if (settingsChanged && SEGMENT.check1) {
        needsReset = true;
      } else if (phase == 3 && state[STOP_TIME_IDX] != 0) {
        if (SEGMENT.check3) {
          if (allReadyToRestart) needsReset = true;
        } else {
          uint16_t spin_delay = map(SEGMENT.custom3, 0, 31, 2000, 15000);
          if ((now - state[STOP_TIME_IDX]) >= spin_delay) needsReset = true;
        }
      }

      if (needsReset && SEGMENT.check1) {
        state[CUR_POS_IDX] = 0;
        uint16_t speed = map(SEGMENT.speed, 0, 255, 300, 800);
        if (speed == 300) {
          state[VELOCITY_IDX] = hw_random16(200, 900) * 655;
        } else {
          state[VELOCITY_IDX] = hw_random16(speed - 100, speed + 100) * 655;
        }
        uint16_t slowdown = map(SEGMENT.intensity, 0, 255, 3000, 5000);
        if (slowdown == 3000) {
          state[SLOWDOWN_TIME_IDX] = now + hw_random16(2000, 6000);
        } else {
          state[SLOWDOWN_TIME_IDX] = now + hw_random16(slowdown - 1000, slowdown + 1000);
        }
        state[PHASE_IDX] = 0;
        state[STOP_TIME_IDX] = 0;
        state[WOBBLE_STEP_IDX] = 0;
        state[WOBBLE_TIME_IDX] = 0;
        state[STOP_POS_IDX] = 0;
        phase = 0;
      }

      uint32_t pos_fixed = state[CUR_POS_IDX];
      uint32_t velocity = state[VELOCITY_IDX];

      if (phase == 0) {
        if ((int32_t)(now - state[SLOWDOWN_TIME_IDX]) >= 0) {
          phase = 1;
          state[PHASE_IDX] = 1;
        }
      } else if (phase == 1) {
        uint32_t decel = velocity / 80;
        if (decel < 100) decel = 100;
        velocity = (velocity > decel) ? velocity - decel : 0;
        state[VELOCITY_IDX] = velocity;
        if (velocity < 2000) {
          velocity = 0;
          state[VELOCITY_IDX] = 0;
          phase = 2;
          state[PHASE_IDX] = 2;
          state[WOBBLE_STEP_IDX] = 0;
          uint16_t stop_pos = (pos_fixed >> 16) % SEGLEN;
          state[STOP_POS_IDX] = stop_pos;
          state[WOBBLE_TIME_IDX] = now;
        }
      } else if (phase == 2) {
        uint32_t wobble_step = state[WOBBLE_STEP_IDX];
        uint16_t stop_pos = state[STOP_POS_IDX];
        uint32_t elapsed = now - state[WOBBLE_TIME_IDX];

        if (wobble_step == 0 && elapsed >= 200) {
          uint16_t back_pos = (stop_pos == 0) ? SEGLEN - 1 : stop_pos - 1;
          pos_fixed = ((uint32_t)back_pos) << 16;
          state[CUR_POS_IDX] = pos_fixed;
          state[WOBBLE_STEP_IDX] = 1;
          state[WOBBLE_TIME_IDX] = now;
        } else if (wobble_step == 1 && elapsed >= 400) {
          pos_fixed = ((uint32_t)stop_pos) << 16;
          state[CUR_POS_IDX] = pos_fixed;
          state[WOBBLE_STEP_IDX] = 2;
          state[WOBBLE_TIME_IDX] = now;
        } else if (wobble_step == 2 && elapsed >= 300) {
          phase = 3;
          state[PHASE_IDX] = 3;
          state[STOP_TIME_IDX] = now;
        }
      }

      if (phase == 0 || phase == 1) {
        pos_fixed += velocity;
        state[CUR_POS_IDX] = pos_fixed;
      }

      uint16_t pos = (pos_fixed >> 16) % SEGLEN;
      uint8_t spinnerSize = map(SEGMENT.custom1, 0, 255, 1, 10);

      uint8_t hue;
      if (SEGMENT.check2) {
        uint16_t numSpinners = max(1U, (strips + spinnerSize - 1) / spinnerSize);
        hue = (uint32_t)(255) * (stripNr / spinnerSize) / numSpinners;
      } else {
        hue = (SEGENV.aux1 * pos) >> 8;
      }

      uint32_t color = ColorFromPalette(SEGPALETTE, hue, 255, LINEARBLEND);

      for (int8_t x = 0; x < spinnerSize; x++) {
        for (uint8_t y = 0; y < spinnerSize; y++) {
          uint16_t drawPos = (pos + y) % SEGLEN;
          int16_t drawStrip = stripNr + x;
          if (drawStrip >= 0 && drawStrip < strips) {
            SEGMENT.setPixelColor(indexToVStrip(drawPos, drawStrip), color);
          }
        }
      }
    }
  };

  for (unsigned stripNr = 0; stripNr < strips; stripNr++) {
    uint8_t spinnerSize = map(SEGMENT.custom1, 0, 255, 1, 10);
    if (stripNr % spinnerSize == 0) {
      virtualStrip::runStrip(stripNr, &state[stripNr * stateVarsPerStrip], settingsChanged, allReadyToRestart, strips);
    }
  }
}
static constexpr const char* _data_FX_MODE_SPINNINGWHEEL = "Spinning Wheel@Speed (0=random),Slowdown (0=random),Spinner size,,Spin delay,Spin me!,Color per block,Sync restart;!,!;!;;m12=1,c1=1,c3=8,o1=1,o3=1";

typedef struct LavaParticle {
  float    x, y;
  float    vx, vy;
  float    size;
  uint8_t  hue;
  bool     active;
  uint16_t delayTop;
  bool     idleTop;
  uint16_t delayBottom;
  bool     idleBottom;
} LavaParticle;

static void mode_2D_lavalamp(void) {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;

  const uint16_t cols = SEG_W;
  const uint16_t rows = SEG_H;
  constexpr float MAX_BLOB_RADIUS = 20.0f;
  constexpr size_t MAX_LAVA_PARTICLES = 34;
  constexpr size_t MAX_TOP_FPS_DELAY = 900;
  constexpr size_t MAX_BOTTOM_FPS_DELAY = 1200;

  if (!SEGENV.allocateData(sizeof(LavaParticle) * MAX_LAVA_PARTICLES)) FX_FALLBACK_STATIC;
  LavaParticle* lavaParticles = reinterpret_cast<LavaParticle*>(SEGENV.data);

  if (SEGENV.call == 0) {
    for (int i = 0; i < MAX_LAVA_PARTICLES; i++) lavaParticles[i].active = false;
  }

  uint8_t currentNumParticles = (SEGMENT.intensity >> 3) + 3;
  uint8_t currentSize = SEGMENT.custom1;
  if (currentNumParticles > MAX_LAVA_PARTICLES) currentNumParticles = MAX_LAVA_PARTICLES;
  bool needsReinit = (currentSize != SEGENV.aux0) || (currentNumParticles != SEGENV.aux1);

  if (needsReinit) {
    for (int i = 0; i < MAX_LAVA_PARTICLES; i++) lavaParticles[i].active = false;
    SEGENV.aux0 = currentSize;
    SEGENV.aux1 = currentNumParticles;
  }

  uint8_t size = currentSize;
  uint8_t numParticles = currentNumParticles;

  const float minSize = cols * 0.15f;
  const float maxSize = cols * 0.4f;
  float sizeRange = (maxSize - minSize) * (size / 255.0f);
  int rangeInt = max(1, (int)(sizeRange));

  const float spawnXStart = cols * 0.20f;
  const float spawnXWidth = cols * 0.60f;
  int spawnX = max(1, (int)(spawnXWidth));

  bool preserveColorRatio = SEGMENT.check3;

  for (int i = 0; i < MAX_LAVA_PARTICLES; i++) {
    if (!lavaParticles[i].active && hw_random8() < 32) {
      lavaParticles[i].x = spawnXStart + (float)hw_random16(spawnX);
      lavaParticles[i].y = rows - 1;
      lavaParticles[i].vx = (hw_random16(7) - 3) / 250.0f;
      lavaParticles[i].vy = -(hw_random16(20) + 10) / 100.0f * 0.3f;
      lavaParticles[i].size = minSize + (float)hw_random16(rangeInt);
      if (lavaParticles[i].size > MAX_BLOB_RADIUS) lavaParticles[i].size = MAX_BLOB_RADIUS;
      lavaParticles[i].hue = hw_random8();
      lavaParticles[i].active = true;
      lavaParticles[i].delayTop = hw_random16(MAX_TOP_FPS_DELAY);
      lavaParticles[i].delayBottom = hw_random16(MAX_BOTTOM_FPS_DELAY);
      lavaParticles[i].idleBottom = true;
      break;
    }
  }

  SEGMENT.fadeToBlackBy(40);

  int activeCount = 0;
  unsigned long currentMillis = strip.now;
  for (int i = 0; i < MAX_LAVA_PARTICLES; i++) {
    if (!lavaParticles[i].active) continue;
    activeCount++;

    if (activeCount > numParticles) {
      lavaParticles[i].active = false;
      activeCount--;
      continue;
    }

    LavaParticle *p = &lavaParticles[i];

    p->x += p->vx;
    p->y += p->vy;

    if (SEGMENT.check2) {
      for (int j = 0; j < MAX_LAVA_PARTICLES; j++) {
        if (i == j || !lavaParticles[j].active) continue;
        LavaParticle *other = &lavaParticles[j];
        if ((p->vy < 0 && other->vy < 0) || (p->vy > 0 && other->vy > 0)) continue;
        float dx = other->x - p->x;
        float dy = other->y - p->y;
        float attractRange = p->size + other->size;
        float distSq = dx*dx + dy*dy;
        float attractRangeSq = attractRange * attractRange;
        if (distSq > 0 && distSq < attractRangeSq) {
          float dist = sqrtf(distSq);
          float force = (1.0f - (dist / attractRange)) * 0.0001f;
          p->vx += (dx / dist) * force;
        }
      }
    }

    float damping = map(SEGMENT.custom2, 0, 255, 97, 87) / 100.0f;
    p->vx += sin((currentMillis / 1000.0f + i) * 0.5f) * 0.002f;
    p->vx *= damping;

    if (p->x < 0) { p->x = 0; p->vx = abs(p->vx); }
    if (p->x >= cols) { p->x = cols - 1; p->vx = -abs(p->vx); }

    if (p->y < rows * .25f) {
      if (p->vy >= 0) {
        if (p->delayTop > 0 && p->idleTop) {
          p->vy = 0.0f; p->delayTop--; p->idleTop = true;
        } else {
          p->vy = 0.01f; p->delayTop = hw_random16(MAX_TOP_FPS_DELAY); p->idleTop = false;
        }
      } else if (p->vy <= 0) { p->vy = -0.03f; }
    }

    if (p->y <= rows * .50f && p->y >= rows * .25f) {
      if (p->vy > 0) { p->vy = 0.03f; }
      else if (p->vy <= 0) { p->vy = -0.05f; }
    }

    if (p->y <= rows * .75f && p->y >= rows * .50f) {
      if (p->vy > 0) { p->vy = 0.04f; }
      else if (p->vy <= 0) { p->vy = -0.03f; }
    }

    if (p->y > rows * .75f) {
      if (p->vy >= 0) { p->vy = 0.02f; }
      else if (p->vy <= 0) {
        if (p->delayBottom > 0 && p->idleBottom) {
          p->vy = 0.0f; p->delayBottom--; p->idleBottom = true;
        } else {
          p->vy = -0.01f; p->delayBottom = hw_random16(MAX_BOTTOM_FPS_DELAY); p->idleBottom = false;
        }
      }
    }

    if (p->y <= 0.5f * p->size) {
      p->y = 0.5f * p->size;
      if (p->vy < 0) { p->vy = 0.005f; p->idleTop = true; }
    }

    if (p->y >= rows - 0.5f * p->size) {
      p->y = rows - 0.5f * p->size;
      if (p->vy > 0) { p->vy = -0.005f; p->idleBottom = true; }
    }

    uint32_t color = SEGMENT.color_from_palette(p->hue, true, PALETTE_SOLID_WRAP, 0);
    uint8_t w = (W(color) * 255) >> 8;
    uint8_t r = (R(color) * 255) >> 8;
    uint8_t g = (G(color) * 255) >> 8;
    uint8_t b = (B(color) * 255) >> 8;

    float sizeSq = p->size * p->size;
    float fracX = p->x - floorf(p->x);
    float fracY = p->y - floorf(p->y);
    int centerX = (int)floorf(p->x);
    int centerY = (int)floorf(p->y);

    for (int dy = -(int)p->size - 1; dy <= (int)p->size + 1; dy++) {
      for (int dx = -(int)p->size - 1; dx <= (int)p->size + 1; dx++) {
        int px = centerX + dx;
        int py = centerY + dy;
        if (px < 0 || px >= cols || py < 0 || py >= rows) continue;
        float subDx = dx - fracX;
        float subDy = dy - fracY;
        float distSq = subDx * subDx + subDy * subDy;
        if (distSq < sizeSq) {
          float intensity = 1.0f - (distSq / sizeSq);
          intensity = intensity * intensity;
          uint8_t bw = (uint8_t)(w * intensity);
          uint8_t br = (uint8_t)(r * intensity);
          uint8_t bg = (uint8_t)(g * intensity);
          uint8_t bb = (uint8_t)(b * intensity);
          uint32_t existing = SEGMENT.getPixelColorXY(px, py);
          uint32_t newColor = RGBW32(br, bg, bb, bw);
          SEGMENT.setPixelColorXY(px, py, color_add(existing, newColor, preserveColorRatio ? true : false));
        }
      }
    }
  }
}
static constexpr const char* _data_FX_MODE_2D_LAVALAMP = "Lava Lamp@,# of blobs,Blob size,H. Damping,,,Attract,Keep Color Ratio;;!;2;ix=64,c2=192,o2=1,o3=1,pal=47";

static void drawMagma(const uint16_t width, const uint16_t height, float *ff_y, float *ff_z, uint8_t *shiftHue) {
  constexpr uint8_t magmaDeltaValue = 12U;
  constexpr uint8_t magmaDeltaHue   = 10U;
  uint16_t ff_y_int = (uint16_t)*ff_y;
  uint16_t ff_z_int = (uint16_t)*ff_z;

  for (uint16_t i = 0; i < width; i++) {
    for (uint16_t j = 0; j < height; j++) {
      uint8_t noise = perlin8(i * magmaDeltaValue, (j + ff_y_int + hw_random8(2)) * magmaDeltaHue, ff_z_int);
      uint8_t paletteIndex = qsub8(noise, shiftHue[j]);
      CRGB col = SEGMENT.color_from_palette(paletteIndex, false, PALETTE_SOLID_WRAP, 0);
      SEGMENT.addPixelColorXY(i, height - 1 - j, col);
    }
  }
}

static void drawLavaBombs(const uint16_t width, const uint16_t height, float *particleData, float gravity, uint8_t particleCount) {
  for (uint16_t i = 0; i < particleCount; i++) {
    uint16_t idx = i * 4;
    particleData[idx + 3] -= gravity;
    particleData[idx + 0] += particleData[idx + 2];
    particleData[idx + 1] += particleData[idx + 3];

    float posX = particleData[idx + 0];
    float posY = particleData[idx + 1];

    if (posY > height + height / 4) {
      particleData[idx + 3] = -particleData[idx + 3] * 0.8f;
    }

    if (posY < (float)(height / 8) - 1.0f || posX < 0 || posX >= width) {
      particleData[idx + 0] = hw_random(0, width * 100) / 100.0f;
      particleData[idx + 1] = hw_random(0, height * 25) / 100.0f;
      particleData[idx + 2] = hw_random(-75, 75) / 100.0f;
      float baseVelocity = hw_random(60, 120) / 100.0f;
      if (hw_random8() < 50) baseVelocity *= 1.6f;
      particleData[idx + 3] = baseVelocity;
      continue;
    }

    int16_t xi = (int16_t)posX;
    int16_t yi = (int16_t)posY;

    if (xi >= 0 && xi < width && yi >= 0 && yi < height) {
      uint8_t randomIndex = hw_random8(64, 128);
      CRGB pcolor = ColorFromPalette(SEGPALETTE, randomIndex, 255, LINEARBLEND);
      float xf = posX - xi;
      float yf = posY - yi;
      float ix = 1.0f - xf;
      float iy = 1.0f - yf;
      uint8_t w0 = 255 * ix * iy;
      uint8_t w1 = 255 * xf * iy;
      uint8_t w2 = 255 * ix * yf;
      uint8_t w3 = 255 * xf * yf;
      int16_t yFlipped = height - 1 - yi;
      SEGMENT.addPixelColorXY(xi, yFlipped, pcolor.scale8(w0));
      if (xi + 1 < width) SEGMENT.addPixelColorXY(xi + 1, yFlipped, pcolor.scale8(w1));
      if (yFlipped - 1 >= 0) SEGMENT.addPixelColorXY(xi, yFlipped - 1, pcolor.scale8(w2));
      if (xi + 1 < width && yFlipped - 1 >= 0) SEGMENT.addPixelColorXY(xi + 1, yFlipped - 1, pcolor.scale8(w3));
    }
  }
}

static void mode_2D_magma(void) {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const uint16_t width = SEG_W;
  const uint16_t height = SEG_H;
  const uint8_t MAGMA_MAX_PARTICLES = width / 2;
  if (MAGMA_MAX_PARTICLES < 2) FX_FALLBACK_STATIC;
  constexpr size_t SETTINGS_SUM_BYTES = 4;

  const uint16_t dataSize = (MAGMA_MAX_PARTICLES * 4 + 2) * sizeof(float) + height * sizeof(uint8_t) + SETTINGS_SUM_BYTES;
  if (!SEGENV.allocateData(dataSize)) FX_FALLBACK_STATIC;

  float* particleData = reinterpret_cast<float*>(SEGENV.data);
  float* ff_y = &particleData[MAGMA_MAX_PARTICLES * 4];
  float* ff_z = &particleData[MAGMA_MAX_PARTICLES * 4 + 1];
  uint32_t* settingsSumPtr = reinterpret_cast<uint32_t*>(&particleData[MAGMA_MAX_PARTICLES * 4 + 2]);
  uint8_t* shiftHue = reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(settingsSumPtr) + SETTINGS_SUM_BYTES);

  uint32_t settingsKey = (uint32_t)SEGMENT.speed | ((uint32_t)SEGMENT.intensity << 8) |
      ((uint32_t)SEGMENT.custom1 << 16) | ((uint32_t)SEGMENT.custom2 << 24);
  bool settingsChanged = (*settingsSumPtr != settingsKey);

  if (SEGENV.call == 0 || settingsChanged) {
    uint16_t intensity = SEGMENT.intensity;
    uint16_t fadeRange = map(intensity, 0, 255, height / 3, height);
    for (uint16_t j = 0; j < height; j++) {
      if (j < fadeRange) {
        if (fadeRange > 1) shiftHue[j] = (uint8_t)(j * 255 / (fadeRange - 1));
        else shiftHue[j] = 0;
      } else {
        shiftHue[j] = 255;
      }
    }
    for (uint16_t i = 0; i < MAGMA_MAX_PARTICLES; i++) {
      uint16_t idx = i * 4;
      particleData[idx + 0] = hw_random(0, width * 100) / 100.0f;
      particleData[idx + 1] = hw_random(0, height * 25) / 100.0f;
      particleData[idx + 2] = hw_random(-75, 75) / 100.0f;
      float baseVelocity = hw_random(60, 120) / 100.0f;
      if (hw_random8() < 50) baseVelocity *= 1.6f;
      particleData[idx + 3] = baseVelocity;
    }
    *ff_y = 0.0f;
    *ff_z = 0.0f;
    *settingsSumPtr = settingsKey;
  }

  if (!shiftHue) FX_FALLBACK_STATIC;

  float speedfactor = SEGMENT.speed / 255.0f;
  speedfactor = speedfactor * speedfactor * 1.5f;
  if (speedfactor < 0.001f) speedfactor = 0.001f;

  float gravity = map(SEGMENT.custom2, 0, 255, 5, 20) / 100.0f;
  uint8_t particleCount = map(SEGMENT.custom1, 0, 255, 0, MAGMA_MAX_PARTICLES);
  particleCount = constrain(particleCount, 0, MAGMA_MAX_PARTICLES);

  if (SEGMENT.check2) {
    drawMagma(width, height, ff_y, ff_z, shiftHue);
    SEGMENT.fadeToBlackBy(70);
    if (particleCount > 0) drawLavaBombs(width, height, particleData, gravity, particleCount);
  } else {
    if (particleCount > 0) drawLavaBombs(width, height, particleData, gravity, particleCount);
    SEGMENT.fadeToBlackBy(70);
    drawMagma(width, height, ff_y, ff_z, shiftHue);
  }

  *ff_y += speedfactor * 2.0f;
  *ff_z += speedfactor;
  SEGENV.step++;
}
static constexpr const char* _data_FX_MODE_2D_MAGMA = "Magma@Flow rate,Magma height,Lava bombs,Gravity,,,Bombs in front;;!;2;ix=192,c2=32,o2=1,pal=35";

struct Ant {
  unsigned long lastBumpUpdate;
  bool hasFood;
  float velocity;
  float position;
};

constexpr unsigned MAX_ANTS = 32;
constexpr float MIN_COLLISION_TIME_MS = 2.0f;
constexpr float VELOCITY_MIN = 2.0f;
constexpr float VELOCITY_MAX = 10.0f;
constexpr unsigned ANT_SIZE_MIN = 1;
constexpr unsigned ANT_SIZE_MAX = 20;

static uint32_t getFoodColor(uint32_t antColor, uint32_t backgroundColor) {
  if (antColor == WHITE)
    return (backgroundColor == YELLOW) ? GRAY : YELLOW;
  return (backgroundColor == WHITE) ? YELLOW : WHITE;
}

static void handleBoundary(Ant& ant, float& position, bool gatherFood, bool atStart, unsigned long currentTime) {
  if (gatherFood) {
    position = atStart ? 0.0f : 1.0f;
    ant.velocity = -ant.velocity;
    ant.lastBumpUpdate = currentTime;
    ant.position = position;
    ant.hasFood = atStart;
  } else {
    position = atStart ? 1.0f : 0.0f;
    ant.lastBumpUpdate = currentTime;
    ant.position = position;
  }
}

static uint32_t getAntColor(int antIndex, int numAnts, bool usePalette) {
  if (usePalette)
    return SEGMENT.color_from_palette(antIndex * 255 / numAnts, false, (paletteBlend == 1 || paletteBlend == 3), 255);
  return (antIndex % 3 == 1) ? SEGCOLOR(0) : SEGCOLOR(2);
}

static void renderAntPixel(int pixelIndex, int pixelOffset, int antSize, const Ant& ant, uint32_t antColor, uint32_t backgroundColor, bool gatherFood) {
  bool isMovingBackward = (ant.velocity < 0);
  bool isFoodPixel = gatherFood && ant.hasFood && ((isMovingBackward && pixelOffset == 0) || (!isMovingBackward && pixelOffset == antSize - 1));
  if (isFoodPixel) {
    SEGMENT.setPixelColor(pixelIndex, getFoodColor(antColor, backgroundColor));
  } else {
    SEGMENT.setPixelColor(pixelIndex, antColor);
  }
}

static void mode_ants(void) {
  if (SEGLEN <= 1) FX_FALLBACK_STATIC;

  uint32_t backgroundColor = SEGCOLOR(1);
  unsigned dataSize = sizeof(Ant) * MAX_ANTS;
  if (!SEGENV.allocateData(dataSize)) FX_FALLBACK_STATIC;
  Ant* ants = reinterpret_cast<Ant*>(SEGENV.data);

  unsigned numAnts = min(1 + (SEGLEN * SEGMENT.intensity >> 12), MAX_ANTS);
  bool gatherFood = SEGMENT.check1;
  bool SmearMode = SEGMENT.check2;
  bool passBy = SEGMENT.check3 || gatherFood;
  unsigned antSize = map(SEGMENT.custom1, 0, 255, ANT_SIZE_MIN, ANT_SIZE_MAX) + (gatherFood ? 1 : 0);

  if (SEGENV.call == 0) {
    int confusedAntIndex = hw_random(0, numAnts);
    for (int i = 0; i < MAX_ANTS; i++) {
      ants[i].lastBumpUpdate = strip.now;
      float velocity = VELOCITY_MIN + (VELOCITY_MAX - VELOCITY_MIN) * hw_random16(1000, 5000) / 5000.0f;
      ants[i].velocity = (i == confusedAntIndex) ? -velocity : velocity;
      ants[i].position = hw_random16(0, 10000) / 10000.0f;
      ants[i].hasFood = false;
    }
  }

  float timeConversionFactor = float(scale8(8, 255 - SEGMENT.speed) + 1) * 20000.0f;
  if (!SmearMode) SEGMENT.fill(backgroundColor);

  for (int i = 0; i < numAnts; i++) {
    float timeSinceLastUpdate = float(int(strip.now - ants[i].lastBumpUpdate)) / timeConversionFactor;
    float newPosition = ants[i].position + ants[i].velocity * timeSinceLastUpdate;

    if (newPosition < -0.5f || newPosition > 1.5f) {
      newPosition = ants[i].position = hw_random16(0, 10000) / 10000.0f;
      ants[i].lastBumpUpdate = strip.now;
    }

    if (newPosition <= 0.0f && ants[i].velocity < 0.0f) {
      handleBoundary(ants[i], newPosition, gatherFood, true, strip.now);
    } else if (newPosition >= 1.0f && ants[i].velocity > 0.0f) {
      handleBoundary(ants[i], newPosition, gatherFood, false, strip.now);
    }

    if (!passBy) {
      for (int j = i + 1; j < numAnts; j++) {
        if (fabsf(ants[j].velocity - ants[i].velocity) < 0.001f) continue;
        float timeOffset = float(int(ants[j].lastBumpUpdate - ants[i].lastBumpUpdate));
        float collisionTime = (timeConversionFactor * (ants[i].position - ants[j].position) + ants[i].velocity * timeOffset) / (ants[j].velocity - ants[i].velocity);
        float timeSinceJ = float(int(strip.now - ants[j].lastBumpUpdate));
        if (collisionTime > MIN_COLLISION_TIME_MS && collisionTime < timeSinceJ) {
          float adjustedTime = (collisionTime + float(int(ants[j].lastBumpUpdate - ants[i].lastBumpUpdate))) / timeConversionFactor;
          ants[i].position += ants[i].velocity * adjustedTime;
          ants[j].position = ants[i].position;
          unsigned long collisionMoment = static_cast<unsigned long>(collisionTime + 0.5f) + ants[j].lastBumpUpdate;
          ants[i].lastBumpUpdate = collisionMoment;
          ants[j].lastBumpUpdate = collisionMoment;
          if (fabsf(ants[i].velocity) > fabsf(ants[j].velocity)) ants[i].velocity = -ants[i].velocity;
          else ants[j].velocity = -ants[j].velocity;
          newPosition = ants[i].position + ants[i].velocity * float(int(strip.now - ants[i].lastBumpUpdate)) / timeConversionFactor;
        }
      }
    }

    newPosition = constrain(newPosition, 0.0f, 1.0f);
    unsigned pixelPosition = roundf(newPosition * (SEGLEN - 1));
    uint32_t antColor = getAntColor(i, numAnts, SEGMENT.palette != 0);

    for (int pixelOffset = 0; pixelOffset < antSize; pixelOffset++) {
      unsigned currentPixel = pixelPosition + pixelOffset;
      if (currentPixel >= SEGLEN) break;
      renderAntPixel(currentPixel, pixelOffset, antSize, ants[i], antColor, backgroundColor, gatherFood);
    }

    ants[i].lastBumpUpdate = strip.now;
    ants[i].position = newPosition;
  }
  SEGMENT.blur(SEGMENT.custom2>>1);
}
static constexpr const char* _data_FX_MODE_ANTS = "Ants@Ant speed,# of ants,Ant size,Blur,,Gathering food,Smear,Pass by;!,!,!;!;1;sx=192,ix=255,c1=32,c2=0,o1=1,o3=1";

static void mode_2D_perlinscape(void) {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const uint16_t width = SEG_W;
  const uint16_t height = SEG_H;
  if (!SEGENV.allocateData(5 * sizeof(int32_t) + sizeof(uint32_t))) FX_FALLBACK_STATIC;

  uint32_t speedMult = map(SEGMENT.speed, 0, 255, 1, 30);
  uint32_t t = strip.now / 10;
  uint8_t  Xmult = map(SEGMENT.custom1, 0, 255, 0, 64);
  uint8_t  Ymult = map(SEGMENT.custom2, 0, 255, 0, 64);

  int32_t &offX = *(reinterpret_cast<int32_t*>(SEGENV.data) + 0);
  int32_t &offY = *(reinterpret_cast<int32_t*>(SEGENV.data) + 1);
  int32_t &stepX = *(reinterpret_cast<int32_t*>(SEGENV.data) + 2);
  int32_t &stepY = *(reinterpret_cast<int32_t*>(SEGENV.data) + 3);
  int32_t &angle = *(reinterpret_cast<int32_t*>(SEGENV.data) + 4);
  uint32_t &prevT = *(reinterpret_cast<uint32_t*>(reinterpret_cast<int32_t*>(SEGENV.data) + 5));

  if (SEGENV.call == 0) {
    SEGENV.aux0 = hw_random16(5000, 10000);
    SEGENV.aux1 = 0;
    offX = 0; offY = 0;
    stepX = 256; stepY = 256;
    angle = 0; prevT = t;
  }

  if (SEGMENT.check1 && (strip.now - SEGENV.step > SEGENV.aux0)) {
    SEGENV.aux0 = hw_random16(5000, 10000);
    SEGENV.aux1 = hw_random8(8);
    SEGENV.step = strip.now;
  }

  static const int16_t direction[8][2] = {
    {   0, -256}, { 256, -256}, { 256,    0}, { 256,  256},
    {   0,  256}, {-256,  256}, {-256,    0}, {-256, -256},
  };

  int16_t targetX = direction[SEGENV.aux1][0];
  int16_t targetY = direction[SEGENV.aux1][1];

  stepX += ((targetX - stepX) * 13) >> 8;
  stepY += ((targetY - stepY) * 13) >> 8;

  uint32_t udt = strip.now - prevT;
  int32_t dt = (udt > 500) ? 0 : (int32_t)udt;
  offX += (stepX * dt * speedMult) >> 14;
  offY += (stepY * dt * speedMult) >> 14;
  prevT = strip.now;

  int32_t tX = static_cast<int32_t>(static_cast<uint16_t>(offX) << 1U);
  int32_t tY = static_cast<int32_t>(static_cast<uint16_t>(offY) << 1U);

  int32_t cosA = 1024;
  int32_t sinA = 0;

  if (SEGMENT.custom3 > 0) {
    int32_t dirOffset = 0;
    if (!SEGMENT.check1) {
      angle = ((angle + (int32_t)SEGMENT.custom3 * dt) & 0xFFFF);
    } else {
      dirOffset = atan2_16(stepY, stepX);
      int8_t rotDir = (stepX >= 0) ? 1 : -1;
      angle = ((angle + rotDir * (int32_t)SEGMENT.custom3 * dt) & 0xFFFF);
    }
    cosA = cos16_t((uint16_t)(angle + dirOffset)) >> 5;
    sinA = sin16_t((uint16_t)(angle + dirOffset)) >> 5;
  }

  constexpr uint16_t colorOffX = 300, colorOffY = 300;
  int32_t cx256 = (int32_t)width  * 128;
  int32_t cy256 = (int32_t)height * 128;
  int32_t scale_q8 = (int32_t)map(SEGMENT.intensity, 0, 255, 10, 200) * 256 / 100;

  for (uint16_t x = 0; x < width; x++) {
    for (uint16_t y = 0; y < height; y++) {
      int32_t dx256 = (int32_t)x * 256 - cx256;
      int32_t dy256 = (int32_t)y * 256 - cy256;
      int32_t rx256 = ((cosA * dx256 - sinA * dy256) >> 10) + cx256;
      int32_t ry256 = ((sinA * dx256 + cosA * dy256) >> 10) + cy256;
      int32_t scaled_x = int32_t((int64_t(rx256) * Xmult * scale_q8) >> 16);
      int32_t scaled_y = int32_t((int64_t(ry256) * Ymult * scale_q8) >> 16);

      if (SEGMENT.palette == 0) {
        SEGMENT.setPixelColorXY(x, y, perlin8(scaled_x + tX, scaled_y + tY, t), perlin8(scaled_x + tX, scaled_y + tY + colorOffY), perlin8(scaled_x + tX + colorOffX, scaled_y + tY));
      } else {
        uint8_t paletteIndex = perlin8(scaled_x + tX, scaled_y + tY, t);
        uint8_t brightness = perlin8(scaled_x + tX + colorOffX, scaled_y + tY + colorOffY);
        SEGMENT.setPixelColorXY(x, y, SEGMENT.color_from_palette(paletteIndex, false, PALETTE_SOLID_WRAP, brightness));
      }
    }
  }
}
static constexpr const char* _data_FX_MODE_2D_PERLINSCAPE = "Perlinscape@!,Zoom (In/Out),X multiplier,Y multiplier,Rotation speed,Random direction;;!;2;c3=0,o1=1,pal=0";

#define DISSOLVE_PHASE          (SEGENV.aux0 & 0xFF)
#define DISSOLVE_DONE           ((SEGENV.aux0 >> 8) & 0x01)
#define DISSOLVE_PREV_LAST_ONE  ((SEGENV.aux0 >> 9) & 0x01)
#define SET_PHASE(p)            (SEGENV.aux0 = (SEGENV.aux0 & 0xFF00) | (p))
#define SET_DONE(d)             (SEGENV.aux0 = (SEGENV.aux0 & 0xFEFF) | ((d) << 8))
#define SET_PREV_LAST_ONE(d)    (SEGENV.aux0 = (SEGENV.aux0 & 0xFDFF) | ((d) << 9))

static void mode_dissolveplus(void) {
  unsigned dataSize = sizeof(uint32_t) * (SEGLEN + 1);
  if (!SEGENV.allocateData(dataSize)) FX_FALLBACK_STATIC;
  uint32_t* pixels = reinterpret_cast<uint32_t*>(SEGENV.data);
  uint32_t& storedBg = pixels[SEGLEN];

  constexpr unsigned PHASE_FILL = 0;
  constexpr unsigned PHASE_DISSOLVE = 1;
  constexpr unsigned PHASE_FILL_SURVIVOR = 2;
  constexpr unsigned PHASE_DISSOLVE_SURVIVOR = 3;
  constexpr unsigned PHASE_PAUSE_SURVIVOR = 4;

  bool lastOneMode = SEGMENT.check3;

  if (SEGENV.call == 0) {
    for (unsigned i = 0; i < SEGLEN; i++) pixels[i] = SEGCOLOR(1);
    storedBg = SEGCOLOR(1);
    SET_PHASE(PHASE_DISSOLVE);
    SEGENV.aux1 = hw_random16(SEGLEN);
    SET_DONE(0);
    SET_PREV_LAST_ONE(lastOneMode ? 1 : 0);
  } else if (storedBg != SEGCOLOR(1)) {
    for (unsigned i = 0; i < SEGLEN; i++) {
      if (pixels[i] == storedBg) pixels[i] = SEGCOLOR(1);
    }
    storedBg = SEGCOLOR(1);
  }

  if ((bool)DISSOLVE_PREV_LAST_ONE != lastOneMode) {
    if (lastOneMode) {
      SET_PHASE(PHASE_DISSOLVE);
      unsigned attempts = 0;
      do {
        SEGENV.aux1 = hw_random16(SEGLEN);
        attempts++;
      } while (pixels[SEGENV.aux1] == SEGCOLOR(1) && attempts < SEGLEN);
    } else {
      if (DISSOLVE_PHASE == PHASE_DISSOLVE_SURVIVOR) SET_PHASE(PHASE_DISSOLVE);
      else if (DISSOLVE_PHASE == PHASE_FILL_SURVIVOR) SET_PHASE(PHASE_FILL);
    }
    SET_DONE(0);
    SEGENV.step = 0;
    SET_PREV_LAST_ONE(lastOneMode ? 1 : 0);
  }

  if (DISSOLVE_PHASE == PHASE_PAUSE_SURVIVOR) {
    uint16_t lastOneDelay = SEGMENT.custom2 << 1;
    if (lastOneDelay < 1) lastOneDelay = 1;
    bool freezeForever = lastOneMode && SEGMENT.custom2 == 255;
    if (freezeForever) { SEGENV.step++; return; }
    if (SEGENV.step >= lastOneDelay) {
      SEGENV.step = 0;
      SET_PHASE(PHASE_FILL_SURVIVOR);
      SET_DONE(0);
    } else SEGENV.step++;
    for (unsigned i = 0; i < SEGLEN; i++) SEGMENT.setPixelColor(i, pixels[i]);
    return;
  }

  bool filling = (DISSOLVE_PHASE == PHASE_FILL || DISSOLVE_PHASE == PHASE_FILL_SURVIVOR);
  bool forceComplete = lastOneMode && (DISSOLVE_PHASE == PHASE_FILL_SURVIVOR || DISSOLVE_PHASE == PHASE_DISSOLVE_SURVIVOR);

  for (unsigned j = 0; j <= SEGLEN / 15; j++) {
    if (hw_random8() <= (filling ? SEGMENT.custom1 : SEGMENT.intensity)) {
      for (size_t times = 0; times < 10; times++) {
        unsigned i = hw_random16(SEGLEN);
        if (lastOneMode && DISSOLVE_PHASE == PHASE_DISSOLVE_SURVIVOR && i == SEGENV.aux1) continue;

        if (filling) {
          if (pixels[i] == storedBg) {
            uint32_t c;
            if (SEGMENT.check1) {
              uint8_t pId = SEGMENT.palette;
              c = (pId == 0) ? SEGMENT.color_wheel(hw_random8()) : SEGMENT.color_from_palette(hw_random16(SEGLEN), true, PALETTE_SOLID_WRAP, 0);
              if (c == SEGCOLOR(1)) c ^= 0x00000001;
              pixels[i] = c;
            } else {
              c = SEGMENT.color_from_palette(i, true, PALETTE_SOLID_WRAP, 0);
              if (c == SEGCOLOR(1)) c ^= 0x00000001;
              pixels[i] = c;
            }
            break;
          }
        } else {
          if (pixels[i] != storedBg) {
            uint8_t fadeRate = SEGENV.custom3;
            if (fadeRate > 0) {
              uint32_t c = color_blend(pixels[i], SEGCOLOR(1), fadeRate << 2);
              pixels[i] = c;
            } else {
              pixels[i] = storedBg;
            }
            break;
          }
        }
      }
    }
  }

  if (lastOneMode && (DISSOLVE_PHASE == PHASE_FILL_SURVIVOR || DISSOLVE_PHASE == PHASE_DISSOLVE_SURVIVOR)) {
    if (pixels[SEGENV.aux1] == SEGCOLOR(1)) {
      uint32_t c;
      if (SEGMENT.check1) {
        uint8_t pId = SEGMENT.palette;
        c = (pId == 0) ? SEGMENT.color_wheel(hw_random8()) : SEGMENT.color_from_palette(hw_random16(SEGLEN), true, PALETTE_SOLID_WRAP, 0);
      } else {
        c = SEGMENT.color_from_palette(SEGENV.aux1, true, PALETTE_SOLID_WRAP, 0);
      }
      if (c == SEGCOLOR(1)) c ^= 0x00000001;
      pixels[SEGENV.aux1] = c;
    }
  }

  unsigned incompletePixels = 0;
  for (unsigned i = 0; i < SEGLEN; i++) {
    SEGMENT.setPixelColor(i, pixels[i]);
    if (SEGMENT.check2 || forceComplete) {
      if (lastOneMode && DISSOLVE_PHASE == PHASE_DISSOLVE_SURVIVOR && i == SEGENV.aux1) continue;
      if (filling) {
        if (pixels[i] == storedBg) incompletePixels++;
      } else {
        if (pixels[i] != storedBg) incompletePixels++;
      }
    }
  }

  if ((SEGMENT.check2 || forceComplete) && incompletePixels == 0 && !DISSOLVE_DONE) {
    SET_DONE(1);
    SEGENV.step = 0;
  }

  bool stepReady = (DISSOLVE_DONE || (!SEGMENT.check2 && !forceComplete)) && SEGENV.step > (255 - SEGMENT.speed) + 15U;

  if (stepReady) {
    SEGENV.step = 0;
    SET_DONE(0);
    if (!lastOneMode) {
      SET_PHASE(DISSOLVE_PHASE == PHASE_FILL ? PHASE_DISSOLVE : PHASE_FILL);
    } else {
      switch (DISSOLVE_PHASE) {
        case PHASE_FILL: SET_PHASE(PHASE_DISSOLVE); break;
        case PHASE_DISSOLVE: SET_PHASE(PHASE_FILL_SURVIVOR); break;
        case PHASE_FILL_SURVIVOR: {
          unsigned attempts = 0;
          do {
            SEGENV.aux1 = hw_random16(SEGLEN);
            attempts++;
          } while (pixels[SEGENV.aux1] == SEGCOLOR(1) && attempts < SEGLEN);
          SET_PHASE(PHASE_DISSOLVE_SURVIVOR);
          break;
        }
        case PHASE_DISSOLVE_SURVIVOR: SET_PHASE(PHASE_PAUSE_SURVIVOR); break;
        case PHASE_PAUSE_SURVIVOR: SET_PHASE(PHASE_FILL_SURVIVOR); break;
      }
    }
  } else SEGENV.step++;
}
#undef DISSOLVE_PHASE
#undef DISSOLVE_DONE
#undef DISSOLVE_PREV_LAST_ONE
#undef SET_PHASE
#undef SET_DONE
#undef SET_PREV_LAST_ONE

static constexpr const char* _data_FX_MODE_DISSOLVEPLUS = "Dissolve Plus@Repeat speed,Dissolve speed,Fill speed,Last one delay,Fade rate,Random,Complete,Last one;!,!;!;;o2=1";

// AI: below section was generated by an AI
constexpr int32_t  JACK_BODY_ASPECT        = 294;
constexpr int32_t  JACK_STEM_BASE          = -200;
constexpr int32_t  JACK_STEM_HALF_W        = 32;
constexpr int32_t  JACK_STEM_LEAN          = 40;
constexpr int32_t  JACK_EYE_X              = 100;
constexpr int32_t  JACK_EYE_TOP            = -150;
constexpr int32_t  JACK_EYE_BOTTOM         = -40;
constexpr int32_t  JACK_EYE_HALF_W         = 58;
constexpr int32_t  JACK_NOSE_TOP           = -25;
constexpr int32_t  JACK_NOSE_BOTTOM        = 55;
constexpr int32_t  JACK_NOSE_HALF_W        = 34;
constexpr int32_t  JACK_MOUTH_HALF_W       = 180;
constexpr int32_t  JACK_MOUTH_TOP          = 70;
constexpr int32_t  JACK_MOUTH_SMILE        = 35;
constexpr int32_t  JACK_MOUTH_SHUT         = 40;
constexpr int32_t  JACK_MOUTH_OPEN         = 80;
constexpr int32_t  JACK_TOOTH_X            = 75;
constexpr int32_t  JACK_TOOTH_HALF_W       = 22;
constexpr int32_t  JACK_TOOTH_LEN          = 115;
constexpr int32_t  JACK_FLAME_V            = 110;
constexpr int32_t  JACK_FLAME_FALLOFF      = 50;
constexpr int32_t  JACK_RIM_DARKEN         = 110;
constexpr uint8_t  JACK_RIB_DEPTH          = 100;
constexpr uint8_t  JACK_SKIN_AMBIENT       = 85;
constexpr uint32_t JACK_SKIN_COLOR         = 0xFF6000;
constexpr uint32_t JACK_STEM_COLOR         = 0x3A7A16;
constexpr uint32_t JACK_FLAME_BRIGHT       = 0xFFD848;
constexpr uint32_t JACK_FLAME_DIM          = 0xFF8410;
constexpr uint32_t JACK_MAX_DT             = 100;
constexpr uint32_t JACK_MOUTH_RATE_MIN     = 64;
constexpr uint32_t JACK_MOUTH_RATE_STEP    = 3;
constexpr uint32_t JACK_MOUTH_ATTACK       = 12;
constexpr uint32_t JACK_MOUTH_RELEASE      = 4;
constexpr uint8_t  JACK_CHOMP_REST         = 48;
constexpr uint8_t  JACK_TALK_PAUSE         = 100;
constexpr uint8_t  JACK_TALK_REST          = 100;
constexpr uint8_t  JACK_FLARE_GAIN         = 160;
constexpr uint32_t JACK_FLARE_DECAY        = 128;
constexpr float    JACK_SILENCE_LEVEL      = 2.0f;
constexpr uint32_t JACK_SILENCE_TIMEOUT_MS = 3000;

enum JackMaterial : uint8_t { JACK_BACKGROUND, JACK_SKIN, JACK_STEM, JACK_LIGHT };

struct JackState {
  uint32_t lastFrame;
  uint32_t lastSound;
  uint32_t phase;
  uint16_t mouthOpen;
  uint16_t flare;
};

static uint8_t jackMaterialAt(int32_t u, int32_t v, int32_t stemTop, int32_t mouthHeight) {
  if (v < JACK_STEM_BASE && v >= stemTop) {
    int32_t lean = (JACK_STEM_BASE - v) * JACK_STEM_LEAN / 256;
    if (abs(u - lean) <= JACK_STEM_HALF_W) return JACK_STEM;
  }
  if (u * u + v * v > 65536) return JACK_BACKGROUND;
  int32_t au = abs(u);
  if (v >= JACK_EYE_TOP && v <= JACK_EYE_BOTTOM && abs(au - JACK_EYE_X) * (JACK_EYE_BOTTOM - JACK_EYE_TOP) <= JACK_EYE_HALF_W * (v - JACK_EYE_TOP)) return JACK_LIGHT;
  if (v >= JACK_NOSE_TOP && v <= JACK_NOSE_BOTTOM && au * (JACK_NOSE_BOTTOM - JACK_NOSE_TOP) <= JACK_NOSE_HALF_W * (v - JACK_NOSE_TOP)) return JACK_LIGHT;
  if (au < JACK_MOUTH_HALF_W) {
    int32_t profile = 256 - au * au * 256 / (JACK_MOUTH_HALF_W * JACK_MOUTH_HALF_W);
    int32_t top = JACK_MOUTH_TOP + JACK_MOUTH_SMILE * profile / 256;
    int32_t height = mouthHeight * profile / 256;
    int32_t bottom = top + height;
    if (v >= top && v <= bottom) {
      int32_t tooth = height * JACK_TOOTH_LEN / 256;
      if (abs(au - JACK_TOOTH_X) < JACK_TOOTH_HALF_W && v < top + tooth) return JACK_SKIN;
      if (au < JACK_TOOTH_HALF_W && v > bottom - tooth) return JACK_SKIN;
      return JACK_LIGHT;
    }
  }
  return JACK_SKIN;
}

static void mode_2D_jackolantern(void) {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  if (!SEGENV.allocateData(sizeof(JackState))) FX_FALLBACK_STATIC;
  JackState* state = reinterpret_cast<JackState*>(SEGENV.data);

  int cols = SEG_W;
  int rows = SEG_H;
  uint32_t now = strip.now;

  if (SEGENV.call == 0) {
    state->lastFrame = now;
    state->lastSound = now - JACK_SILENCE_TIMEOUT_MS;
    state->phase = 0;
    state->mouthOpen = 0;
    state->flare = 0;
  }
  uint32_t dt = min(now - state->lastFrame, JACK_MAX_DT);
  state->lastFrame = now;

  um_data_t *um_data;
  bool haveAudio = UsermodManager::getUMData(&um_data, USERMOD_ID_AUDIOREACTIVE);
  uint8_t volume = 0;
  bool peak = false;
  if (haveAudio) {
    float volumeSmth = *(float*)um_data->u_data[0];
    peak = *(uint8_t*)um_data->u_data[3];
    if (volumeSmth > JACK_SILENCE_LEVEL) state->lastSound = now;
    volume = constrain(int(volumeSmth * float(SEGMENT.custom2 + 16) / 128.0f), 0, 255);
  }
  bool hearing = haveAudio && (now - state->lastSound < JACK_SILENCE_TIMEOUT_MS);

  uint8_t target = 0;
  if (hearing) {
    target = volume;
  } else if (!haveAudio || SEGMENT.check2) {
    state->phase += dt * (JACK_MOUTH_RATE_MIN + SEGMENT.speed * JACK_MOUTH_RATE_STEP);
    if (SEGMENT.check1) {
      target = qsub8(sin8_t(uint8_t(state->phase >> 10)), JACK_CHOMP_REST) * 255 / (255 - JACK_CHOMP_REST);
    } else {
      uint8_t sentence = perlin8(uint16_t(state->phase >> 11));
      uint8_t syllable = perlin8(uint16_t(state->phase >> 8));
      if (sentence >= JACK_TALK_PAUSE) target = min(qsub8(syllable, JACK_TALK_REST) * 2, 255);
    }
  }
  int32_t diff = (int32_t(target) << 8) - state->mouthOpen;
  int32_t alpha = min(dt * (diff > 0 ? JACK_MOUTH_ATTACK : JACK_MOUTH_RELEASE), uint32_t(256));
  state->mouthOpen += diff * alpha / 256;
  int32_t mouthHeight = JACK_MOUTH_SHUT + (state->mouthOpen >> 8) * JACK_MOUTH_OPEN / 255;

  uint8_t fastNoise = perlin8(uint16_t(now << 1));
  uint8_t slowNoise = perlin8(uint16_t((now >> 1) + 0x8000));
  uint8_t level = 255 - scale8(255 - ((fastNoise * 3 + slowNoise) >> 2), SEGMENT.intensity);
  uint32_t flareFade = dt * JACK_FLARE_DECAY;
  state->flare = (state->flare > flareFade) ? state->flare - flareFade : 0;
  if (hearing) {
    state->flare = max(state->flare, uint16_t(scale8(volume, JACK_FLARE_GAIN) << 8));
    if (peak) state->flare = 255 << 8;
  }
  level += scale8(255 - level, state->flare >> 8);
  int32_t flameU = (int32_t(slowNoise) - 128) * SEGMENT.intensity / 512;
  uint8_t skinBri = JACK_SKIN_AMBIENT + scale8(255 - JACK_SKIN_AMBIENT, scale8(level, SEGMENT.custom1));

  bool customColors = SEGMENT.check3;
  uint32_t skinColor = customColors ? SEGCOLOR(0) : JACK_SKIN_COLOR;
  uint32_t lightColor = customColors ? SEGCOLOR(1) : JACK_FLAME_BRIGHT;
  uint32_t dimColor = customColors ? SEGCOLOR(1) : JACK_FLAME_DIM;
  uint32_t stemColor = customColors ? SEGCOLOR(2) : JACK_STEM_COLOR;

  int32_t ry = rows * 112;
  int32_t rx = cols * 128;
  if (rx * 256 > ry * JACK_BODY_ASPECT) {
    rx = ry * JACK_BODY_ASPECT / 256;
  } else {
    ry = rx * 256 / JACK_BODY_ASPECT;
  }
  int32_t stemH = ry * 2 / 7;
  int32_t top = (rows * 256 - 2 * ry - stemH) / 2;
  int32_t cx = cols * 128;
  int32_t cy = top + stemH + ry;
  int32_t invRx = (1 << 24) / rx;
  int32_t invRy = (1 << 24) / ry;
  int32_t stemTop = -256 - stemH * 256 / ry;
  unsigned lobes = (rx >= 6 * 256) ? 5 : 3;

  unsigned pixelCount = cols * rows;
  unsigned ss = (pixelCount <= 400) ? 4 : (pixelCount <= 1600) ? 2 : 1;
  unsigned samples = ss * ss;
  int32_t subU[4], subV[4];
  for (unsigned i = 0; i < ss; i++) {
    int32_t offset = int32_t((2 * i + 1) * 128 / ss) - 128;
    subU[i] = offset * invRx / 65536;
    subV[i] = offset * invRy / 65536;
  }

  int yStart = top / 256;
  int yEnd = min(rows - 1, int((top + 2 * ry + stemH) / 256));
  int xStart = (cx - rx) / 256;
  int xEnd = min(cols - 1, int((cx + rx) / 256));

  SEGMENT.fill(BLACK);
  for (int y = yStart; y <= yEnd; y++) {
    int32_t vc = (y * 256 + 128 - cy) * invRy / 65536;
    int32_t rowHalf = max(int32_t(sqrt32_bw(max(int32_t(0), 65536 - vc * vc))), int32_t(16));
    int32_t rowInv = 65536 / rowHalf;
    for (int x = xStart; x <= xEnd; x++) {
      int32_t uc = (x * 256 + 128 - cx) * invRx / 65536;
      unsigned nSkin = 0, nStem = 0, nLight = 0;
      for (unsigned j = 0; j < ss; j++) {
        for (unsigned i = 0; i < ss; i++) {
          switch (jackMaterialAt(uc + subU[i], vc + subV[j], stemTop, mouthHeight)) {
            case JACK_SKIN:  nSkin++;  break;
            case JACK_STEM:  nStem++;  break;
            case JACK_LIGHT: nLight++; break;
            default: break;
          }
        }
      }
      if (nSkin + nStem + nLight == 0) continue;

      uint32_t r = 0, g = 0, b = 0, w = 0;
      const auto addColor = [&](uint32_t c, unsigned n) { r += R(c) * n; g += G(c) * n; b += B(c) * n; w += W(c) * n; };
      if (nSkin) {
        int32_t d2 = min(uc * uc + vc * vc, int32_t(65536));
        uint8_t rim = 255 - d2 * JACK_RIM_DARKEN / 65536;
        int32_t lobeU = constrain(uc * rowInv / 256, int32_t(-256), int32_t(256));
        unsigned lobePos = ((lobeU + 256) * lobes) & 511;
        uint8_t bump = (sin8_t(lobePos >> 2) - 128) * 2;
        uint8_t ribs = 255 - scale8(JACK_RIB_DEPTH, 255 - bump);
        addColor(color_fade(skinColor, scale8(scale8(rim, ribs), skinBri)), nSkin);
      }
      if (nStem) addColor(stemColor, nStem);
      unsigned nOther = samples - nLight;
      uint32_t color = nOther ? RGBW32(r / nOther, g / nOther, b / nOther, w / nOther) : BLACK;
      if (nLight) {
        int32_t du = uc - flameU;
        int32_t dv = vc - JACK_FLAME_V;
        uint8_t falloff = min((du * du + dv * dv) * JACK_FLAME_FALLOFF / 65536, int32_t(255));
        uint8_t bri = scale8(level, 255 - falloff);
        uint32_t light = color_fade(color_blend(dimColor, lightColor, bri), bri);
        color = color_blend(color, light, min(nLight * 510 / samples, 255u));
      }
      SEGMENT.setPixelColorXY(x, y, color);
    }
  }
}
static constexpr const char* _data_FX_MODE_2D_JACKOLANTERN = "Jack-o-Lantern@Mouth speed,Flicker,Glow,Sensitivity,,Chomp,Animate in silence,Custom colors;Pumpkin,Light,Stem;;2v;sx=96,ix=128,c1=96,c2=128,o2=1";
// AI: end

// ============================================================================
// CUSTOM EFFECTS (34 effects, from 6. Вариант для wled.txt)
// Каждый эффект защищён проверкой is2D — на 1D-сегменте покажет статику.
// ============================================================================

static uint16_t mode_eff_01() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t val = sin8((x + y) * 25 - SEGENV.aux0 * 3);
      drawSym(x, y, CHSV(SEGENV.aux1 + (x + y) * 10, 255, val));
    }
  }
  SEGENV.aux0 += 3;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_02() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t val = sin8(x * 40 + y * 40 + SEGENV.aux0 * 4) > 128 ? 255 : 0;
      drawSym(x, y, CHSV(SEGENV.aux1, 150, val));
    }
  }
  SEGENV.aux0 += 4;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_03() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      float angle = atan2f(y - (rows / 2.0f - 0.5f), x - (cols / 2.0f - 0.5f));
      uint8_t ab = (angle + PI) * (255.0 / (2.0 * PI));
      uint8_t val = sin8(ab * 3 + SEGENV.aux0 * 4);
      drawSym(x, y, CHSV(SEGENV.aux1 + ab, 200, val));
    }
  }
  SEGENV.aux0 += 4;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_04() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t val = sin8(x * x + y * y + SEGENV.aux0);
      drawSym(x, y, CHSV(45, 255, val));
    }
  }
  SEGENV.aux0++;
  return FRAMETIME;
}

static uint16_t mode_eff_05() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      float a = atan2f(y, x);
      uint8_t ab = (a + PI) * 20;
      uint8_t d = sqrt16(x * x + y * y) * 10;
      uint8_t val = ((ab + SEGENV.aux0 / 4) % 40 < 20) ^
                    ((d - SEGENV.aux0 / 4) % 40 < 20) ? 255 : 0;
      drawSym(x, y, CHSV(SEGENV.aux1, 150, val));
    }
  }
  SEGENV.aux0 += 4;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_06() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  fadeToBlackBy(SEGMENT, SEGLEN, 30);
  drawSym(hw_random8() % (SEG_W / 2), hw_random8() % (SEG_H / 2),
          CHSV(hw_random8(), 200, 255));
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_07() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t val = sin8(x * 40 + SEGENV.aux0) + cos8(y * 40 + SEGENV.aux0);
      drawSym(x, y, CHSV(SEGENV.aux1, 255, val > 150 ? 255 : 0));
    }
  }
  SEGENV.aux0++;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_08() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t val = sin8(x * 15 + y * 15 + SEGENV.aux0 * 2);
      drawSym(x, y, CHSV(SEGENV.aux1 + x * 16 + y * 16, 255, val));
    }
  }
  SEGENV.aux0 += 2;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_09() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  SEGMENT.fill(BLACK);
  uint8_t x = (sin8(SEGENV.aux0 * 2) / 36) % (SEG_W / 2);
  uint8_t y = (cos8(SEGENV.aux0 * 3) / 36) % (SEG_H / 2);
  drawSym(x, y, CHSV(SEGENV.aux1, 200, 255));
  SEGENV.aux0 += 2;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_10() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      float a = atan2f(y, x);
      uint8_t ab = (a + PI) * 40.5;
      uint8_t val = sin8(ab * 5 + SEGENV.aux0 * 2);
      drawSym(x, y, CHSV(SEGENV.aux1, 200, val));
    }
  }
  SEGENV.aux0 += 2;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_11() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  uint8_t s = sin8(SEGENV.aux0) / 4;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t d = sqrt16(x * x + y * y) * s;
      drawSym(x, y, CHSV(SEGENV.aux1, 255, 255 - d));
    }
  }
  SEGENV.aux0++;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_12() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t val = sin8(x * 20 + sin8(y * 30 + SEGENV.aux0));
      drawSym(x, y, CHSV(SEGENV.aux1, 255, val));
    }
  }
  SEGENV.aux0++;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_13() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      drawSym(x, y, CHSV(SEGENV.aux1, 255,
                        (x + y + SEGENV.aux0 / 30) % 4 == 0 ? 255 : 0));
    }
  }
  SEGENV.aux0 += 30;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_14() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      drawSym(x, y, CHSV(SEGENV.aux1 + x * y * 4, 255,
                        sin8(SEGENV.aux0 + x * y)));
    }
  }
  SEGENV.aux0++;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_15() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  fadeToBlackBy(SEGMENT, SEGLEN, 60);
  for (uint8_t i = 0; i < 3; i++) {
    uint8_t rx = hw_random8() % (SEG_W / 2);
    uint8_t ry = hw_random8() % (SEG_H / 2);
    drawSym(rx, ry, CHSV(SEGENV.aux1 + rx * 10, 200, 255));
  }
  drawSym(3, 3, CHSV(SEGENV.aux1, 255, beatsin8(40, 0, 255)));
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_16() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  SEGMENT.fill(BLACK);
  uint8_t pos = map(sin8(SEGENV.aux0 * 4), 0, 255, 0, (SEG_W / 2) - 1);
  for (uint8_t i = 0; i <= pos; i++) {
    drawSym(i, i, CHSV(SEGENV.aux1, 255, 255));
    drawSym(i, 0, CHSV(SEGENV.aux1 + 80, 255, 255));
    drawSym(0, i, CHSV(SEGENV.aux1 + 160, 255, 255));
  }
  SEGENV.aux0 += 4;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_17() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t v = sin8(x * 20 + SEGENV.aux0) + cos8(y * 20 - SEGENV.aux0);
      drawSym(x, y, CHSV(v, 255, v));
    }
  }
  SEGENV.aux0++;
  return FRAMETIME;
}

static uint16_t mode_eff_18() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      drawSym(x, y, CHSV(SEGENV.aux1 + (x + y) * 5, 255,
                        cubicwave8(x * 20 + y * 20 + SEGENV.aux0)));
    }
  }
  SEGENV.aux0++;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_19() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  uint16_t slowOff = (SEGENV.aux0 * 2) / 3;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      drawSym(x, y, CHSV(SEGENV.aux1 + x * y, 200,
                        (x + y + (slowOff * 10 / 35)) % 8 * 32));
    }
  }
  SEGENV.aux0 += 2;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_20() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      drawSym(x, y, CHSV(SEGENV.aux1 + x * 5 + y * 5, 255,
                        sin8(x * y * 5 + SEGENV.aux0)));
    }
  }
  SEGENV.aux0++;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_21() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      drawSym(x, y, CHSV(SEGENV.aux1 + x * 40, 255,
                        y * 32 > sin8(x * 20 + SEGENV.aux0) ? 255 : 0));
    }
  }
  SEGENV.aux0++;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_22() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  SEGMENT.fill(BLACK);
  for (uint8_t i = 0; i < 4; i++) {
    uint8_t x = beatsin8(20 + i * 5, 0, (SEG_W / 2) - 1);
    uint8_t y = beatsin8(25 + i * 5, 0, (SEG_H / 2) - 1);
    drawSym(x, y, CHSV(SEGENV.aux1 + i * 40, 255, 255));
  }
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_23() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  uint16_t slowOff = (SEGENV.aux0 * 2) / 3;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t d = sqrt16(x * x + y * y) * 15;
      uint8_t val = sin8(d - slowOff * 8 + x * 20);
      drawSym(x, y, CHSV(SEGENV.aux1 + d, 255, val));
    }
  }
  SEGENV.aux0 += 2;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_24() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t v = sin8(x * 30 + sin8(y * 20 + SEGENV.aux0 / 2));
      drawSym(x, y, CHSV(SEGENV.aux1, 255, v > 180 ? 255 : 0));
    }
  }
  SEGENV.aux0 += 2;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_25() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  fadeToBlackBy(SEGMENT, SEGLEN, 20);
  uint8_t x = beatsin8(40, 0, (SEG_W / 2) - 1);
  uint8_t y = beatsin8(30, 0, (SEG_H / 2) - 1);
  drawSym(x, y, CHSV(SEGENV.aux1, 255, 255));
  drawSym((SEG_W / 2) - 1 - x, (SEG_H / 2) - 1 - y,
          CHSV(SEGENV.aux1 + 128, 255, 255));
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_26() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t v = sin8((x + y) * 40 - SEGENV.aux0 * 5) + hw_random8() % 60;
      drawSym(x, y, CHSV(SEGENV.aux1 + x * 5, 255, v));
    }
  }
  SEGENV.aux0 += 5;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_27() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      float a = atan2f(y, x);
      uint8_t v = sin8(a * 40 + SEGENV.aux0 * 4 + sin8(x * 20));
      drawSym(x, y, CHSV(SEGENV.aux1 + (int)(a * 20), 200, v));
    }
  }
  SEGENV.aux0 += 4;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_28() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t v = sin8(x * 50 + SEGENV.aux0) ^ cos8(y * 50 + SEGENV.aux0);
      drawSym(x, y, CHSV(SEGENV.aux1, 255, v));
    }
  }
  SEGENV.aux0++;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_29() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  fadeToBlackBy(SEGMENT, SEGLEN, 40);
  uint8_t x = hw_random8() % (SEG_W / 2);
  for (uint8_t y = 0; y < SEG_H / 2; y++) {
    drawSym(x, y, CHSV(SEGENV.aux1 + y * 20, 255,
                      sin8(y * 30 + SEGENV.aux0)));
  }
  SEGENV.aux0++;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_30() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  uint16_t slowOff = (SEGENV.aux0 * 2) / 3;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t v = sin8(max(x, y) * 50 - slowOff * 7);
      drawSym(x, y, CHSV(SEGENV.aux1 + max(x, y) * 15, 255, v));
    }
  }
  SEGENV.aux0 += 2;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_31() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t v = sin8(x * 25 + SEGENV.aux0) + sin8(y * 25 + SEGENV.aux0 / 2);
      drawSym(x, y, CHSV(SEGENV.aux1 + v, 255, v));
    }
  }
  SEGENV.aux0++;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_32() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  uint16_t slowOff = (SEGENV.aux0 * 2) / 3;
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      float a = atan2f(y - (rows / 2.0f - 0.5f), x - (cols / 2.0f - 0.5f));
      uint8_t v = sin8(a * 20 - slowOff * 4);
      drawSym(x, y, CHSV(SEGENV.aux1, 255, v > 200 ? 255 : 0));
    }
  }
  SEGENV.aux0 += 2;
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_33() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  const int cols = SEG_W;
  const int rows = SEG_H;
  uint8_t b = beat8(30);
  for (uint8_t x = 0; x < cols / 2; x++) {
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t d = sqrt16(x * x + y * y) * 20;
      drawSym(x, y, CHSV(SEGENV.aux1 + d, 255, qsub8(255, qadd8(d, b))));
    }
  }
  SEGENV.aux1++;
  return FRAMETIME;
}

static uint16_t mode_eff_34() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC_RET;
  fadeToBlackBy(SEGMENT, SEGLEN, 50);
  uint8_t x = hw_random8() % (SEG_W / 2);
  drawSym(x, (SEGENV.aux0 / 10) % (SEG_H / 2), CHSV(SEGENV.aux1, 255, 255));
  SEGENV.aux0++;
  SEGENV.aux1++;
  return FRAMETIME;
}

// ============================================================================
// CUSTOM EFFECT METADATA (34 strings)
// ============================================================================

static const char _data_FX_MODE_EFF_01[] PROGMEM = "Sym Sin@!;2;";
static const char _data_FX_MODE_EFF_02[] PROGMEM = "Sym Sine@!;2;";
static const char _data_FX_MODE_EFF_03[] PROGMEM = "Sym Angle@!;2;";
static const char _data_FX_MODE_EFF_04[] PROGMEM = "Sym Radial@!;2;";
static const char _data_FX_MODE_EFF_05[] PROGMEM = "Sym Checker@!;2;";
static const char _data_FX_MODE_EFF_06[] PROGMEM = "Sym Sparks@!;2;";
static const char _data_FX_MODE_EFF_07[] PROGMEM = "Sym Waves@!;2;";
static const char _data_FX_MODE_EFF_08[] PROGMEM = "Sym Grad@!;2;";
static const char _data_FX_MODE_EFF_09[] PROGMEM = "Sym Dot@!;2;";
static const char _data_FX_MODE_EFF_10[] PROGMEM = "Sym Spiral@!;2;";
static const char _data_FX_MODE_EFF_11[] PROGMEM = "Sym Ripple@!;2;";
static const char _data_FX_MODE_EFF_12[] PROGMEM = "Sym Warp@!;2;";
static const char _data_FX_MODE_EFF_13[] PROGMEM = "Sym Grid@!;2;";
static const char _data_FX_MODE_EFF_14[] PROGMEM = "Sym Prism@!;2;";
static const char _data_FX_MODE_EFF_15[] PROGMEM = "Sym Stars@!;2;";
static const char _data_FX_MODE_EFF_16[] PROGMEM = "Sym Diagonal@!;2;";
static const char _data_FX_MODE_EFF_17[] PROGMEM = "Sym Plasma@!;2;";
static const char _data_FX_MODE_EFF_18[] PROGMEM = "Sym Cubic@!;2;";
static const char _data_FX_MODE_EFF_19[] PROGMEM = "Sym Matrix@!;2;";
static const char _data_FX_MODE_EFF_20[] PROGMEM = "Sym Fractal@!;2;";
static const char _data_FX_MODE_EFF_21[] PROGMEM = "Sym Stripes@!;2;";
static const char _data_FX_MODE_EFF_22[] PROGMEM = "Sym Orbit@!;2;";
static const char _data_FX_MODE_EFF_23[] PROGMEM = "Sym Rings@!;2;";
static const char _data_FX_MODE_EFF_24[] PROGMEM = "Sym Threshold@!;2;";
static const char _data_FX_MODE_EFF_25[] PROGMEM = "Sym Comet@!;2;";
static const char _data_FX_MODE_EFF_26[] PROGMEM = "Sym Noise@!;2;";
static const char _data_FX_MODE_EFF_27[] PROGMEM = "Sym Polar@!;2;";
static const char _data_FX_MODE_EFF_28[] PROGMEM = "Sym XOR@!;2;";
static const char _data_FX_MODE_EFF_29[] PROGMEM = "Sym Matrix Rain@!;2;";
static const char _data_FX_MODE_EFF_30[] PROGMEM = "Sym Cube@!;2;";
static const char _data_FX_MODE_EFF_31[] PROGMEM = "Sym Plasma2@!;2;";
static const char _data_FX_MODE_EFF_32[] PROGMEM = "Sym Angle2@!;2;";
static const char _data_FX_MODE_EFF_33[] PROGMEM = "Sym Ripple2@!;2;";
static const char _data_FX_MODE_EFF_34[] PROGMEM = "Sym Rain@!;2;";

// ============================================================================
// USERMOD CLASS — single instance, all 42 effects registered
// ============================================================================

class UserFxUsermod : public Usermod {
 private:
 public:
  void setup() override {
    // --- 8 stock effects ---
    strip.addEffect(255, &mode_diffusionfire,  _data_FX_MODE_DIFFUSIONFIRE);
    strip.addEffect(255, &mode_spinning_wheel, _data_FX_MODE_SPINNINGWHEEL);
    strip.addEffect(255, &mode_2D_lavalamp,    _data_FX_MODE_2D_LAVALAMP);
    strip.addEffect(255, &mode_2D_magma,       _data_FX_MODE_2D_MAGMA);
    strip.addEffect(255, &mode_ants,           _data_FX_MODE_ANTS);
    strip.addEffect(255, &mode_2D_perlinscape, _data_FX_MODE_2D_PERLINSCAPE);
    strip.addEffect(255, &mode_dissolveplus,   _data_FX_MODE_DISSOLVEPLUS);
    strip.addEffect(255, &mode_2D_jackolantern,_data_FX_MODE_2D_JACKOLANTERN);

    // --- 34 custom effects ---
    strip.addEffect(255, &mode_eff_01, _data_FX_MODE_EFF_01);
    strip.addEffect(255, &mode_eff_02, _data_FX_MODE_EFF_02);
    strip.addEffect(255, &mode_eff_03, _data_FX_MODE_EFF_03);
    strip.addEffect(255, &mode_eff_04, _data_FX_MODE_EFF_04);
    strip.addEffect(255, &mode_eff_05, _data_FX_MODE_EFF_05);
    strip.addEffect(255, &mode_eff_06, _data_FX_MODE_EFF_06);
    strip.addEffect(255, &mode_eff_07, _data_FX_MODE_EFF_07);
    strip.addEffect(255, &mode_eff_08, _data_FX_MODE_EFF_08);
    strip.addEffect(255, &mode_eff_09, _data_FX_MODE_EFF_09);
    strip.addEffect(255, &mode_eff_10, _data_FX_MODE_EFF_10);
    strip.addEffect(255, &mode_eff_11, _data_FX_MODE_EFF_11);
    strip.addEffect(255, &mode_eff_12, _data_FX_MODE_EFF_12);
    strip.addEffect(255, &mode_eff_13, _data_FX_MODE_EFF_13);
    strip.addEffect(255, &mode_eff_14, _data_FX_MODE_EFF_14);
    strip.addEffect(255, &mode_eff_15, _data_FX_MODE_EFF_15);
    strip.addEffect(255, &mode_eff_16, _data_FX_MODE_EFF_16);
    strip.addEffect(255, &mode_eff_17, _data_FX_MODE_EFF_17);
    strip.addEffect(255, &mode_eff_18, _data_FX_MODE_EFF_18);
    strip.addEffect(255, &mode_eff_19, _data_FX_MODE_EFF_19);
    strip.addEffect(255, &mode_eff_20, _data_FX_MODE_EFF_20);
    strip.addEffect(255, &mode_eff_21, _data_FX_MODE_EFF_21);
    strip.addEffect(255, &mode_eff_22, _data_FX_MODE_EFF_22);
    strip.addEffect(255, &mode_eff_23, _data_FX_MODE_EFF_23);
    strip.addEffect(255, &mode_eff_24, _data_FX_MODE_EFF_24);
    strip.addEffect(255, &mode_eff_25, _data_FX_MODE_EFF_25);
    strip.addEffect(255, &mode_eff_26, _data_FX_MODE_EFF_26);
    strip.addEffect(255, &mode_eff_27, _data_FX_MODE_EFF_27);
    strip.addEffect(255, &mode_eff_28, _data_FX_MODE_EFF_28);
    strip.addEffect(255, &mode_eff_29, _data_FX_MODE_EFF_29);
    strip.addEffect(255, &mode_eff_30, _data_FX_MODE_EFF_30);
    strip.addEffect(255, &mode_eff_31, _data_FX_MODE_EFF_31);
    strip.addEffect(255, &mode_eff_32, _data_FX_MODE_EFF_32);
    strip.addEffect(255, &mode_eff_33, _data_FX_MODE_EFF_33);
    strip.addEffect(255, &mode_eff_34, _data_FX_MODE_EFF_34);
  }

  void loop() override {}

  uint16_t getId() override { return USERMOD_ID_USER_FX; }
};

static UserFxUsermod user_fx;
REGISTER_USERMOD(user_fx);
