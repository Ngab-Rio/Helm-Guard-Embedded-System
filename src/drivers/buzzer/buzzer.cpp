#include <Arduino.h>
#include "config/pins.h"
#include "buzzer.h"

namespace {
    constexpr unsigned long GPS_FIX_BEEP_DURATION = 200;

    bool hasPlayedFixBeep = false;
    bool buzzerActive = false;
    bool alarmEnabled = true;

    unsigned long buzzerStartTime = 0;
}

void buzzerBegin() {
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);

    hasPlayedFixBeep = false;
    buzzerActive = false;

    Serial.println("[BUZZER] Module initialized");
}

void buzzerUpdate(bool gpsFix, bool outsideGeofence) {
    if (!alarmEnabled) {
        digitalWrite(BUZZER_PIN, LOW);
        buzzerActive = false;
        return;
    }
    // GPS belum mendapatkan fix
    if (!gpsFix) {
        digitalWrite(BUZZER_PIN, LOW);
        buzzerActive = false;
        return;
    }

    // GPS mendapatkan fix pertama kali
    if (!hasPlayedFixBeep) {
        hasPlayedFixBeep = true;

        buzzerActive = true;
        buzzerStartTime = millis();

        digitalWrite(BUZZER_PIN, HIGH);

        Serial.println("[BUZZER] First GPS fix - Beep");
        return;
    }

    // Perangkat berada di luar geofence
    if (outsideGeofence) {
        buzzerActive = false;
        digitalWrite(BUZZER_PIN, HIGH);
        return;
    }

    // Perangkat berada di dalam geofence
    if (buzzerActive) {
        if (millis() - buzzerStartTime >= GPS_FIX_BEEP_DURATION) {
            buzzerActive = false;
            digitalWrite(BUZZER_PIN, LOW);
        }
    } else {
        digitalWrite(BUZZER_PIN, LOW);
    }
}

void buzzerSetEnabled(bool enabled) {
    alarmEnabled = enabled;

    if (!alarmEnabled) {
        digitalWrite(BUZZER_PIN, LOW);
        buzzerActive = false;
    }

    Serial.print("[BUZZER] Alarm ");
    Serial.println(alarmEnabled ? "enabled" : "disabled");
}