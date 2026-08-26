#include <Arduino.h>
#include "config.h"
#include "gnssmanager.h"
#include "performanceengine.h"
#include "displaymanager.h"

GnssManager gnss;
PerformanceEngine performance;
DisplayManager display;

static bool lastButton = HIGH;
static uint32_t buttonDownMs = 0;
static bool longHandled = false;

void handleButton() {
    bool now = digitalRead(Config::USER_BUTTON);
    if (lastButton == HIGH && now == LOW) { buttonDownMs = millis(); longHandled = false; }
    if (now == LOW && !longHandled && millis()-buttonDownMs >= Config::LONG_PRESS_MS) {
        performance.reset(); display.showPopup("RESET",0); longHandled=true;
    }
    if (lastButton == LOW && now == HIGH && !longHandled) display.nextPage();
    lastButton=now;
}

void setup() {
    Serial.begin(Config::SERIAL_BAUD);
    delay(300);
    Serial.println("\nHeltec Dragy V1 boot");
    pinMode(Config::USER_BUTTON, INPUT_PULLUP);
    display.begin();
    gnss.begin();
    performance.begin();
    Serial.println("GNSS: V4 power ON, UART1 9600 RX39 TX38");
}

void loop() {
    handleButton();
    if (gnss.update()) {
        performance.update(gnss.sample(), gnss.hasFix());
        String label; float value;
        if (performance.consumeNewMark(label,value)) display.showPopup(label,value);
        const auto &g=gnss.sample();
        Serial.printf("GPS sat=%u hdop=%.1f rate=%.1fHz speed=%.2fm/s state=%u dist=%.1fm\n",
            g.satellites,g.hdop,gnss.updateRateHz(),g.speedMps,(unsigned)performance.data().state,performance.data().distanceM);
    }
    display.update(gnss.sample(),gnss.updateRateHz(),performance.data());
    delay(2);
}
