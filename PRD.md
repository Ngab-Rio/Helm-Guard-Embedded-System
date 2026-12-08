# HELM GUARD

## Embedded System Specification

**Version:** 0.2 — Current Firmware
**Platform:** ESP32
**Framework:** Arduino (PlatformIO)
**Domain:** Embedded System / IoT
**Project:** Helm Guard — Smart Helmet Monitoring

> Dokumen ini mencerminkan firmware yang benar-benar tersedia di repository.
> Fitur yang belum diimplementasikan dipisahkan secara eksplisit pada bagian
> **Known Limitations** dan **Development Roadmap**.

---

# 1. Embedded System Overview

## 1.1 Purpose

Helm Guard adalah perangkat embedded berbasis ESP32 yang dipasang pada helm.
Firmware saat ini berfokus pada:

* pembacaan lokasi GPS;
* penentuan apakah perangkat berada di dalam atau di luar geofence;
* peringatan lokal menggunakan buzzer;
* identitas perangkat yang persisten;
* penyimpanan konfigurasi perangkat di NVS;
* pengiriman lokasi ke backend melalui WiFi dan HTTP;
* penanganan command konfigurasi (handler sudah ada, transport belum
  terintegrasi).

## 1.2 Implemented Capabilities

| Fitur | Status | Modul |
| ----- | ------ | ----- |
| GPS parsing | Implemented | `src/drivers/gps` |
| Deteksi GPS fix | Implemented | `src/drivers/gps` |
| Geofence haversine | Implemented | `src/geofences` |
| Buzzer lokal | Implemented | `src/drivers/buzzer` |
| Device identity | Implemented | `src/identity` |
| Konfigurasi NVS | Implemented | `src/config` |
| WiFi STA | Implemented | `src/communications/wifi` |
| JSON payload lokasi | Implemented | `src/communications/json` |
| HTTP POST lokasi | Implemented | `src/communications/api` |
| Command handler | Implemented, belum dipanggil | `src/communications/commands` |
| MPU6050 / IMU | Tidak ada | — |
| SOS button | Tidak ada | — |
| Crash detection | Tidak ada | — |
| Emergency state machine | Tidak ada | — |

## 1.3 Main System Flow

Alur firmware saat ini:

```text
GPS Module
    │ NMEA
    ▼
ESP32 UART2
    │
    ▼
TinyGPSPlus
    │
    ├──────────────► Status GPS (fix / no fix)
    │
    ▼
Geofence Check
    │
    ▼
Buzzer
    │
    └──────────────► Local alert

ESP32
    │
    ▼
WiFi
    │
    ▼
HTTP POST /api/locations
    │
    ▼
Backend
```

Tidak ada pembacaan MPU6050, tombol SOS, crash detection, atau emergency
state machine pada firmware saat ini.

---

# 2. Hardware Architecture

## 2.1 Current Hardware

| Component | Role | Status |
| --------- | ---- | ------ |
| ESP32 Dev Module | Main controller | Digunakan |
| GPS Module | Location tracking | Digunakan |
| Buzzer | Local alert | Digunakan |
| WiFi (internal ESP32) | Komunikasi backend | Digunakan |

Komponen berikut **belum** digunakan oleh firmware:

* MPU6050 / IMU;
* SOS button;
* battery monitoring;
* display;
* LED indicator;
* vibration motor;
* modul cellular.

## 2.2 Communication Interfaces

| Interface | Device | Fungsi |
| --------- | ------ | ------ |
| UART2 | GPS | Menerima data NMEA |
| GPIO | Buzzer | Output peringatan lokal |
| WiFi | Backend API | Komunikasi HTTP |
| NVS | Internal ESP32 | Menyimpan identity dan config |

## 2.3 Optional / Future Hardware

Komponen berikut hanya boleh ditambahkan setelah kode driver dan kebutuhan
hardware benar-benar tersedia:

* MPU6050 untuk crash detection;
* SOS button;
* battery voltage monitor;
* OLED / LED indicator;
* modul GSM/LTE.

