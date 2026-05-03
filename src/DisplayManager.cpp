#include "DisplayManager.h"
#include <string.h>

DisplayManager::DisplayManager(U8G2_SSD1306_72X40_ER_F_SW_I2C& builtinDisplay,
                               U8G2_SSD1306_128X64_NONAME_F_SW_I2C& externalDisplay)
    : u8g2(builtinDisplay), u8g2ext(externalDisplay) {
}

void DisplayManager::begin() {
    u8g2.begin();
    u8g2.setContrast(255);
    u8g2.enableUTF8Print();

    u8g2ext.begin();
    u8g2ext.setContrast(255);
    u8g2ext.enableUTF8Print();
}

// Helper function to center text on any display
void DisplayManager::drawCenteredText(U8G2& display, int y, const char* text, const uint8_t* font) {
    if (font != nullptr) {
        display.setFont(font);
    }
    int textWidth = display.getStrWidth(text);
    int x = (display.getWidth() - textWidth) / 2;
    display.drawStr(x, y, text);
}

void DisplayManager::showIntro() {
    // --- Built-in 72x40 ---
    u8g2.clearBuffer();
    drawCenteredText(u8g2, 12, "OxyGluco", u8g2_font_5x7_tr);
    drawCenteredText(u8g2, 22, "Meter", u8g2_font_5x7_tr);
    drawCenteredText(u8g2, 35, "Place Finger", u8g2_font_micro_tr);
    u8g2.sendBuffer();

    // --- External 128x64 ---
    u8g2ext.clearBuffer();
    drawCenteredText(u8g2ext, 22, "OxyGluco", u8g2_font_10x20_tr);
    drawCenteredText(u8g2ext, 44, "Meter", u8g2_font_10x20_tr);
    drawCenteredText(u8g2ext, 60, "Place finger on sensor", u8g2_font_6x10_tr);
    u8g2ext.sendBuffer();
}

void DisplayManager::showStandby() {
    // --- Built-in 72x40 ---
    u8g2.clearBuffer();
    drawCenteredText(u8g2, 12, "OxyGluco", u8g2_font_5x7_tr);
    drawCenteredText(u8g2, 22, "Meter", u8g2_font_5x7_tr);
    drawCenteredText(u8g2, 33, "Place finger", u8g2_font_micro_tr);
    drawCenteredText(u8g2, 40, "on sensor", u8g2_font_micro_tr);
    u8g2.sendBuffer();

    // --- External ---
    drawExtStandby();
}

void DisplayManager::showSensorError() {
    // --- Built-in 72x40 ---
    u8g2.clearBuffer();
    drawCenteredText(u8g2, 12, "SENSOR", u8g2_font_5x7_tr);
    drawCenteredText(u8g2, 22, "ERROR", u8g2_font_5x7_tr);
    drawCenteredText(u8g2, 33, "Check wiring", u8g2_font_micro_tr);
    drawCenteredText(u8g2, 40, "Restart device", u8g2_font_micro_tr);
    u8g2.sendBuffer();

    // --- External ---
    drawExtError();
}

void DisplayManager::showMeasuring(uint8_t progress, uint8_t total) {
    // --- Built-in 72x40 ---
    u8g2.clearBuffer();
    drawCenteredText(u8g2, 10, "Measuring", u8g2_font_5x7_tr);
    drawCenteredText(u8g2, 20, "Hold still...", u8g2_font_micro_tr);
    drawProgressBar(0, 27, 72, 6, progress, total);
    char stepStr[8];
    snprintf(stepStr, sizeof(stepStr), "%d/%d", progress, total);
    drawCenteredText(u8g2, 38, stepStr, u8g2_font_micro_tr);
    u8g2.sendBuffer();

    // --- External ---
    drawExtMeasuring(progress, total);
}

void DisplayManager::showI2CScanning() {
    // --- Built-in 72x40 ---
    u8g2.clearBuffer();
    drawCenteredText(u8g2, 10, "Scanning", u8g2_font_5x7_tr);
    drawCenteredText(u8g2, 20, "I2C bus...", u8g2_font_5x7_tr);
    drawCenteredText(u8g2, 33, "Please wait", u8g2_font_micro_tr);
    u8g2.sendBuffer();

    // --- External 128x64 ---
    u8g2ext.clearBuffer();
    drawCenteredText(u8g2ext, 12, "Scanning I2C bus...", u8g2_font_6x10_tr);
    drawCenteredText(u8g2ext, 30, "Please wait", u8g2_font_5x7_tr);
    u8g2ext.sendBuffer();
}

