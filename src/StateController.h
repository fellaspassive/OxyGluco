#ifndef STATE_CONTROLLER_H
#define STATE_CONTROLLER_H

#include "DisplayManager.h"
#include "SensorManager.h"
#include "PulseManager.h"
#include "GlucoseAlgorithm.h"

class StateController {
public:
    enum class State {
        STANDBY,
        FINGER_DETECTED,
        MEASURING,
        DISPLAY_RESULT,
        ERROR
    };

    StateController(DisplayManager& display, SensorManager& sensor,
                   GlucoseAlgorithm& algorithm, PulseManager& pulse);

    void  update();
    State getCurrentState() const { return currentState; }

private:
    DisplayManager&   display;
    SensorManager&    sensor;
    GlucoseAlgorithm& algorithm;
    PulseManager&     pulse;
    State             currentState;

    unsigned long displayStartTime;
    static constexpr unsigned long DISPLAY_DURATION       = 10000; 
    static constexpr unsigned long STANDBY_CHECK_INTERVAL = 1000;
    static constexpr unsigned long FINGER_DEBOUNCE_MS     = 500;
    static constexpr unsigned long REMEASURE_COOLDOWN     = 2000;

    GlucoseAlgorithm::GlucoseResult cachedResult;
    float cachedHeartRate;
    State previousState;

    void handleStandby();
    void handleFingerDetected();
    void handleMeasuring();
    void handleDisplayResult();
    void handleError();

    bool isTimerExpired(unsigned long startTime, unsigned long duration) const;
};

#endif