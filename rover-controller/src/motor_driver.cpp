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
    const TrackPins tracks[2] = {
        {PIN_L298N_IN1, PIN_L298N_IN2, 0, 1},
        {PIN_L298N_IN3, PIN_L298N_IN4, 2, 3}
    };

    for (const auto& t : tracks) {
        ledcSetup(t.ch1, MOTOR_PWM_FREQ, MOTOR_PWM_RES);
        ledcAttachPin(t.in1Pin, t.ch1);
        ledcWrite(t.ch1, 0);

        ledcSetup(t.ch2, MOTOR_PWM_FREQ, MOTOR_PWM_RES);
        ledcAttachPin(t.in2Pin, t.ch2);
        ledcWrite(t.ch2, 0);
    }
    stop();
}

void MotorDriver::applyTrack(const TrackPins& track, int dir) {
    if (dir > 0) {
        ledcWrite(track.ch1, MOTOR_CONST_DUTY);
        ledcWrite(track.ch2, 0);
    } else if (dir < 0) {
        ledcWrite(track.ch1, 0);
        ledcWrite(track.ch2, MOTOR_CONST_DUTY);
    } else {
        ledcWrite(track.ch1, 0);
        ledcWrite(track.ch2, 0);
    }
}

void MotorDriver::setTracks(int leftDir, int rightDir) {
    _leftDir = clampDir(leftDir);
    _rightDir = clampDir(rightDir);

    const TrackPins leftTrack{PIN_L298N_IN1, PIN_L298N_IN2, 0, 1};
    const TrackPins rightTrack{PIN_L298N_IN3, PIN_L298N_IN4, 2, 3};

    applyTrack(leftTrack, INVERT_LEFT_MOTOR ? -_leftDir : _leftDir);
    applyTrack(rightTrack, INVERT_RIGHT_MOTOR ? -_rightDir : _rightDir);
}

void MotorDriver::stop() {
    setTracks(0, 0);
}
