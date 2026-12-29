// Strip WS2812B depan/belakang dan OLED tujuan. Jalan di task sendiri agar kendali tidak tersendat.
#pragma once
#include <Adafruit_NeoPixel.h>
#include <U8g2lib.h>
#include <Wire.h>

#define PIN_STRIP_FRONT 27
#define PIN_STRIP_REAR  12
#define PIN_OLED_SDA     5
#define PIN_OLED_SCL    15
#define STRIP_LEDS      16      // jumlah LED tiap strip
#define STRIP_BRIGHT    90      // 0..255, batasi agar hemat arus
#define FRONT_REVERSED  false   // true jika LED pertama ada di sisi kanan bus
#define REAR_REVERSED   false
#define VARIASI_COUNT   10      // 0=mati, 1..8 animasi, 9=otomatis

struct BusFxState { volatile bool on, brake, reverse, hazard, turnL, turnR; volatile uint8_t mode; };
BusFxState busFx = {};
char busText[81] = "PARIWISATA  -  SELAMAT JALAN";

Adafruit_NeoPixel stripF(STRIP_LEDS, PIN_STRIP_FRONT, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel stripR(STRIP_LEDS, PIN_STRIP_REAR, NEO_GRB + NEO_KHZ800);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);

static uint32_t rgb(uint8_t r, uint8_t g, uint8_t b) { return Adafruit_NeoPixel::Color(r, g, b); }
static uint32_t wheel(uint8_t p) {
  if (p < 85)  return rgb(255 - p * 3, p * 3, 0);
  if (p < 170) { p -= 85; return rgb(0, 255 - p * 3, p * 3); }
  p -= 170;    return rgb(p * 3, 0, 255 - p * 3);
}

static uint32_t variasi(uint8_t mode, int i, uint32_t t) {
  const int n = STRIP_LEDS, half = n / 2;
  int d = i < half ? half - 1 - i : i - half;            // jarak dari tengah
  if (mode == 9) mode = 1 + (t / 8000) % 8;
  switch (mode) {
    case 1: return wheel(i * 256 / n + t / 8);                                   // pelangi
    case 2: return d <= (int)(t / 90 % (half + 3)) ? wheel(t / 1500 * 40) : 0;   // mekar dari tengah
    case 3: return wheel(t / 30);                                                // ganti warna halus
    case 4: { int tail = ((int)(t / 60 % n) - i + n) % n;                        // komet
              return tail < 6 ? rgb(0, 200 >> tail, 255 >> tail) : 0; }
    case 5: return (i + t / 120) % 3 == 0 ? wheel(t / 40) : 0;                   // kejar-kejaran
    case 6: { int v = abs((int)((i * 32 + t / 4) % 512) - 256);                  // ombak
              return rgb(0, v / 3, v > 255 ? 255 : v); }
    case 7: return ((i * 37 + t / 110 * 13) % 11) == 0 ? wheel(i * 50 + t / 20) : 0;  // kelap-kelip
    case 8: { bool flash = (t / 70) % 2; bool left = (t / 420) % 2;              // polisi-polisian
              if (!flash || (i < half) != left) return 0;
              return left ? rgb(255, 0, 0) : rgb(0, 0, 255); }
  }
  return 0;
}

static uint32_t stripColor(bool rear, int i, uint32_t t) {
  const int n = STRIP_LEDS, half = n / 2;
  const uint32_t AMBER = rgb(255, 110, 0);
  bool blink = (t / 160) % 2;
  uint32_t step = t % 800;                               // satu putaran sein
  bool turning = busFx.turnL || busFx.turnR;
  if (rear && busFx.reverse && !busFx.brake) return rgb(255, 255, 255);
  if (rear && busFx.brake) {
    bool turnSide = (busFx.turnL && i < half) || (busFx.turnR && i >= half);
    if (!turnSide) return blink ? rgb(255, 0, 0) : 0;
  }
  if (busFx.hazard) {                                    // dari tengah ke samping
    int d = i < half ? half - 1 - i : i - half;
    return d <= (int)(step * (half + 2) / 800) ? AMBER : 0;
  }
  if (turning) {
    bool mine = (busFx.turnL && i < half) || (busFx.turnR && i >= half);
    if (!mine) return busFx.on ? variasi(busFx.mode, i, t) : 0;
    int d = i < half ? half - 1 - i : i - half;          // bergerak ke arah sisi yang sein
    return d <= (int)(step * (half + 2) / 800) ? AMBER : 0;
  }
  return busFx.on ? variasi(busFx.mode, i, t) : 0;
}

static void busFxTask(void *) {
  int x = 128;
  uint32_t lastText = 0;
  for (;;) {
    uint32_t t = millis();
    for (int i = 0; i < STRIP_LEDS; i++) {
      stripF.setPixelColor(FRONT_REVERSED ? STRIP_LEDS - 1 - i : i, stripColor(false, i, t));
      stripR.setPixelColor(REAR_REVERSED ? STRIP_LEDS - 1 - i : i, stripColor(true, i, t));
    }
    stripF.show();
    stripR.show();
    if (t - lastText >= 45) {
      lastText = t;
      oled.clearBuffer();
      if (busFx.on) {
        int w = oled.getUTF8Width(busText);
        oled.drawUTF8(x, 48, busText);
        x -= 3;                                          // berjalan dari kanan ke kiri
        if (x < -w) x = 128;
      }
      oled.sendBuffer();
    }
    vTaskDelay(pdMS_TO_TICKS(25));
  }
}

void busFxBegin() {
  stripF.begin(); stripR.begin();
  stripF.setBrightness(STRIP_BRIGHT); stripR.setBrightness(STRIP_BRIGHT);
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  oled.begin();
  oled.setFont(u8g2_font_logisoso32_tf);
  xTaskCreatePinnedToCore(busFxTask, "busfx", 4096, nullptr, 1, nullptr, 1);   // core 1: core 0 dipakai audio
}
