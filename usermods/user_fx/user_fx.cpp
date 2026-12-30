// ============================================================================
// CUSTOM EFFECTS (34 effects, fixed for WLED V5 API)
// ============================================================================

static uint32_t hsv2rgbw(uint8_t h, uint8_t s, uint8_t v) {
  if (s == 0) return RGBW32(v, v, v, 0);
  uint8_t region = h / 43;
  uint8_t remainder = (h - (region * 43)) * 6;
  uint8_t p = (v * (255 - s)) >> 8;
  uint8_t q = (v * (255 - ((s * remainder) >> 8))) >> 8;
  uint8_t t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8;
  uint8_t r, g, b;
  switch (region) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
  }
  return RGBW32(r, g, b, 0);
}

static inline uint8_t custom_sqrt16(uint32_t x) {
  return (uint8_t)sqrtf((float)x);
}

static void mode_eff_01() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t val = sin8_t((x + y) * 25 - SEGENV.aux0 * 3);
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + (x + y) * 10, 255, val));
    }
  SEGENV.aux0 += 3; SEGENV.aux1++;
}

static void mode_eff_02() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t val = sin8_t(x * 40 + y * 40 + SEGENV.aux0 * 4) > 128 ? 255 : 0;
      drawSym(x, y, hsv2rgbw(SEGENV.aux1, 150, val));
    }
  SEGENV.aux0 += 4; SEGENV.aux1++;
}

static void mode_eff_03() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      float angle = atan2f(y - (rows / 2.0f - 0.5f), x - (cols / 2.0f - 0.5f));
      uint8_t ab = (angle + PI) * (255.0 / (2.0 * PI));
      uint8_t val = sin8_t(ab * 3 + SEGENV.aux0 * 4);
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + ab, 200, val));
    }
  SEGENV.aux0 += 4; SEGENV.aux1++;
}

static void mode_eff_04() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t val = sin8_t(x * x + y * y + SEGENV.aux0);
      drawSym(x, y, hsv2rgbw(45, 255, val));
    }
  SEGENV.aux0++;
}

static void mode_eff_05() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      float a = atan2f(y, x);
      uint8_t ab = (a + PI) * 20;
      uint8_t d = custom_sqrt16(x * x + y * y) * 10;
      uint8_t val = ((ab + SEGENV.aux0 / 4) % 40 < 20) ^
                    ((d - SEGENV.aux0 / 4) % 40 < 20) ? 255 : 0;
      drawSym(x, y, hsv2rgbw(SEGENV.aux1, 150, val));
    }
  SEGENV.aux0 += 4; SEGENV.aux1++;
}

static void mode_eff_06() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  SEGMENT.fadeToBlackBy(30);
  drawSym(hw_random8() % (SEG_W / 2), hw_random8() % (SEG_H / 2),
          hsv2rgbw(hw_random8(), 200, 255));
  SEGENV.aux1++;
}

static void mode_eff_07() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t val = sin8_t(x * 40 + SEGENV.aux0) + cos8_t(y * 40 + SEGENV.aux0);
      drawSym(x, y, hsv2rgbw(SEGENV.aux1, 255, val > 150 ? 255 : 0));
    }
  SEGENV.aux0++; SEGENV.aux1++;
}

static void mode_eff_08() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t val = sin8_t(x * 15 + y * 15 + SEGENV.aux0 * 2);
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + x * 16 + y * 16, 255, val));
    }
  SEGENV.aux0 += 2; SEGENV.aux1++;
}

static void mode_eff_09() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  SEGMENT.fill(BLACK);
  uint8_t x = (sin8_t(SEGENV.aux0 * 2) / 36) % (SEG_W / 2);
  uint8_t y = (cos8_t(SEGENV.aux0 * 3) / 36) % (SEG_H / 2);
  drawSym(x, y, hsv2rgbw(SEGENV.aux1, 200, 255));
  SEGENV.aux0 += 2; SEGENV.aux1++;
}

static void mode_eff_10() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      float a = atan2f(y, x);
      uint8_t ab = (a + PI) * 40.5;
      uint8_t val = sin8_t(ab * 5 + SEGENV.aux0 * 2);
      drawSym(x, y, hsv2rgbw(SEGENV.aux1, 200, val));
    }
  SEGENV.aux0 += 2; SEGENV.aux1++;
}

static void mode_eff_11() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  uint8_t s = sin8_t(SEGENV.aux0) / 4;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t d = custom_sqrt16(x * x + y * y) * s;
      drawSym(x, y, hsv2rgbw(SEGENV.aux1, 255, 255 - d));
    }
  SEGENV.aux0++; SEGENV.aux1++;
}