---

# 3. Pin & Interface Mapping

Sumber konfigurasi pin: `include/config/pins.h`.

## 3.1 GPS

| GPS | ESP32 |
| --- | ----- |
| TX | GPIO 17 |
| RX | GPIO 18 |
| GND | GND |
| VCC | Sesuai modul |

Konfigurasi firmware:

```text
HardwareSerial UART2
Baud rate: 9600
Format: SERIAL_8N1
ESP32 RX: GPIO 17
ESP32 TX: GPIO 18
```

## 3.2 Buzzer

| Buzzer | ESP32 |
| ------ | ----- |
| Signal | GPIO 4 |
| GND | GND |

Buzzer dikendalikan sebagai output digital (`HIGH` / `LOW`).

## 3.3 MPU6050

Tidak ada pin, driver, atau library MPU6050 di firmware saat ini.

## 3.4 SOS Button

Tidak ada pin atau driver SOS button di firmware saat ini.

---

# 4. Firmware Architecture

## 4.1 Struktur Aktual

```text
src/
├── main.cpp
├── config/
│   ├── device_config.cpp
│   └── device_config.h
├── drivers/
│   ├── gps/
│   │   ├── gps.cpp
│   │   └── gps.h
│   └── buzzer/
│       ├── buzzer.cpp
│       └── buzzer.h
├── geofences/
│   ├── geofence.cpp
│   └── geofence.h
├── identity/
│   ├── device_identity.cpp
│   └── device_identity.h
└── communications/
    ├── wifi/
    ├── json/
    ├── api/
    └── commands/
```

Konfigurasi tambahan:

```text
include/config/
├── app_config.h
├── pins.h
└── secrets.h.example
```

## 4.2 Layer

| Layer | Isi |
| ----- | --- |
| Driver | GPS, buzzer |
| Domain / Service | Geofence, identity, device config |
| Communication | WiFi, JSON, HTTP API, command handler |
| Application | `main.cpp` |

## 4.3 Main Entry Point

`main.cpp` saat ini menjalankan lifecycle berikut:

```cpp
void setup() {
    // Serial, identity, config, drivers, geofence, API
}

void loop() {
    // GPS update, geofence, buzzer, status, API send
}
```

Belum ada `appInit()` / `appUpdate()` atau state machine terpisah.

## 4.4 Boot Sequence

```text
Serial init
   ↓
DeviceIdentity::begin()
   ↓
deviceConfigBegin()
   ↓
buzzerBegin()
   ↓
gpsHasBegin()
   ↓
geofenceBegin()
   ↓
Apply geofence config (jika tersedia)
   ↓
apiBegin() → wifiBegin()
   ↓
systemReady = true
```

Jika identity atau konfigurasi gagal, `setup()` berhenti dan `loop()` tidak
menjalankan proses utama.

## 4.5 Runtime Loop

Setiap iterasi:

1. Membaca data GPS yang tersedia dari UART.
2. Mengecek GPS fix.
3. Jika fix dan geofence aktif, menghitung jarak ke pusat geofence.
4. Meng-update buzzer.
5. Mencetak status ke Serial setiap 1 detik.
6. Mengirim lokasi ke API setiap 30 detik saat GPS fix.

Loop memakai `delay(2)` di akhir iterasi.

---

# 5. Device Identity

## 5.1 Tujuan

Setiap perangkat memiliki UID yang digunakan pada payload API dan validasi
command.

## 5.2 Implementasi

* UID disimpan di NVS namespace `device`, key `device_uid`.
* Format UID hasil generate: `HG-` + UUID v4.
* UUID dibuat dengan `esp_random()`.
* UID dapat ditentukan terlebih dahulu melalui
  `HELM_GUARD_DEVICE_UID` di `include/config/app_config.h` atau
  `include/config/secrets.h`.
* Jika UID pre-provisioned diisi dan berbeda dengan UID di NVS, firmware akan
  mengganti UID tersimpan saat boot.
* Jika UID pre-provisioned kosong, firmware membuat UID baru saat pertama kali
  boot.
