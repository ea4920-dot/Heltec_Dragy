#pragma once
#include <Arduino.h>
#include <TinyGPSPlus.h>

struct GnssSample {
    uint64_t timeUs = 0;
    double latitude = 0;
    double longitude = 0;
    float altitudeM = 0;
    float speedMps = 0;
    float courseDeg = 0;
    uint8_t satellites = 0;
    float hdop = 99;
    bool locationValid = false;
    bool speedValid = false;
    bool altitudeValid = false;
    bool fresh = false;
};

class GnssManager {
public:
    void begin();
    bool update();
    const GnssSample& sample() const { return current; }
    bool hasFix() const;
    float updateRateHz() const { return rateHz; }
    uint32_t charsProcessed() const { return gps.charsProcessed(); }
private:
    TinyGPSPlus gps;
    GnssSample current;
    uint32_t lastFixMs = 0;
    uint32_t lastSpeedUpdateMs = 0;
    float rateHz = 0;
};
