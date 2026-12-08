# Helm Guard — Integration & API Handoff

**Version:** 0.1 draft
**Audience:** Backend, Android, dan AI coding agent
**Status:** Sebagian sudah diimplementasikan di firmware, sebagian masih proposal.
**Source of truth firmware:** `src/` dan `PRD.md`

> Dokumen ini **bukan kontrak final**. Tujuannya menjadi bahan komunikasi
> antara firmware, backend, dan aplikasi Android. Setiap bagian diberi label:
>
> * **[IMPLEMENTED]** — sudah ada di firmware.
> * **[PROPOSED]** — usulan, belum tentu disetujui backend.
> * **[TBD]** — harus diputuskan bersama tim backend/Android.
> * **[NOT IMPLEMENTED]** — belum ada dan tidak boleh diasumsikan ada.

---

# 1. Cara Memakai Dokumen Ini

Dokumen ini bisa diberikan ke anak informatika atau AI coding agent bersama
`PRD.md`.

Aturan untuk AI agent:

1. Jangan menganggap endpoint `[PROPOSED]` sudah tersedia.
2. Jangan menambah field atau status yang tidak tertulis di sini tanpa
   konfirmasi.
3. Perlakukan `[IMPLEMENTED]` sebagai perilaku firmware saat ini.
4. Jangan membuat fitur Android untuk crash/SOS/emergency karena firmware
   belum memilikinya.
5. Jika ada `[TBD]`, ajukan pertanyaan; jangan mengarang kontrak.
6. Gunakan `device_uid` sebagai identitas perangkat di aplikasi.
7. Perhatikan bahwa payload lokasi firmware saat ini memakai key `device_id`,
   bukan `device_uid`. Jangan mengubah salah satu sisi tanpa kesepakatan.

---

# 2. System Overview

```text
┌──────────────┐        HTTP POST        ┌──────────────┐
│ ESP32        │ ──────────────────────► │ Backend API  │
│ Helm Guard   │                         │              │
└──────────────┘                         └──────┬───────┘
                                                │
                                                │ HTTPS/REST
                                                ▼
                                         ┌──────────────┐
                                         │ Android App  │
                                         └──────────────┘
```

Poin penting:

* ESP32 adalah **HTTP client**. Firmware tidak menjalankan HTTP server.
* Android **tidak boleh** mengakses ESP32 langsung.
* Semua komunikasi aplikasi harus melalui backend.
* Backend bertanggung jawab atas autentikasi, penyimpanan, validasi,
  antrean command, dan notifikasi.
* Firmware hanya mengirim lokasi secara periodik dan (nanti) menerima command.

---

# 3. Identifiers

## 3.1 `device_uid` [IMPLEMENTED]

Format hasil firmware:

```text
HG-<UUID v4>
```

Contoh:

```text
HG-009678AC-9700-4F4F-A0C6-C8E6C2A65F3E
```

Sifat:

* disimpan di NVS perangkat;
* dapat di-pre-provision sesuai QR yang dicetak;
* dipakai di payload API dan validasi command.

## 3.2 QR Code [IMPLEMENTED ARTIFACT]

QR yang dicetak dibuat oleh `tools/generate.py` dan berisi JSON, bukan UID
mentah:

```json
{
  "type": "helmet_tracker",
  "version": 1,
  "device_uid": "HG-009678AC-9700-4F4F-A0C6-C8E6C2A65F3E"
}
```

Android harus mem-parse JSON tersebut dan mengambil field `device_uid`.
Jangan menganggap isi QR hanya string UID.

Jika format QR berubah, naikkan `version` dan sesuaikan parser aplikasi.

## 3.3 `command_id` [IMPLEMENTED di handler]

* Dibuat oleh backend/aplikasi.
* Harus unik per command.
* Dipakai untuk mencocokkan ACK.
* Firmware saat ini **belum** melakukan deduplikasi `command_id`.

## 3.4 `location_id` / `report_id` [TBD]

Belum ada ID lokasi dari firmware. Backend dapat membuat ID sendiri saat
menyimpan data.

---

# 4. Firmware Capabilities

## 4.1 Sudah Ada

