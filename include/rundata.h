#pragma once
#include <Arduino.h>
#include <math.h>

enum class RunState : uint8_t { NO_FIX, WAITING, ARMED, RUNNING, COMPLETE };

struct Mark {
    bool hit = false;
    float seconds = NAN;
    float trapMph = NAN;
};

struct RunData {
    RunState state = RunState::NO_FIX;
    uint32_t runNumber = 0;
    uint64_t startUs = 0;
    uint64_t lastSampleUs = 0;
    float distanceM = 0;
    float peakMps = 0;
    float startAltitudeM = NAN;
    float endAltitudeM = NAN;
    float slopePct = NAN;
    bool valid = false;

    Mark mph30, mph60, mph100, mph130;
    Mark kph50, kph100, kph200;
    Mark ft60, ft330, eighth, ft1000, quarter;
};
