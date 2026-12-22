#pragma once

#include <Arduino.h>

/**
 * @brief 4-wire power-capped tank-drive controller for an L298N dual H-bridge.
 *        Keep ENA and ENB jumpers installed on the L298N.
 */
class MotorDriver {
public:
    void begin();

    /**
     * @brief Set track directions: -1 (reverse), 0 (stop), 1 (forward).
     */
    void setTracks(int leftDir, int rightDir);

    void stop();

    int leftDir() const { return _leftDir; }
    int rightDir() const { return _rightDir; }

private:
    struct TrackPins {
        uint8_t in1Pin;
        uint8_t in2Pin;
        uint8_t ch1;
        uint8_t ch2;
    };

    void applyTrack(const TrackPins& track, int dir);

    int _leftDir = 0;
    int _rightDir = 0;
};
