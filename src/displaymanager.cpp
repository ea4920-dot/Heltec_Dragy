#include "displaymanager.h"
#include "config.h"
#include <Wire.h>
#include <math.h>

DisplayManager::DisplayManager() : oled(U8G2_R0, U8X8_PIN_NONE) {}

void DisplayManager::begin() {
    pinMode(Config::OLED_RESET, OUTPUT);
    digitalWrite(Config::OLED_RESET, LOW); delay(20); digitalWrite(Config::OLED_RESET, HIGH);
    Wire.begin(Config::OLED_SDA, Config::OLED_SCL);
    oled.setBusClock(400000);
    oled.begin();
    oled.setFont(u8g2_font_6x10_tf);
    oled.clearBuffer();
    oled.drawStr(18, 27, "HELTEC DRAGY V1");
    oled.drawStr(22, 43, "GNSS STARTING...");
    oled.sendBuffer();
}

const char* DisplayManager::stateName(RunState s) {
    switch(s){case RunState::NO_FIX:return "NO GPS";case RunState::WAITING:return "WAIT";case RunState::ARMED:return "READY";case RunState::RUNNING:return "RUN";default:return "DONE";}
}

void DisplayManager::header(const char* title, const GnssSample& gps) {
    oled.setFont(u8g2_font_6x10_tf); oled.drawStr(0,9,title);
    char b[20]; snprintf(b,sizeof(b),"%u SAT",gps.satellites); oled.drawStr(92,9,b);
    oled.drawHLine(0,11,128);
}

void DisplayManager::row(int y, const char* label, const Mark& m, bool trap) {
    char b[30];
    if (!m.hit) snprintf(b,sizeof(b),"%-9s --.--",label);
    else if (trap) snprintf(b,sizeof(b),"%-7s %5.2f @%3.0f",label,m.seconds,m.trapMph);
    else snprintf(b,sizeof(b),"%-9s %5.2f",label,m.seconds);
    oled.drawStr(0,y,b);
}

void DisplayManager::showPopup(const String& label, float seconds) {
    popupLabel=label; popupValue=seconds; popupUntilMs=millis()+Config::POPUP_MS;
}

void DisplayManager::nextPage() { currentPage=(currentPage+1)%6; }

void DisplayManager::update(const GnssSample& gps, float rateHz, const RunData& r) {
    if (millis()-lastDrawMs < Config::PAGE_REFRESH_MS) return;
    lastDrawMs=millis(); oled.clearBuffer();
    if ((int32_t)(popupUntilMs-millis()) > 0) {
        oled.setFont(u8g2_font_6x10_tf); int x=max(0,(128-(int)popupLabel.length()*6)/2); oled.drawStr(x,14,popupLabel.c_str());
        if (popupLabel=="LAUNCH") { oled.setFont(u8g2_font_logisoso24_tf); oled.drawStr(20,50,"GO!"); }
        else { char b[16]; snprintf(b,sizeof(b),"%.2f",popupValue); oled.setFont(u8g2_font_logisoso24_tn); oled.drawStr(25,50,b); }
        oled.sendBuffer(); return;
    }
    char b[32];
    switch(currentPage) {
    case 0:
        header("LIVE",gps); oled.setFont(u8g2_font_logisoso24_tn); snprintf(b,sizeof(b),"%.1f",gps.speedMps*Config::MPH_PER_MPS); oled.drawStr(20,42,b);
        oled.setFont(u8g2_font_6x10_tf); oled.drawStr(91,40,"MPH"); snprintf(b,sizeof(b),"%s  %.1fHz",stateName(r.state),rateHz); oled.drawStr(0,62,b); break;
    case 1:
        header("ACCEL MPH",gps); row(24,"0-30",r.mph30); row(36,"0-60",r.mph60); row(48,"0-100",r.mph100); row(60,"60-130",r.mph130); break;
    case 2:
        header("ACCEL KM/H",gps); row(27,"0-50",r.kph50); row(43,"0-100",r.kph100); row(59,"100-200",r.kph200); break;
    case 3:
        header("DRAG",gps); row(22,"60ft",r.ft60); row(32,"330ft",r.ft330); row(42,"1/8",r.eighth,true); row(52,"1000ft",r.ft1000); row(62,"1/4",r.quarter,true); break;
    case 4:
        header("RUN",gps); snprintf(b,sizeof(b),"STATE  %s",stateName(r.state)); oled.drawStr(0,24,b); snprintf(b,sizeof(b),"DIST   %.1f m",r.distanceM); oled.drawStr(0,36,b); snprintf(b,sizeof(b),"PEAK   %.1f mph",r.peakMps*Config::MPH_PER_MPS); oled.drawStr(0,48,b); if(isnan(r.slopePct)) snprintf(b,sizeof(b),"SLOPE  --"); else snprintf(b,sizeof(b),"SLOPE  %+.2f%%",r.slopePct); oled.drawStr(0,60,b); break;
    default:
        header("GNSS DEBUG",gps); snprintf(b,sizeof(b),"FIX:%s SAT:%u",gps.locationValid?"YES":"NO",gps.satellites); oled.drawStr(0,23,b); snprintf(b,sizeof(b),"RATE:%.1f HDOP:%.1f",rateHz,gps.hdop); oled.drawStr(0,34,b); snprintf(b,sizeof(b),"LAT %.5f",gps.latitude); oled.drawStr(0,45,b); snprintf(b,sizeof(b),"LON %.5f",gps.longitude); oled.drawStr(0,56,b); snprintf(b,sizeof(b),"ALT %.1fm",gps.altitudeM); oled.drawStr(0,64,b); break;
    }
    oled.sendBuffer();
}
