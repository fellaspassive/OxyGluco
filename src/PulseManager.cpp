#include "PulseManager.h"
#include <Arduino.h>
#include <string.h>

PulseManager::PulseManager() 
    : connected(false), rateSpot(0), lastBeat(0), beatsPerMinute(0.0f), beatAvg(0) {
    memset(rates, 0, sizeof(rates));
}

bool PulseManager::begin(TwoWire& wire) {
    connected = false;
    
    // Attempt device initialization (Default I2C Address: 0x57)
    if (bioSensor.begin(wire, I2C_SPEED_STANDARD)) {
        // Setup options tailored for heart rate reading
        byte ledBrightness = 60; // Options: 0=Off to 255=50mA
        byte sampleAverage = 4;  // Options: 1, 2, 4, 8, 16, 32
        byte ledMode = 2;        // Options: 1 = Red only, 2 = Red + IR
        int sampleRate = 100;    // Options: 50, 100, 200, 400, 800, 1000, 1600, 3200
        int pulseWidth = 411;    // Options: 69, 118, 215, 411
        int adcRange = 4096;     // Options: 2048, 4096, 8192, 16384

        bioSensor.setup(ledBrightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange);
        connected = true;
        Serial.println("MAX30102 pulse sensor initialized successfully!");
        return true;
    }

    Serial.println("MAX30102 initialization failed!");
    return false;
}

bool PulseManager::isConnected() const {
    return connected;
}

PulseManager::PulseData PulseManager::update() {
    PulseData data = {false, 0.0f, 0};
    if (!connected) return data;

    // Read the IR value from FIFO queue
    data.irValue = bioSensor.getIR();

    // Check if a finger is touching the sensor window
    if (data.irValue > FINGER_THRESHOLD) {
        data.fingerPresent = true;

        // Check if a pulse peak happened
        if (checkForBeat(data.irValue) == true) {
            long delta = millis() - lastBeat;
            lastBeat = millis();

            beatsPerMinute = 60.0f / (delta / 1000.0f);

            // Filter out unrealistic noise spikes
            if (beatsPerMinute < 255.0f && beatsPerMinute > 20.0f) {
                rates[rateSpot++] = (uint8_t)beatsPerMinute; // Store this reading
                rateSpot %= RATE_SIZE; // Wrap pointer

                // Take average of readings
                beatAvg = 0;
                for (uint8_t x = 0; x < RATE_SIZE; x++) {
                    beatAvg += rates[x];
                }
                beatAvg /= RATE_SIZE;
            }
        }
        data.heartRateBPM = static_cast<float>(beatAvg);
    } else {
        // Reset calculations if finger is lifted
        data.fingerPresent = false;
        beatsPerMinute = 0.0f;
        beatAvg = 0;
    }

    return data;
}

bool PulseManager::checkFingerPresence() {
    if (!connected) return false;
    return (bioSensor.getIR() > FINGER_THRESHOLD);
}

float PulseManager::getLatestBPM() const {
    if (!connected) return 0.0f;
    return static_cast<float>(beatAvg);
}
