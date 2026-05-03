#ifndef GLUCOSE_ALGORITHM_H
#define GLUCOSE_ALGORITHM_H

#include <cstdint>

class GlucoseAlgorithm {
public:
    struct SpectralData {
        float R, S, T, U, V, W;
        bool isValid() const;
        float totalIntensity() const;
    };
    
    struct GlucoseResult {
        float level;
        float trend;
        const char* status;
        bool isValid;
    };
    
    GlucoseAlgorithm();
    
    void addReading(const SpectralData& data);
    GlucoseResult calculateResult();
    void reset();
    
    static const char* getStatus(float level);
    
    // Thresholds
    static constexpr float GLUCOSE_LOW = 70.0f;
    static constexpr float GLUCOSE_NORMAL_LOW = 80.0f;
    static constexpr float GLUCOSE_NORMAL_HIGH = 120.0f;
    static constexpr float GLUCOSE_HIGH = 180.0f;
    
private:
    static constexpr uint8_t NUM_SAMPLES = 10;
    static constexpr float GLUCOSE_SCALE = 100.0f;
    static constexpr float GLUCOSE_OFFSET = 0.0f;
    
    // Spectral weights
    static constexpr float WEIGHT_R = 0.05f;
    static constexpr float WEIGHT_S = 0.05f;
    static constexpr float WEIGHT_T = 0.10f;
    static constexpr float WEIGHT_U = 0.20f;
    static constexpr float WEIGHT_V = 0.30f;
    static constexpr float WEIGHT_W = 0.30f;
    
    float readings[NUM_SAMPLES];
    uint8_t readingIndex;
    float currentLevel;
    
    float calculateGlucose(const SpectralData& data) const;
    void updateAverage(float newReading);
};

#endif