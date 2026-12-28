#include "motor_driver.h"
#include "config.h"

namespace {
int clampDir(int dir) {
    if (dir > 0) return 1;
    if (dir < 0) return -1;
    return 0;
}
}

void MotorDriver::begin() {
    // ESP32 Arduino core 3.x attaches PWM to the pin itself: ledcAttach(pin, freq, res) and
    // ledcWrite(pin, duty). The old ledcSetup + ledcAttachPin pair was removed in core 3.0,
    // which is why this file stopped compiling on the current espressif32 platform.
    const uint8_t pins[4] = {
        PIN_L298N_IN1, PIN_L298N_IN2, PIN_L298N_IN3, PIN_L298N_IN4
    };

    for (uint8_t pin : pins) {
        ledcAttach(pin, MOTOR_PWM_FREQ, MOTOR_PWM_RES);
        ledcWrite(pin, 0);
    }
    stop();
}

void MotorDriver::applyTrack(const TrackPins& track, int dir) {
    if (dir > 0) {
        ledcWrite(track.in1Pin, MOTOR_CONST_DUTY);
        ledcWrite(track.in2Pin, 0);
    } else if (dir < 0) {
        ledcWrite(track.in1Pin, 0);
        ledcWrite(track.in2Pin, MOTOR_CONST_DUTY);
    } else {
        ledcWrite(track.in1Pin, 0);
        ledcWrite(track.in2Pin, 0);
    }
}

void MotorDriver::setTracks(int leftDir, int rightDir) {
    _leftDir = clampDir(leftDir);
    _rightDir = clampDir(rightDir);

    const TrackPins leftTrack{PIN_L298N_IN1, PIN_L298N_IN2};
    const TrackPins rightTrack{PIN_L298N_IN3, PIN_L298N_IN4};

    applyTrack(leftTrack, INVERT_LEFT_MOTOR ? -_leftDir : _leftDir);
    applyTrack(rightTrack, INVERT_RIGHT_MOTOR ? -_rightDir : _rightDir);
}

void MotorDriver::stop() {
    setTracks(0, 0);
}
