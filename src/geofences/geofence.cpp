#include <Arduino.h>
#include <math.h>

#include "geofence.h"

namespace {
    constexpr double EARTH_RADIUS_METERS = 6371000.0;
    constexpr double DEGREES_TO_RADIANS = PI / 180.0;

    bool initialized = false;
    bool enabled = false;

    double centerLatitude = 0.0;
    double centerLongitude = 0.0;
    double currentDistance = 0.0;
    double radiusMeters = 30.0;

    bool isValidCoordinate(double latitude, double longitude) {
        return isfinite(latitude) &&
               isfinite(longitude) &&
               latitude >= -90.0 &&
               latitude <= 90.0 &&
               longitude >= -180.0 &&
               longitude <= 180.0;
    }

    double calculateDistance(
        double lat1,
        double lon1,
        double lat2,
        double lon2
    ) {
        double dLat =
            (lat2 - lat1) * DEGREES_TO_RADIANS;

        double dLon =
            (lon2 - lon1) * DEGREES_TO_RADIANS;

        double a =
            sin(dLat / 2.0) * sin(dLat / 2.0) +
            cos(lat1 * DEGREES_TO_RADIANS) *
            cos(lat2 * DEGREES_TO_RADIANS) *
            sin(dLon / 2.0) * sin(dLon / 2.0);

        a = constrain(a, 0.0, 1.0);

        double c = 2.0 * atan2(
            sqrt(a),
            sqrt(1.0 - a)
        );

        return EARTH_RADIUS_METERS * c;
    }
}

void geofenceBegin() {
    initialized = false;
    enabled = false;

    centerLatitude = 0.0;
    centerLongitude = 0.0;
    currentDistance = 0.0;

    radiusMeters = 30.0;

    Serial.println("[GEOFENCE] Module initialized");
    Serial.println("[GEOFENCE] Waiting for configuration");
}

bool geofenceSetConfig(
    double latitude,
    double longitude,
    double radius,
    bool enable
) {
    if (!isValidCoordinate(latitude, longitude)) {
        Serial.println("[GEOFENCE] Invalid coordinates");
        return false;
    }

    if (!isfinite(radius) || radius <= 0.0) {
        Serial.println("[GEOFENCE] Invalid radius");
        return false;
    }

    centerLatitude = latitude;
    centerLongitude = longitude;
    radiusMeters = radius;

    currentDistance = 0.0;
    initialized = true;
    enabled = enable;

    Serial.println("[GEOFENCE] Configuration updated");

    Serial.print("[GEOFENCE] Center latitude: ");
    Serial.println(centerLatitude, 6);

    Serial.print("[GEOFENCE] Center longitude: ");
    Serial.println(centerLongitude, 6);

    Serial.print("[GEOFENCE] Radius: ");
    Serial.print(radiusMeters, 2);
    Serial.println(" m");

    Serial.print("[GEOFENCE] Status: ");
    Serial.println(enabled ? "ENABLED" : "DISABLED");

    return true;
}

bool geofenceUpdate(double latitude, double longitude) {
    if (!initialized || !enabled) {
        currentDistance = 0.0;
        return false;
    }

    if (!isValidCoordinate(latitude, longitude)) {
        return false;
    }

    currentDistance = calculateDistance(
        centerLatitude,
        centerLongitude,
        latitude,
        longitude
    );

    return currentDistance > radiusMeters;
}

bool geofenceSetEnabled(bool state) {
    if (state && !initialized) {
        Serial.println(
            "[GEOFENCE] Cannot enable: configuration missing"
        );

        return false;
    }

    enabled = state;

    Serial.print("[GEOFENCE] Status changed: ");
    Serial.println(enabled ? "ENABLED" : "DISABLED");

    return true;
}

bool geofenceIsEnabled() {
    return enabled;
}

bool geofenceIsInitialized() {
    return initialized;
}

double geofenceGetDistanceMeters() {
    return currentDistance;
}

double geofenceGetRadiusMeters() {
    return radiusMeters;
}