static void mode_eff_12() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t val = sin8_t(x * 20 + sin8_t(y * 30 + SEGENV.aux0));
      drawSym(x, y, hsv2rgbw(SEGENV.aux1, 255, val));
    }
  SEGENV.aux0++; SEGENV.aux1++;
}

static void mode_eff_13() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      drawSym(x, y, hsv2rgbw(SEGENV.aux1, 255,
                        (x + y + SEGENV.aux0 / 30) % 4 == 0 ? 255 : 0));
    }
  SEGENV.aux0 += 30; SEGENV.aux1++;
}

static void mode_eff_14() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + x * y * 4, 255,
                        sin8_t(SEGENV.aux0 + x * y)));
    }
  SEGENV.aux0++; SEGENV.aux1++;
}

static void mode_eff_15() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  SEGMENT.fadeToBlackBy(60);
  for (uint8_t i = 0; i < 3; i++) {
    uint8_t rx = hw_random8() % (SEG_W / 2);
    uint8_t ry = hw_random8() % (SEG_H / 2);
    drawSym(rx, ry, hsv2rgbw(SEGENV.aux1 + rx * 10, 200, 255));
  }
  drawSym(3, 3, hsv2rgbw(SEGENV.aux1, 255, beatsin8_t(40, 0, 255)));
  SEGENV.aux1++;
}

static void mode_eff_16() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  SEGMENT.fill(BLACK);
  uint8_t pos = map(sin8_t(SEGENV.aux0 * 4), 0, 255, 0, (SEG_W / 2) - 1);
  for (uint8_t i = 0; i <= pos; i++) {
    drawSym(i, i, hsv2rgbw(SEGENV.aux1, 255, 255));
    drawSym(i, 0, hsv2rgbw(SEGENV.aux1 + 80, 255, 255));
    drawSym(0, i, hsv2rgbw(SEGENV.aux1 + 160, 255, 255));
  }
  SEGENV.aux0 += 4; SEGENV.aux1++;
}

static void mode_eff_17() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t v = sin8_t(x * 20 + SEGENV.aux0) + cos8_t(y * 20 - SEGENV.aux0);
      drawSym(x, y, hsv2rgbw(v, 255, v));
    }
  SEGENV.aux0++;
}

static void mode_eff_18() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + (x + y) * 5, 255,
                        cubicwave8(x * 20 + y * 20 + SEGENV.aux0)));
    }
  SEGENV.aux0++; SEGENV.aux1++;
}

static void mode_eff_19() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  uint16_t slowOff = (SEGENV.aux0 * 2) / 3;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + x * y, 200,
                        (x + y + (slowOff * 10 / 35)) % 8 * 32));
    }
  SEGENV.aux0 += 2; SEGENV.aux1++;
}

static void mode_eff_20() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + x * 5 + y * 5, 255,
                        sin8_t(x * y * 5 + SEGENV.aux0)));
    }
  SEGENV.aux0++; SEGENV.aux1++;
}

static void mode_eff_21() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + x * 40, 255,
                        y * 32 > sin8_t(x * 20 + SEGENV.aux0) ? 255 : 0));
    }
  SEGENV.aux0++; SEGENV.aux1++;
}

static void mode_eff_22() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  SEGMENT.fill(BLACK);
  for (uint8_t i = 0; i < 4; i++) {
    uint8_t x = beatsin8_t(20 + i * 5, 0, (SEG_W / 2) - 1);
    uint8_t y = beatsin8_t(25 + i * 5, 0, (SEG_H / 2) - 1);
    drawSym(x, y, hsv2rgbw(SEGENV.aux1 + i * 40, 255, 255));
  }
  SEGENV.aux1++;
}

static void mode_eff_23() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  uint16_t slowOff = (SEGENV.aux0 * 2) / 3;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t d = custom_sqrt16(x * x + y * y) * 15;
      uint8_t val = sin8_t(d - slowOff * 8 + x * 20);
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + d, 255, val));
    }
  SEGENV.aux0 += 2; SEGENV.aux1++;
}

static void mode_eff_24() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t v = sin8_t(x * 30 + sin8_t(y * 20 + SEGENV.aux0 / 2));
      drawSym(x, y, hsv2rgbw(SEGENV.aux1, 255, v > 180 ? 255 : 0));
    }
  SEGENV.aux0 += 2; SEGENV.aux1++;
}

static void mode_eff_25() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  SEGMENT.fadeToBlackBy(20);
  uint8_t x = beatsin8_t(40, 0, (SEG_W / 2) - 1);
  uint8_t y = beatsin8_t(30, 0, (SEG_H / 2) - 1);
  drawSym(x, y, hsv2rgbw(SEGENV.aux1, 255, 255));
  drawSym((SEG_W / 2) - 1 - x, (SEG_H / 2) - 1 - y,
          hsv2rgbw(SEGENV.aux1 + 128, 255, 255));
  SEGENV.aux1++;
}

