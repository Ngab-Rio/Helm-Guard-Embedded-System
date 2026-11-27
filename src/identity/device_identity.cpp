#include "identity/device_identity.h"

#include <Preferences.h>
#include <esp_system.h>
#include <cstring>

namespace {

    Preferences preferences;

    constexpr char NVS_NAMESPACE[] = "device";
    constexpr char NVS_KEY_UID[] = "device_uid";
    constexpr char UID_PREFIX[] = "DV-";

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

        deviceUID = preferences.getString(NVS_KEY_UID, "");

        if (deviceUID.isEmpty()) {
            Serial.println("[IDENTITY] No UID found. Generating new UID...");

            deviceUID = generateUUID();

            size_t written = preferences.putString(
                NVS_KEY_UID,
                deviceUID
            );

            if (written == 0) {
                Serial.println("[IDENTITY] Failed to save UID");

                deviceUID = "";
                preferences.end();

                return false;
            }

            Serial.println("[IDENTITY] New UID generated and saved");
        } else {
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
