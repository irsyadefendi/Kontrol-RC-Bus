// Telolet dari microSD: taruh file .wav (PCM 8/16 bit, mono/stereo) di folder /telolet
#pragma once
#include <SPI.h>
#include <SD.h>

#define PIN_SD_CS   33
#define PIN_SD_SCK  22
#define PIN_SD_MOSI 23
#define PIN_SD_MISO 35

static SPIClass sdSpi(HSPI);
static uint8_t tltBuf[4096];                    // 8 bit, 16 kHz
static volatile uint16_t tltHead = 0, tltTail = 0;
static volatile bool tltNew = false, tltStop = false;
static char tltReq[64];
char tltList[1024] = "";                        // nama file, satu per baris

inline bool teloletPlaying() { return tltHead != tltTail; }
inline int teloletSample() {                    // dipanggil task audio tiap sampel
  if (tltHead == tltTail) return 0;
  int v = (int)tltBuf[tltTail] - 128;
  tltTail = (tltTail + 1) % sizeof(tltBuf);
  return v;
}
void teloletPlay(const char *name) {
  if (!name[0] || strchr(name, '/')) { tltStop = true; return; }
  strlcpy(tltReq, name, sizeof(tltReq));
  tltNew = true;
}

static bool openWav(File &f, uint32_t &rate, int &ch, int &bits, uint32_t &left) {
  uint8_t h[16];
  if (f.read(h, 12) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) return false;
  bool gotFmt = false;
  while (f.read(h, 8) == 8) {
    uint32_t len = h[4] | h[5] << 8 | h[6] << 16 | (uint32_t)h[7] << 24;
    uint32_t next = f.position() + len + (len & 1);
    if (!memcmp(h, "fmt ", 4)) {
      if (f.read(h, 16) != 16 || h[0] != 1) return false;       // hanya PCM
      ch = h[2]; rate = h[4] | h[5] << 8 | h[6] << 16; bits = h[14]; gotFmt = true;
    } else if (!memcmp(h, "data", 4)) {
      left = len;
      return gotFmt && rate >= 8000 && (ch == 1 || ch == 2) && (bits == 8 || bits == 16);
    }
    f.seek(next);
  }
  return false;
}

static void scanTelolet() {
  File dir = SD.open("/telolet");
  if (!dir) return;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    String n = f.name(), low = n; low.toLowerCase();
    if (!f.isDirectory() && low.endsWith(".wav") && !n.startsWith(".") && n.length() < 63) {
      strlcat(tltList, n.c_str(), sizeof(tltList));
      strlcat(tltList, "\n", sizeof(tltList));
    }
  }
}

static void teloletTask(void *) {
  sdSpi.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
  if (SD.begin(PIN_SD_CS, sdSpi, 8000000)) scanTelolet();
  else Serial.println("microSD tidak terbaca");
  File f; uint32_t rate = 16000, left = 0, phase = 0; int ch = 1, bits = 8;
  static uint8_t in[512];
  for (;;) {
    if (tltStop) { tltStop = false; left = 0; if (f) f.close(); tltHead = tltTail; }
    if (tltNew) {
      tltNew = false; left = 0; phase = 0; if (f) f.close();
      f = SD.open(String("/telolet/") + tltReq);
      if (!f || !openWav(f, rate, ch, bits, left)) { left = 0; Serial.println("WAV tidak didukung"); }
    }
    uint16_t space = (tltTail + sizeof(tltBuf) - tltHead - 1) % sizeof(tltBuf);
    int frame = ch * bits / 8;
    size_t maxOut = 128 * 2;                    // 128 frame x paling banyak 2x (8 kHz)
    if (left >= (uint32_t)frame && space > maxOut) {
      int n = f.read(in, min((uint32_t)(128 * frame), left - left % frame));
      if (n <= 0) { left = 0; continue; }
      left -= n;
      for (int i = 0; i + frame <= n; i += frame) {
        uint8_t v = bits == 8 ? in[i] : (uint8_t)(in[i + 1] + 128);   // kanal kiri saja
        for (phase += 16000; phase >= rate; phase -= rate) {
          tltBuf[tltHead] = v;
          tltHead = (tltHead + 1) % sizeof(tltBuf);
        }
      }
    } else vTaskDelay(pdMS_TO_TICKS(5));
  }
}
void teloletBegin() { xTaskCreatePinnedToCore(teloletTask, "telolet", 4096, nullptr, 2, nullptr, 1); }