* UID divalidasi: tidak kosong, maksimal 64 karakter, dan hanya karakter
  printable ASCII.

## 5.3 Penggunaan

UID dipakai oleh:

* payload lokasi (`device_id`);
* validasi `device_uid` pada command;
* ACK command (`device_uid`).

## 5.4 Batasan

* UID tidak terikat ke hardware MAC.
* Jika NVS dihapus, UID dapat berubah kecuali pre-provisioned UID diisi.
* Belum ada mekanisme reset identity dari firmware.

---

# 6. Device Configuration

## 6.1 Struktur

```cpp
struct DeviceConfig {
    double latitude;
    double longitude;
    double radiusMeters;

    bool geofenceConfigured;
    bool geofenceEnabled;
    bool alarmEnabled;
    bool trackingEnabled;
};
```

## 6.2 Penyimpanan NVS

Namespace: `helmguard`.

| Key | Tipe | Arti |
| --- | ---- | ---- |
| `configured` | bool | Penanda konfigurasi lengkap |
| `latitude` | double | Latitude pusat geofence |
| `longitude` | double | Longitude pusat geofence |
| `radius` | double | Radius geofence (meter) |
| `gf_configured` | bool | Geofence sudah pernah dikonfigurasi |
| `geofence` | bool | Geofence aktif |
| `alarm` | bool | Alarm/buzzer aktif |
| `tracking` | bool | Tracking lokasi aktif |

Default:

```text
latitude          = 0.0
longitude         = 0.0
radiusMeters      = 30.0
geofenceConfigured = false
geofenceEnabled   = false
alarmEnabled      = true
trackingEnabled   = true
```

## 6.3 Validasi

`deviceConfigSave()` menolak konfigurasi jika:

* radius bukan bilangan finite;
* radius <= 0;
* radius > 100000 meter;
* geofence sudah dikonfigurasi tetapi latitude/longitude tidak valid atau di
  luar rentang.

## 6.4 Fungsi

| Fungsi | Kegunaan |
| ------ | -------- |
| `deviceConfigBegin()` | Inisialisasi NVS dan load config |
| `deviceConfigGet()` | Mengambil salinan config |
| `deviceConfigSave()` | Validasi dan simpan config |
| `deviceConfigReset()` | Kembalikan config ke default |

## 6.5 Catatan Implementasi

* `trackingEnabled` sudah disimpan, tetapi belum dipakai untuk menghentikan
  pengiriman lokasi di `main.cpp`.
* `alarmEnabled` sudah disimpan, tetapi belum diterapkan ke buzzer saat boot.
* `main.cpp` masih menerapkan geofence uji tetap setelah config dimuat.
* Penulisan NVS belum atomik penuh: penanda `configured` ditulis `false`
  sebelum field lain, lalu `true` setelah selesai.

---

# 7. GPS Subsystem

## 7.1 Purpose

GPS menentukan posisi perangkat dan status fix.

## 7.2 Data Flow

```text
GPS Module
    │ NMEA
    ▼
ESP32 UART2 (GPIO 17/18)
    │
    ▼
TinyGPSPlus
    │
    ▼
GPS getter
```

## 7.3 Data yang Tersedia

Firmware mengekspos:

* latitude;
* longitude;
* altitude;
* jumlah satelit;
* kecepatan (km/h);
* status fix.

Firmware **tidak** mengekspos timestamp GPS atau HDOP ke layer komunikasi.

## 7.4 Status Fix

```cpp
gpsHasFix() =
    gps.location.isValid() &&
    gps.location.age() < 2000 ms
```

Jika belum fix:

* geofence tidak dihitung;
* buzzer dimatikan;
* pengiriman lokasi ke API dilewati;
* status Serial menampilkan `GPS: NO FIX`.

## 7.5 Transmission Policy

Saat GPS fix, lokasi dikirim:

* segera setelah fix pertama;
* setiap 30 detik berikutnya.

Tidak ada interval berbeda untuk mode warning/emergency karena mode tersebut
belum ada di firmware.

