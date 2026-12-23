#ifndef DRIVE_CONTROL_H
#define DRIVE_CONTROL_H

#include <stdint.h>

// All motor speeds are signed 8-bit PWM duty values: -255 ... +255.
const int PWM_MAX = 255;
const int SPEED_STEP = 25;
const int ACCEL_STEP = 8;
const int DECEL_STEP = 16;
const uint32_t CONTROL_INTERVAL_MS = 20;
const uint32_t COMMAND_TIMEOUT_MS = 600;
const uint32_t REVERSE_PAUSE_MS = 100;

struct WheelState {
    int duty = 0;
    uint32_t zeroSince = 0;
    bool pauseAtZero = false;
};

struct DriveState {
    int throttle = 0;       // -100 to +100
    int steering = 0;       // -100 = left, +100 = right
    int speedLimit = 150;   // maximum PWM duty
    bool active = false;
    uint32_t lastCommandMs = 0;
    WheelState left;
    WheelState right;
};

struct MotorTargets {
    int left;
    int right;
};

inline int magnitude(int value) {
    return value < 0 ? -value : value;
}

inline int clamp(int value, int minValue, int maxValue) {
    if (value < minValue) return minValue;
    if (value > maxValue) return maxValue;
    return value;
}

// Differential steering: different left/right wheel speeds produce a turn.
// Normalise the pair together to retain the intended steering ratio.
inline MotorTargets mixMotorSpeeds(const DriveState &car) {
    if (!car.active) return {0, 0};

    int left = car.throttle + car.steering;
    int right = car.throttle - car.steering;
    int scale = magnitude(left) > magnitude(right)
                ? magnitude(left) : magnitude(right);
    if (scale < 100) scale = 100;

    return {left * car.speedLimit / scale,
            right * car.speedLimit / scale};
}

inline void brake(DriveState &car, uint32_t now) {
    car.active = false;
    car.throttle = 0;
    car.steering = 0;
    car.left = {0, now, true};
    car.right = {0, now, true};
}

// Returns true only for recognised commands.
inline bool handleCommand(DriveState &car, char command, uint32_t now) {
    if (command >= 'a' && command <= 'z') command -= 'a' - 'A';

    switch (command) {
        case 'F': car.throttle = 100;  car.steering = 0;   break;
        case 'B': car.throttle = -100; car.steering = 0;   break;
        case 'L': car.throttle = 0;    car.steering = -100; break;
        case 'R': car.throttle = 0;    car.steering = 100;  break;
        case 'Q': car.throttle = 100;  car.steering = -60;  break;
        case 'E': car.throttle = 100;  car.steering = 60;   break;
        case '+':
            car.speedLimit = clamp(car.speedLimit + SPEED_STEP, 0, PWM_MAX);
            car.lastCommandMs = now;
            return true;
        case '-':
            car.speedLimit = clamp(car.speedLimit - SPEED_STEP, 0, PWM_MAX);
            car.lastCommandMs = now;
            return true;
        case 'H': // keep-alive; does not restart a stopped car
            car.lastCommandMs = now;
            return true;
        case 'S':
            brake(car, now);
            car.lastCommandMs = now;
            return true;
        default:
            return false;
    }
    car.active = true;
    car.lastCommandMs = now;
    return true;
}

inline bool checkTimeout(DriveState &car, uint32_t now) {
    if (car.active && now - car.lastCommandMs >= COMMAND_TIMEOUT_MS) {
        brake(car, now);
        return true;
    }
    return false;
}

// Change one wheel's PWM gradually, reaching zero before reversing.
inline void rampMotor(WheelState &wheel, int target, uint32_t now) {
    if (wheel.pauseAtZero) {
        if (now - wheel.zeroSince < REVERSE_PAUSE_MS) return;
        wheel.pauseAtZero = false;
    }

    if ((wheel.duty > 0 && target < 0) ||
        (wheel.duty < 0 && target > 0)) {
        target = 0;
    }

    int step = magnitude(target) > magnitude(wheel.duty)
               ? ACCEL_STEP : DECEL_STEP;
    int previous = wheel.duty;
    wheel.duty += clamp(target - wheel.duty, -step, step);

    if (previous != 0 && wheel.duty == 0) {
        wheel.zeroSince = now;
        wheel.pauseAtZero = true;
    }
}

inline void updateDrive(DriveState &car, uint32_t now) {
    MotorTargets target = mixMotorSpeeds(car);
    rampMotor(car.left, target.left, now);
    rampMotor(car.right, target.right, now);
}

#endif
