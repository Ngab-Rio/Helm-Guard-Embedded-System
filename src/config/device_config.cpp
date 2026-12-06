#include <Arduino.h>
#include <Preferences.h>
#include <math.h>

#include "device_config.h"

namespace {
    Preferences preferences;

    DeviceConfig config;

    bool initialized = false;

    constexpr double DEFAULT_LATITUDE = 0.0;
    constexpr double DEFAULT_LONGITUDE = 0.0;
    constexpr double DEFAULT_RADIUS = 30.0;

    void setDefaultConfig() {
        config.latitude = DEFAULT_LATITUDE;
        config.longitude = DEFAULT_LONGITUDE;
        config.radiusMeters = DEFAULT_RADIUS;

        config.geofenceConfigured = false;
        config.geofenceEnabled = false;
        config.alarmEnabled = true;
        config.trackingEnabled = true;
    }

    bool isValidConfig(const DeviceConfig& value) {
        if (!isfinite(value.radiusMeters) ||
            value.radiusMeters <= 0.0 ||
            value.radiusMeters > 100000.0) {
            return false;
        }

        if (value.geofenceConfigured) {
            return isfinite(value.latitude) &&
                   isfinite(value.longitude) &&
                   value.latitude >= -90.0 &&
                   value.latitude <= 90.0 &&
                   value.longitude >= -180.0 &&
                   value.longitude <= 180.0;
        }

        return true;
    }
}

bool deviceConfigBegin() {
    if (!preferences.begin("helmguard", false)) {
        Serial.println("[CONFIG] Failed to initialize NVS");
        return false;
    }

    initialized = true;

    if (!preferences.getBool("configured", false)) {
        setDefaultConfig();

        Serial.println("[CONFIG] No saved configuration");
        Serial.println("[CONFIG] Loading defaults");

        return deviceConfigSave(config);
    }

    config.latitude = preferences.getDouble(
        "latitude", DEFAULT_LATITUDE
    );

    config.longitude = preferences.getDouble(
        "longitude", DEFAULT_LONGITUDE
    );

    config.radiusMeters = preferences.getDouble(
        "radius", DEFAULT_RADIUS
    );

    config.geofenceConfigured = preferences.getBool(
        "gf_configured", false
    );

    config.geofenceEnabled = preferences.getBool(
        "geofence", false
    );

    config.alarmEnabled = preferences.getBool(
        "alarm", true
    );

    config.trackingEnabled = preferences.getBool(
        "tracking", true
    );

    if (!isValidConfig(config)) {
        Serial.println("[CONFIG] Invalid saved configuration");

        setDefaultConfig();

        return deviceConfigSave(config);
    }

    Serial.println("[CONFIG] Configuration loaded");

    return true;
}

DeviceConfig deviceConfigGet() {
    return config;
}

bool deviceConfigSave(const DeviceConfig& value) {
    if (!initialized) {
        Serial.println("[CONFIG] NVS is not initialized");
        return false;
    }

    if (!isValidConfig(value)) {
        Serial.println("[CONFIG] Invalid configuration");
        return false;
    }

    // Tandai konfigurasi belum lengkap selama proses penulisan.
    preferences.putBool("configured", false);

    bool success = true;

    success &= preferences.putDouble(
        "latitude", value.latitude
    ) == sizeof(double);

    success &= preferences.putDouble(
        "longitude", value.longitude
    ) == sizeof(double);

    success &= preferences.putDouble(
        "radius", value.radiusMeters
    ) == sizeof(double);

    success &= preferences.putBool(
        "gf_configured", value.geofenceConfigured
    ) == 1;

    success &= preferences.putBool(
        "geofence", value.geofenceEnabled
    ) == 1;

    success &= preferences.putBool(
        "alarm", value.alarmEnabled
    ) == 1;

    success &= preferences.putBool(
        "tracking", value.trackingEnabled
    ) == 1;

    if (!success) {
        Serial.println("[CONFIG] Failed to save configuration");
        return false;
    }

    if (preferences.putBool("configured", true) != 1) {
        Serial.println("[CONFIG] Failed to finalize configuration");
        return false;
    }

    config = value;

    Serial.println("[CONFIG] Configuration saved");

    return true;
}

bool deviceConfigReset() {
    if (!initialized) {
        Serial.println("[CONFIG] NVS is not initialized");
        return false;
    }

    setDefaultConfig();

    if (!deviceConfigSave(config)) {
        return false;
    }

    Serial.println("[CONFIG] Configuration reset");

    return true;
}