---

# 8. Geofence Subsystem

## 8.1 Purpose

Geofence menentukan apakah perangkat berada di dalam atau di luar area aman.

## 8.2 Konfigurasi

```text
center latitude
center longitude
radius (meter)
enabled
```

Radius default: 30 meter.

## 8.3 Perhitungan

Jarak dihitung menggunakan formula haversine:

```text
d = 2 × R × atan2(√a, √(1−a))

a = sin²(Δlat/2)
  + cos(lat1) × cos(lat2) × sin²(Δlon/2)

R = 6.371.000 meter
```

Status:

```text
distance <= radius  → INSIDE
distance >  radius  → OUTSIDE
```

`OUTSIDE` memicu buzzer.

## 8.4 API Modul

| Fungsi | Kegunaan |
| ------ | -------- |
| `geofenceBegin()` | Reset state geofence |
| `geofenceSetConfig()` | Set pusat, radius, dan status aktif |
| `geofenceSetEnabled()` | Aktifkan/nonaktifkan geofence |
| `geofenceUpdate()` | Hitung dan kembalikan status outside |
| `geofenceIsInitialized()` | Cek config tersedia |
| `geofenceIsEnabled()` | Cek geofence aktif |
| `geofenceGetDistanceMeters()` | Jarak terakhir |
| `geofenceGetRadiusMeters()` | Radius aktif |

## 8.5 Batasan

* Belum ada hysteresis/debounce di batas radius.
* `geofenceSetConfig()` hanya memvalidasi radius > 0, tanpa batas atas.
* `main.cpp` masih menimpa config geofence dengan nilai uji tetap.
* Belum ada getter untuk koordinat pusat.

---

# 9. Buzzer Subsystem

## 9.1 Hardware

Buzzer aktif pada GPIO 4, dikendalikan digital.

## 9.2 Perilaku Saat Ini

| Kondisi | Buzzer |
| ------- | ------ |
| Alarm disabled | OFF |
| GPS belum fix | OFF |
| GPS fix pertama | Beep 200 ms |
| Di dalam geofence | OFF |
| Di luar geofence | ON terus-menerus |

## 9.3 Fungsi

| Fungsi | Kegunaan |
| ------ | -------- |
| `buzzerBegin()` | Inisialisasi pin dan state |
| `buzzerUpdate(gpsFix, outsideGeofence)` | Update output buzzer |
| `buzzerSetEnabled(bool)` | Enable/disable alarm |

## 9.4 Batasan

* Belum ada pola warning/emergency seperti konsep awal PRD.
* Di luar geofence buzzer menyala terus, bukan pola tertentu.
* `buzzerSetEnabled()` belum dipanggil dengan nilai dari config saat boot.
* Belum ada kontrol volume atau tone.

---

# 10. Command Handler

## 10.1 Status Integrasi

Handler command sudah diimplementasikan di
`src/communications/commands/command.cpp`, tetapi **belum dipanggil** dari
`main.cpp` atau transport lain.

`commandsBegin()` belum dipanggil. `commandsProcess()` belum memiliki caller,
sehingga command belum dapat diterima perangkat pada runtime.

## 10.2 Format Request

```json
{
  "command": "SET_GEOFENCE",
  "command_id": "cmd-001",
  "device_uid": "HG-XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX",
  "payload": {}
}
```

## 10.3 Command yang Didukung

| Command | Payload | Efek |
| ------- | ------- | ---- |
| `SET_GEOFENCE` | `latitude`, `longitude`, `radius_meters`, `enabled` | Simpan dan terapkan geofence |
| `ENABLE_GEOFENCE` | — | Aktifkan geofence |
| `DISABLE_GEOFENCE` | — | Nonaktifkan geofence |
| `ENABLE_ALARM` | — | Aktifkan alarm/buzzer |
| `DISABLE_ALARM` | — | Nonaktifkan alarm/buzzer |
| `SET_TRACKING` | `enabled` | Simpan status tracking |

## 10.4 Validasi

Handler memeriksa:

* JSON dapat di-parse;
* `command_id` dan `device_uid` tidak kosong;
* `device_uid` sama dengan UID perangkat;
* payload SET_GEOFENCE memiliki tipe data yang benar;
* latitude antara -90..90;
* longitude antara -180..180;
* radius > 0 dan <= 100000;
* payload SET_TRACKING memiliki boolean `enabled`.

## 10.5 Response ACK

```json
{
  "device_uid": "HG-...",
  "command_id": "cmd-001",
  "status": "success",
  "message": "Geofence configuration updated"
}
```

Status yang dipakai: `success` atau `failed`.

Jika JSON gagal di-parse atau buffer ACK tidak cukup, fungsi mengembalikan
`false` tanpa ACK.

## 10.6 Batasan

* Belum ada autentikasi token/HMAC.
* Belum ada timestamp, nonce, atau replay protection.
* Belum ada audit log command.
* Belum ada deduplikasi `command_id`.
* UID mismatch mengembalikan UID perangkat saat ini di ACK.
* `SET_TRACKING` belum memengaruhi pengiriman lokasi.
* Penyimpanan config dan penerapan runtime belum sepenuhnya transaksional.

---

# 11. Communication Subsystem

## 11.1 WiFi

Konfigurasi WiFi berasal dari `include/config/app_config.h`, yang dapat
di-override oleh `include/config/secrets.h`.

```cpp
#define HELM_GUARD_WIFI_SSID "..."
#define HELM_GUARD_WIFI_PASSWORD "..."
```

Perilaku:

* mode `WIFI_STA`;
* timeout koneksi 15 detik;
* status koneksi dicek sebelum mengirim;
* jika terputus, API mencoba reconnect.

WiFi dan API URL adalah konfigurasi compile-time, bukan disimpan di NVS.
Perubahan memerlukan build dan flash ulang.

## 11.2 HTTP API

```text
ESP32
  │
  ▼
WiFi
  │
  ▼
HTTPClient
  │
  ▼
POST HELM_GUARD_API_URL
```

Karakteristik:

* `Content-Type: application/json`;
* timeout HTTP 10 detik;
* mengirim payload lokasi;
* mencatat HTTP status dan response body ke Serial;
* dianggap sukses jika status 2xx.

Belum ada:

* authentication header;
* retry dengan backoff;
* queue offline;
* HTTPS certificate handling;
* pengiriman emergency event.

## 11.3 Blocking Behavior

`wifiBegin()` dan `apiSendLocation()` masih blocking. Saat koneksi atau HTTP
request berlangsung, pembacaan GPS dan update buzzer berhenti sementara.
Untuk MVP ini diterima, tetapi perlu diperbaiki sebelum fitur emergency
ditambahkan.

---

# 12. Device → API Contract

> Contract backend masih dibahas dengan tim backend. Bagian ini mencatat
> payload yang **saat ini dihasilkan firmware**, bukan kontrak final.
> Dokumen handoff untuk backend/Android ada di
> [`docs/INTEGRATION.md`](docs/INTEGRATION.md).

## 12.1 Location Payload

Saat GPS fix:

```json
{
  "gps_fix": true,
  "device_id": "HG-XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX",
  "latitude": -7.123456,
  "longitude": 110.123456,
  "altitude": 450.2,
  "satellites": 9,
  "speed": 42.5
}
```

Saat tidak ada fix, firmware tidak memanggil endpoint lokasi. Status
`gps_fix: false` tetap dapat dibentuk oleh `gpsGetJson()`, tetapi alur
`apiSendLocation()` melewatkan pengiriman jika fix tidak valid.

## 12.2 Field yang Tidak Ada

Payload saat ini tidak memuat:

* timestamp;
* HDOP;
* event type;
* emergency status;
* command ACK.

## 12.3 Endpoint Default

```text
http://127.0.0.1:3000/api/locations
```

Nilai ini hanya default di `app_config.h`. Untuk perangkat nyata, URL harus
diarahkan ke IP LAN server atau domain backend melalui `secrets.h`.

