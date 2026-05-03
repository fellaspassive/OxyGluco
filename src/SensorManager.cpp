#include "SensorManager.h"
#include <Arduino.h>

SensorManager::SensorManager()
    : connected(false) {
    config.gain            = 3;
    config.integrationTime = 100;
    config.bulbStabilizeMs = 50;
}

bool SensorManager::begin(TwoWire& wire, const SensorConfig& cfg) {
    config    = cfg;
    connected = false;

    for (uint8_t attempt = 0; attempt < MAX_INIT_ATTEMPTS; attempt++) {
        Serial.printf("Init AS7263 attempt %d/%d\n", attempt + 1, MAX_INIT_ATTEMPTS);

        if (sensor.begin(wire)) {
            sensor.disableBulb();
            sensor.setGain(config.gain);
            sensor.setIntegrationTime(config.integrationTime);

            // Verify with a test read
            sensor.takeMeasurements();
            if (sensor.getR() >= 0) {
                connected = true;
                Serial.println("AS7263 initialized successfully!");
                return true;
            }
        }
        delay(500);
    }

    Serial.println("AS7263 initialization failed!");
    return false;
}

bool SensorManager::isConnected() const {
    return connected;
}

// Internal: raw read with bulb on, no validation
GlucoseAlgorithm::SpectralData SensorManager::readRaw() {
    GlucoseAlgorithm::SpectralData data = {0};
    BulbGuard bulbOn(sensor);
    delay(config.bulbStabilizeMs);
    sensor.takeMeasurements();
    data.R = sensor.getR();
    data.S = sensor.getS();
    data.T = sensor.getT();
    data.U = sensor.getU();
    data.V = sensor.getV();
    data.W = sensor.getW();
    return data;
}

GlucoseAlgorithm::SpectralData SensorManager::takeMeasurement() {
    GlucoseAlgorithm::SpectralData data = {0};
    if (!connected) return data;

    data = readRaw();

    if (!validateReading(data)) {
        Serial.println("Warning: Measurement validation failed!");
        data = {0};
    }

    return data;
}

// -----------------------------------------------------------------------
// Finger detection — three independent checks:
//
//  1. INTENSITY   — total signal must be in [FINGER_MIN_SIGNAL, FINGER_MAX_SIGNAL]
//                   Rejects ambient light (too low) and no-contact saturation (too high)
//
//  2. NIR/VIS RATIO — a finger absorbs visible wavelengths much more than NIR.
//                   So (V+W) / (R+S+T+U) should be clearly above ambient levels.
//                   Ambient light tends to be spectrally flat → ratio ≈ 0.5
//                   In reflectance, finger absorbs NIR → ratio is LOW (≤ FINGER_MAX_NIR_RATIO)
//
//  3. STABILITY   — take FINGER_STABILITY_SAMPLES reads and check the
//                   max total-signal deviation is below FINGER_MAX_STABILITY.
//                   Ambient noise fluctuates; a pressed finger is steady.
//
// Watch the Serial output and use these to tune your thresholds:
//   [FINGER] Total=XXXX  NIR/Vis=X.XX  Stability=XXX
//   [FINGER] Pass: intensity=Y ratio=Y stability=Y  → detected=Y
// -----------------------------------------------------------------------
SensorManager::FingerCheckResult SensorManager::checkFingerDetailed() {
    FingerCheckResult result = {};

    if (!connected) {
        Serial.println("[FINGER] Sensor not connected");
        return result;
    }

    // --- Stability check: collect N samples ---
    float totals[FINGER_STABILITY_SAMPLES];
    GlucoseAlgorithm::SpectralData samples[FINGER_STABILITY_SAMPLES];

    for (uint8_t i = 0; i < FINGER_STABILITY_SAMPLES; i++) {
        samples[i] = readRaw();
        totals[i]  = samples[i].totalIntensity();
        if (i < FINGER_STABILITY_SAMPLES - 1) {
            delay(FINGER_SAMPLE_DELAY_MS);
        }
    }

    // Use the middle sample as the representative read
    uint8_t mid = FINGER_STABILITY_SAMPLES / 2;
    GlucoseAlgorithm::SpectralData& d = samples[mid];

    float minTotal = totals[0], maxTotal = totals[0];
    for (uint8_t i = 1; i < FINGER_STABILITY_SAMPLES; i++) {
        if (totals[i] < minTotal) minTotal = totals[i];
        if (totals[i] > maxTotal) maxTotal = totals[i];
    }

    result.totalSignal = d.totalIntensity();
    result.stability   = maxTotal - minTotal;

    // --- NIR / Visible ratio ---
    float nirSignal = d.V + d.W;
    float visSignal = d.R + d.S + d.T + d.U;
    result.nirVisRatio = (visSignal > 0.1f) ? (nirSignal / visSignal) : 0.0f;

    // --- Apply thresholds ---
    result.passedIntensity  = (result.totalSignal >= FINGER_MIN_SIGNAL &&
                               result.totalSignal <= FINGER_MAX_SIGNAL);
    result.passedRatio      = (result.nirVisRatio <= FINGER_MAX_NIR_RATIO);
    result.passedStability  = (result.stability   <= FINGER_MAX_STABILITY);
    result.fingerDetected   = result.passedIntensity &&
                              result.passedRatio     &&
                              result.passedStability;

    // --- Serial diagnostics (tune your thresholds from this output) ---
    Serial.printf("[FINGER] R=%.0f S=%.0f T=%.0f U=%.0f V=%.0f W=%.0f\n",
                  d.R, d.S, d.T, d.U, d.V, d.W);
    Serial.printf("[FINGER] Total=%.1f  NIR/Vis=%.2f  Stability=%.1f\n",
                  result.totalSignal, result.nirVisRatio, result.stability);
    Serial.printf("[FINGER] Pass: intensity=%s(min=%.0f,max=%.0f)  ratio=%s(max=%.2f)  stability=%s(max=%.0f)  => %s\n",
                  result.passedIntensity  ? "Y" : "N", FINGER_MIN_SIGNAL, FINGER_MAX_SIGNAL,
                  result.passedRatio      ? "Y" : "N", FINGER_MAX_NIR_RATIO,
                  result.passedStability  ? "Y" : "N", FINGER_MAX_STABILITY,
                  result.fingerDetected   ? "FINGER DETECTED" : "no finger");

    return result;
}

bool SensorManager::checkFingerPresence() {
    return checkFingerDetailed().fingerDetected;
}

bool SensorManager::validateReading(const GlucoseAlgorithm::SpectralData& data) const {
    if (!data.isValid()) return false;

    constexpr float SATURATION_THRESHOLD = 65000.0f;
    if (data.R > SATURATION_THRESHOLD || data.S > SATURATION_THRESHOLD ||
        data.T > SATURATION_THRESHOLD || data.U > SATURATION_THRESHOLD ||
        data.V > SATURATION_THRESHOLD || data.W > SATURATION_THRESHOLD) {
        return false;
    }

    float total = data.totalIntensity();
    if (total > 0) {
        float rRatio = data.R / total;
        float wRatio = data.W / total;
        if (rRatio > 0.9f || wRatio > 0.9f) return false;
    }

    return true;
}

// BulbGuard
SensorManager::BulbGuard::BulbGuard(AS726X& s) : sensor(s) {
    sensor.enableBulb();
}

SensorManager::BulbGuard::~BulbGuard() {
    sensor.disableBulb();
}