void DisplayManager::showI2CScanResult(int deviceCount, bool sensorFound) {
    // --- Built-in 72x40 ---
    u8g2.clearBuffer();
    drawCenteredText(u8g2, 8, "I2C Scan Done", u8g2_font_4x6_tf);
    char devStr[20];
    snprintf(devStr, sizeof(devStr), "Found: %d dev", deviceCount);
    drawCenteredText(u8g2, 20, devStr, u8g2_font_micro_tr);
    drawCenteredText(u8g2, 30, sensorFound ? "AS7263: OK" : "AS7263: MISSING", u8g2_font_micro_tr);
    u8g2.sendBuffer();

    // --- External 128x64 ---
    u8g2ext.clearBuffer();
    drawCenteredText(u8g2ext, 12, "I2C Scan Complete", u8g2_font_6x10_tr);
    char extDevStr[24];
    snprintf(extDevStr, sizeof(extDevStr), "Devices found: %d", deviceCount);
    drawCenteredText(u8g2ext, 30, extDevStr, u8g2_font_6x10_tr);
    drawCenteredText(u8g2ext, 48, sensorFound ? "AS7263 Sensor: OK" : "AS7263: NOT FOUND!", u8g2_font_6x10_tr);
    u8g2ext.sendBuffer();
}

void DisplayManager::showInitProgress(int attempt) {
    // --- Built-in 72x40 ---
    u8g2.clearBuffer();
    drawCenteredText(u8g2, 8, "Init sensor", u8g2_font_4x6_tf);
    char attemptStr[20];
    snprintf(attemptStr, sizeof(attemptStr), "Attempt %d/3", attempt);
    drawCenteredText(u8g2, 22, attemptStr, u8g2_font_micro_tr);
    drawCenteredText(u8g2, 33, "Please wait...", u8g2_font_micro_tr);
    u8g2.sendBuffer();

    // --- External 128x64 ---
    u8g2ext.clearBuffer();
    drawCenteredText(u8g2ext, 12, "Initializing...", u8g2_font_6x10_tr);
    char extAttempt[24];
    snprintf(extAttempt, sizeof(extAttempt), "Attempt %d / 3", attempt);
    drawCenteredText(u8g2ext, 30, extAttempt, u8g2_font_6x10_tr);
    u8g2ext.sendBuffer();
}

void DisplayManager::showResults(float glucoseLevel, float glucoseTrend,
                                const char* status, unsigned long remainingSeconds) {
    // --- Built-in 72x40 (compact layout) ---
    u8g2.clearBuffer();
    
    // Header
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(0, 6, "GLUCOSE");
    char timeStr[8];
    snprintf(timeStr, sizeof(timeStr), "%lus", remainingSeconds);
    int timeWidth = u8g2.getStrWidth(timeStr);
    u8g2.drawStr(72 - timeWidth, 6, timeStr);
    
    // Glucose value
    u8g2.setFont(u8g2_font_fur11_tf);
    char glucoseStr[8];
    int wholePart = static_cast<int>(glucoseLevel);
    int fracPart  = static_cast<int>((glucoseLevel - wholePart) * 10 + 0.5f);
    snprintf(glucoseStr, sizeof(glucoseStr), "%d.%d", wholePart, fracPart);
    u8g2.drawStr(0, 23, glucoseStr);
    
    // Unit
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawStr(42, 18, "mg");
    u8g2.drawStr(42, 25, "/dL");
    
    drawStatusBox(status);
    drawTrendArrow(glucoseTrend);
    
    // Footer
    u8g2.setFont(u8g2_font_micro_tr);
    drawCenteredText(u8g2, 34, "Remove finger", u8g2_font_micro_tr);
    drawCenteredText(u8g2, 40, "for standby", u8g2_font_micro_tr);
    u8g2.sendBuffer();

    // --- External 128x64 (full detail layout) ---
    drawExtResults(glucoseLevel, glucoseTrend, status, remainingSeconds);
}

// =============================================================================
// External 128x64 screen helpers
// =============================================================================
void DisplayManager::drawExtResults(float glucoseLevel, float glucoseTrend,
                                   const char* status, unsigned long remainingSeconds) {
    u8g2ext.clearBuffer();

    // Title bar
    u8g2ext.setFont(u8g2_font_6x10_tr);
    drawCenteredText(u8g2ext, 10, "OxyGluco Meter", u8g2_font_6x10_tr);
    u8g2ext.drawHLine(0, 13, 128);

    // Big glucose number - LEFT ALIGNED
    u8g2ext.setFont(u8g2_font_fur30_tf);
    char glucoseStr[8];
    int wholePart = static_cast<int>(glucoseLevel);
    int fracPart  = static_cast<int>((glucoseLevel - wholePart) * 10 + 0.5f);
    snprintf(glucoseStr, sizeof(glucoseStr), "%d.%d", wholePart, fracPart);
    u8g2ext.drawStr(10, 50, glucoseStr);  // Left aligned with 10px margin

    // Unit - centered below the glucose number
    u8g2ext.setFont(u8g2_font_6x10_tr);
    drawCenteredText(u8g2ext, 62, "mg/dL", u8g2_font_6x10_tr);  // Keep centered below

    // Status box
    int statusBoxX = 90;
    u8g2ext.drawFrame(statusBoxX, 42, 35, 14);
    int statusWidth = u8g2ext.getStrWidth(status);
    int statusX = statusBoxX + (35 - statusWidth) / 2;
    u8g2ext.drawStr(statusX, 53, status);

    // Countdown timer - bottom left
    char timeStr[12];
    snprintf(timeStr, sizeof(timeStr), "Next: %lus", remainingSeconds);
    u8g2ext.setFont(u8g2_font_5x7_tr);
    u8g2ext.drawStr(0, 63, timeStr);

    // Trend arrow - bottom right
    const char* trendText;
    if      (glucoseTrend >  1.0f) trendText = "Rising^^";
    else if (glucoseTrend >  0.3f) trendText = "Rising ^";
    else if (glucoseTrend < -1.0f) trendText = "Drop vv";
    else if (glucoseTrend < -0.3f) trendText = "Drop  v";
    else                           trendText = "Stable -";
    
    int trendWidth = u8g2ext.getStrWidth(trendText);
    u8g2ext.drawStr(128 - trendWidth, 63, trendText);

    u8g2ext.sendBuffer();
}

