/*
 * Descriere:
 *   Sketch de test si calibrare pentru panoul LED HUB75 64x32 Q5H25A8V1 (scan 1/8,
 *   pinul D legat la masa) controlat de un ESP32-S3 SuperMini prin DMA (buffer
 *   intern 128x16). Afiseaza implicit grila de benzi (L1..L4 / R1..R4) pentru
 *   verificarea maparii fizice si permite comutarea in Serial Monitor intre
 *   modul benzi ('b') si modul text ('t' - "ESP32-S3" derulant + "HUB75 OK!").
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

struct BandSlot {
  uint8_t slot; // 0..3 -> dx = slot * 32 + localX
  uint8_t half; // 0 (y=0..7) sau 1 (y=8..15)
};

// Stanga validata: L1, L2, L3, L4
static const uint8_t PHYS_L[4] = {1, 3, 0, 2};
// Dreapta inversata din R4,R3,R2,R1 in R1,R2,R3,R4
static const uint8_t PHYS_R[4] = {1, 3, 0, 2};

// Coordonatele DMA pentru cele 4 benzi fizice (0..3) pe stanga si dreapta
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

bool showBandsTest = true;
int scrollX = 64;
unsigned long lastScrollTick = 0;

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
    int srcBand = y / 8; // 0..3
    int row     = y % 8; // 0..7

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

void drawBandsTest() {
  canvas64.fillScreen(0);
  canvas64.setTextWrap(false);
  canvas64.setTextSize(1);

  const uint16_t colors[4] = {0xF800, 0x07E0, 0x001F, 0xFFE0};

  for (int b = 0; b < 4; b++) {
    canvas64.drawRect(0, b * 8, 32, 8, colors[b]);
    canvas64.setCursor(2, b * 8 + 1);
    canvas64.setTextColor(0xFFFF);
    canvas64.printf("L%d", b + 1);

    canvas64.drawRect(32, b * 8, 32, 8, colors[b]);
    canvas64.setCursor(34, b * 8 + 1);
    canvas64.setTextColor(0xFFFF);
    canvas64.printf("R%d", b + 1);
  }

  blitCanvas8Bands();
}

void drawTextScene(int xPos) {
  canvas64.fillScreen(0);
  canvas64.setTextWrap(false);
  canvas64.setTextSize(1);

  canvas64.setTextColor(0x07E0);
  canvas64.setCursor(xPos, 0);
  canvas64.print("ESP32-S3");

  canvas64.setTextColor(0x07FF);
  canvas64.setCursor(2, 16);
  canvas64.print("HUB75 OK!");

  blitCanvas8Bands();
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
  dma_display->setBrightness8(50);

  drawBandsTest();
  Serial.println("Comenzi: 'b'=benzi, 't'=text");
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 't') {
      showBandsTest = false;
      scrollX = 64;
      Serial.println("Mod text activ.");
    } else if (c == 'b') {
      showBandsTest = true;
      drawBandsTest();
      Serial.println("Mod benzi activ.");
    }
  }

  if (!showBandsTest && (millis() - lastScrollTick > 90)) {
    lastScrollTick = millis();
    drawTextScene(scrollX);
    scrollX -= 1;
    if (scrollX < -48) scrollX = 64;
  }
}
