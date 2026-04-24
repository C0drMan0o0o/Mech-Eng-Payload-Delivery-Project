#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <Bluepad32.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

// PCA9685 Channels
const int STEERING_CH = 0;
const int PAYLOAD_CH = 1;
const int LEFT_TIRE_CH = 2;
const int RIGHT_TIRE_CH = 3; // Moved from Arduino Pin to PCA Channel 3

// --- CALIBRATION ---
#define SERVO_STOP_PWM 307 // Center/Stop (Approx 1.5ms)
#define SERVO_FWD_PWM  150 // Full speed one direction
#define SERVO_REV_PWM  450 // Full speed other direction

// --- INVERSION SETTINGS ---
// If wheels spin in opposite directions, toggle these values (true/false)
bool INVERT_LEFT = false;
bool INVERT_RIGHT = true; // Typically true if mounted mirrored to the left wheel

GamepadPtr myGamepads[BP32_MAX_GAMEPADS];

void onConnectedGamepad(GamepadPtr gp) {
    for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
        if (myGamepads[i] == nullptr) {
            myGamepads[i] = gp;
            Serial.println("CONNECTED!");
            break;
        }
    }
}

void onDisconnectedGamepad(GamepadPtr gp) {
    for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
        if (myGamepads[i] == gp) {
            myGamepads[i] = nullptr;
            Serial.println("DISCONNECTED!");
            break;
        }
    }
}

void setup() {
    Serial.begin(115200);
    
    pwm.begin();
    pwm.setPWMFreq(50);
    
    // Initialize all servos to Stop/Center position
    pwm.setPWM(STEERING_CH, 0, SERVO_STOP_PWM);
    pwm.setPWM(PAYLOAD_CH, 0, SERVO_STOP_PWM);
    pwm.setPWM(LEFT_TIRE_CH, 0, SERVO_STOP_PWM);
    pwm.setPWM(RIGHT_TIRE_CH, 0, SERVO_STOP_PWM);
    
    BP32.setup(&onConnectedGamepad, &onDisconnectedGamepad);
}

void loop() {
    BP32.update();

    for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
        GamepadPtr gp = myGamepads[i];

        if (gp && gp->isConnected()) {
            
            // --- DRIVE SYSTEM (X = Forward, B = Backward) ---
            if (gp->x()) {
                // Forward
                pwm.setPWM(LEFT_TIRE_CH, 0, INVERT_LEFT ? SERVO_REV_PWM : SERVO_FWD_PWM);
                pwm.setPWM(RIGHT_TIRE_CH, 0, INVERT_RIGHT ? SERVO_REV_PWM : SERVO_FWD_PWM);
            } 
            else if (gp->b()) {
                // Backward
                pwm.setPWM(LEFT_TIRE_CH, 0, INVERT_LEFT ? SERVO_FWD_PWM : SERVO_REV_PWM);
                pwm.setPWM(RIGHT_TIRE_CH, 0, INVERT_RIGHT ? SERVO_FWD_PWM : SERVO_REV_PWM);
            } 
            else {
                // Stop
                pwm.setPWM(LEFT_TIRE_CH, 0, SERVO_STOP_PWM);
                pwm.setPWM(RIGHT_TIRE_CH, 0, SERVO_STOP_PWM);
            }

            // --- STEERING (Y = Left, A = Right) ---
            if (gp->y()) {
                pwm.setPWM(STEERING_CH, 0, 200); // Turn Left
            } else if (gp->a()) {
                pwm.setPWM(STEERING_CH, 0, 400); // Turn Right
            } else {
                pwm.setPWM(STEERING_CH, 0, SERVO_STOP_PWM); // Center
            }

            // --- PAYLOAD (L1/R1) ---
            if (gp->l1()) {
                pwm.setPWM(PAYLOAD_CH, 0, 330); // Rotate one way
            } else if (gp->r1()) {
                pwm.setPWM(PAYLOAD_CH, 0, 280); // Rotate other way
            } else {
                pwm.setPWM(PAYLOAD_CH, 0, SERVO_STOP_PWM);
            }
        }
    }
    delay(20);
}
