#include "gnssmanager.h"
#include "config.h"

void GnssManager::begin() {
    pinMode(Config::GNSS_POWER, OUTPUT);
    digitalWrite(Config::GNSS_POWER, LOW);
    pinMode(Config::GNSS_RESET, OUTPUT);
    digitalWrite(Config::GNSS_RESET, HIGH);
    pinMode(Config::GNSS_PPS, INPUT);
    delay(100);
    Serial1.begin(Config::GNSS_BAUD, SERIAL_8N1, Config::GNSS_RX, Config::GNSS_TX);
}

bool GnssManager::update() {
    bool got = false;
    while (Serial1.available()) {
        if (gps.encode((char)Serial1.read()) && gps.speed.isUpdated()) {
            const uint32_t now = millis();
            current.timeUs = micros();
            current.speedMps = gps.speed.mps();
            current.speedValid = gps.speed.isValid();
            current.locationValid = gps.location.isValid();
            current.latitude = gps.location.lat();
            current.longitude = gps.location.lng();
            current.altitudeValid = gps.altitude.isValid();
            current.altitudeM = gps.altitude.meters();
            current.courseDeg = gps.course.isValid() ? gps.course.deg() : 0;
            current.satellites = gps.satellites.isValid() ? gps.satellites.value() : 0;
            current.hdop = gps.hdop.isValid() ? gps.hdop.hdop() : 99;
            current.fresh = true;
            lastFixMs = now;
            if (lastSpeedUpdateMs) {
                const uint32_t dt = now - lastSpeedUpdateMs;
                if (dt > 0) {
                    const float instant = 1000.0f / dt;
                    rateHz = rateHz == 0 ? instant : rateHz * 0.8f + instant * 0.2f;
                }
            }
            lastSpeedUpdateMs = now;
            got = true;
        }
    }
    return got;
}

bool GnssManager::hasFix() const {
    return current.speedValid && current.locationValid && current.satellites >= 4 &&
           (millis() - lastFixMs) < Config::FIX_STALE_MS;
}
