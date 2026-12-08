#ifndef JSON_H
#define JSON_H
#include <ArduinoJson.h>

// Payload lokasi dari data GPS asli.
String gpsGetJson(const char* deviceId);

// Payload lokasi simulasi (mode demo saat GPS belum fix).
String gpsGetDemoJson(const char* deviceId, double latitude, double longitude);
#endif // JSON_H