---

# 13. Error Handling & Fail-Safe

| Kondisi | Perilaku Saat Ini | Gap |
| ------- | ----------------- | --- |
| Identity NVS gagal | `setup()` berhenti | Tidak ada indikator hardware |
| Config NVS gagal | `setup()` berhenti | Tidak ada fallback runtime |
| GPS belum fix | Buzzer OFF, API skip | Tidak ada status LED |
| GPS hilang setelah fix | Fix dianggap invalid setelah 2 detik | Buzzer langsung OFF |
| WiFi gagal saat boot | `apiBegin()` gagal diam-diam | Tidak ada retry periodik selain saat kirim |
| WiFi putus saat kirim | Coba reconnect sekali | Tidak ada backoff |
| HTTP gagal | Log error | Tidak ada retry/queue |
| Geofence invalid | Tidak update; status lama | Tidak ada alarm konfigurasi |
| Command invalid | ACK failed | Caller belum terintegrasi |
| Command parser error | Return false tanpa ACK | Caller tidak bisa membedakan penyebab |

Prinsip fail-safe yang sudah diterapkan: data GPS tidak valid tidak dianggap
sebagai koordinat `0,0`, dan status fix dicek sebelum geofence/API.

---

# 14. Testing

## 14.1 Status Saat Ini

Belum ada automated test di repository. Build firmware dapat diverifikasi
dengan:

```bash
pio run
```

Build terakhir pada dokumen ini: **SUCCESS** (ESP32 Dev Module).

## 14.2 Manual Test yang Relevan

### GPS

* UART menerima NMEA;
* `gpsHasFix()` berubah menjadi true setelah fix;
* latitude/longitude/satellites tampil di Serial;
* saat GPS dicabut, status kembali `NO FIX`.

### Identity

* Boot pertama tanpa UID di NVS → UID dibuat dan disimpan;
* Boot berikutnya → UID sama;
* Pre-provisioned UID berbeda → NVS diganti;
* Restart → UID tetap.

### Config

* Tanpa config tersimpan → default dimuat;
* Simpan config → restart → nilai tetap;
* Config invalid → default dimuat ulang;
* `deviceConfigReset()` mengembalikan default.

### Geofence

* Titik di dalam radius → INSIDE, buzzer OFF;
* Titik di luar radius → OUTSIDE, buzzer ON;
* Geofence disabled → tidak ada alarm;
* GPS tidak fix → geofence tidak dihitung.

### WiFi / API

* SSID/password benar → terhubung dan mendapat IP;
* SSID kosong → log `Wi-Fi is not configured`;
* API hidup → HTTP 2xx;
* API mati → error tercatat, firmware tetap berjalan.

### Command

* Command valid → ACK success;
* UID berbeda → ACK failed;
* Payload geofence di luar range → ACK failed;
* Command tidak dikenal → ACK failed;
* Buffer ACK kecil → return false.

## 14.3 Test yang Belum Ada

* unit test untuk validasi config;
* unit test untuk haversine/geofence;
* unit test untuk command handler;
* integration test otomatis;
* long-duration test;
* hardware-in-the-loop test.

---

# 15. Known Limitations

Daftar ini adalah gap nyata antara firmware dan konsep awal Helm Guard:

1. MPU6050 tidak digunakan dan tidak ada driver IMU.
2. Tidak ada SOS button.
3. Tidak ada crash detection.
4. Tidak ada state machine `NORMAL / WARNING / EMERGENCY / OFFLINE`.
5. Tidak ada emergency event maupun emergency payload.
6. Command handler belum dipanggil dari `main.cpp`.
7. `main.cpp` masih menerapkan geofence uji hardcoded setiap boot.
8. `alarmEnabled` belum diterapkan ke buzzer saat boot.
9. `trackingEnabled` belum menghentikan pengiriman lokasi.
10. HTTP dan WiFi masih blocking.
11. Belum ada autentikasi command dan API.
12. Belum ada retry/queue untuk pengiriman yang gagal.
13. Belum ada automated test.
14. Belum ada power management/battery monitoring.
15. Penulisan config NVS belum atomik penuh.
16. Geofence belum memiliki hysteresis.
17. Kontrak backend belum final.

