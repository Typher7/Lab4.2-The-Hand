#include <Servo.h>

Servo thumbServo;
Servo indexServo;
Servo middleServo;
Servo ringServo;
Servo pinkyServo;

float thumbAngle  = 90;
float indexAngle  = 90;
float middleAngle = 90;
float ringAngle   = 90;
float pinkyAngle  = 90;

// Joystick pins
const int vrx = A0;
const int vry = A1;
const int SW  = 12;

// Finger selection (0–4)
int currentFinger = 0;

// Button debounce
bool lastButtonState         = HIGH;
unsigned long lastDebounceTime = 0;
const int debounceDelay      = 200;

// Mode flag
bool joystickActive = true;

// Timing
unsigned long lastLoopTime = 0;
const int loopInterval     = 20;

void setup() {
    Serial.begin(115200);

    thumbServo.attach(3);
    indexServo.attach(5);
    middleServo.attach(6);
    ringServo.attach(9);
    pinkyServo.attach(10);

    pinMode(SW, INPUT_PULLUP);

    updateServos();

    Serial.println("READY");
    Serial.println("X = position, Y = speed");
}

void loop() {
    handleSerial();

    if (millis() - lastLoopTime >= loopInterval) {
        lastLoopTime = millis();

        if (joystickActive) {
            handleJoystick();
        }
    }
}

// ---------------- JOYSTICK ----------------
void handleJoystick() {
    int buttonState = digitalRead(SW);

    // Button press to switch finger
    if (buttonState == LOW && lastButtonState == HIGH &&
        millis() - lastDebounceTime > debounceDelay) {

        currentFinger = (currentFinger + 1) % 5;

        Serial.print("Selected finger: ");
        Serial.println(currentFinger);

        lastDebounceTime = millis();
    }

    lastButtonState = buttonState;

    // Read joystick
    int xVal = analogRead(vrx);
    int yVal = analogRead(vry);

    int targetAngle = map(xVal, 0, 1023, 0, 180);

    // Deadzone on Y axis to prevent creep at rest
    const float deadzone = 50.0;
    float speed = 0;
    int centeredY = yVal - 512;

    if (abs(centeredY) > deadzone) {
        speed = abs(centeredY) / 512.0 * 10.0; // 0.0 → 10.0
    }

    // Move selected finger toward target
    float prevAngle;

    switch (currentFinger) {
        case 0: thumbAngle  = moveSmooth(thumbAngle,  targetAngle, speed); break;
        case 1: indexAngle  = moveSmooth(indexAngle,  targetAngle, speed); break;
        case 2: middleAngle = moveSmooth(middleAngle, targetAngle, speed); break;
        case 3: ringAngle   = moveSmooth(ringAngle,   targetAngle, speed); break;
        case 4: pinkyAngle  = moveSmooth(pinkyAngle,  targetAngle, speed); break;
    }

    updateServos();
    reportAngles();
}

// ---------------- SMOOTH MOVEMENT ----------------
float moveSmooth(float current, float target, float speed) {
    if (speed == 0) return current;
    if (abs(target - current) < speed) return target;
    return current + (current < target ? speed : -speed);
}

// ---------------- UPDATE SERVOS ----------------
void updateServos() {
    thumbServo.write((int)thumbAngle);
    indexServo.write((int)indexAngle);
    middleServo.write((int)middleAngle);
    ringServo.write((int)ringAngle);
    pinkyServo.write((int)pinkyAngle);
}

// ---------------- REPORT ANGLES ----------------
void reportAngles() {
    Serial.print("T:");   Serial.print((int)thumbAngle);
    Serial.print(",I:");  Serial.print((int)indexAngle);
    Serial.print(",M:");  Serial.print((int)middleAngle);
    Serial.print(",R:");  Serial.print((int)ringAngle);
    Serial.print(",P:");  Serial.println((int)pinkyAngle);
}

// ---------------- SERIAL CONTROL ----------------
void handleSerial() {
    if (Serial.available()) {
        String line = Serial.readStringUntil('\n');
        line.trim();

        if (line == "RESET") {
            thumbAngle = indexAngle = middleAngle = ringAngle = pinkyAngle = 90;
            joystickActive = true;
            updateServos();
            Serial.println("RESET OK");
            return;
        }

        if (line.length() > 0) {
            parseAndMove(line);
        }
    }
}

void parseAndMove(String data) {
    int t, i, m, r, p;

    int matched = sscanf(
        data.c_str(),
        "T:%d,I:%d,M:%d,R:%d,P:%d",
        &t, &i, &m, &r, &p
    );

    if (matched == 5) {
        thumbAngle  = constrain(t, 0, 180);
        indexAngle  = constrain(i, 0, 180);
        middleAngle = constrain(m, 0, 180);
        ringAngle   = constrain(r, 0, 180);
        pinkyAngle  = constrain(p, 0, 180);

        joystickActive = false; // serial takes priority

        updateServos();
        reportAngles();

        Serial.print("OK ");
        Serial.println(data);
    } else {
        Serial.print("BAD DATA: ");
        Serial.println(data);
    }
}