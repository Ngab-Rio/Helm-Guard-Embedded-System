#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#if __has_include("config/secrets.h")
#include "config/secrets.h"
#endif

#ifndef HELM_GUARD_WIFI_SSID
#define HELM_GUARD_WIFI_SSID ""
#endif

#ifndef HELM_GUARD_WIFI_PASSWORD
#define HELM_GUARD_WIFI_PASSWORD ""
#endif

#ifndef HELM_GUARD_API_URL
#define HELM_GUARD_API_URL "http://127.0.0.1:3000/api/locations"
#endif

#ifndef HELM_GUARD_DEVICE_UID
// UID yang sudah tercetak pada QR perangkat.
// Set ke "" agar firmware membuat UID baru secara otomatis saat boot pertama.
#define HELM_GUARD_DEVICE_UID "HG-009678AC-9700-4F4F-A0C6-C8E6C2A65F3E"
#endif

#ifndef HELM_GUARD_DEVICE_ID
#define HELM_GUARD_DEVICE_ID "HG-001"
#endif

#ifndef HELM_GUARD_GEOFENCE_RADIUS_METERS
#define HELM_GUARD_GEOFENCE_RADIUS_METERS 30.0
#endif

#define HELM_GUARD_WIFI_TIMEOUT_MS 15000UL
#define HELM_GUARD_HTTP_TIMEOUT_MS 10000

// Mode demo: kirim koordinat simulasi saat GPS belum fix (default mati).
#ifndef HELM_GUARD_DEMO_FALLBACK
#define HELM_GUARD_DEMO_FALLBACK 0
#endif

#ifndef HELM_GUARD_DEMO_LATITUDE
#define HELM_GUARD_DEMO_LATITUDE -7.763794
#endif

#ifndef HELM_GUARD_DEMO_LONGITUDE
#define HELM_GUARD_DEMO_LONGITUDE 110.358845
#endif

#endif