| Fitur | Status | Catatan |
| ----- | ------ | ------- |
| GPS fix + koordinat | [IMPLEMENTED] | UART2, TinyGPSPlus |
| Pengiriman lokasi | [IMPLEMENTED] | Setiap 30 detik saat fix |
| Device identity | [IMPLEMENTED] | UID persisten di NVS |
| Geofence | [IMPLEMENTED] | Haversine, inside/outside |
| Buzzer | [IMPLEMENTED] | Lokal, bukan status backend |
| Config NVS | [IMPLEMENTED] | Geofence, alarm, tracking |
| WiFi | [IMPLEMENTED] | STA, timeout 15 detik |
| JSON + HTTP | [IMPLEMENTED] | POST lokasi |
| Command handler | [PARTIAL] | Parser/handler ada, transport belum |
| Command ACK | [IMPLEMENTED] | Hanya saat handler dipanggil |

## 4.2 Tidak Ada

* MPU6050 / IMU;
* SOS button;
* crash detection;
* emergency event;
* emergency payload;
* state machine `NORMAL/WARNING/EMERGENCY/OFFLINE`;
* battery monitoring;
* HTTPS/autentikasi device;
* retry/queue offline;
* HTTP server di ESP32;
* push notification langsung dari ESP32.

Android **tidak boleh** menampilkan fitur crash/SOS/emergency sampai firmware
dan backend benar-benar menyediakannya.

---

# 5. Device → Backend: Location Payload

## 5.1 Endpoint Saat Ini [IMPLEMENTED di firmware]

Default firmware:

```http
POST /api/locations
Content-Type: application/json
```

Default URL ada di `include/config/app_config.h` dan dapat dioverride lewat
`include/config/secrets.h`:

```cpp
#define HELM_GUARD_API_URL "http://192.168.1.10:3000/api/locations"
```

URL final harus disepakati dengan backend.

## 5.2 Payload [IMPLEMENTED]

Saat GPS fix:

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

Tipe data:

| Field | Tipe | Catatan |
| ----- | ---- | ------- |
| `gps_fix` | boolean | Saat request dikirim selalu `true` |
| `device_id` | string | Berisi UID perangkat |
| `latitude` | number | Derajat |
| `longitude` | number | Derajat |
| `altitude` | number | Meter |
| `satellites` | integer | Jumlah satelit |
| `speed` | number | km/h |

## 5.3 Field yang Belum Ada

* `timestamp` perangkat;
* `hdop`;
* `inside_geofence` / `outside_geofence`;
* `alarm_enabled`;
* `tracking_enabled`;
* `event_type`;
* `battery`;
* `firmware_version`.

Backend harus memakai waktu server (`received_at`) karena ESP32 belum
melakukan sinkronisasi waktu.

## 5.4 Perilaku Pengiriman [IMPLEMENTED]

* Kirim pertama kali setelah GPS fix.
* Kirim berikutnya setiap 30 detik.
* Jika tidak ada GPS fix, firmware **tidak mengirim** request.
* Timeout HTTP 10 detik.
* Jika WiFi terputus, firmware mencoba reconnect sekali sebelum kirim.
* Response 2xx dianggap sukses.
* Body response hanya dicatat ke Serial, belum diproses.

## 5.5 Konsekuensi untuk Backend/Aplikasi [IMPORTANT]

Karena firmware tidak mengirim status geofence:

* backend harus menghitung sendiri `inside/outside` dari koordinat terakhir
  dan config geofence; atau
* firmware harus diubah untuk mengirim status tersebut.

Karena firmware tidak mengirim heartbeat:

* backend tidak bisa membedakan “perangkat mati” dan “GPS belum fix” hanya dari
  data lokasi;
* perlu heartbeat atau endpoint status terpisah [TBD].

---

# 6. Backend → Android API

Semua endpoint di bagian ini adalah **[PROPOSED]**. Nama endpoint, autentikasi,
dan bentuk response harus disepakati dengan tim backend.

## 6.1 Device List

```http
GET /api/devices
```

Response yang diusulkan:

```json
{
  "devices": [
    {
      "device_uid": "HG-...",
      "name": "Helm A",
      "online": true,
      "last_seen": "2026-12-08T10:00:00Z"
    }
  ]
}
```

## 6.2 Device Detail / Current State

```http
GET /api/devices/{device_uid}
```

Response yang diusulkan:

```json
{
  "device_uid": "HG-...",
  "name": "Helm A",
  "online": true,
  "last_seen": "2026-12-08T10:00:00Z",
  "gps_fix": true,
  "latitude": -7.123456,
  "longitude": 110.123456,
  "altitude": 450.2,
  "satellites": 9,
  "speed": 42.5,
  "geofence": {
    "configured": true,
    "enabled": true,
    "latitude": -7.123000,
    "longitude": 110.123000,
    "radius_meters": 30,
    "state": "inside"
  },
  "alarm_enabled": true,
  "tracking_enabled": true,
  "updated_at": "2026-12-08T10:00:00Z"
}
```