static void mode_eff_26() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t v = sin8_t((x + y) * 40 - SEGENV.aux0 * 5) + hw_random8() % 60;
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + x * 5, 255, v));
    }
  SEGENV.aux0 += 5; SEGENV.aux1++;
}

static void mode_eff_27() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      float a = atan2f(y, x);
      uint8_t v = sin8_t(a * 40 + SEGENV.aux0 * 4 + sin8_t(x * 20));
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + (int)(a * 20), 200, v));
    }
  SEGENV.aux0 += 4; SEGENV.aux1++;
}

static void mode_eff_28() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t v = sin8_t(x * 50 + SEGENV.aux0) ^ cos8_t(y * 50 + SEGENV.aux0);
      drawSym(x, y, hsv2rgbw(SEGENV.aux1, 255, v));
    }
  SEGENV.aux0++; SEGENV.aux1++;
}

static void mode_eff_29() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  SEGMENT.fadeToBlackBy(40);
  uint8_t x = hw_random8() % (SEG_W / 2);
  for (uint8_t y = 0; y < SEG_H / 2; y++) {
    drawSym(x, y, hsv2rgbw(SEGENV.aux1 + y * 20, 255,
                      sin8_t(y * 30 + SEGENV.aux0)));
  }
  SEGENV.aux0++; SEGENV.aux1++;
}

static void mode_eff_30() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  uint16_t slowOff = (SEGENV.aux0 * 2) / 3;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t v = sin8_t(max(x, y) * 50 - slowOff * 7);
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + max(x, y) * 15, 255, v));
    }
  SEGENV.aux0 += 2; SEGENV.aux1++;
}

static void mode_eff_31() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t v = sin8_t(x * 25 + SEGENV.aux0) + sin8_t(y * 25 + SEGENV.aux0 / 2);
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + v, 255, v));
    }
  SEGENV.aux0++; SEGENV.aux1++;
}

static void mode_eff_32() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  uint16_t slowOff = (SEGENV.aux0 * 2) / 3;
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      float a = atan2f(y - (rows / 2.0f - 0.5f), x - (cols / 2.0f - 0.5f));
      uint8_t v = sin8_t(a * 20 - slowOff * 4);
      drawSym(x, y, hsv2rgbw(SEGENV.aux1, 255, v > 200 ? 255 : 0));
    }
  SEGENV.aux0 += 2; SEGENV.aux1++;
}

static void mode_eff_33() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  const int cols = SEG_W, rows = SEG_H;
  uint8_t b = beat8(30);
  for (uint8_t x = 0; x < cols / 2; x++)
    for (uint8_t y = 0; y < rows / 2; y++) {
      uint8_t d = custom_sqrt16(x * x + y * y) * 20;
      drawSym(x, y, hsv2rgbw(SEGENV.aux1 + d, 255, qsub8(255, qadd8(d, b))));
    }
  SEGENV.aux1++;
}

static void mode_eff_34() {
  if (!strip.isMatrix || !SEGMENT.is2D()) FX_FALLBACK_STATIC;
  SEGMENT.fadeToBlackBy(50);
  uint8_t x = hw_random8() % (SEG_W / 2);
  drawSym(x, (SEGENV.aux0 / 10) % (SEG_H / 2), hsv2rgbw(SEGENV.aux1, 255, 255));
  SEGENV.aux0++; SEGENV.aux1++;
}

// ============================================================================
// METADATA (34 strings)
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
// USERMOD CLASS
// ============================================================================

class UserFxUsermod : public Usermod {
 public:
  void setup() override {
    strip.addEffect(255, &mode_diffusionfire,  _data_FX_MODE_DIFFUSIONFIRE);
    strip.addEffect(255, &mode_spinning_wheel, _data_FX_MODE_SPINNINGWHEEL);
    strip.addEffect(255, &mode_2D_lavalamp,    _data_FX_MODE_2D_LAVALAMP);
    strip.addEffect(255, &mode_2D_magma,       _data_FX_MODE_2D_MAGMA);
    strip.addEffect(255, &mode_ants,           _data_FX_MODE_ANTS);
    strip.addEffect(255, &mode_2D_perlinscape, _data_FX_MODE_2D_PERLINSCAPE);
    strip.addEffect(255, &mode_dissolveplus,   _data_FX_MODE_DISSOLVEPLUS);
    strip.addEffect(255, &mode_2D_jackolantern,_data_FX_MODE_2D_JACKOLANTERN);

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
