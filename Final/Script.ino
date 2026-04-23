#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <Servo.h>
#include <Bluepad32.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();
Servo rightTireServo; 

// PCA9685 Channels
const int STEERING_CH = 0;
const int PAYLOAD_CH = 1;
const int LEFT_TIRE_CH = 2;

// Arduino Pin
const int RIGHT_TIRE_PIN = 2; 

// --- INVERSION SETTINGS ---
bool INVERT_LEFT = false;
bool INVERT_RIGHT = true; 

// --- CALIBRATION ---
#define SERVO_STOP_PWM 315 
#define SERVO_STOP_PIN 90  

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
    Serial.begin(9600);
    
    pwm.begin();
    pwm.setPWMFreq(50);
    
    // Explicitly set min/max pulse for the Pin Servo (500us to 2500us)
    rightTireServo.attach(RIGHT_TIRE_PIN, 500, 2500);
    
    // Initialize Stop
    pwm.setPWM(STEERING_CH, 0, SERVO_STOP_PWM);
    pwm.setPWM(PAYLOAD_CH, 0, SERVO_STOP_PWM);
    pwm.setPWM(LEFT_TIRE_CH, 0, SERVO_STOP_PWM);
    rightTireServo.write(SERVO_STOP_PIN);
    
    BP32.setup(&onConnectedGamepad, &onDisconnectedGamepad);
}

void loop() {
    BP32.update();

    for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
        GamepadPtr gp = myGamepads[i];

        if (gp && gp->isConnected()) {
            
            // --- REAR TIRES (X = Forward, B = Backward) ---
            if (gp->x()) {
                // Forward
                pwm.setPWM(LEFT_TIRE_CH, 0, INVERT_LEFT ? 450 : 150);
                rightTireServo.write(INVERT_RIGHT ? 180 : 0);
                
                static uint32_t lastDbg = 0;
                if(millis() - lastDbg > 1000) { Serial.println("Right Tire: FORWARD"); lastDbg = millis(); }
            } 
            else if (gp->b()) {
                // Backward
                pwm.setPWM(LEFT_TIRE_CH, 0, INVERT_LEFT ? 150 : 450);
                rightTireServo.write(INVERT_RIGHT ? 0 : 180);
                
                static uint32_t lastDbg = 0;
                if(millis() - lastDbg > 1000) { Serial.println("Right Tire: BACKWARD"); lastDbg = millis(); }
            } 
            else {
                pwm.setPWM(LEFT_TIRE_CH, 0, SERVO_STOP_PWM);
                rightTireServo.write(SERVO_STOP_PIN);
            }

            // --- STEERING (Y/A) ---
            if (gp->y()) {
                pwm.setPWM(STEERING_CH, 0, 150 + (30 * 2.5)); // Approx 30 deg
            } else if (gp->a()) {
                pwm.setPWM(STEERING_CH, 0, 150 + (150 * 2.5)); // Approx 150 deg
            } else {
                pwm.setPWM(STEERING_CH, 0, SERVO_STOP_PWM);
            }

            // --- PAYLOAD (L1/R1) ---
            if (gp->l1()) {
                pwm.setPWM(PAYLOAD_CH, 0, 330); // Slow
            } else if (gp->r1()) {
                pwm.setPWM(PAYLOAD_CH, 0, 300); // Slow
            } else {
                pwm.setPWM(PAYLOAD_CH, 0, SERVO_STOP_PWM);
            }
        }
    }
    delay(20);
}
