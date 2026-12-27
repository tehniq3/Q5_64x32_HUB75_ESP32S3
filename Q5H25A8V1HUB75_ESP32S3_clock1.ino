/*
 * Descriere:
 *   Ceas cu tranzitie fluida (morphing clock) + secunde pe panoul LED HUB75
 *   64x32 Q5H25A8V1 (scan 1/8, pinul D legat la masa) controlat de un
 *   ESP32-S3 SuperMini prin DMA (buffer intern 128x16). Afiseaza HH:MM cu
 *   morphing la schimbarea cifrelor si secundele (:SS) in coltul din dreapta
 *   jos. Pastreaza acelasi blitCanvas8Bands() validat pe panou.
 *
 * Corespondenta pini ESP32-S3 SuperMini <-> Conector HUB75:
 *   GPIO 4  -> R1
 *   GPIO 5  -> G1
 *   GPIO 6  -> B1
 *   GPIO 7  -> R2
 *   GPIO 8  -> G2
 *   GPIO 9  -> B2
 *   GPIO 10 -> A
 *   GPIO 11 -> B
 *   GPIO 12 -> C
 *   (neconectat / -1) -> D (legat la masa pe panou)
 *   (neconectat / -1) -> E
 *   GPIO 1  -> LAT
 *   GPIO 2  -> OE
 *   GPIO 3  -> CLK
 *   GND     -> GND (masa comuna ESP32-S3 <-> sursa 5V panou)
 */

#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <math.h>
#include <string.h>
#include <time.h>

#define R1_PIN 4
#define G1_PIN 5
#define B1_PIN 6
#define R2_PIN 7
#define G2_PIN 8
#define B2_PIN 9

#define A_PIN 10
#define B_PIN 11
#define C_PIN 12
#define D_PIN -1
#define E_PIN -1

#define LAT_PIN 1
#define OE_PIN  2
#define CLK_PIN 3

#define DMA_RES_X 128
#define DMA_RES_Y 16
#define PANEL_CHAIN 1

// Optional: seteaza WiFi doar daca vrei NTP; altfel ramane pe ceas intern/serial
#define USE_WIFI_NTP 1
#if USE_WIFI_NTP
  #include <WiFi.h>
  static const char *WIFI_SSID = "bbk2";
  static const char *WIFI_PASS = "internet2";
  static const char *TZ_INFO   = "EET-2EEST,M3.5.0/3,M10.5.0/4";
#endif

struct BandSlot {
  uint8_t slot; // 0..3 -> dx = slot * 32 + localX
  uint8_t half; // 0 (y=0..7) sau 1 (y=8..15)
};

// Stanga validata: L1, L2, L3, L4
static const uint8_t PHYS_L[4] = {1, 3, 0, 2};
// Dreapta validata
static const uint8_t PHYS_R[4] = {1, 3, 0, 2};

static const BandSlot DMA_L[4] = {
  {0, 0},
  {0, 1},
  {1, 0},
  {1, 1},
};

static const BandSlot DMA_R[4] = {
  {2, 0},
  {2, 1},
  {3, 0},
  {3, 1},
};

MatrixPanel_I2S_DMA *dma_display = nullptr;
GFXcanvas16 canvas64(64, 32);

// Font compact pentru cifre 0..9: 11 latime x 18 inaltime (biti pe rand)
static const uint16_t DIGIT_FONT[10][18] = {
  // 0
  {0x3F8,0x7FC,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x7FC,0x3F8},
  // 1
  {0x0C0,0x1C0,0x3C0,0x0C0,0x0C0,0x0C0,0x0C0,0x0C0,0x0C0,0x0C0,0x0C0,0x0C0,0x0C0,0x0C0,0x0C0,0x0C0,0x3F0,0x3F0},
  // 2
  {0x3F8,0x7FC,0x00C,0x00C,0x00C,0x00C,0x00C,0x3F8,0x7FC,0x600,0x600,0x600,0x600,0x600,0x600,0x600,0x7FC,0x3F8},
  // 3
  {0x3F8,0x7FC,0x00C,0x00C,0x00C,0x00C,0x00C,0x1F8,0x1F8,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x7FC,0x3F8},
  // 4
  {0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x7FC,0x3F8,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C},
  // 5
  {0x7FC,0x3F8,0x600,0x600,0x600,0x600,0x600,0x7F8,0x3FC,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x7FC,0x3F8},
  // 6
  {0x7FC,0x3F8,0x600,0x600,0x600,0x600,0x600,0x7FC,0x7FC,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x7FC,0x3F8},
  // 7
  {0x7FC,0x3F8,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C},
  // 8
  {0x3F8,0x7FC,0x60C,0x60C,0x60C,0x60C,0x60C,0x7FC,0x7FC,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x60C,0x7FC,0x3F8},
  // 9
  {0x3F8,0x7FC,0x60C,0x60C,0x60C,0x60C,0x60C,0x7FC,0x3FC,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x00C,0x7FC,0x3F8},
};

