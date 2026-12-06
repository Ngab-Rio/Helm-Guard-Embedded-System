#include <Arduino.h>
#include <ArduinoJson.h>
#include <math.h>

#include "commands.h"

#include "config/device_config.h"
#include "identity/device_identity.h"
#include "geofences/geofence.h"
#include "drivers/buzzer/buzzer.h"

namespace {
    bool createAck(
        JsonDocument& response,
        const char* deviceUid,
        const char* commandId,
        const char* status,
        const char* message,
        char* ackBuffer,
        size_t ackBufferSize
    ) {
        response["device_uid"] = deviceUid;
        response["command_id"] = commandId;
        response["status"] = status;
        response["message"] = message;

        size_t required = measureJson(response);

        if (required + 1 > ackBufferSize) {
            return false;
        }

        serializeJson(response, ackBuffer, ackBufferSize);

        return true;
    }

    bool saveConfig(DeviceConfig& config) {
        return deviceConfigSave(config);
    }
}

bool commandsBegin() {
    Serial.println("[COMMAND] Command module initialized");
    return true;
}

bool commandsProcess(
    const char* json,
    char* ackBuffer,
    size_t ackBufferSize
) {
    if (json == nullptr ||
        ackBuffer == nullptr ||
        ackBufferSize == 0) {
        return false;
    }

    JsonDocument request;
    JsonDocument response;

    DeserializationError error = deserializeJson(request, json);

    if (error) {
        Serial.print("[COMMAND] JSON parsing failed: ");
        Serial.println(error.c_str());

        return false;
    }

    String command = request["command"] | "";
    String commandId = request["command_id"] | "";
    String deviceUid = request["device_uid"] | "";

    String currentUid = DeviceIdentity::getUID();

    if (commandId.isEmpty() || deviceUid.isEmpty()) {
        return createAck(
            response,
            currentUid.c_str(),
            commandId.c_str(),
            "failed",
            "Missing command_id or device_uid",
            ackBuffer,
            ackBufferSize
        );
    }

    if (deviceUid != currentUid) {
        return createAck(
            response,
            currentUid.c_str(),
            commandId.c_str(),
            "failed",
            "Device UID mismatch",
            ackBuffer,
            ackBufferSize
        );
    }

    DeviceConfig config = deviceConfigGet();

    JsonObject payload = request["payload"].as<JsonObject>();

    bool success = false;
    const char* message = "Unknown command";

    // SET_GEOFENCE
    if (command == "SET_GEOFENCE") {
        if (!payload["latitude"].is<double>() ||
            !payload["longitude"].is<double>() ||
            !payload["radius_meters"].is<double>() ||
            !payload["enabled"].is<bool>()) {

            message = "Invalid geofence payload";
        } else {
            double latitude = payload["latitude"].as<double>();
            double longitude = payload["longitude"].as<double>();
            double radius = payload["radius_meters"].as<double>();
            bool enabled = payload["enabled"].as<bool>();

            if (!isfinite(latitude) ||
                !isfinite(longitude) ||
                !isfinite(radius) ||
                latitude < -90.0 ||
                latitude > 90.0 ||
                longitude < -180.0 ||
                longitude > 180.0 ||
                radius <= 0.0 ||
                radius > 100000.0) {

                message = "Geofence values out of range";
            } else {
                config.latitude = latitude;
                config.longitude = longitude;
                config.radiusMeters = radius;
                config.geofenceConfigured = true;
                config.geofenceEnabled = enabled;

                if (saveConfig(config) &&
                    geofenceSetConfig(
                        latitude,
                        longitude,
                        radius,
                        enabled
                    )) {
                    success = true;
                    message = "Geofence configuration updated";
                } else {
                    message = "Failed to apply geofence configuration";
                }
            }
        }
    }

    // ENABLE_GEOFENCE
    else if (command == "ENABLE_GEOFENCE") {
        if (!config.geofenceConfigured ||
            !geofenceIsInitialized()) {
            message = "Geofence configuration is missing";
        } else {
            config.geofenceEnabled = true;

            if (saveConfig(config) &&
                geofenceSetEnabled(true)) {
                success = true;
                message = "Geofence enabled";
            } else {
                message = "Failed to enable geofence";
            }
        }
    }

    // DISABLE_GEOFENCE
    else if (command == "DISABLE_GEOFENCE") {
        config.geofenceEnabled = false;

        if (saveConfig(config) &&
            geofenceSetEnabled(false)) {
            success = true;
            message = "Geofence disabled";
        } else {
            message = "Failed to disable geofence";
        }
    }

    // ENABLE_ALARM
    else if (command == "ENABLE_ALARM") {
        config.alarmEnabled = true;

        if (saveConfig(config)) {
            buzzerSetEnabled(true);
            success = true;
            message = "Alarm enabled";
        } else {
            message = "Failed to save alarm configuration";
        }
    }

    // DISABLE_ALARM
    else if (command == "DISABLE_ALARM") {
        config.alarmEnabled = false;

        if (saveConfig(config)) {
            buzzerSetEnabled(false);
            success = true;
            message = "Alarm disabled";
        } else {
            message = "Failed to save alarm configuration";
        }
    }

    // SET_TRACKING
    else if (command == "SET_TRACKING") {
        if (!payload["enabled"].is<bool>()) {
            message = "Invalid tracking payload";
        } else {
            config.trackingEnabled =
                payload["enabled"].as<bool>();

            if (saveConfig(config)) {
                success = true;
                message = "Tracking configuration updated";
            } else {
                message = "Failed to save tracking configuration";
            }
        }
    }

    return createAck(
        response,
        currentUid.c_str(),
        commandId.c_str(),
        success ? "success" : "failed",
        message,
        ackBuffer,
        ackBufferSize
    );
}