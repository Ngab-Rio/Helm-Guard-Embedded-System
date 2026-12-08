# Helm Guard

Firmware PlatformIO untuk ESP32 Dev Module. Firmware membaca GPS, menghitung
geofence, mengendalikan buzzer lokal, menyimpan identitas/konfigurasi di NVS,
dan mengirim lokasi ke backend melalui WiFi + HTTP setiap 30 detik saat GPS
mendapatkan fix.

Saat ini firmware **belum** memakai MPU6050, SOS button, crash detection, atau
emergency state machine.

## Status fitur

| Fitur | Status |
| ----- | ------ |
| GPS UART2 + TinyGPSPlus | Selesai |
| Deteksi GPS fix | Selesai |
| Geofence haversine | Selesai |
| Buzzer lokal | Selesai |
| Device identity (NVS) | Selesai |
| Config geofence/alarm/tracking (NVS) | Selesai |
| WiFi + HTTP POST lokasi | Selesai (MVP) |
| Command handler | Sebagian — belum terhubung ke transport |
| MPU6050 / crash detection | Belum ada |
| SOS / emergency state | Belum ada |

Detail arsitektur dan batasan ada di:

* [`PRD.md`](PRD.md) — spesifikasi firmware saat ini.
* [`docs/INTEGRATION.md`](docs/INTEGRATION.md) — bahan handoff ke backend dan
  aplikasi Android.

## Struktur folder

```text
Helm-Guard/
├── platformio.ini
├── README.md
├── PRD.md
├── helmguard_qr.png
├── docs/
│   └── INTEGRATION.md
├── tools/
│   └── generate.py
├── include/
│   └── config/
│       ├── app_config.h
│       ├── pins.h
│       └── secrets.h.example
├── src/
│   ├── main.cpp
│   ├── config/
│   │   ├── device_config.cpp
│   │   └── device_config.h
│   ├── drivers/
│   │   ├── gps/
│   │   │   ├── gps.cpp
│   │   │   └── gps.h
│   │   └── buzzer/
│   │       ├── buzzer.cpp
│   │       └── buzzer.h
│   ├── geofences/
│   │   ├── geofence.cpp
│   │   └── geofence.h
│   ├── identity/
│   │   ├── device_identity.cpp
│   │   └── device_identity.h
│   └── communications/
│       ├── api/
│       │   ├── api.cpp
│       │   └── api.h
│       ├── commands/
│       │   ├── command.cpp
│       │   └── command.h
│       ├── json/
│       │   ├── json.cpp
│       │   └── json.h
│       └── wifi/
│           ├── wifi.cpp
│           └── wifi.h
└── .pio/                 # dibuat otomatis oleh PlatformIO
```

`include/config/secrets.h` tidak disimpan di Git. File itu dibuat lokal dari
`secrets.h.example` dan sudah masuk `.gitignore`. Jika file tersebut sudah ada
di folder kerja, langsung edit; jangan salin ulang agar isinya tidak tertimpa.

## Kebutuhan

* PlatformIO
* Board ESP32 Dev Module
* Modul GPS pada UART2
* Buzzer pada GPIO 4

Pin lengkap ada di `include/config/pins.h`:

```cpp
#define GPS_RX_PIN 17
#define GPS_TX_PIN 18
#define BUZZER_PIN 4
```

## Build, upload, dan monitor

```bash
pio run
pio run --target upload
pio device monitor -b 115200
```

Jika `pio` tidak ada di PATH, sesuaikan dengan lokasi PlatformIO lokal, misalnya:

```bash
~/.platformio/penv/bin/pio run
```

## Konfigurasi lokal dan `secrets.h`

Firmware tidak memakai file `.env`. Nilai WiFi dan API URL adalah macro C++ yang
dikompilasi ke firmware.

Ada dua tempat konfigurasi:

1. `include/config/app_config.h` — default yang di-commit ke Git.
2. `include/config/secrets.h` — konfigurasi lokal, tidak di-commit, dan
   **menimpa** default.

`app_config.h` meng-include `secrets.h` lebih dulu:

```cpp
#if __has_include("config/secrets.h")
#include "config/secrets.h"
#endif

#ifndef HELM_GUARD_WIFI_SSID
#define HELM_GUARD_WIFI_SSID ""
#endif
```

Karena memakai `#ifndef`, nilai yang didefinisikan di `secrets.h` akan menang.

### Cara membuat `secrets.h`

1. Jika `include/config/secrets.h` belum ada, salin contoh:

```bash
cp include/config/secrets.h.example include/config/secrets.h
```

   Jika file sudah ada, lewati langkah ini dan langsung edit file tersebut.

