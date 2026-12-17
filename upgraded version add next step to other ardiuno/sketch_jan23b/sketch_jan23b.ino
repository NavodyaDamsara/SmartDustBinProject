#include <Servo.h>

// ---------- PIN DEFINITIONS ----------
#define TRIG1 2
#define ECHO1 3
#define TRIG2 4
#define ECHO2 5
#define TRIG3 6
#define ECHO3 7

#define SERVO1_PIN 9
#define SERVO2_PIN 10
#define STATUS_PIN 13      // Servo1 indicator
#define RED_LED_PIN 8
#define GREEN_LED_PIN 11
#define USER_SIGNAL_PIN 12

#define RANGE1_CM 70
#define RANGE2_CM 25

// ---------- OBJECTS ----------
Servo servo1;
Servo servo2;

// ---------- STATE VARIABLES ----------
bool servo1Open = false;
bool servo2Open = false;

bool redLatched = false;
bool waitingForUser = false;

unsigned long detectStartTime = 0;
unsigned long objectGoneTime = 0;
unsigned long servo2OpenTime = 0;
unsigned long userSignalTime = 0;

// ---------- FUNCTION: Read distance ----------
long readDistance(int trig, int echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);

  long duration = pulseIn(echo, HIGH, 30000);
  if (duration == 0) return -1;
  return duration * 0.034 / 2;
}

// ---------- SERVO 1 ----------
void openServo1() {
  servo1.write(180);
  digitalWrite(STATUS_PIN, HIGH);
  servo1Open = true;
}

void closeServo1() {
  servo1.write(0);
  digitalWrite(STATUS_PIN, LOW);
  servo1Open = false;
}

// ---------- SERVO 2 ----------
void openServo2() {
  servo2.write(90);
  servo2Open = true;
  servo2OpenTime = millis();
}

void closeServo2() {
  servo2.write(0);
  servo2Open = false;
  servo2OpenTime = 0;
}

// ---------- SERVO 1 LOGIC ----------
void handleServo1(bool detected) {

  if (!servo1Open && detected) {
    if (detectStartTime == 0) detectStartTime = millis();
    if (millis() - detectStartTime >= 2000) {
      openServo1();
      detectStartTime = 0;
    }
  }

  if (!detected && !servo1Open) detectStartTime = 0;

  if (servo1Open) {
    if (detected) {
      objectGoneTime = 0;
    } else {
      if (objectGoneTime == 0) objectGoneTime = millis();
      if (millis() - objectGoneTime >= 3000) {
        closeServo1();
        objectGoneTime = 0;
      }
    }
  }
}

// ---------- SERVO 2 LOGIC ----------
void handleServo2(long d3) {

  if (!servo1Open) {
    if (d3 > 0 && d3 <= RANGE2_CM) {
      if (!servo2Open) openServo2();
    }
  }

  if (servo1Open && servo2Open) {
    closeServo2();
  }
}

// ---------- RED / GREEN LED + USER LOGIC ----------
void handleRedGreenLogic(long d3) {

  // RED latch when servo2 open & sensor3 <=25cm
  if (servo2Open && d3 > 0 && d3 <= RANGE2_CM) {
    redLatched = true;
    waitingForUser = true;
  }

  // Keep RED ON while sensor3 <=25cm
  if (redLatched && d3 > 0 && d3 <= RANGE2_CM) {
    digitalWrite(RED_LED_PIN, HIGH);
  }

  // USER SIGNAL
  if (waitingForUser && digitalRead(USER_SIGNAL_PIN) == HIGH) {
    userSignalTime = millis();
    waitingForUser = false;

    digitalWrite(GREEN_LED_PIN, HIGH);
    digitalWrite(RED_LED_PIN, LOW);

    closeServo2();
    redLatched = false;
  }

  // GREEN valid for 4 seconds
  if (userSignalTime > 0 && millis() - userSignalTime >= 4000) {
    digitalWrite(GREEN_LED_PIN, LOW);
    userSignalTime = 0;
  }

  // RESET when object removed
  if (d3 > RANGE2_CM || d3 <= 0) {
    digitalWrite(RED_LED_PIN, LOW);
    redLatched = false;
    waitingForUser = false;
  }
}

// ---------- SETUP ----------
void setup() {
  pinMode(TRIG1, OUTPUT);
  pinMode(ECHO1, INPUT);
  pinMode(TRIG2, OUTPUT);
  pinMode(ECHO2, INPUT);
  pinMode(TRIG3, OUTPUT);
  pinMode(ECHO3, INPUT);

  pinMode(STATUS_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(USER_SIGNAL_PIN, INPUT_PULLUP);

  servo1.attach(SERVO1_PIN);
  servo2.attach(SERVO2_PIN);

  closeServo1();
  closeServo2();

  Serial.begin(9600);
}

// ---------- LOOP ----------
void loop() {
  long d1 = readDistance(TRIG1, ECHO1);
  delay(40);
  long d2 = readDistance(TRIG2, ECHO2);
  delay(40);
  long d3 = readDistance(TRIG3, ECHO3);

  bool detected12 = (d1 > 0 && d1 <= RANGE1_CM) ||
                    (d2 > 0 && d2 <= RANGE1_CM);

  handleServo1(detected12);
  handleServo2(d3);
  handleRedGreenLogic(d3);

  delay(200);
}