void DisplayManager::drawExtStandby() {
    u8g2ext.clearBuffer();
    drawCenteredText(u8g2ext, 25, "OxyGluco", u8g2_font_10x20_tr);
    drawCenteredText(u8g2ext, 47, "Meter", u8g2_font_10x20_tr);
    drawCenteredText(u8g2ext, 62, "Place finger on sensor", u8g2_font_5x7_tr);
    u8g2ext.sendBuffer();
}

void DisplayManager::drawExtMeasuring(uint8_t progress, uint8_t total) {
    u8g2ext.clearBuffer();
    drawCenteredText(u8g2ext, 25, "Measuring", u8g2_font_10x20_tr);
    drawCenteredText(u8g2ext, 42, "Hold finger still...", u8g2_font_6x10_tr);

    // Progress bar - centered
    u8g2ext.drawFrame(0, 48, 128, 5);
    if (total > 0) {
        uint8_t fill = static_cast<uint8_t>(
            (static_cast<uint16_t>(progress) * 126) / total
        );
        if (fill > 0) u8g2ext.drawBox(1, 49, fill, 4);
    }

    char stepStr[10];
    snprintf(stepStr, sizeof(stepStr), "Step %d/%d", progress, total);
    drawCenteredText(u8g2ext, 63, stepStr, u8g2_font_5x7_tr);
    u8g2ext.sendBuffer();
}

void DisplayManager::drawExtError() {
    u8g2ext.clearBuffer();
    drawCenteredText(u8g2ext, 25, "SENSOR", u8g2_font_10x20_tr);
    drawCenteredText(u8g2ext, 47, "ERROR", u8g2_font_10x20_tr);
    drawCenteredText(u8g2ext, 62, "Check wiring & restart", u8g2_font_6x10_tr);
    u8g2ext.sendBuffer();
}

// =============================================================================
// Built-in display private helpers
// =============================================================================

void DisplayManager::drawStatusBox(const char* status) {
    u8g2.drawFrame(55, 0, 17, 10);
    u8g2.setFont(u8g2_font_4x6_tf);
    int statusWidth = u8g2.getStrWidth(status);
    int statusX = 55 + (17 - statusWidth) / 2;
    u8g2.drawStr(statusX, 8, status);
    if (strcmp(status, "LO!") == 0 || strcmp(status, "HI!") == 0) {
        u8g2.setDrawColor(0);
        u8g2.drawBox(56, 1, 15, 8);
        u8g2.setDrawColor(1);
        u8g2.drawStr(statusX, 8, status);
    }
}

void DisplayManager::drawTrendArrow(float trend) {
    const uint8_t ax = 57;
    const uint8_t ay = 30;
    if (trend > 1.0f) {
        u8g2.drawTriangle(ax+3,ay-6, ax,ay-1, ax+6,ay-1);
        u8g2.drawTriangle(ax+3,ay-1, ax,ay+4, ax+6,ay+4);
    } else if (trend > 0.3f) {
        u8g2.drawTriangle(ax+3,ay-5, ax,ay+2, ax+6,ay+2);
        u8g2.drawVLine(ax+3, ay+2, 3);
    } else if (trend < -1.0f) {
        u8g2.drawTriangle(ax+3,ay+6, ax,ay+1, ax+6,ay+1);
        u8g2.drawTriangle(ax+3,ay+1, ax,ay-4, ax+6,ay-4);
    } else if (trend < -0.3f) {
        u8g2.drawTriangle(ax+3,ay+5, ax,ay-2, ax+6,ay-2);
        u8g2.drawVLine(ax+3, ay-4, 3);
    } else {
        u8g2.drawHLine(ax, ay, 7);
        u8g2.drawTriangle(ax+5,ay-2, ax+5,ay+2, ax+9,ay);
    }
}

void DisplayManager::drawProgressBar(uint8_t x, uint8_t y, uint8_t width,
                                    uint8_t height, uint8_t progress, uint8_t total) {
    u8g2.drawFrame(x, y, width, height);
    if (total == 0) return;
    uint8_t fillWidth = static_cast<uint8_t>(
        (static_cast<uint16_t>(progress) * (width - 2)) / total
    );
    if (fillWidth > 0) u8g2.drawBox(x + 1, y + 1, fillWidth, height - 2);
}