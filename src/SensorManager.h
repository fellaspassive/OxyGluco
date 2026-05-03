#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <AS726X.h>
#include <Wire.h>
#include "GlucoseAlgorithm.h"

class SensorManager {
public:
    struct SensorConfig {
        uint8_t  gain;
        uint16_t integrationTime;
        uint16_t bulbStabilizeMs;
    };

    // Holds the result of a finger detection attempt with diagnostics
    struct FingerCheckResult {
        bool  fingerDetected;
        float totalSignal;
        float nirVisRatio;      // (V+W)/(R+S+T+U) — LOW ratio (~0.07) means finger present in reflectance mode
        float stability;        // max deviation across samples (lower = steadier)
        bool  passedIntensity;
        bool  passedRatio;
        bool  passedStability;
    };

    SensorManager();

    bool begin(TwoWire& wire, const SensorConfig& config);
    bool isConnected() const;

    GlucoseAlgorithm::SpectralData takeMeasurement();

    // Returns detailed diagnostics — use Serial output to tune thresholds
    FingerCheckResult checkFingerDetailed();

    // Simple bool wrapper used by StateController
    bool checkFingerPresence();

    // Resource management
    class BulbGuard {
    public:
        explicit BulbGuard(AS726X& sensor);
        ~BulbGuard();
        BulbGuard(const BulbGuard&) = delete;
        BulbGuard& operator=(const BulbGuard&) = delete;
    private:
        AS726X& sensor;
    };

    // ----------------------------------------------------------------
    // Tunable thresholds — adjust based on your Serial Monitor output
    // ----------------------------------------------------------------
    static constexpr float   FINGER_MIN_SIGNAL      = 500.0f;   // raise if ambient light triggers detection
    static constexpr float   FINGER_MAX_SIGNAL      = 50000.0f; // lower if saturation occurs
    static constexpr float   FINGER_MAX_NIR_RATIO   = 0.25f;    // finger must be BELOW this (your data: ~0.07)
    static constexpr float   FINGER_MAX_STABILITY   = 500.0f;   // raise if real finger keeps failing
    static constexpr uint8_t FINGER_STABILITY_SAMPLES = 3;
    static constexpr uint16_t FINGER_SAMPLE_DELAY_MS  = 30;

private:
    AS726X       sensor;
    SensorConfig config;
    bool         connected;

    static constexpr uint8_t MAX_INIT_ATTEMPTS = 3;

    GlucoseAlgorithm::SpectralData readRaw();
    bool validateReading(const GlucoseAlgorithm::SpectralData& data) const;
};

#endif