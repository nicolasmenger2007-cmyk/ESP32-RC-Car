# ESP32 Bluetooth RC Car

An embedded C++ controller for a two-motor, differential-drive remote-controlled car. The sketch translates Bluetooth serial commands into motor direction and PWM duty cycle through a TB6612FNG dual H-bridge.

This is a reconstructed firmware example based on the project description, not an archive of the original firmware. Pin assignments, motor polarity, driver model and communication method should be checked against the actual car.

## Features

- Forward and reverse driving
- Incremental speed adjustment and smooth acceleration/deceleration
- Left and right pivot turns and gentle forward turns
- Immediate dynamic braking
- A brief pause at zero PWM before reversing a motor
- A 600 ms command watchdog that brakes the car if communication stops

## Hardware

- Original ESP32 with Bluetooth Classic SPP support
- TB6612FNG dual DC motor driver
- Two geared DC motors, one for each side
- Suitable regulated logic power supply and motor power supply

| Driver pin | ESP32 GPIO |
|---|---:|
| AIN1 | 25 |
| AIN2 | 26 |
| PWMA | 27 |
| BIN1 | 32 |
| BIN2 | 33 |
| PWMB | 14 |
| STBY | 13 |

Connect the motor driver's logic supply to 3.3 V, its motor supply to a suitable motor power source, and the grounds together. Connect motor A to the left motor and motor B to the right motor. Check the motor's stall current and supply voltage against driver ratings. Use a hardware pull-down on STBY to keep the bridge disabled during reset. Never power the motors directly from ESP32 GPIOs. With the wheels lifted, verify that positive duty rotates both wheels forward; set the appropriate motor's invert flag if required.

## Build and run

1. Install Arduino IDE and the Espressif ESP32 board package **3.x**.
2. Open `rc_car/rc_car.ino`.
3. Select the original ESP32 board matching your module and upload the sketch.
4. Pair a Bluetooth Classic serial terminal/controller (e.g. on Android or a PC) with `ESP32-RC-Car`. ESP32 variants without Classic SPP are not supported by this sketch.
5. Send the commands below. USB Serial at 115200 baud can also be used for stationary bench testing.

| Command | Action |
|---|---|
| F | Forward |
| B | Reverse |
| L | Pivot left |
| R | Pivot right |
| Q | Forward-left turn |
| E | Forward-right turn |
| + | Increase speed limit by 25 PWM counts |
| - | Decrease speed limit by 25 PWM counts |
| S | Brake immediately |
| H | Keep-alive without changing direction |

The controller should repeatedly send a motion command or H (e.g. every 100 ms) while motion is requested, and send S when the control is released. Without a recognised command for 600 ms, the controller brakes and will not resume on a heartbeat alone.

## Control logic

The controller maps signed throttle and steering values to independent, signed motor duty targets:

```
left  = throttle + steering
right = throttle - steering
```

Both targets are scaled together to keep the duty within the selected speed limit (0–255). At a 50 Hz update rate, the firmware ramps PWM up/down to limit abrupt changes and pauses at zero before reversing. PWM sets motor power; actual vehicle speed is not measured because there are no encoders in this example.

## Testing

The portable control logic can be tested without an ESP32, motor driver or motor.

```sh
g++ -std=c++17 -Wall -Wextra -Werror tests/test_drive.cpp -o test_drive
./test_drive
```

The tests cover forward/reverse, differential steering, acceleration, reversal delay, speed limiting, braking, watchdog timeout and timer wraparound. Hardware integration, Arduino board compilation and measured stopping performance have not been verified for this reconstruction. Test with the wheels clear of the ground before driving.

## References

- [Arduino-ESP32 LEDC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/ledc.html)
- [Arduino-ESP32 Bluetooth API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/bluetooth.html)
- [TB6612FNG datasheet](https://toshiba.semicon-storage.com/info/TB6612FNG_datasheet_en_20141001.pdf?did=10660&prodName=TB6612FNG)
