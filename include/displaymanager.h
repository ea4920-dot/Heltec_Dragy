#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include "gnssmanager.h"
#include "rundata.h"

class DisplayManager {
public:
    DisplayManager();
    void begin();
    void update(const GnssSample& gps, float rateHz, const RunData& run);
    void nextPage();
    void showPopup(const String& label, float seconds);
    uint8_t page() const { return currentPage; }
private:
    U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled;
    uint8_t currentPage = 0;
    uint32_t lastDrawMs = 0;
    uint32_t popupUntilMs = 0;
    String popupLabel;
    float popupValue = 0;
    void header(const char* title, const GnssSample& gps);
    void row(int y, const char* label, const Mark& m, bool trap=false);
    const char* stateName(RunState s);
};