`geofence.state` adalah **[TBD]**: dihitung backend atau dikirim firmware.
Nilai yang disarankan: `inside`, `outside`, `unknown`.

## 6.3 Location History

```http
GET /api/devices/{device_uid}/locations?from=...&to=...&limit=100
```

Response yang diusulkan:

```json
{
  "locations": [
    {
      "received_at": "2026-12-08T10:00:00Z",
      "gps_fix": true,
      "latitude": -7.123456,
      "longitude": 110.123456,
      "altitude": 450.2,
      "satellites": 9,
      "speed": 42.5,
      "inside_geofence": true
    }
  ]
}
```

## 6.4 Send Command from App

```http
POST /api/devices/{device_uid}/commands
Content-Type: application/json
```

Request yang diusulkan:

```json
{
  "command": "SET_GEOFENCE",
  "payload": {
    "latitude": -7.123456,
    "longitude": 110.123456,
    "radius_meters": 30,
    "enabled": true
  }
}
```

Backend membuat `command_id`, menyimpan command, lalu mengirimkannya ke
perangkat. Response:

```json
{
  "command_id": "cmd-001",
  "status": "pending"
}
```

## 6.5 Command Status

```http
GET /api/commands/{command_id}
```

Response yang diusulkan:

```json
{
  "command_id": "cmd-001",
  "device_uid": "HG-...",
  "command": "SET_GEOFENCE",
  "status": "acked_success",
  "message": "Geofence configuration updated",
  "created_at": "2026-12-08T10:00:00Z",
  "acked_at": "2026-12-08T10:00:05Z"
}
```

Status yang disarankan:

```text
pending
delivered
acked_success
acked_failed
expired
```

---

# 7. Backend → Device: Command Contract

Handler command sudah ada di firmware, tetapi **transport belum terintegrasi**.
Artinya backend belum bisa mengirim command ke perangkat saat ini.

## 7.1 Request yang Diharapkan Handler [IMPLEMENTED]

```json
{
  "command": "SET_GEOFENCE",
  "command_id": "cmd-001",
  "device_uid": "HG-...",
  "payload": {
    "latitude": -7.123456,
    "longitude": 110.123456,
    "radius_meters": 30,
    "enabled": true
  }
}
```

## 7.2 Command yang Didukung [IMPLEMENTED di handler]

### SET_GEOFENCE

```json
{
  "command": "SET_GEOFENCE",
  "command_id": "cmd-001",
  "device_uid": "HG-...",
  "payload": {
    "latitude": -7.123456,
    "longitude": 110.123456,
    "radius_meters": 30,
    "enabled": true
  }
}
```

Validasi:

* latitude -90..90;
* longitude -180..180;
* radius > 0 dan <= 100000 meter;
* `enabled` boolean.

### ENABLE_GEOFENCE

```json
{
  "command": "ENABLE_GEOFENCE",
  "command_id": "cmd-002",
  "device_uid": "HG-...",
  "payload": {}
}
```

Gagal jika geofence belum dikonfigurasi.

### DISABLE_GEOFENCE

```json
{
  "command": "DISABLE_GEOFENCE",
  "command_id": "cmd-003",
  "device_uid": "HG-...",
  "payload": {}
}
```

### ENABLE_ALARM

```json
{
  "command": "ENABLE_ALARM",
  "command_id": "cmd-004",
  "device_uid": "HG-...",
  "payload": {}
}
```

### DISABLE_ALARM

```json
{
  "command": "DISABLE_ALARM",
  "command_id": "cmd-005",
  "device_uid": "HG-...",
  "payload": {}
}
```

### SET_TRACKING

```json
{
  "command": "SET_TRACKING",
  "command_id": "cmd-006",
  "device_uid": "HG-...",
  "payload": {
    "enabled": true
  }
}
```

Catatan: firmware menyimpan nilai ini, tetapi **belum** menghentikan
pengiriman lokasi saat `enabled=false`. Harus diperbaiki di firmware.

## 7.3 ACK dari Firmware [IMPLEMENTED di handler]

```json
{
  "device_uid": "HG-...",
  "command_id": "cmd-001",
  "status": "success",
  "message": "Geofence configuration updated"
}
```

Status:

* `success`;
* `failed`.

Pesan contoh:

```text
Missing command_id or device_uid
Device UID mismatch
Unknown command
Invalid geofence payload
Geofence values out of range
Failed to apply geofence configuration
Geofence configuration is missing
Failed to enable geofence
Failed to disable geofence
Failed to save alarm configuration
Invalid tracking payload
Failed to save tracking configuration
Geofence configuration updated
Geofence enabled
Geofence disabled
Alarm enabled
Alarm disabled
Tracking configuration updated
```

**Penting:** `message` adalah teks manusia, bukan kode error stabil. Android
tidak boleh bergantung pada isi `message` untuk logika. Gunakan `status` dan
`command_id`.

## 7.4 Transport [TBD]

Belum ada mekanisme pengiriman command dari backend ke ESP32. Opsi:

1. **Polling HTTP** — perangkat memanggil endpoint pending command.
2. **MQTT/WebSocket** — backend push command.
3. **Long polling** — perangkat menahan request sampai ada command.

Keputusan ini harus dibuat sebelum Android mengimplementasikan tombol
“terapkan geofence” atau “matikan alarm”.

## 7.5 Command Lifecycle yang Diusulkan

```text
APP
 │ create command
 ▼
BACKEND
 │ pending
 ▼
DEVICE
 │ delivered
 ▼
DEVICE
 │ execute
 ▼
DEVICE
 │ ack success/failed
 ▼
BACKEND
 │ update status
 ▼
APP
```

Rekomendasi backend:

* deduplikasi berdasarkan `command_id`;
* simpan command minimal sampai ACK;
* tetapkan timeout/expired;
* jangan mengirim ulang command yang sudah `acked_success`;
* validasi ulang payload sebelum dikirim ke perangkat;
* simpan audit trail.

## 7.6 Keamanan Command [TBD — WAJIB]

Firmware saat ini hanya memeriksa `device_uid`. UID **bukan autentikasi**.
Belum ada token, HMAC, timestamp, atau nonce.

Sebelum command dipakai di lapangan:

* gunakan HTTPS;
* tambahkan device token/HMAC;
* tambahkan timestamp/nonce untuk mencegah replay;
* batasi command berdasarkan user yang berhak;
* jangan menaruh `device_uid` sebagai satu-satunya kredensial.

---

# 8. State Model untuk Aplikasi

## 8.1 Online / Offline

**[TBD]**

Firmware tidak mengirim heartbeat. Backend dapat menentukan:

```text
last_seen < threshold  → online
last_seen >= threshold → offline
```

Threshold harus disepakati, misalnya 90 detik. Perlu diingat bahwa perangkat
bisa online tetapi tidak mengirim lokasi karena GPS belum fix.

## 8.2 GPS

```text
fix      → koordinat tersedia
no fix   → koordinat terakhir mungkin sudah lama
unknown  → belum pernah ada data
```

## 8.3 Geofence

```text
not_configured
disabled
inside
outside
unknown
```

`inside/outside` perlu dihitung backend atau dikirim firmware [TBD].

## 8.4 Alarm

Ada dua konsep yang harus dibedakan:

* `alarm_enabled` — konfigurasi alarm di perangkat;
* `alarm_sounding` — buzzer benar-benar berbunyi.

Firmware saat ini hanya menyimpan `alarm_enabled`. Status buzzer aktual tidak
dikirim ke backend.

## 8.5 Tracking

`tracking_enabled` disimpan di config, tetapi belum ditegakkan di firmware.
Aplikasi sebaiknya menampilkan status “tersimpan, belum diterapkan” atau
menunggu perbaikan firmware.

---

# 9. Android App Scope (MVP)

Fitur yang masuk akal untuk tahap saat ini:

1. Login/autentikasi aplikasi [backend TBD].
2. Daftar perangkat milik user.
3. Tambah/claim perangkat dengan scan QR, parse JSON, lalu ambil
   `device_uid` [TBD].
4. Peta lokasi terakhir.
5. Menampilkan `last_seen`, `gps_fix`, dan status online.
6. Konfigurasi geofence: latitude, longitude, radius, enabled.
7. Enable/disable alarm.
8. Enable/disable tracking (dengan catatan firmware belum menegakkan).
9. Status command: pending, success, failed.
10. Riwayat lokasi [TBD].

Fitur yang **tidak boleh** dibuat dulu:

* crash detection;
* SOS;
* emergency button;
* emergency event timeline;
* notifikasi kecelakaan;
* status keselamatan otomatis dari AI.

Alasannya: firmware belum menghasilkan event tersebut.

---

# 10. Sequence Diagrams

## 10.1 Location Update

