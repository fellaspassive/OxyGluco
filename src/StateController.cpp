#include "StateController.h"

StateController::StateController(DisplayManager& disp, SensorManager& sens,
                               GlucoseAlgorithm& alg)
    : display(disp), sensor(sens), algorithm(alg),
      currentState(State::STANDBY),
      displayStartTime(0),
      previousState(State::ERROR)
{
    cachedResult = {};
}

void StateController::update() {
    switch (currentState) {
        case State::STANDBY:         handleStandby();        break;
        case State::FINGER_DETECTED: handleFingerDetected(); break;
        case State::MEASURING:       handleMeasuring();      break;
        case State::DISPLAY_RESULT:  handleDisplayResult();  break;
        case State::ERROR:           handleError();          break;
    }
}

void StateController::handleStandby() {
    if (previousState != State::STANDBY) {
        Serial.println("[STATE] -> STANDBY");
        display.showStandby();
        previousState = State::STANDBY;
    }

    if (sensor.checkFingerPresence()) {
        Serial.println("[STATE] Finger detected! -> FINGER_DETECTED");
        digitalWrite(LED_BUILTIN, HIGH);
        previousState = currentState;
        currentState  = State::FINGER_DETECTED;
        delay(FINGER_DEBOUNCE_MS);
    } else {
        delay(STANDBY_CHECK_INTERVAL);
    }
}

void StateController::handleFingerDetected() {
    if (!sensor.checkFingerPresence()) {
        Serial.println("[STATE] Finger removed before measurement -> STANDBY");
        digitalWrite(LED_BUILTIN, LOW);
        previousState = currentState;
        currentState  = State::STANDBY;
        return;
    }
    Serial.println("[STATE] -> MEASURING");
    previousState = currentState;
    currentState  = State::MEASURING;
}

void StateController::handleMeasuring() {
    constexpr uint8_t MEASUREMENTS_PER_READING = 5;

    algorithm.reset();

    for (uint8_t i = 0; i < MEASUREMENTS_PER_READING; i++) {
        display.showMeasuring(i + 1, MEASUREMENTS_PER_READING);

        // FIX: Take the actual measurement first, THEN check if it's valid
        //      instead of calling checkFingerPresence() which wastes a read
        //      and can zero out good data with a failed validation.
        auto spectralData = sensor.takeMeasurement();

        Serial.printf("[MEAS] Sample %d: R=%.0f S=%.0f T=%.0f U=%.0f V=%.0f W=%.0f total=%.0f\n",
                      i + 1,
                      spectralData.R, spectralData.S, spectralData.T,
                      spectralData.U, spectralData.V, spectralData.W,
                      spectralData.totalIntensity());

        // If total signal drops near zero, finger was removed
        if (spectralData.totalIntensity() < 50.0f) {
            Serial.println("[STATE] Finger removed during measurement -> STANDBY");
            digitalWrite(LED_BUILTIN, LOW);
            previousState = currentState;
            currentState  = State::STANDBY;
            return;
        }

        algorithm.addReading(spectralData);
        delay(200);
    }

    cachedResult = algorithm.calculateResult();

    Serial.printf("[STATE] Measurement done: level=%.1f valid=%s status=%s\n",
                  cachedResult.level,
                  cachedResult.isValid ? "YES" : "NO",
                  cachedResult.status);

    if (!cachedResult.isValid) {
        Serial.println("[STATE] Result invalid -> ERROR");
        previousState = currentState;
        currentState  = State::ERROR;
        return;
    }

    displayStartTime = millis();
    digitalWrite(LED_BUILTIN, LOW);
    Serial.println("[STATE] -> DISPLAY_RESULT");
    previousState = currentState;
    currentState  = State::DISPLAY_RESULT;
}

void StateController::handleDisplayResult() {
    unsigned long elapsed          = millis() - displayStartTime;
    unsigned long totalSeconds     = DISPLAY_DURATION / 1000;
    unsigned long elapsedSeconds   = elapsed / 1000;
    unsigned long remainingSeconds = (elapsedSeconds < totalSeconds)
                                     ? (totalSeconds - elapsedSeconds)
                                     : 0;

    display.showResults(cachedResult.level, cachedResult.trend,
                        cachedResult.status, remainingSeconds);

    if (isTimerExpired(displayStartTime, DISPLAY_DURATION)) {
        Serial.println("[STATE] Display time ended -> STANDBY");
        algorithm.reset();
        previousState = currentState;
        currentState  = State::STANDBY;
        return;
    }

    // Allow re-measurement after cooldown
    if (isTimerExpired(displayStartTime, REMEASURE_COOLDOWN) &&
        sensor.checkFingerPresence()) {
        Serial.println("[STATE] Re-measurement requested -> FINGER_DETECTED");
        previousState = currentState;
        currentState  = State::FINGER_DETECTED;
        delay(FINGER_DEBOUNCE_MS);
        return;
    }

    delay(500);
}

void StateController::handleError() {
    if (previousState != State::ERROR) {
        Serial.println("[STATE] -> ERROR");
        display.showSensorError();
        previousState = State::ERROR;
    }

    // Blink LED
    static unsigned long lastBlink = 0;
    if (millis() - lastBlink > 500) {
        digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
        lastBlink = millis();
    }

    // FIX: Only auto-recover if sensor is connected AND was previously
    //      working — don't immediately bounce back to STANDBY on the
    //      same tick that an invalid result sent us here.
    static unsigned long errorEntryTime = 0;
    if (previousState == State::ERROR) {
        // We're already settled in ERROR state
        if (errorEntryTime == 0) errorEntryTime = millis();

        // Wait at least 2 seconds before attempting recovery
        if (millis() - errorEntryTime > 2000 && sensor.isConnected()) {
            Serial.println("[STATE] Recovering from error -> STANDBY");
            errorEntryTime = 0;
            digitalWrite(LED_BUILTIN, LOW);
            previousState = currentState;
            currentState  = State::STANDBY;
        }
    }

    delay(100);
}

bool StateController::isTimerExpired(unsigned long startTime,
                                     unsigned long duration) const {
    unsigned long currentTime = millis();
    if (currentTime >= startTime) {
        return (currentTime - startTime) >= duration;
    }
    return (ULONG_MAX - startTime + currentTime + 1) >= duration;
}