// Font mic 3x5 pentru secunde (SS)
static const uint8_t MINI_FONT_3X5[10][5] = {
  {0b111, 0b101, 0b101, 0b101, 0b111}, // 0
  {0b010, 0b110, 0b010, 0b010, 0b111}, // 1
  {0b111, 0b001, 0b111, 0b100, 0b111}, // 2
  {0b111, 0b001, 0b111, 0b001, 0b111}, // 3
  {0b101, 0b101, 0b111, 0b001, 0b001}, // 4
  {0b111, 0b100, 0b111, 0b001, 0b111}, // 5
  {0b111, 0b100, 0b111, 0b101, 0b111}, // 6
  {0b111, 0b001, 0b010, 0b010, 0b010}, // 7
  {0b111, 0b101, 0b111, 0b101, 0b111}, // 8
  {0b111, 0b101, 0b111, 0b001, 0b111}, // 9
};

struct Pt {
  int8_t x;
  int8_t y;
};

struct DigitMorph {
  uint8_t fromDigit = 0;
  uint8_t toDigit   = 0;
  Pt srcPts[160];
  Pt dstPts[160];
  uint16_t srcCount = 0;
  uint16_t dstCount = 0;
  bool active       = false;
  unsigned long startMs = 0;
  unsigned long durationMs = 650;
};

static const int DIGIT_W = 11;
static const int DIGIT_H = 18;
static const int DIGIT_X[4] = {0, 11, 27, 38}; // face loc pentru :SS in dreapta jos
static const int DIGIT_Y = 7;

DigitMorph morphs[4];
uint8_t shownDigits[4] = {1, 2, 3, 4};
uint8_t currentSec = 0;
unsigned long lastSecTick = 0;
uint8_t brightness = 50;

static int logicalToPhys(const uint8_t physOrder[4], int logicalBand) {
  for (int phys = 0; phys < 4; phys++) {
    if (physOrder[phys] == logicalBand) return phys;
  }
  return logicalBand;
}

void blitCanvas8Bands() {
  dma_display->fillScreen(0);
  const uint16_t *buf = canvas64.getBuffer();

  for (int y = 0; y < 32; y++) {
    int srcBand = y / 8;
    int row     = y % 8;

    for (int x = 0; x < 64; x++) {
      uint16_t c = buf[y * 64 + x];
      if (c == 0) continue;

      bool isRight = (x >= 32);
      int localX   = x % 32;

      int physBand = isRight ? logicalToPhys(PHYS_R, srcBand)
                             : logicalToPhys(PHYS_L, srcBand);

      BandSlot dst = isRight ? DMA_R[physBand] : DMA_L[physBand];
      dma_display->drawPixel(dst.slot * 32 + localX, dst.half * 8 + row, c);
    }
  }
}

static uint16_t sampleDigitPixels(uint8_t d, Pt *out, uint16_t maxPts) {
  uint16_t count = 0;
  for (int y = 0; y < DIGIT_H && count < maxPts; y++) {
    uint16_t rowBits = DIGIT_FONT[d][y];
    for (int x = 0; x < DIGIT_W && count < maxPts; x++) {
      if (rowBits & (1u << (DIGIT_W - 1 - x))) {
        out[count++] = {(int8_t)x, (int8_t)y};
      }
    }
  }
  return count;
}

static void startDigitMorph(int slotIdx, uint8_t newDigit, unsigned long now) {
  DigitMorph &m = morphs[slotIdx];
  m.fromDigit = shownDigits[slotIdx];
  m.toDigit   = newDigit;

  m.srcCount = sampleDigitPixels(m.fromDigit, m.srcPts, 160);
  m.dstCount = sampleDigitPixels(m.toDigit,   m.dstPts, 160);
  if (m.srcCount == 0 || m.dstCount == 0) {
    shownDigits[slotIdx] = newDigit;
    m.active = false;
    return;
  }

  m.startMs = now;
  m.active  = true;
}