2. Buka `include/config/secrets.h`, lalu ganti placeholder dengan nilai asli:

```cpp
#ifndef HELM_GUARD_SECRETS_H
#define HELM_GUARD_SECRETS_H

#define HELM_GUARD_WIFI_SSID "NamaWiFiKamu"
#define HELM_GUARD_WIFI_PASSWORD "PasswordWiFiKamu"
#define HELM_GUARD_API_URL "http://192.168.1.10:3000/api/locations"

// Opsional: UID perangkat. Harus sama dengan QR yang dicetak.
// #define HELM_GUARD_DEVICE_UID "HG-009678AC-9700-4F4F-A0C6-C8E6C2A65F3E"

#endif
```

   Jika masih ada nilai `"your-wifi-ssid"` atau `"your-wifi-password"`, berarti
   placeholder belum diganti. Firmware akan mencoba terhubung ke SSID tersebut
   dan akhirnya timeout.

3. Pastikan URL API bisa dijangkau dari ESP32:

   * Jangan pakai `127.0.0.1` atau `localhost`; dari ESP32 itu menunjuk ke
     perangkat ESP32 sendiri.
   * Gunakan IP LAN server, misalnya `http://192.168.1.10:3000/api/locations`,
     atau domain backend.
   * ESP32 dan server harus berada di jaringan yang sama jika memakai IP lokal.

4. Build dan upload ulang karena nilai ini compile-time:

```bash
pio run --target upload
pio device monitor -b 115200
```

5. Cek log Serial:

```text
Wi-Fi connected
192.168.1.123
HTTP status: 201
```

Jika muncul:

```text
Wi-Fi is not configured
```

berarti `secrets.h` belum ada, SSID kosong, atau nama file salah.

### Jangan commit `secrets.h`

File tersebut sudah masuk `.gitignore`:

```text
include/config/secrets.h
```

Cek dengan:

```bash
git check-ignore -v include/config/secrets.h
git status
```

`secrets.h` tetap berupa teks biasa di disk. Jangan dibagikan atau diunggah.

### Override UID per perangkat

UID default ada di `include/config/app_config.h`:

```cpp
#define HELM_GUARD_DEVICE_UID "HG-009678AC-9700-4F4F-A0C6-C8E6C2A65F3E"
```

Jika satu repository dipakai untuk beberapa perangkat, override nilainya di
`secrets.h`:

```cpp
#define HELM_GUARD_DEVICE_UID "HG-UID-PERANGKAT-BERIKUTNYA"
```

Saat boot, firmware menyimpan UID tersebut ke NVS. Jika NVS sudah berisi UID
lain, UID lama akan diganti. Set ke `""` jika ingin firmware membuat UID baru
secara otomatis.

## QR perangkat

`helmguard_qr.png` dibuat oleh `tools/generate.py`. QR tersebut **bukan** UID
mentah, melainkan JSON:

```json
{
  "type": "helmet_tracker",
  "version": 1,
  "device_uid": "HG-009678AC-9700-4F4F-A0C6-C8E6C2A65F3E"
}
```

Aplikasi Android harus mem-parse JSON tersebut dan mengambil field
`device_uid`. Detail ada di `docs/INTEGRATION.md`.

## Alur runtime singkat

`setup()`:

```text
identity → config NVS → buzzer → GPS → geofence → WiFi/API → ready
```

`loop()`:

```text
baca GPS → cek fix → update geofence → update buzzer → status Serial
→ kirim lokasi setiap 30 detik (saat fix)
```

## Payload lokasi saat ini

```json
{
  "gps_fix": true,
  "device_id": "HG-009678AC-9700-4F4F-A0C6-C8E6C2A65F3E",
  "latitude": -7.123456,
  "longitude": 110.123456,
  "altitude": 450.2,
  "satellites": 9,
  "speed": 42.5
}
```

Catatan:

* Key yang dipakai firmware saat ini adalah `device_id`, bukan `device_uid`.
* Tidak ada timestamp, HDOP, status geofence, atau emergency event.
* Jika GPS belum fix, firmware tidak mengirim lokasi.
* Kontrak backend belum final; lihat `docs/INTEGRATION.md`.

## Batasan yang diketahui

* `main.cpp` masih menerapkan geofence uji hardcoded saat boot.
* `alarmEnabled` belum diterapkan ke buzzer saat boot.
* `trackingEnabled` belum menghentikan pengiriman lokasi.
* Command handler belum dipanggil dari `main.cpp`.
* HTTP dan WiFi masih blocking.
* Belum ada autentikasi command/API.
* Belum ada automated test.
* MPU6050, SOS, crash detection, dan emergency state belum ada.

Daftar lengkap ada di `PRD.md` bagian **Known Limitations**.
