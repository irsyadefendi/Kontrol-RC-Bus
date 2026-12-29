# RC Bus ESP32 (kontrol lewat HP, PWA)

Belum di-compile atau diuji di hardware. Yang sudah diuji di komputer: aturan lampu strip dan tombol web.

## Build (ESP-IDF + komponen Arduino, sama seperti proyek truk)
1. Library ESP32Servo dan WebSockets sudah tersedia di folder `components/`.
2. `cmake -P get_libs.cmake` (mengunduh Adafruit NeoPixel dan U8g2 pada commit yang sama dengan arsip proyek).
3. `idf.py set-target esp32`, lalu `idf.py build`.
4. Pertama kali lewat USB: `idf.py flash`.

Flash 4 MB, dua slot OTA masing-masing 1,94 MB (`partitions.csv`).

## Pembaruan OTA
Naikkan `FW_VERSION` di `main/main.cpp`, `idf.py build`, lalu pakai file `build/RC_Bus.bin`.
Unggah ke repo `rc-bus-update` dan ubah `version.json`.

## Pin (mengikuti PCB shield RC truk)
| Fungsi | GPIO | Tempat di PCB truk |
|---|---|---|
| ESC gerak / servo / relay | 13 / 14 / 32 | sama |
| Lampu kota / dekat / jauh | 16 / 17 / 18 | sama |
| Sein kiri / kanan | 19 / 21 | sama |
| Lampu rem | 2 | sama |
| Lampu kabin | 26 | lampu atap |
| Strip depan | 27 | header ESC hidrolik |
| Strip belakang | 12 | header AUX 2 |
| OLED SDA / SCL | 5 / 15 | header AUX 1 / AUX 3 |
| Audio / sensor baterai | 25 / 36 | sama |

Header strip dan OLED harus langsung dari ESP32, tidak lewat ULN2003A.
Strip diberi 5 V sendiri dengan GND disatukan. OLED diberi 3V3.
microSD (kabel): CS 33, SCK 22, MOSI 23, MISO 35. Keluaran ULN untuk GPIO 33, 22, 23 dikosongkan.

## Telolet
Format kartu FAT32, buat folder `telolet`, isi file `.wav` PCM 8/16 bit (disarankan mono 16 kHz).
MP3 tidak bisa. Daftar dibaca saat ESP32 menyala, jadi restart setelah menambah file.

## Pengaturan strip (bus_fx.h)
STRIP_LEDS, STRIP_BRIGHT, FRONT_REVERSED, REAR_REVERSED.
Tombol variasi: 0 mati, 1 pelangi, 2 mekar, 3 ganti warna, 4 komet, 5 kejar, 6 ombak,
7 kelap-kelip, 8 polisi, 9 otomatis.

## Belum ada
Upload file lewat web, sampel klakson pilihan (masih klakson sintetis), rekaman khusus Hino RK
(memakai suara Hino 500, Mercedes Axor, dan Volvo FH).
