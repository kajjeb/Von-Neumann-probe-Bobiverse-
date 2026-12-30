#pragma once
// BobNet's screen on board ADAC: a 2.8" 320x240 ILI9341 (display chip) with XPT2046 touch, showing
// the star map (lib/BobMap). Pins and touch reading are the ones tested with the Project 1 gateway.
//
// Words: SPI = the wires the display is fed over. PSRAM = the board's large extra memory.
// Sprite = a picture built in memory first and sent to the screen in one go, so nothing flickers.
#define LGFX_USE_V1
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <Preferences.h>

#include "StarMap.h"
#include "Touch.h"   // NeuroEvo's lib/GatewayUi: touch calibration

namespace screen {

// Landscape. If the picture is upside down on your board, change 1 to 3 (touch then asks to calibrate again).
constexpr int kRotation = 1;

class Lcd : public lgfx::LGFX_Device {
public:
    Lcd() {
        {
            auto cfg = bus_.config();
            cfg.spi_host = SPI2_HOST;
            cfg.spi_mode = 0;
            cfg.freq_write = 40000000;
            cfg.freq_read = 16000000;
            cfg.spi_3wire = false;
            cfg.use_lock = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;
            cfg.pin_sclk = 3;
            cfg.pin_mosi = 45;
            cfg.pin_miso = 46;
            cfg.pin_dc = 47;
            bus_.config(cfg);
            panel_.setBus(&bus_);
        }
        {
            auto cfg = panel_.config();
            cfg.pin_cs = 14;
            cfg.pin_rst = 21;
            cfg.pin_busy = -1;
            cfg.panel_width = 240;
            cfg.panel_height = 320;
            cfg.readable = true;
            cfg.invert = false;
            cfg.rgb_order = false;
            cfg.bus_shared = false;   // touch has its own pins
            panel_.config(cfg);
        }
        {
            auto cfg = light_.config();
            cfg.pin_bl = 9;   // backlight
            cfg.invert = false;
            cfg.freq = 44100;
            cfg.pwm_channel = 7;
            light_.config(cfg);
            panel_.setLight(&light_);
        }
        setPanel(&panel_);
    }

private:
    lgfx::Panel_ILI9341 panel_;
    lgfx::Bus_SPI bus_;
    lgfx::Light_PWM light_;
};

// The XPT2046 touch chip, read by toggling its four pins in code.
class Touch {
public:
    void begin() {
        pinMode(kClk, OUTPUT);
        pinMode(kCs, OUTPUT);
        pinMode(kDin, OUTPUT);
        pinMode(kDout, INPUT);
        digitalWrite(kCs, HIGH);
        digitalWrite(kClk, LOW);
    }
    // True when pressed; rawX and rawY are the chip's own numbers (0..4095).
    bool read(int& rawX, int& rawY) {
        digitalWrite(kCs, LOW);
        const int z1 = transfer(0xB0), z2 = transfer(0xC0);   // pressure
        if (z1 + 4095 - z2 < 300) {
            digitalWrite(kCs, HIGH);
            return false;
        }
        transfer(0xD0);   // the first reading is often off
        long sx = 0, sy = 0;
        for (int i = 0; i < 4; i++) {
            sx += transfer(0xD0);
            sy += transfer(0x90);
        }
        digitalWrite(kCs, HIGH);
        rawX = (int)(sx / 4);
        rawY = (int)(sy / 4);
        return true;
    }

private:
    static constexpr int kClk = 42, kCs = 1, kDin = 2, kDout = 41;
    static void pulse() {
        digitalWrite(kClk, HIGH);
        delayMicroseconds(2);
        digitalWrite(kClk, LOW);
        delayMicroseconds(2);
    }
    static int transfer(uint8_t cmd) {   // 8 command bits out, 12 result bits in, 3 spare clocks
        for (int i = 7; i >= 0; i--) {
            digitalWrite(kDin, (cmd >> i) & 1);
            pulse();
        }
        digitalWrite(kDin, LOW);
        int v = 0;
        for (int i = 11; i >= 0; i--) {
            pulse();
            v |= digitalRead(kDout) << i;
        }
        for (int i = 0; i < 3; i++) pulse();
        return v;
    }
};

// Forwards the map's drawing calls to the sprite (or straight to the panel).
class GfxCanvas : public bobmap::Canvas {
public:
    lgfx::LovyanGFX* g = nullptr;
    void fill(int x, int y, int w, int h, uint16_t c) override { g->fillRect(x, y, w, h, c); }
    void line(int x0, int y0, int x1, int y1, uint16_t c) override { g->drawLine(x0, y0, x1, y1, c); }
    void disc(int x, int y, int r, uint16_t c) override { g->fillCircle(x, y, r, c); }
    void circle(int x, int y, int r, uint16_t c) override { g->drawCircle(x, y, r, c); }
    void text(int x, int y, uint16_t c, const char* s) override {
        g->setTextSize(1);
        g->setTextColor(c);
        g->setCursor(x, y);
        g->print(s);
    }
    void bigText(int x, int y, uint16_t c, const char* s) override {
        g->setTextSize(2);
        g->setTextColor(c);
        g->setCursor(x, y);
        g->print(s);
    }
};

static Lcd lcd;
static lgfx::LGFX_Sprite sprite(&lcd);
static GfxCanvas canvas;
static Touch touch;
static bobmap::Gesture gesture;
static gwui::TouchCal cal;
static bool buffered = false;
static uint32_t lastTouchMs = 0;

// The same place the Project 1 gateway saves it, so a calibrated ADAC is not asked again.
static const char* const kCalSpace = "gw_touch";
static const char* const kCalKey = kRotation == 1 ? "cal1" : "cal3";

static bool loadCal() {
    Preferences p;
    if (!p.begin(kCalSpace, true)) return false;
    gwui::TouchCal c;
    const bool ok = p.getBytesLength(kCalKey) == sizeof c && p.getBytes(kCalKey, &c, sizeof c) == sizeof c;
    p.end();
    if (!ok || !c.plausible() || c.width != lcd.width() || c.height != lcd.height()) return false;
    cal = c;
    return true;
}

// One press, averaged. False if nobody touches for a minute, so BobNet still starts.
static bool waitPress(int& rawX, int& rawY) {
    const uint32_t start = millis();
    while (millis() - start < 60000) {
        long sx = 0, sy = 0;
        int n = 0, x, y;
        if (!touch.read(x, y)) {
            delay(10);
            continue;
        }
        delay(60);   // let the finger settle
        while (touch.read(x, y)) {
            if (n < 32) sx += x, sy += y, n++;
            delay(10);
        }
        delay(150);
        if (n >= 4) {
            rawX = (int)(sx / n);
            rawY = (int)(sy / n);
            return true;
        }
    }
    return false;
}

static void calibrate() {
    const gwui::CalTargets t = gwui::calTargets(lcd.width(), lcd.height());
    for (;;) {
        int rx[3], ry[3];
        lcd.fillScreen(TFT_BLACK);
        lcd.setTextSize(1);
        lcd.setTextColor(TFT_WHITE);
        lcd.setCursor(60, 115);
        lcd.print("Tap the centre of each cross.");
        for (int i = 0; i < 3; i++) {
            lcd.drawFastHLine(t.x[i] - 12, t.y[i], 25, TFT_YELLOW);
            lcd.drawFastVLine(t.x[i], t.y[i] - 12, 25, TFT_YELLOW);
            if (!waitPress(rx[i], ry[i])) {
                Serial.println("[screen] no touch, calibration skipped until the next start");
                return;
            }
            lcd.drawFastHLine(t.x[i] - 12, t.y[i], 25, TFT_DARKGREY);
            lcd.drawFastVLine(t.x[i], t.y[i] - 12, 25, TFT_DARKGREY);
        }
        if (gwui::calibrateTouch(rx, ry, lcd.width(), lcd.height(), cal)) break;
        Serial.println("[screen] those taps did not make sense, again");
    }
    Preferences p;
    if (p.begin(kCalSpace, false)) {
        p.putBytes(kCalKey, &cal, sizeof cal);
        p.end();
    }
    Serial.println("[screen] touch calibration saved");
}

inline void begin() {
    lcd.init();
    lcd.setRotation(kRotation);
    lcd.setBrightness(200);
    touch.begin();
    int x, y;
    const bool held = touch.read(x, y);   // a finger on the screen at power-up: calibrate again
    if (held) {
        lcd.setCursor(90, 115);
        lcd.print("Release to calibrate");
        while (touch.read(x, y)) delay(10);
        delay(300);
    }
    if (held || !loadCal()) calibrate();
    sprite.setPsram(true);
    sprite.setColorDepth(16);
    buffered = sprite.createSprite(bobmap::kWidth, bobmap::kHeight) != nullptr;
    canvas.g = buffered ? static_cast<lgfx::LovyanGFX*>(&sprite) : static_cast<lgfx::LovyanGFX*>(&lcd);
    if (!buffered) Serial.println("[screen] no memory for the picture buffer, drawing directly");
}

// party: the name of a newborn Bob to celebrate over the map, or null.
inline void draw(bobmap::StarMap& map, const bobmap::Scene& scene, const char* status, const char* party = nullptr,
                 int frame = 0) {
    lcd.startWrite();
    map.draw(canvas, scene, status);
    if (party) bobmap::celebrate(canvas, party, frame);
    if (buffered) sprite.pushSprite(0, 0);
    lcd.endWrite();
}

// Call often. Hands taps and drags to the map; true when it needs drawing again.
inline bool handleTouch(bobmap::StarMap& map) {
    if (millis() - lastTouchMs < 15) return false;
    lastTouchMs = millis();
    int rawX = 0, rawY = 0, x = 0, y = 0;
    const bool pressed = touch.read(rawX, rawY);
    if (pressed) cal.map(rawX, rawY, x, y);
    const bobmap::Gesture::Result g = gesture.feed(pressed, x, y);
    if (g.kind == bobmap::Gesture::Kind::Tap) return map.tap(g.x, g.y);
    if (g.kind == bobmap::Gesture::Kind::Drag) {
        map.drag(g.dx, g.dy);
        return true;
    }
    return false;
}

}  // namespace screen
