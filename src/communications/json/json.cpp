#include "json.h"

#include <ArduinoJson.h>
#include "drivers/gps/gps.h"

// Format diterima Edge Function Supabase `ingest`:
// {"gps_fix":true,"device_id":"HG-...","latitude":..,"longitude":..,"altitude":..,"satellites":..,"speed":..,"simulated":false}
String gpsGetJson(const char* deviceId) {
    JsonDocument doc;

    const bool fix = gpsHasFix();
    doc["gps_fix"] = fix;
    doc["device_id"] = deviceId;
    doc["simulated"] = false;

    if (fix) {
        doc["latitude"] = serialized(String(gpsGetLatitude(), 6));
        doc["longitude"] = serialized(String(gpsGetLongitude(), 6));
        doc["altitude"] = gpsGetAltitude();
        doc["satellites"] = gpsGetSatellites();
        doc["speed"] = gpsGetSpeed();
    }

    String jsonString;
    serializeJson(doc, jsonString);
    return jsonString;
}

String gpsGetDemoJson(const char* deviceId, double latitude, double longitude) {
    JsonDocument doc;

    doc["gps_fix"] = true;
    doc["device_id"] = deviceId;
    doc["simulated"] = true;
    doc["latitude"] = serialized(String(latitude, 6));
    doc["longitude"] = serialized(String(longitude, 6));
    doc["altitude"] = 0;
    doc["satellites"] = 0;
    doc["speed"] = 0;

    String jsonString;
    serializeJson(doc, jsonString);
    return jsonString;
}
