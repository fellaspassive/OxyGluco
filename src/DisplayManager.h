#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <U8g2lib.h>

class DisplayManager {
public:
    // Takes both displays: built-in small OLED + external 128x64
    DisplayManager(U8G2_SSD1306_72X40_ER_F_SW_I2C& builtinDisplay,
                   U8G2_SSD1306_128X64_NONAME_F_SW_I2C& externalDisplay);

    void begin();
    void showIntro();
    void showSensorError();
    void showStandby();
    void showMeasuring(uint8_t progress, uint8_t total);
    void showResults(float glucoseLevel, float glucoseTrend,
                    const char* status, unsigned long remainingSeconds);
    void showI2CScanning();
    void showI2CScanResult(int deviceCount, bool sensorFound);
    void showInitProgress(int attempt);

private:
        private:
    // Helper function to center text on any display
    
    void drawCenteredText(U8G2& display, int y, const char* text, const uint8_t* font = nullptr);
    U8G2_SSD1306_72X40_ER_F_SW_I2C&       u8g2;      // built-in  72x40
    U8G2_SSD1306_128X64_NONAME_F_SW_I2C&  u8g2ext;   // external 128x64

    struct Layout {
        static constexpr int TITLE_X  = 10;
        static constexpr int TITLE_Y  = 10;
        static constexpr int STATUS_X = 55;
        static constexpr int STATUS_Y = 0;
    } layout;

    void drawStatusBox(const char* status);
    void drawTrendArrow(float trend);
    void drawProgressBar(uint8_t x, uint8_t y, uint8_t width,
                        uint8_t height, uint8_t progress, uint8_t total);

    // External display helpers (128x64 has more room for detail)
    void drawExtResults(float glucoseLevel, float glucoseTrend,
                       const char* status, unsigned long remainingSeconds);
    void drawExtStandby();
    void drawExtMeasuring(uint8_t progress, uint8_t total);
    void drawExtError();
};

#endif