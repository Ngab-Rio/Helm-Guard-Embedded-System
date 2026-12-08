#include "api.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <math.h>

#include "communications/wifi/wifi.h"
#include "config/app_config.h"
#include "config/device_config.h"
#include "communications/json/json.h"
#include "drivers/buzzer/buzzer.h"
#include "drivers/gps/gps.h"
#include "geofences/geofence.h"
#include "identity/device_identity.h"

namespace {
    bool sameDouble(double a, double b) {
        return fabs(a - b) < 1e-7;
    }

    // Terapkan konfigurasi geofence dari server (titik pusat + radius + alarm
    // yang diatur di aplikasi HP) ke buzzer lokal ESP32.
    void applyServerGeofence(const String& body) {
        JsonDocument doc;
        if (deserializeJson(doc, body)) {
            return;
        }

        JsonObject gf = doc["geofence"].as<JsonObject>();
        if (gf.isNull() ||
            !gf["latitude"].is<double>() ||
            !gf["longitude"].is<double>() ||
            !gf["radius_meters"].is<double>()) {
            return;
        }

        const double lat = gf["latitude"].as<double>();
        const double lng = gf["longitude"].as<double>();
        const double radius = gf["radius_meters"].as<double>();
        const bool enabled = gf["enabled"] | true;

        DeviceConfig config = deviceConfigGet();
        const bool changed =
            !config.geofenceConfigured ||
            !sameDouble(config.latitude, lat) ||
            !sameDouble(config.longitude, lng) ||
            !sameDouble(config.radiusMeters, radius) ||
            config.geofenceEnabled != enabled ||
            config.alarmEnabled != enabled;

        if (!changed) {
            return;
        }

        config.latitude = lat;
        config.longitude = lng;
        config.radiusMeters = radius;
        config.geofenceConfigured = true;
        config.geofenceEnabled = enabled;
        config.alarmEnabled = enabled;

        // Simpan ke NVS hanya jika berubah (hemat siklus tulis flash).
        deviceConfigSave(config);
        geofenceSetConfig(lat, lng, radius, enabled);
        buzzerSetEnabled(enabled);

        Serial.printf(
            "[API] Geofence dari aplikasi: %.6f, %.6f radius %.0f m (%s)\n",
            lat, lng, radius, enabled ? "aktif" : "nonaktif"
        );
    }
}

void apiBegin()
{
    wifiBegin();
}

bool apiSendLocation()
{
    if (!wifiIsConnected()) {
        Serial.println("Wi-Fi disconnected, reconnecting");
        if (!wifiBegin()) {
            return false;
        }
    }

    String deviceUid = DeviceIdentity::getUID();
    String payload;

    if (gpsHasFix()) {
        payload = gpsGetJson(deviceUid.c_str());
    } else if (HELM_GUARD_DEMO_FALLBACK) {
        Serial.println("[API] GPS belum fix -> MODE DEMO, kirim koordinat simulasi");
        payload = gpsGetDemoJson(
            deviceUid.c_str(),
            HELM_GUARD_DEMO_LATITUDE,
            HELM_GUARD_DEMO_LONGITUDE
        );
    } else {
        Serial.println("No GPS fix. Skipping POST.");
        return false;
    }

    Serial.print("[API] POST ");
    Serial.println(payload);

    // Supabase memakai HTTPS. Mode demo: sertifikat tidak diverifikasi.
    WiFiClientSecure secureClient;
    secureClient.setInsecure();
    WiFiClient plainClient;

    const String url = HELM_GUARD_API_URL;
    const bool useHttps = url.startsWith("https://");

    HTTPClient http;
    http.setTimeout(HELM_GUARD_HTTP_TIMEOUT_MS);

    const bool started = useHttps
        ? http.begin(secureClient, url)
        : http.begin(plainClient, url);

    if (!started) {
        Serial.println("Could not initialize HTTP client");
        return false;
    }
    http.addHeader("Content-Type", "application/json");

    int statusCode = http.POST(payload);

    Serial.print("HTTP status: ");
    Serial.println(statusCode);

    if (statusCode > 0) {
        const String body = http.getString();
        Serial.println(body);

        if (statusCode >= 200 && statusCode < 300) {
            applyServerGeofence(body);
        }
    } else {
        Serial.println(http.errorToString(statusCode));
    }

    http.end();

    return statusCode >= 200 && statusCode < 300;
}