static float easeInOutCubic(float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  return (t < 0.5f) ? (4.0f * t * t * t)
                    : (1.0f - powf(-2.0f * t + 2.0f, 3.0f) / 2.0f);
}

static uint16_t lerpColor565(uint16_t c0, uint16_t c1, float t) {
  int r0 = (c0 >> 11) & 0x1F, g0 = (c0 >> 5) & 0x3F, b0 = c0 & 0x1F;
  int r1 = (c1 >> 11) & 0x1F, g1 = (c1 >> 5) & 0x3F, b1 = c1 & 0x1F;
  int r  = (int)(r0 + (r1 - r0) * t + 0.5f);
  int g  = (int)(g0 + (g1 - g0) * t + 0.5f);
  int b  = (int)(b0 + (b1 - b0) * t + 0.5f);
  return (uint16_t)((r << 11) | (g << 5) | b);
}

static void drawDigitStatic(int slotIdx, uint8_t d, uint16_t color) {
  int ox = DIGIT_X[slotIdx];
  int oy = DIGIT_Y;
  for (int y = 0; y < DIGIT_H; y++) {
    uint16_t rowBits = DIGIT_FONT[d][y];
    for (int x = 0; x < DIGIT_W; x++) {
      if (rowBits & (1u << (DIGIT_W - 1 - x))) {
        canvas64.drawPixel(ox + x, oy + y, color);
      }
    }
  }
}

static void drawDigitMorph(int slotIdx, unsigned long now, uint16_t cFrom, uint16_t cTo) {
  DigitMorph &m = morphs[slotIdx];
  float rawT = (float)(now - m.startMs) / (float)m.durationMs;
  if (rawT >= 1.0f) {
    shownDigits[slotIdx] = m.toDigit;
    m.active = false;
    drawDigitStatic(slotIdx, m.toDigit, cTo);
    return;
  }

  float t = easeInOutCubic(rawT);
  uint16_t n = (m.srcCount > m.dstCount) ? m.srcCount : m.dstCount;
  int ox = DIGIT_X[slotIdx];
  int oy = DIGIT_Y;

  uint16_t col = lerpColor565(cFrom, cTo, t);
  for (uint16_t i = 0; i < n; i++) {
    Pt a = m.srcPts[i % m.srcCount];
    Pt b = m.dstPts[i % m.dstCount];
    int px = (int)roundf(a.x + (b.x - a.x) * t);
    int py = (int)roundf(a.y + (b.y - a.y) * t);
    canvas64.drawPixel(ox + px, oy + py, col);
  }
}

static void drawMiniDigit(int x, int y, uint8_t d, uint16_t color) {
  d %= 10;
  for (int r = 0; r < 5; r++) {
    uint8_t bits = MINI_FONT_3X5[d][r];
    for (int c = 0; c < 3; c++) {
      if (bits & (1u << (2 - c))) {
        canvas64.drawPixel(x + c, y + r, color);
      }
    }
  }
}

static void getClockDigits(uint8_t out[4], uint8_t &secOut) {
#if USE_WIFI_NTP
  struct tm ti;
  if (getLocalTime(&ti, 5)) {
    out[0] = ti.tm_hour / 10;
    out[1] = ti.tm_hour % 10;
    out[2] = ti.tm_min / 10;
    out[3] = ti.tm_min % 10;
    secOut = ti.tm_sec;
    return;
  }
#endif
  unsigned long now = millis();
  if (now - lastSecTick >= 1000) {
    lastSecTick += 1000;
    currentSec++;
    if (currentSec >= 60) {
      currentSec = 0;
      shownDigits[3]++;
      if (shownDigits[3] >= 10) {
        shownDigits[3] = 0;
        shownDigits[2]++;
        if (shownDigits[2] >= 6) {
          shownDigits[2] = 0;
          int hh = shownDigits[0] * 10 + shownDigits[1];
          hh = (hh + 1) % 24;
          shownDigits[0] = hh / 10;
          shownDigits[1] = hh % 10;
        }
      }
    }
  }
  out[0] = shownDigits[0];
  out[1] = shownDigits[1];
  out[2] = shownDigits[2];
  out[3] = shownDigits[3];
  secOut = currentSec;
}