---

# 16. Development Roadmap

## Phase 1 — GPS

**Status: COMPLETED**

* UART2 9600;
* NMEA via TinyGPSPlus;
* fix detection;
* latitude, longitude, altitude, satellites, speed.

## Phase 2 — Firmware Modularization

**Status: COMPLETED**

* driver GPS dipisahkan;
* driver buzzer dipisahkan;
* modul geofence, identity, config, dan communication dibuat.

## Phase 3 — Device Identity

**Status: COMPLETED**

* UID UUID v4;
* penyimpanan NVS;
* pre-provisioned UID;
* penggunaan UID di payload API.

## Phase 4 — Device Configuration

**Status: COMPLETED**

* config geofence/alarm/tracking di NVS;
* validasi config;
* load/save/reset.

## Phase 5 — Geofence & Buzzer

**Status: COMPLETED**

* haversine;
* status inside/outside;
* buzzer lokal;
* enable/disable alarm.

## Phase 6 — WiFi, JSON, API

**Status: COMPLETED (MVP)**

* WiFi STA;
* JSON lokasi;
* HTTP POST berkala.

## Phase 7 — Command Handler

**Status: PARTIAL**

* parser dan handler tersedia;
* command yang didukung sudah didefinisikan;
* transport dan integrasi ke `main.cpp` belum ada.

## Phase 8 — Command Integration & Hardening

**Status: NEXT**

Target:

* hubungkan command ke transport (Serial/HTTP/queue);
* panggil `commandsBegin()` dan `commandsProcess()`;
* terapkan `alarmEnabled` dan `trackingEnabled` saat boot/runtime;
* hapus geofence uji hardcoded;
* tambahkan autentikasi command;
* tambahkan unit test.

## Phase 9 — Communication Reliability

**Status: PLANNED**

* non-blocking HTTP;
* retry/backoff;
* queue offline;
* kontrak backend final;
* HTTPS.

## Phase 10 — Crash Detection & Emergency

**Status: PLANNED / NOT IMPLEMENTED**

* MPU6050 driver;
* acceleration/gyro processing;
* crash candidate + validation;
* SOS button;
* emergency state machine;
* emergency payload;
* local alert patterns.

Fitur pada phase ini **tidak boleh** dianggap tersedia sampai kode dan
pengujian hardware benar-benar ada.

## Phase 11 — Power & Field Testing

**Status: PLANNED**

* battery monitoring;
* power optimization;
* long-duration test;
* false-positive/false-negative analysis untuk crash detection.

---

# 17. Embedded System Design Principles

Prinsip yang relevan dengan firmware saat ini:

### 1. Separation of Concerns

```text
Driver
  ↓
Domain / Config
  ↓
Communication
  ↓
Application (main)
```

### 2. Hardware Independence

Logika geofence dan config tidak membaca register sensor secara langsung.
Driver GPS/buzzer menjadi batas hardware.

### 3. Interval Berbasis `millis()`

Status dan pengiriman lokasi memakai `millis()`, bukan `delay()` panjang,
kecuali `delay(2)` kecil di akhir loop.

### 4. Fail-Safe Dasar

* GPS tanpa fix tidak dianggap posisi valid;
* koordinat tidak valid ditolak;
* config invalid dikembalikan ke default;
* API gagal tidak menghentikan loop.

### 5. Data Validation

* koordinat, radius, dan payload command divalidasi;
* identity divalidasi sebelum disimpan;
* API hanya menerima data saat GPS fix.

### 6. API Boundary

ESP32 tidak mengakses database secara langsung.

```text
ESP32 → API → Backend → Database
```

### 7. Incremental Development

Fitur yang belum ada (MPU6050, SOS, crash detection, emergency state) tetap
dipisahkan sebagai roadmap dan tidak dicampur dengan spesifikasi firmware
saat ini.
