#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "DisplayManager.h"
#include "SensorManager.h"
#include "PulseManager.h"
#include "GlucoseAlgorithm.h"
#include "StateController.h"

// FreeRTOS components
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

struct HardwareConfig {
    static constexpr int I2C_SDA      = 8;
    static constexpr int I2C_SCL      = 9;

    static constexpr int OLED_BUILTIN_CLK  = 6;
    static constexpr int OLED_BUILTIN_DATA = 5;

    static constexpr int OLED_EXT_CLK  = 3;
    static constexpr int OLED_EXT_DATA = 4;

    static constexpr uint32_t I2C_CLOCK = 100000;
};

void taskController(void *pvParameters);
void performI2CScan();

U8G2_SSD1306_72X40_ER_F_SW_I2C u8g2_builtin(
    U8G2_R0, HardwareConfig::OLED_BUILTIN_CLK, HardwareConfig::OLED_BUILTIN_DATA, U8X8_PIN_NONE
);

U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2_external(
    U8G2_R0, HardwareConfig::OLED_EXT_CLK, HardwareConfig::OLED_EXT_DATA, U8X8_PIN_NONE
);

SemaphoreHandle_t i2cMutex = NULL;
DisplayManager   display(u8g2_builtin, u8g2_external);
SensorManager    sensor;
PulseManager     pulse;
GlucoseAlgorithm algorithm;

// Pass pulse to the state controller
StateController  controller(display, sensor, algorithm, pulse);

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 2000) {}
    
    Serial.println("\nESP32-C3 Glucose & Pulse Monitor Booting...");

    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);

    display.begin();
    display.showIntro();
    delay(1500);

    i2cMutex = xSemaphoreCreateMutex();
    
    Wire.begin(HardwareConfig::I2C_SDA, HardwareConfig::I2C_SCL, HardwareConfig::I2C_CLOCK);

    performI2CScan();

    SensorManager::SensorConfig sensorConfig;
    sensorConfig.gain            = 3;
    sensorConfig.integrationTime = 100;
    sensorConfig.bulbStabilizeMs = 150;

    bool initSuccess = false;

    if (xSemaphoreTake(i2cMutex, portMAX_DELAY) == pdTRUE) {
        display.showInitProgress(1);
        bool as7263Success = sensor.begin(Wire, sensorConfig);
        
        display.showInitProgress(2);
        bool max30102Success = pulse.begin(Wire);

        initSuccess = as7263Success && max30102Success;
        xSemaphoreGive(i2cMutex);
    }

    if (!initSuccess) {
        display.showSensorError();
        Serial.println("FATAL: Peripherals failed to initialize.");
        while (1) {
            digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
            delay(250);
        }
    }

    Serial.println("System ready. Starting FreeRTOS scheduler...");

    xTaskCreatePinnedToCore(
        taskController,
        "TaskController",
        4096,
        NULL,
        1,
        NULL,
        0
    );
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}

void taskController(void *pvParameters) {
    (void) pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(50); 

    for (;;) {
        if (xSemaphoreTake(i2cMutex, pdMS_TO_TICKS(25)) == pdTRUE) {
            // Update pulse manager to clear MAX30102 FIFO and compute BPM
            pulse.update();
            
            // Run system state machine
            controller.update();
            
            xSemaphoreGive(i2cMutex);
        }
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

void performI2CScan() {
    Serial.println("\nScanning I2C...");
    display.showI2CScanning();

    byte error, address;
    int  nDevices    = 0;
    bool asFound = false, maxFound = false;

    if (xSemaphoreTake(i2cMutex, portMAX_DELAY) == pdTRUE) {
        for (address = 1; address < 127; address++) {
            Wire.beginTransmission(address);
            error = Wire.endTransmission();
            if (error == 0) {
                if (address == 0x49) asFound = true;
                if (address == 0x57) maxFound = true;
                nDevices++;
            }
        }
        xSemaphoreGive(i2cMutex);
    }
    display.showI2CScanResult(nDevices, asFound && maxFound);
    delay(1000);
}