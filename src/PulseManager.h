#ifndef PULSE_MANAGER_H
#define PULSE_MANAGER_H

#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h" // Standard SparkFun algorithm utility

class PulseManager {
public:
    struct PulseData {
        bool fingerPresent;
        float heartRateBPM;
        long irValue;
    };

    PulseManager();

    // Hardware setup using the shared I2C Wire instance
    bool begin(TwoWire& wire);
    bool isConnected() const;

    // Non-blocking processing function to update buffers
    // Should be called periodically inside your task loop
    PulseData update();

    // Direct access helper
    bool checkFingerPresence();
    float getLatestBPM() const;

private:
    MAX30105 bioSensor;
    bool     connected;

    // Heart Rate calculation state variables
    static constexpr uint8_t RATE_SIZE = 4; // Buffer for moving average
    uint8_t rates[RATE_SIZE]; 
    uint8_t rateSpot;
    long    lastBeat; // Tracks timing between beats
    float   beatsPerMinute;
    int     beatAvg;

    // Configuration values
    static constexpr long FINGER_THRESHOLD = 50000; // IR threshold to verify a finger is resting on the sensor
};

#endif