static void renderClockFrame(unsigned long now) {
  canvas64.fillScreen(0);

  uint8_t target[4];
  uint8_t sec;
  getClockDigits(target, sec);

  for (int i = 0; i < 4; i++) {
    if (!morphs[i].active && target[i] != shownDigits[i]) {
      startDigitMorph(i, target[i], now);
    }
  }

  const uint16_t colHour = 0x07E0; // verde
  const uint16_t colMin  = 0x07FF; // cyan

  for (int i = 0; i < 4; i++) {
    uint16_t baseCol = (i < 2) ? colHour : colMin;
    if (morphs[i].active) {
      drawDigitMorph(i, now, colHour, colMin);
    } else {
      drawDigitStatic(i, shownDigits[i], baseCol);
    }
  }

  // Separator ":" intre ore si minute
  if ((sec % 2) == 0) {
    canvas64.fillRect(23, 12, 2, 2, 0xFFE0);
    canvas64.fillRect(23, 19, 2, 2, 0xFFE0);
  }

  // Secunde mici (:SS) in dreapta jos
  canvas64.drawPixel(50, 25, 0xF81F);
  canvas64.drawPixel(50, 28, 0xF81F);
  drawMiniDigit(52, 24, sec / 10, 0xF81F);
  drawMiniDigit(56, 24, sec % 10, 0xF81F);

  // Bara fina de secunde pe ultimul rand
  int barW = (sec * 64) / 60;
  if (barW > 0) {
    canvas64.drawFastHLine(0, 31, barW, 0xF800);
  }

  blitCanvas8Bands();
}

static void handleSerialCommands() {
  if (!Serial.available()) return;
  char cmd = Serial.read();
  if (cmd == 'm') {
    unsigned long now = millis();
    uint8_t nextMin = (shownDigits[3] + 1) % 10;
    startDigitMorph(3, nextMin, now);
    Serial.println("Test morph minut.");
  } else if (cmd == 's') {
    char buf[5] = {0};
    size_t n = Serial.readBytes(buf, 4);
    if (n == 4) {
      shownDigits[0] = buf[0] - '0';
      shownDigits[1] = buf[1] - '0';
      shownDigits[2] = buf[2] - '0';
      shownDigits[3] = buf[3] - '0';
      currentSec = 0;
      for (int i = 0; i < 4; i++) morphs[i].active = false;
      Serial.printf("Ora setata: %c%c:%c%c\n", buf[0], buf[1], buf[2], buf[3]);
    }
  } else if (cmd == '+') {
    brightness = (brightness <= 235) ? brightness + 20 : 255;
    dma_display->setBrightness8(brightness);
    Serial.printf("Brightness: %u\n", brightness);
  } else if (cmd == '-') {
    brightness = (brightness >= 20) ? brightness - 20 : 0;
    dma_display->setBrightness8(brightness);
    Serial.printf("Brightness: %u\n", brightness);
  }
}

void setup() {
  Serial.begin(115200);

  HUB75_I2S_CFG::i2s_pins _pins = {
    R1_PIN, G1_PIN, B1_PIN,
    R2_PIN, G2_PIN, B2_PIN,
    A_PIN, B_PIN, C_PIN, D_PIN, E_PIN,
    LAT_PIN, OE_PIN, CLK_PIN
  };

  HUB75_I2S_CFG mxconfig(DMA_RES_X, DMA_RES_Y, PANEL_CHAIN, _pins);
  mxconfig.double_buff = false;
  mxconfig.i2sspeed    = HUB75_I2S_CFG::HZ_10M;
  mxconfig.clkphase    = false;

  dma_display = new MatrixPanel_I2S_DMA(mxconfig);
  if (!dma_display->begin()) {
    Serial.println("DMA FAIL");
    while (true) delay(1000);
  }
  dma_display->setBrightness8(brightness);

#if USE_WIFI_NTP
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 8000) {
    delay(200);
  }
  if (WiFi.status() == WL_CONNECTED) {
    configTzTime(TZ_INFO, "pool.ntp.org");
  }
#endif

  lastSecTick = millis();
  Serial.println("Morphing Clock + secunde activ. Comenzi: 'm', 'sHHMM', '+', '-'");
}

void loop() {
  handleSerialCommands();
  unsigned long now = millis();
  static unsigned long lastFrame = 0;
  if (now - lastFrame >= 25) {
    lastFrame = now;
    renderClockFrame(now);
  }
}
