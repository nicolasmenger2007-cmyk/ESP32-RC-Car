#include <Arduino.h>
#include <BluetoothSerial.h>
#include "drive_control.h"

// ESP32 GPIO connections to the TB6612FNG dual motor driver.
struct MotorPins {
    uint8_t in1;
    uint8_t in2;
    uint8_t pwm;
    bool invert;
};

const MotorPins LEFT_MOTOR  = {25, 26, 27, false};
const MotorPins RIGHT_MOTOR = {32, 33, 14, false};
const uint8_t STBY_PIN = 13;
const uint32_t PWM_FREQUENCY = 20000;
const uint8_t PWM_RESOLUTION = 8;

BluetoothSerial remote;
DriveState car;
uint32_t lastControlMs = 0;
bool ready = false;

// Set up a motor output while the motor driver is in standby.
bool setupMotor(const MotorPins &motor) {
    pinMode(motor.in1, OUTPUT);
    pinMode(motor.in2, OUTPUT);
    digitalWrite(motor.in1, LOW);
    digitalWrite(motor.in2, LOW);
    return ledcAttach(motor.pwm, PWM_FREQUENCY, PWM_RESOLUTION);
}

// Signed duty sets the direction; PWM magnitude sets the motor power.
void writeMotor(const MotorPins &motor, int duty) {
    if (motor.invert) duty = -duty;

    if (duty == 0) {
        // TB6612FNG short-brake mode.
        ledcWrite(motor.pwm, 0);
        digitalWrite(motor.in1, HIGH);
        digitalWrite(motor.in2, HIGH);
        return;
    }

    digitalWrite(motor.in1, duty > 0 ? HIGH : LOW);
    digitalWrite(motor.in2, duty > 0 ? LOW : HIGH);
    ledcWrite(motor.pwm, magnitude(duty));
}

void writeOutputs() {
    writeMotor(LEFT_MOTOR, car.left.duty);
    writeMotor(RIGHT_MOTOR, car.right.duty);
}

void readCommands(Stream &source) {
    // Limit each batch so incoming data cannot starve the control loop.
    for (int i = 0; i < 32 && source.available(); ++i) {
        char command = static_cast<char>(source.read());
        if (handleCommand(car, command, millis())) {
            // A stop command bypasses the acceleration/deceleration ramp.
            if (command == 'S' || command == 's') writeOutputs();
        }
    }
}

void setup() {
    pinMode(STBY_PIN, OUTPUT);
    digitalWrite(STBY_PIN, LOW);
    Serial.begin(115200);

    bool leftOK = setupMotor(LEFT_MOTOR);
    bool rightOK = setupMotor(RIGHT_MOTOR);
    if (!leftOK || !rightOK) {
        Serial.println("PWM setup failed; driver disabled.");
        return;
    }

    writeOutputs();
    if (!remote.begin("ESP32-RC-Car")) {
        Serial.println("Bluetooth setup failed; driver disabled.");
        return;
    }

    digitalWrite(STBY_PIN, HIGH);
    ready = true;
    Serial.println("Ready: F B L R Q E + - S H");
}

void loop() {
    if (!ready) {
        delay(20);
        return;
    }

    // Check the watchdog before accepting new input.
    uint32_t now = millis();
    if (checkTimeout(car, now)) writeOutputs();

    readCommands(Serial); // USB serial for bench testing
    readCommands(remote); // Bluetooth commands from a remote device

    now = millis();
    if (checkTimeout(car, now)) writeOutputs();

    // Non-blocking control update at 50 Hz.
    if (now - lastControlMs >= CONTROL_INTERVAL_MS) {
        lastControlMs = now;
        updateDrive(car, now);
        writeOutputs();
    }
}