```text
ESP32
  │ POST /api/locations
  ▼
Backend
  │ validate + store
  │ compute geofence state (jika dipilih)
  ▼
Android
  │ GET device detail / history
  ▼
User melihat lokasi terakhir
```

## 10.2 App Mengubah Geofence

```text
Android
  │ POST /api/devices/{uid}/commands
  ▼
Backend
  │ simpan command (pending)
  │ kirim ke perangkat (transport TBD)
  ▼
ESP32
  │ validasi + simpan config + ACK
  ▼
Backend
  │ update status command
  ▼
Android
  │ GET /api/commands/{command_id}
  ▼
Status success/failed
```

## 10.3 Perangkat Offline

```text
Tidak ada POST lokasi/heartbeat
   ↓
Backend menandai offline setelah threshold
   ↓
Android menampilkan data terakhir + last_seen
```

---

# 11. HTTP Status & Error Convention

**[PROPOSED]**

| Status | Arti |
| ------ | ---- |
| 200 | OK |
| 201 | Created |
| 202 | Accepted (command masuk antrean) |
| 400 | Request tidak valid |
| 401 | Belum login / token invalid |
| 403 | Tidak berhak atas perangkat |
| 404 | Device/command tidak ditemukan |
| 409 | Konflik (misalnya command_id duplikat) |
| 422 | Validasi field gagal |
| 429 | Rate limit |
| 500 | Error backend |
| 503 | Backend/perangkat tidak tersedia |

Body error yang disarankan:

```json
{
  "error": {
    "code": "INVALID_GEOFENCE_RADIUS",
    "message": "Radius must be greater than 0",
    "field": "radius_meters"
  }
}
```

Kode error harus stabil; `message` hanya untuk ditampilkan.

---

# 12. Security & Privacy

* Lokasi perangkat adalah data sensitif. Jangan tampilkan ke user yang tidak
  berhak.
* Saat ini firmware memakai HTTP, bukan HTTPS. Untuk produksi, gunakan HTTPS.
* Tidak ada autentikasi device pada endpoint lokasi.
* `device_uid` bukan secret; QR dapat difoto orang lain.
* Command harus memiliki otorisasi user dan autentikasi device.
* Jangan mengandalkan UID saja untuk mengubah konfigurasi perangkat.
* Simpan audit trail perubahan geofence/alarm/tracking.
* Jangan menambahkan data pribadi pengemudi ke payload tanpa kebutuhan dan
  persetujuan.

---

# 13. Open Questions

Pertanyaan yang harus dijawab sebelum kontrak final:

1. Bagaimana backend memvalidasi `type` dan `version` dari payload QR?
2. Apa nama endpoint final untuk lokasi?
3. Apakah backend akan menghitung `inside/outside` geofence?
4. Apakah firmware perlu mengirim `timestamp`, `hdop`, dan status geofence?
5. Transport command mana yang dipilih: polling, MQTT, atau WebSocket?
6. Bagaimana autentikasi device dan aplikasi?
7. Berapa threshold online/offline?
8. Apakah perlu heartbeat terpisah dari lokasi?
9. Berapa lama riwayat lokasi disimpan?
10. Apakah `device_id` di payload akan diganti menjadi `device_uid`?
11. Siapa yang membuat `command_id` dan bagaimana formatnya?
12. Bagaimana penanganan command yang timeout?
13. Apakah aplikasi perlu multi-device per user?
14. Apakah perlu notifikasi geofence keluar/masuk?
15. Apakah backend akan menyediakan OpenAPI/Swagger?

---

# 14. Rekomendasi Langkah Berikutnya

1. Firmware:
   * integrasikan command transport;
   * terapkan `trackingEnabled` dan `alarmEnabled` saat boot/runtime;
   * hapus geofence uji hardcoded;
   * tambahkan timestamp/status geofence jika backend membutuhkan;
   * tambahkan heartbeat jika diperlukan.
2. Backend:
   * finalisasi endpoint dan autentikasi;
   * buat OpenAPI/Swagger;
   * tentukan transport command;
   * tentukan perhitungan geofence state;
   * siapkan audit trail.
3. Android:
   * bangun MVP sesuai bagian 9;
   * gunakan `device_uid` untuk identifikasi;
   * tampilkan `last_seen` dan status data, bukan hanya marker di peta;
   * jangan membuat fitur crash/SOS/emergency.
4. Semua tim:
   * jadikan dokumen ini living document;
   * ubah label `[PROPOSED]` menjadi `[AGREED]` setelah disepakati;
   * naikkan versi setiap ada perubahan kontrak.
