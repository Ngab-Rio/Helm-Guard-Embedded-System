## Helm Guard

Firmware PlatformIO untuk ESP32 Dev Module. Data GPS dikirim ke API setiap 30
detik saat perangkat memiliki GPS fix dan koneksi Wi-Fi.

### Setup konfigurasi lokal

1. Salin `include/config/secrets.h.example` menjadi
	`include/config/secrets.h`.
2. Isi SSID, password Wi-Fi, URL API, dan ID perangkat.
3. Jangan commit `include/config/secrets.h`; file tersebut sudah masuk
	`.gitignore`.
4. Build dengan `pio run`, lalu upload dengan `pio run --target upload`.

Tanpa `secrets.h`, firmware tetap dapat dikompilasi tetapi tidak akan mencoba
terhubung ke Wi-Fi.

### Identitas perangkat

UID perangkat diatur di `include/config/app_config.h` melalui
`HELM_GUARD_DEVICE_UID`. Nilai default saat ini adalah UID yang sudah tercetak
pada QR:

```text
HG-009678AC-9700-4F4F-A0C6-C8E6C2A65F3E
```

Saat boot, firmware akan menyimpan UID tersebut ke NVS. Jika NVS sudah berisi
UID lain, UID tersimpan akan diganti agar sama dengan nilai konfigurasi. Untuk
perangkat berikutnya, ubah nilai tersebut (atau override lewat `secrets.h`)
sebelum build. Set ke `""` jika ingin firmware membuat UID baru secara otomatis.

### Struktur utama

- `src/main.cpp`: lifecycle firmware dan interval pengiriman.
- `src/drivers/gps`: pembacaan GPS melalui UART2.
- `src/communications/wifi`: koneksi dan retry Wi-Fi.
- `src/communications/json`: serialisasi payload GPS.
- `src/communications/api`: pengiriman HTTP ke server.
- `include/config`: pin dan konfigurasi lokal.
# Helm-Guard-Embedded-System
