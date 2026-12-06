#include "identity/device_identity.h"

#include <Preferences.h>
#include <esp_system.h>
#include <cstring>

#include "config/app_config.h"

namespace {

    Preferences preferences;

    constexpr char NVS_NAMESPACE[] = "device";
    constexpr char NVS_KEY_UID[] = "device_uid";
    constexpr char UID_PREFIX[] = "HG-";
    constexpr size_t UID_MAX_LENGTH = 64;

    String deviceUID;
    bool initialized = false;

    String generateUUID() {
        uint8_t uuid[16];

        // Generate 128-bit random UUID.
        for (int i = 0; i < 16; i += 4) {
            uint32_t randomValue = esp_random();
            memcpy(&uuid[i], &randomValue, sizeof(randomValue));
        }

        // UUID version 4.
        uuid[6] = (uuid[6] & 0x0F) | 0x40;

        // UUID variant 1.
        uuid[8] = (uuid[8] & 0x3F) | 0x80;

        char buffer[37];

        snprintf(
            buffer,
            sizeof(buffer),
            "%02X%02X%02X%02X-%02X%02X-%02X%02X-"
            "%02X%02X-%02X%02X%02X%02X%02X%02X",
            uuid[0], uuid[1], uuid[2], uuid[3],
            uuid[4], uuid[5],
            uuid[6], uuid[7],
            uuid[8], uuid[9],
            uuid[10], uuid[11],
            uuid[12], uuid[13],
            uuid[14], uuid[15]
        );

        return String(UID_PREFIX) + String(buffer);
    }

    bool isValidUid(const String& uid) {
        if (uid.isEmpty() || uid.length() > UID_MAX_LENGTH) {
            return false;
        }

        for (size_t i = 0; i < uid.length(); ++i) {
            const char character = uid[i];

            if (character < 0x20 || character > 0x7E) {
                return false;
            }
        }

        return true;
    }

    bool saveUid(const String& uid) {
        return preferences.putString(NVS_KEY_UID, uid) == uid.length();
    }
}

namespace DeviceIdentity {
    bool begin() {
        if (initialized) {
            return true;
        }

        if (!preferences.begin(NVS_NAMESPACE, false)) {
            Serial.println("[IDENTITY] Failed to initialize NVS");

            return false;
        }

        const String storedUid = preferences.getString(NVS_KEY_UID, "");

        String provisionedUid = HELM_GUARD_DEVICE_UID;

        if (!provisionedUid.isEmpty() && !isValidUid(provisionedUid)) {
            Serial.println(
                "[IDENTITY] Invalid pre-provisioned UID, ignoring"
            );

            provisionedUid = "";
        }

        if (!provisionedUid.isEmpty()) {
            deviceUID = provisionedUid;

            if (storedUid != provisionedUid) {
                Serial.println(
                    storedUid.isEmpty()
                        ? "[IDENTITY] Saving pre-provisioned UID"
                        : "[IDENTITY] Replacing stored UID with "
                          "pre-provisioned UID"
                );

                if (!saveUid(deviceUID)) {
                    Serial.println("[IDENTITY] Failed to save UID");

                    deviceUID = "";
                    preferences.end();

                    return false;
                }
            } else {
                Serial.println(
                    "[IDENTITY] Pre-provisioned UID already stored"
                );
            }
        } else if (storedUid.isEmpty()) {
            Serial.println(
                "[IDENTITY] No UID found. Generating new UID..."
            );

            deviceUID = generateUUID();

            if (!isValidUid(deviceUID) || !saveUid(deviceUID)) {
                Serial.println(
                    "[IDENTITY] Failed to save generated UID"
                );

                deviceUID = "";
                preferences.end();

                return false;
            }

            Serial.println("[IDENTITY] New UID generated and saved");
        } else {
            deviceUID = storedUid;

            Serial.println("[IDENTITY] Existing UID loaded from NVS");
        }

        preferences.end();

        initialized = true;

        Serial.println("[IDENTITY] Device UID: " + deviceUID);

        return true;
    }

    String getUID() {
        if (!initialized) {
            Serial.println("[IDENTITY] Error: Module not initialized");

            return "";
        }
        return deviceUID;
    }

    bool isInitialized() {
        return initialized;
    }
}
