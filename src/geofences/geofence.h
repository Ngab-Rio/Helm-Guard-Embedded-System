#pragma once

void geofenceBegin();

bool geofenceSetConfig(
    double latitude,
    double longitude,
    double radiusMeters,
    bool enabled
);

bool geofenceUpdate(double latitude, double longitude);

bool geofenceSetEnabled(bool enabled);

bool geofenceIsEnabled();
bool geofenceIsInitialized();

double geofenceGetDistanceMeters();
double geofenceGetRadiusMeters();
