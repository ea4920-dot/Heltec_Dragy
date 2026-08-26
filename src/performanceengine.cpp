#include "performanceengine.h"
#include "config.h"
#include <math.h>

static float interp(float a, float b, float target) {
    const float d = b - a;
    if (fabsf(d) < 0.00001f) return 1.0f;
    return constrain((target - a) / d, 0.0f, 1.0f);
}

void PerformanceEngine::begin() { reset(); }

void PerformanceEngine::reset() {
    uint32_t n = run.runNumber;
    run = RunData{};
    run.runNumber = n;
    havePrev = false;
    stationarySinceMs = 0;
    popupPending = false;
}

void PerformanceEngine::startRun(const GnssSample& s) {
    run = RunData{};
    run.runNumber++;
    run.state = RunState::RUNNING;
    // Back-estimate launch from the previous stationary solution to current speed.
    float f = 1.0f;
    if (havePrev && s.speedMps > prev.speedMps)
        f = interp(prev.speedMps, s.speedMps, 0.1f);
    run.startUs = havePrev ? prev.timeUs + (uint64_t)((s.timeUs - prev.timeUs) * f) : s.timeUs;
    run.lastSampleUs = s.timeUs;
    run.startAltitudeM = s.altitudeValid ? s.altitudeM : NAN;
    run.peakMps = s.speedMps;
    run.valid = true;
    popupLabel = "LAUNCH"; popupValue = 0; popupPending = true;
}

void PerformanceEngine::speedMark(Mark& m, float target, const char* label, const GnssSample& a, const GnssSample& b) {
    if (m.hit || a.speedMps >= target || b.speedMps < target) return;
    const float f = interp(a.speedMps, b.speedMps, target);
    const uint64_t t = a.timeUs + (uint64_t)((b.timeUs - a.timeUs) * f);
    m.hit = true;
    m.seconds = (t - run.startUs) / 1000000.0f;
    m.trapMph = target * Config::MPH_PER_MPS;
    popupLabel = label; popupValue = m.seconds; popupPending = true;
}

void PerformanceEngine::distanceMark(Mark& m, float target, const char* label, float oldD, float newD, const GnssSample& a, const GnssSample& b) {
    if (m.hit || oldD >= target || newD < target) return;
    const float f = interp(oldD, newD, target);
    const uint64_t t = a.timeUs + (uint64_t)((b.timeUs - a.timeUs) * f);
    m.hit = true;
    m.seconds = (t - run.startUs) / 1000000.0f;
    m.trapMph = (a.speedMps + (b.speedMps - a.speedMps) * f) * Config::MPH_PER_MPS;
    popupLabel = label; popupValue = m.seconds; popupPending = true;
}

void PerformanceEngine::processSpeedMarks(const GnssSample& a, const GnssSample& b) {
    speedMark(run.mph30, 30.0f / Config::MPH_PER_MPS, "0-30 MPH", a, b);
    speedMark(run.mph60, 60.0f / Config::MPH_PER_MPS, "0-60 MPH", a, b);
    speedMark(run.mph100, 100.0f / Config::MPH_PER_MPS, "0-100 MPH", a, b);
    bool had130 = run.mph130.hit;
    speedMark(run.mph130, 130.0f / Config::MPH_PER_MPS, "60-130 MPH", a, b);
    if (!had130 && run.mph130.hit && run.mph60.hit) run.mph130.seconds -= run.mph60.seconds;
    speedMark(run.kph50, 50.0f / Config::KPH_PER_MPS, "0-50 KMH", a, b);
    speedMark(run.kph100, 100.0f / Config::KPH_PER_MPS, "0-100 KMH", a, b);
    bool had200 = run.kph200.hit;
    speedMark(run.kph200, 200.0f / Config::KPH_PER_MPS, "100-200 KMH", a, b);
    if (!had200 && run.kph200.hit && run.kph100.hit) run.kph200.seconds -= run.kph100.seconds;
}

void PerformanceEngine::processDistanceMarks(float oldD, float newD, const GnssSample& a, const GnssSample& b) {
    distanceMark(run.ft60, 60.0f / Config::FT_PER_M, "60 FT", oldD, newD, a, b);
    distanceMark(run.ft330, 330.0f / Config::FT_PER_M, "330 FT", oldD, newD, a, b);
    distanceMark(run.eighth, Config::MILE_M / 8.0f, "1/8 MILE", oldD, newD, a, b);
    distanceMark(run.ft1000, 1000.0f / Config::FT_PER_M, "1000 FT", oldD, newD, a, b);
    distanceMark(run.quarter, Config::MILE_M / 4.0f, "1/4 MILE", oldD, newD, a, b);
}

void PerformanceEngine::finishIfNeeded(const GnssSample& s) {
    if (run.quarter.hit || run.mph130.hit || run.kph200.hit) {
        run.state = RunState::COMPLETE;
        run.endAltitudeM = s.altitudeValid ? s.altitudeM : NAN;
        if (!isnan(run.startAltitudeM) && !isnan(run.endAltitudeM) && run.distanceM > Config::MIN_VALID_DISTANCE_M)
            run.slopePct = 100.0f * (run.endAltitudeM - run.startAltitudeM) / run.distanceM;
    }
}

void PerformanceEngine::update(const GnssSample& s, bool fixGood) {
    if (!s.fresh) return;
    if (!fixGood) {
        if (run.state != RunState::RUNNING && run.state != RunState::COMPLETE) run.state = RunState::NO_FIX;
        havePrev = true; prev = s; return;
    }

    if (run.state == RunState::NO_FIX) run.state = RunState::WAITING;

    if (run.state == RunState::WAITING || run.state == RunState::ARMED) {
        if (s.speedMps <= Config::STATIONARY_MPS) {
            if (!stationarySinceMs) stationarySinceMs = millis();
            if (millis() - stationarySinceMs >= Config::ARM_TIME_MS) run.state = RunState::ARMED;
        } else if (run.state != RunState::ARMED) stationarySinceMs = 0;

        if (run.state == RunState::ARMED && s.speedMps >= Config::LAUNCH_MPS) startRun(s);
    }

    if (run.state == RunState::RUNNING && havePrev && s.timeUs > prev.timeUs) {
        const float dt = (s.timeUs - prev.timeUs) / 1000000.0f;
        if (dt > 0 && dt < 2.0f) {
            const float oldD = run.distanceM;
            run.distanceM += 0.5f * (prev.speedMps + s.speedMps) * dt;
            run.peakMps = max(run.peakMps, s.speedMps);
            run.lastSampleUs = s.timeUs;
            processSpeedMarks(prev, s);
            processDistanceMarks(oldD, run.distanceM, prev, s);
            finishIfNeeded(s);
        } else run.valid = false;
    }
    havePrev = true;
    prev = s;
}

bool PerformanceEngine::consumeNewMark(String& label, float& value) {
    if (!popupPending) return false;
    label = popupLabel; value = popupValue; popupPending = false; return true;
}
