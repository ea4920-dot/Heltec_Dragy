#pragma once
#include "gnssmanager.h"
#include "rundata.h"

class PerformanceEngine {
public:
    void begin();
    void update(const GnssSample& s, bool fixGood);
    void reset();
    const RunData& data() const { return run; }
    bool consumeNewMark(String& label, float& value);
private:
    RunData run;
    GnssSample prev{};
    bool havePrev = false;
    uint32_t stationarySinceMs = 0;
    String popupLabel;
    float popupValue = NAN;
    bool popupPending = false;

    void startRun(const GnssSample& s);
    void processSpeedMarks(const GnssSample& a, const GnssSample& b);
    void processDistanceMarks(float oldDist, float newDist, const GnssSample& a, const GnssSample& b);
    void speedMark(Mark& mark, float targetMps, const char* label, const GnssSample& a, const GnssSample& b);
    void distanceMark(Mark& mark, float targetM, const char* label, float oldDist, float newDist, const GnssSample& a, const GnssSample& b);
    void finishIfNeeded(const GnssSample& s);
};
