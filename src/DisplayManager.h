#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <U8g2lib.h>

class DisplayManager {
public:
    DisplayManager(U8G2_SSD1306_72X40_ER_F_SW_I2C& builtinDisplay,
                   U8G2_SSD1306_128X64_NONAME_F_SW_I2C& externalDisplay);

    void begin();
    void showIntro();
    void showSensorError();
    void showStandby();
    void showMeasuring(uint8_t progress, uint8_t total);
    
    // Updated signature
    void showResults(float glucoseLevel, float glucoseTrend, float heartRate,
                    const char* status, unsigned long remainingSeconds);
                    
    void showI2CScanning();
    void showI2CScanResult(int deviceCount, bool sensorFound);
    void showInitProgress(int attempt);

private:
    void drawCenteredText(U8G2& display, int y, const char* text, const uint8_t* font = nullptr);
    U8G2_SSD1306_72X40_ER_F_SW_I2C&       u8g2;      
    U8G2_SSD1306_128X64_NONAME_F_SW_I2C&  u8g2ext;   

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

    // Updated signature
    void drawExtResults(float glucoseLevel, float glucoseTrend, float heartRate,
                       const char* status, unsigned long remainingSeconds);
    void drawExtStandby();
    void drawExtMeasuring(uint8_t progress, uint8_t total);
    void drawExtError();
};

#endif