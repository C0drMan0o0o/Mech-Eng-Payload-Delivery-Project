#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <Bluepad32.h>

// PCA9685 Setup
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

// Servo Channel Definitions on PCA9685
const int STEERING_CH = 0;   // Servo 1
const int ACCESSORY_CH = 1;  // Servo 2
const int LEFT_REAR_CH = 2;  // Servo 3
const int RIGHT_REAR_CH = 3; // Servo 4

// PWM Pulse Width Constants (12-bit: 0 to 4095)
// These may need slight adjustment based on your specific servos
#define SERVOMIN  150 // Minimum pulse length (0 degrees)
#define SERVOMAX  600 // Maximum pulse length (180 degrees)
#define SERVO_MID 375 // Center pulse length (90 degrees)

// Controller State
GamepadPtr myGamepads[BP32_MAX_GAMEPADS];

// Helper to convert degrees (0-180) to PCA9685 pulse width
int degreesToPulse(int degrees) {
    return map(degrees, 0, 180, SERVOMIN, SERVOMAX);
}

void onConnectedGamepad(GamepadPtr gp) {
    for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
        if (myGamepads[i] == nullptr) {
            myGamepads[i] = gp;
            Serial.println("8BitDo Controller Connected!");
            break;
        }
    }
}

void onDisconnectedGamepad(GamepadPtr gp) {
    for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
        if (myGamepads[i] == gp) {
            myGamepads[i] = nullptr;
            Serial.println("8BitDo Controller Disconnected.");
            break;
        }
    }
}

void setup() {
    Serial.begin(115200);

    // Initialize PCA9685
    pwm.begin();
    pwm.setPWMFreq(50); // Standard servo frequency is 50Hz

    // Initialize positions
    pwm.setPWM(STEERING_CH, 0, SERVO_MID);
    pwm.setPWM(ACCESSORY_CH, 0, SERVO_MID);
    pwm.setPWM(LEFT_REAR_CH, 0, SERVO_MID);  // Stop (90 deg for continuous)
    pwm.setPWM(RIGHT_REAR_CH, 0, SERVO_MID); // Stop

    // Initialize Bluepad32
    BP32.setup(&onConnectedGamepad, &onDisconnectedGamepad);
}

void loop() {
    BP32.update();

    for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
        GamepadPtr gp = myGamepads[i];

        if (gp && gp->isConnected()) {
            // --- SERVO 1: Steering (D-Pad Left/Right) ---
            if (gp->dpad() & 0x04) { // Left
                pwm.setPWM(STEERING_CH, 0, degreesToPulse(45));
            } else if (gp->dpad() & 0x08) { // Right
                pwm.setPWM(STEERING_CH, 0, degreesToPulse(135));
            } else {
                pwm.setPWM(STEERING_CH, 0, SERVO_MID);
            }

            // --- SERVO 2: Accessory (Button A for Right, Button B for Left) ---
            if (gp->a()) {
                pwm.setPWM(ACCESSORY_CH, 0, degreesToPulse(150)); // Right 60
            } else if (gp->b()) {
                pwm.setPWM(ACCESSORY_CH, 0, degreesToPulse(30));  // Left 60
            } else {
                pwm.setPWM(ACCESSORY_CH, 0, SERVO_MID);           // Center
            }

            // --- SERVO 3 & 4: Rear Tires (Button X for Forward, Button Y for Backward) ---
            if (gp->x()) {
                pwm.setPWM(LEFT_REAR_CH, 0, SERVOMAX);  // Full Forward
                pwm.setPWM(RIGHT_REAR_CH, 0, SERVOMAX);
            } else if (gp->y()) {
                pwm.setPWM(LEFT_REAR_CH, 0, SERVOMIN);  // Full Backward
                pwm.setPWM(RIGHT_REAR_CH, 0, SERVOMIN);
            } else {
                pwm.setPWM(LEFT_REAR_CH, 0, SERVO_MID); // Stop
                pwm.setPWM(RIGHT_REAR_CH, 0, SERVO_MID);
            }
        }
    }
    
    delay(20);
}
