#include "GlucoseAlgorithm.h"
#include <Arduino.h>
#include <cmath>

bool GlucoseAlgorithm::SpectralData::isValid() const {
    // Check for NaN, Inf, negative values, and reasonable ranges
    if (std::isnan(R) || std::isnan(S) || std::isnan(T) ||
        std::isnan(U) || std::isnan(V) || std::isnan(W)) {
        return false;
    }
    
    if (std::isinf(R) || std::isinf(S) || std::isinf(T) ||
        std::isinf(U) || std::isinf(V) || std::isinf(W)) {
        return false;
    }
    
    // All values should be non-negative
    if (R < 0 || S < 0 || T < 0 || U < 0 || V < 0 || W < 0) {
        return false;
    }
    
    // Check for reasonable maximum (sensor saturation)
    constexpr float MAX_REASONABLE = 10000.0f;
    if (totalIntensity() > MAX_REASONABLE) {
        return false;
    }
    
    return true;
}

float GlucoseAlgorithm::SpectralData::totalIntensity() const {
    return R + S + T + U + V + W;
}

GlucoseAlgorithm::GlucoseAlgorithm() 
    : readingIndex(0), currentLevel(0.0f) {
    reset();
}

void GlucoseAlgorithm::reset() {
    for (uint8_t i = 0; i < NUM_SAMPLES; i++) {
        readings[i] = 0.0f;
    }
    readingIndex = 0;
    currentLevel = 0.0f;
}

float GlucoseAlgorithm::calculateGlucose(const SpectralData& data) const {
    if (!data.isValid()) {
        return -1.0f; // Invalid reading indicator
    }
    
    float totalIntensity = data.totalIntensity();
    if (totalIntensity < 1.0f) {
        return 0.0f;
    }
    
    // NIR region typically correlates with glucose
    float nirSignal = (WEIGHT_V * data.V + WEIGHT_W * data.W);
    
    // Visible region as reference
    float visSignal = (WEIGHT_R * data.R + WEIGHT_S * data.S + 
                      WEIGHT_T * data.T + WEIGHT_U * data.U);
    
    // Avoid division by near-zero
    if (visSignal < 0.001f) {
        return 0.0f;
    }
    
    float glucoseIndex = nirSignal / visSignal;
    float glucose = (glucoseIndex * GLUCOSE_SCALE) + GLUCOSE_OFFSET;
    
    // Clamp to reasonable physiological range
    constexpr float MIN_GLUCOSE = 20.0f;
    constexpr float MAX_GLUCOSE = 600.0f;
    
    if (glucose < MIN_GLUCOSE) return MIN_GLUCOSE;
    if (glucose > MAX_GLUCOSE) return MAX_GLUCOSE;
    
    return glucose;
}

void GlucoseAlgorithm::addReading(const SpectralData& data) {
    if (!data.isValid()) {
        return; // Silently ignore invalid data
    }
    
    float rawGlucose = calculateGlucose(data);
    if (rawGlucose < 0) {
        return; // Invalid calculation
    }
    
    updateAverage(rawGlucose);
    Serial.printf("New reading: %.1f mg/dL\n", rawGlucose);
}

void GlucoseAlgorithm::updateAverage(float newReading) {
    readings[readingIndex] = newReading;
    readingIndex = (readingIndex + 1) % NUM_SAMPLES;
    
    float sum = 0.0f;
    uint8_t validSamples = 0;
    
    for (uint8_t i = 0; i < NUM_SAMPLES; i++) {
        if (readings[i] > 0.0f) {
            sum += readings[i];
            validSamples++;
        }
    }
    
    if (validSamples > 0) {
        currentLevel = sum / validSamples;
    }
}

GlucoseAlgorithm::GlucoseResult GlucoseAlgorithm::calculateResult() {
    GlucoseResult result;
    result.level = currentLevel;
    result.trend = 0.0f; // Would need previous value tracking
    result.status = getStatus(currentLevel);
    result.isValid = (currentLevel > 0.0f);
    return result;
}

const char* GlucoseAlgorithm::getStatus(float level) {
    if (level <= 0) return "ERR";
    if (level < GLUCOSE_LOW) return "LO!";
    if (level < GLUCOSE_NORMAL_LOW) return "LO";
    if (level <= GLUCOSE_NORMAL_HIGH) return "OK";
    if (level <= GLUCOSE_HIGH) return "HI";
    return "HI!";
}