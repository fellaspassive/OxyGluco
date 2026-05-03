#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "DisplayManager.h"
#include "SensorManager.h"
#include "GlucoseAlgorithm.h"
#include "StateController.h"

// ---------------------------------------------------------------------------
// Hardware pin configuration — WeAct ESP32-C3 with built-in OLED
// ---------------------------------------------------------------------------
struct HardwareConfig {
    // AS7263 sensor I2C bus
    static constexpr int I2C_SDA      = 8;
    static constexpr int I2C_SCL      = 9;

    // Built-in OLED (72x40) — software I2C, fixed on WeAct board
    static constexpr int OLED_BUILTIN_CLK  = 6;   // built-in OLED SCL
    static constexpr int OLED_BUILTIN_DATA = 5;   // built-in OLED SDA

    // External OLED (128x64) — software I2C on spare pins
    // Wire: SDA -> GPIO4,  SCL -> GPIO3
    static constexpr int OLED_EXT_CLK  = 3;
    static constexpr int OLED_EXT_DATA = 4;

    static constexpr uint32_t I2C_CLOCK = 100000;
};

void performI2CScan();

// Built-in 72x40 OLED (WeAct on-board)
U8G2_SSD1306_72X40_ER_F_SW_I2C u8g2_builtin(
    U8G2_R0,
    HardwareConfig::OLED_BUILTIN_CLK,
    HardwareConfig::OLED_BUILTIN_DATA,
    U8X8_PIN_NONE
);

// External 128x64 SSD1306 OLED
U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2_external(
    U8G2_R0,
    HardwareConfig::OLED_EXT_CLK,
    HardwareConfig::OLED_EXT_DATA,
    U8X8_PIN_NONE
);

DisplayManager   display(u8g2_builtin, u8g2_external);
SensorManager    sensor;
GlucoseAlgorithm algorithm;
StateController  controller(display, sensor, algorithm);

void setup() {
    delay(1000);
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, HIGH);

    Serial.begin(115200);
    delay(500);
    Serial.println("\nESP32-C3 Glucose Monitor v2.0");
    Serial.println("Initializing...");

    // Sensor I2C bus (Wire)
    Wire.begin(HardwareConfig::I2C_SDA, HardwareConfig::I2C_SCL);
    Wire.setClock(HardwareConfig::I2C_CLOCK);

    // Both OLEDs init inside display.begin()
    display.begin();
    display.showIntro();
    delay(2000);

    performI2CScan();

    SensorManager::SensorConfig sensorConfig;
    sensorConfig.gain            = 3;
    sensorConfig.integrationTime = 100;
    sensorConfig.bulbStabilizeMs = 50;

    if (!sensor.begin(Wire, sensorConfig)) {
        display.showSensorError();
        Serial.println("FATAL: Sensor initialization failed!");
        while (1) {
            digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
            delay(500);
        }
    }

    digitalWrite(LED_BUILTIN, LOW);
    Serial.println("System ready! Place finger on sensor.");
}

void loop() {
    controller.update();
}

void performI2CScan() {
    Serial.println("\nScanning I2C devices...");
    display.showI2CScanning();

    byte error, address;
    int  nDevices    = 0;
    bool sensorFound = false;

    for (address = 1; address < 127; address++) {
        Wire.beginTransmission(address);
        error = Wire.endTransmission();
        if (error == 0) {
            Serial.printf("Found device at 0x%02X\n", address);
            if (address == 0x49) {
                sensorFound = true;
                Serial.println("AS7263 detected!");
            }
            nDevices++;
        }
    }

    display.showI2CScanResult(nDevices, sensorFound);
    delay(2000);
}