#pragma once

struct DeviceConfig {
    double latitude;
    double longitude;
    double radiusMeters;

    bool geofenceConfigured;
    bool geofenceEnabled;
    bool alarmEnabled;
    bool trackingEnabled;
};

bool deviceConfigBegin();

DeviceConfig deviceConfigGet();

bool deviceConfigSave(const DeviceConfig& config);

bool deviceConfigReset();