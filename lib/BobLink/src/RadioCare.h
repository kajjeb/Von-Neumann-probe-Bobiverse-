#pragma once
// ESP32 only, shared by the two firmwares: keeps the radio healthy, using NeuroEvo's EspNowRadio.
// Sends one packet at a time, and if sends keep being refused tries the cures in order: wait,
// restart ESP-NOW, restart WiFi, restart the board (the lessons from Project 1, doc/plan.md).
#include <Arduino.h>

#include <EspNowRadio.h>

namespace boblink {

// Call every loop. `save` runs before a board restart; `readd` adds the peers again after a cure
// (EspNowRadio only remembers four by itself).
inline void careForRadio(EspNowRadio& radio, void (*save)(), void (*readd)()) {
    const uint32_t now = millis();
    radio.poll(now);
    using Action = tttlink::RadioWatch::Action;
    static uint32_t lastProbeMs = 0;
    if (radio.watch().streak() > 0 && now - lastProbeMs >= 500) {   // test whether sends work again
        lastProbeMs = now;
        radio.probe();
    }
    switch (radio.watch().poll(now)) {
        case Action::FirstRefusal:
            Serial.printf("[radio] send refused (error %d)\n", EspNowRadio::lastSendError());
            break;
        case Action::Reinit:
            Serial.println("[radio] still refused: restarting ESP-NOW");
            radio.reinit();
            readd();
            break;
        case Action::WifiRestart:
            Serial.println("[radio] still refused: restarting WiFi");
            radio.wifiRestart();
            readd();
            break;
        case Action::Restart:
            Serial.println("[radio] still refused: restarting the board");
            save();
            delay(200);
            ESP.restart();
            break;
        case Action::Recovered:
            Serial.printf("[radio] sending again after %lu ms (cure %u: 0 wait, 1 ESP-NOW, 2 WiFi)\n",
                          (unsigned long)radio.watch().lastStreakMs(), (unsigned)radio.watch().recoveredBy());
            break;
        case Action::None:
            break;
    }
}

}  // namespace boblink
