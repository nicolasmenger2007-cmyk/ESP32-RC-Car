#include <cassert>
#include <iostream>
#include "../rc_car/drive_control.h"

int main() {
    DriveState car;
    assert(mixMotorSpeeds(car).left == 0);
    assert(mixMotorSpeeds(car).right == 0);

    assert(handleCommand(car, 'F', 0));
    assert(mixMotorSpeeds(car).left == 150);
    assert(mixMotorSpeeds(car).right == 150);
    updateDrive(car, 20);
    assert(car.left.duty == 8 && car.right.duty == 8);

    for (uint32_t t = 40; t <= 400; t += 20) updateDrive(car, t);
    assert(car.left.duty == 150 && car.right.duty == 150);

    assert(handleCommand(car, 'B', 400));
    for (uint32_t t = 420; t <= 600; t += 20) {
        updateDrive(car, t);
        assert(car.left.duty >= 0 && car.right.duty >= 0);
    }
    assert(car.left.duty == 0 && car.right.duty == 0);
    updateDrive(car, 680);
    assert(car.left.duty == 0);
    updateDrive(car, 700);
    assert(car.left.duty == -8 && car.right.duty == -8);

    assert(handleCommand(car, 'L', 700));
    MotorTargets left = mixMotorSpeeds(car);
    assert(left.left == -150 && left.right == 150);

    assert(handleCommand(car, 'R', 720));
    MotorTargets right = mixMotorSpeeds(car);
    assert(right.left == 150 && right.right == -150);

    assert(handleCommand(car, 'Q', 740));
    MotorTargets turn = mixMotorSpeeds(car);
    assert(turn.left == 37 && turn.right == 150);

    assert(handleCommand(car, 'E', 760));
    turn = mixMotorSpeeds(car);
    assert(turn.left == 150 && turn.right == 37);

    for (int i = 0; i < 20; ++i) handleCommand(car, '+', 760);
    assert(car.speedLimit == 255);
    for (int i = 0; i < 20; ++i) handleCommand(car, '-', 760);
    assert(car.speedLimit == 0);

    assert(handleCommand(car, 'S', 800));
    assert(!car.active && car.left.duty == 0 && car.right.duty == 0);
    assert(handleCommand(car, 'H', 900));
    assert(!car.active);
    assert(handleCommand(car, 'F', 1000));
    assert(!handleCommand(car, '?', 1400));
    assert(!checkTimeout(car, 1599));
    assert(checkTimeout(car, 1600));
    assert(!car.active);
    assert(handleCommand(car, 'f', 1700));
    assert(handleCommand(car, 'H', 2000));
    assert(!checkTimeout(car, 2300));
    assert(checkTimeout(car, 2600));

    DriveState wrap;
    handleCommand(wrap, 'F', UINT32_MAX - 100);
    assert(!checkTimeout(wrap, 498));
    assert(checkTimeout(wrap, 499));

    std::cout << "All drive-control tests passed.\n";
}
