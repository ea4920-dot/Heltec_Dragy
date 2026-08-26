#pragma once
#include <Arduino.h>

namespace Config {
constexpr uint32_t SERIAL_BAUD = 115200;
constexpr uint32_t GNSS_BAUD = 9600;
constexpr int GNSS_RX = 39;
constexpr int GNSS_TX = 38;
constexpr int GNSS_POWER = 34;      // V4: active LOW
constexpr int GNSS_RESET = 42;      // V4: HIGH releases reset
constexpr int GNSS_PPS = 41;
constexpr int OLED_SDA = 17;
constexpr int OLED_SCL = 18;
constexpr int OLED_RESET = 21;
constexpr int USER_BUTTON = 0;

constexpr float MPH_PER_MPS = 2.23693629f;
constexpr float KPH_PER_MPS = 3.6f;
constexpr float FT_PER_M = 3.2808399f;
constexpr float MILE_M = 1609.344f;

constexpr float STATIONARY_MPS = 0.45f;  // ~1.0 mph
constexpr float LAUNCH_MPS = 0.90f;      // ~2.0 mph
constexpr uint32_t ARM_TIME_MS = 2000;
constexpr uint32_t FIX_STALE_MS = 1500;
constexpr uint32_t LONG_PRESS_MS = 1200;
constexpr uint32_t PAGE_REFRESH_MS = 100;
constexpr uint32_t POPUP_MS = 1800;
constexpr float MIN_VALID_DISTANCE_M = 1.0f;
}
