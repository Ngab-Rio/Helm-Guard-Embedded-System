#include <Arduino.h>

#include "drivers/gps/gps.h"
#include "drivers/buzzer/buzzer.h"
#include "geofences/geofence.h"
#include "communications/api/api.h"
#include "identity/device_identity.h"
#include "config/device_config.h"
#include "config/app_config.h"

constexpr unsigned long LOCATION_INTERVAL = 30000;
constexpr unsigned long STATUS_INTERVAL = 1000;

unsigned long lastLocationSend = 0;
unsigned long lastStatusPrint = 0;

bool firstLocationSend = true;
bool systemReady = false;

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n[BOOT] HelmGuard starting...");
    Serial.println("[BOOT] Initializing device identity...");

    if (!DeviceIdentity::begin()) {
        Serial.println("[FATAL] Device identity initialization failed");
        return;
    }

    if (!deviceConfigBegin()) {
        Serial.println("[FATAL] Device configuration failed");
        return;
    }

    DeviceConfig config = deviceConfigGet();

    Serial.println("[BOOT] Device configuration loaded");

    Serial.println("[BOOT] Device identity initialized");
    Serial.print("[IDENTITY] UID: ");
    Serial.println(DeviceIdentity::getUID());

    // Initialize modules
    buzzerBegin();
    gpsHasBegin();

    geofenceBegin();

    if (config.geofenceConfigured) {
        geofenceSetConfig(
            config.latitude,
            config.longitude,
            config.radiusMeters,
            config.geofenceEnabled
        );
    } else {
        Serial.println("[BOOT] Geofence not configured (menunggu pairing di aplikasi)");
    }

    buzzerSetEnabled(config.alarmEnabled);

    if (HELM_GUARD_DEMO_FALLBACK) {
        Serial.println("[BOOT] MODE DEMO aktif: koordinat simulasi dikirim saat GPS belum fix");
    }

    apiBegin();

    systemReady = true;

    Serial.println("[BOOT] HelmGuard started successfully");
}

void loop() {
    if (!systemReady) {
        return;
    }

    // Update GPS data
    gpsHasUpdate();

    bool gpsFix = gpsHasFix();
    bool outsideGeofence = false;

    // Check geofence only when GPS and configuration are ready
    if (gpsFix &&
        geofenceIsInitialized() &&
        geofenceIsEnabled()) {

        outsideGeofence = geofenceUpdate(
            gpsGetLatitude(),
            gpsGetLongitude()
        );
    }

    // Update buzzer
    buzzerUpdate(gpsFix, outsideGeofence);

    unsigned long now = millis();

    // Print device status
    if (now - lastStatusPrint >= STATUS_INTERVAL) {
        lastStatusPrint = now;

        Serial.println("=============================");

        if (!gpsFix) {
            Serial.println("GPS: NO FIX");
            Serial.println("Geofence: WAITING FOR GPS");
            Serial.println("Buzzer: OFF");
        } else {
            Serial.print("Latitude: ");
            Serial.println(gpsGetLatitude(), 6);

            Serial.print("Longitude: ");
            Serial.println(gpsGetLongitude(), 6);

            Serial.print("Satellites: ");
            Serial.println(gpsGetSatellites());

            Serial.print("Geofence: ");

            if (!geofenceIsInitialized()) {
                Serial.println("NOT CONFIGURED");
            } else if (!geofenceIsEnabled()) {
                Serial.println("DISABLED");
            } else {
                Serial.println(
                    outsideGeofence ? "OUTSIDE" : "INSIDE"
                );

                Serial.print("Distance: ");
                Serial.print(geofenceGetDistanceMeters(), 2);
                Serial.println(" m");

                Serial.print("Radius: ");
                Serial.print(geofenceGetRadiusMeters(), 2);
                Serial.println(" m");
            }

            Serial.print("Buzzer: ");
            Serial.println(
                outsideGeofence ? "CONTINUOUS" : "OFF"
            );
        }
    }

    // Send GPS location to backend (atau koordinat simulasi di MODE DEMO)
    const bool canSend = gpsFix || HELM_GUARD_DEMO_FALLBACK;

    if (canSend &&
        (firstLocationSend ||
         now - lastLocationSend >= LOCATION_INTERVAL)) {

        firstLocationSend = false;
        lastLocationSend = now;

        if (apiSendLocation()) {
            Serial.println("[API] Location sent successfully");
        } else {
            Serial.println("[API] Failed to send location");
        }
    }

    delay(2);
}
