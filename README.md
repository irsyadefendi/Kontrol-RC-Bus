# RC Bus ESP32 (kontrol lewat HP, PWA)

Belum di-compile atau diuji di hardware. Yang sudah diuji di komputer: aturan lampu strip dan tombol web.

## Build (ESP-IDF + komponen Arduino, sama seperti proyek truk)
1. Library ESP32Servo dan WebSockets sudah tersedia di folder `components/`.
2. `cmake -P get_libs.cmake` (mengunduh Adafruit NeoPixel dan U8g2 pada commit yang sama dengan arsip proyek).
3. `idf.py set-target esp32`, lalu `idf.py build`.
4. Pertama kali lewat USB: `idf.py flash`.

Flash 4 MB, dua slot OTA masing-masing 1,94 MB (`partitions.csv`).

## Pembaruan OTA
Naikkan PROJECT_VER di CMakeLists.txt, jalankan idf.py build, lalu publikasikan build/RC_Bus.bin yang sudah diuji melalui panel admin Zetta RC. Worker membuat paket .zrc bertanda tangan; pelanggan mengunduh dengan MAC dan kode lisensi. Lihat panduan migrasi v2 di bawah.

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

## Zetta RC v2 — lisensi dan OTA bertanda tangan

- Firmware aktif adalah main/main.cpp (ESP-IDF 5.5). Jalankan cmake -P get_libs.cmake untuk menyiapkan library yang terkunci.
- **Migrasi awal:** backup data NVS bila diperlukan, program v2 melalui USB untuk board yang tepat, tanpa menghapus NVS, dan uji di meja dengan beban penggerak dilepas. Jangan menyalakan secure boot / flash encryption atau membakar eFuse sebelum prosedur produksi teruji. Lisensi MAC lama tetap dibaca; lisensi v2 terikat MAC SoftAP + tipe produk ECDSA P-256.
- Build versi baru dengan mengubah PROJECT_VER di CMakeLists.txt menjadi semver yang meningkat; idf.py build. Gunakan hanya binary aplikasi build/RC_Bus.bin, bukan bootloader/merged image.
- Admin masuk ke https://lisensirc.zetta3dofficialstore.com/admin, pilih Bus, upload aplikasi yang sudah lulus tes; server memeriksa identitas, versi, ukuran dan menandatangani paket .zrc.
- Pembeli: saat HP online buka https://lisensirc.zetta3dofficialstore.com/, masukkan MAC + lisensi, unduh file .zrc. Hubungkan kembali ke Wi-Fi RC, login, matikan kontak dan mesin; buka http://192.168.4.1/update dan unggah file .zrc. Jangan putus baterai saat update.
- ESP32 memverifikasi tanda tangan manifest, jenis produk, versi lebih tinggi, panjang, identitas image, dan SHA-256 sebelum menetapkan slot OTA. File .bin lama tidak diterima melalui OTA v2.
- Software anti-downgrade tidak sama dengan eFuse anti-rollback / Secure Boot. Akses fisik ke flash dan firmware yang belum dimigrasikan masih dapat melewati proteksi. Nonaktifkan lisensi di panel untuk memblokir download, bukan mematikan kendaraan offline.
- Uji host: g++ -std=c++11 tests/test_ota_format.cpp -o /tmp/test-rc-ota && /tmp/test-rc-ota. CI membangun binary tanpa kunci privat. Hardware dan flashing harus divalidasi sebelum penerbitan komersial.

## Produksi & Servis USB (firmware v2.0.1+)

1. Flash pertama firmware ini melalui USB, atau OTA bertanda tangan dari firmware v2 yang telah diuji. Untuk produksi/servis lepaskan beban penggerak, matikan kontak dan mesin, matikan relay/aux, dan tutup Serial Monitor.
2. Buka https://lisensirc.zetta3dofficialstore.com/admin di Chrome/Edge desktop. Masuk dengan password admin yang sudah digunakan. Pilih Produksi & Servis USB, lalu pilih port COM ESP32.
3. MAC SoftAP, produk, versi, status lisensi, dan kondisi aman dibaca dari board (UART 115200). Isi label dan pelanggan opsional. Centang pemeriksaan keselamatan.
4. Unit kosong: buat lisensi V2 dan provision otomatis. Unit telah terdaftar tetapi lisensi hilang/rusak: pulihkan kode yang sama. Unit aktif: verifikasi/catat tanpa menulis ulang; jika kode lama belum ada di database, impor dengan kartu aktivasi aslinya bila fingerprint cocok.
5. Firmware mengunci kontrol Wi-Fi sementara maksimal 120 detik dan membatalkan sesi Wi-Fi lama; menolak operasi ketika kendaraan belum aman, MAC/produk berbeda, atau signature tidak valid. Kode lisensi disimpan ke NVS dan diverifikasi kembali. Tidak ada reset NVS, flashing otomatis, atau konfigurasi pin baru. Setelah servis, sambung/login kembali ke Wi-Fi RC.
6. Jika kabel terputus, baca ulang identitas. DB mempertahankan lisensi yang sudah diterbitkan berstatus pending sampai readback terverifikasi. Jangan membuat lisensi baru.
7. Tes lokal parser: g++ -std=c++11 tests/test_usb_protocol.cpp -o /tmp/test-rc-usb && /tmp/test-rc-usb. Pengujian UART, NVS, reset, failsafe dan output pada board asli harus dilakukan sebelum pemakaian komersial.
