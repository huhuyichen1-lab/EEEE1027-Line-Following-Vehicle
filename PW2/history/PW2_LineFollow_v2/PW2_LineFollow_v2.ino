// EEEE1027 PW2 - Line following test v2 (Group E2, 19 Nov 2026)
//
// Change from v1:
//   - When ONE sensor sees black, the inner side now runs BACKWARD
//     (spin turn) and the outer side runs forward, so the car turns
//     sharply without moving forward much (for 90-degree corners / circle).
//   - Separate speeds for straight / outer / inner (all adjustable).
//   - Optional "turn hold": keep turning for TURN_HOLD_MS after the
//     sensor leaves the line (0 = off).
//   - Finish-line stop (both black) kept from v1.
//
// Wiring assumed (as reported 19 Nov afternoon):
//   L298N: IN1=A1, IN2=A2 (RIGHT side), IN3=A3, IN4=A4 (LEFT side)
//   ENA and ENB tied to 5V (always enabled)
//   Left sensor D output  -> A5,  Right sensor D output -> D13
//   LCD Keypad Shield: RS=8, EN=9, D4-D7 = 4,5,6,7
//   NOTHING on D0 / D1 (needed for upload)
//
// Sensor rule: WHITE = HIGH, BLACK = LOW

#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

#define IN1 A1
#define IN2 A2
#define IN3 A3
#define IN4 A4
#define SENSOR_LEFT  A5
#define SENSOR_RIGHT 13

// ===== Settings to tune (change ONE at a time) =====
const unsigned long PERIOD_MS = 20;   // software PWM cycle
const int STRAIGHT_DUTY = 60;         // % both sides, both sensors white
const int OUTER_DUTY    = 60;         // % outer side (forward) while turning
const int INNER_DUTY    = 50;         // % inner side while turning
const bool INNER_REVERSE = true;      // true = inner side backward (spin turn)
                                      // false = inner side just stops (like v1)
const unsigned long TURN_HOLD_MS = 0; // keep turning this long after line lost (try 50-150)

const unsigned long IGNORE_START_MS = 1000; // no finish detection in first 1 s
const unsigned long STOP_CONFIRM_MS = 20;   // both black this long = finish
const unsigned long LCD_MS = 200;

unsigned long startTime;
unsigned long bothBlackSince = 0;
bool finished = false;
int lastTurn = 0;                 // 0 = none, 1 = left, 2 = right
unsigned long lastTurnTime = 0;
unsigned long lastLcd = 0;

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(SENSOR_LEFT, INPUT);
  pinMode(SENSOR_RIGHT, INPUT);
  stopAll();

  lcd.begin(16, 2);
  lcd.print("Line test v2");
  delay(2000);                      // 2 s to put the car on the line
  lcd.clear();
  startTime = millis();
}

void loop() {
  if (finished) {
    stopAll();
    return;
  }

  // ---- INPUT ----
  int leftSig  = digitalRead(SENSOR_LEFT);   // HIGH = white, LOW = black
  int rightSig = digitalRead(SENSOR_RIGHT);

  // ---- PROCESSING: decide a command for each side ----
  // command: +duty = forward, -duty = backward, 0 = stop
  int leftCmd;
  int rightCmd;
  char mode;                        // shown on LCD: S / L / R / H

  if (leftSig == LOW && rightSig == LOW) {
    // both black: finish line? (needs to last STOP_CONFIRM_MS)
    if (bothBlackSince == 0) bothBlackSince = millis();
    if (millis() - startTime > IGNORE_START_MS &&
        millis() - bothBlackSince >= STOP_CONFIRM_MS) {
      stopAll();
      finished = true;
      lcd.clear();
      lcd.print("FINISH");
      return;
    }
    leftCmd = STRAIGHT_DUTY;        // not confirmed yet: go straight
    rightCmd = STRAIGHT_DUTY;
    mode = 'S';
  } else {
    bothBlackSince = 0;

    if (leftSig == LOW) {           // line is on the LEFT -> turn left
      leftCmd  = INNER_REVERSE ? -INNER_DUTY : 0;
      rightCmd = OUTER_DUTY;
      lastTurn = 1;
      lastTurnTime = millis();
      mode = 'L';
    } else if (rightSig == LOW) {   // line is on the RIGHT -> turn right
      leftCmd  = OUTER_DUTY;
      rightCmd = INNER_REVERSE ? -INNER_DUTY : 0;
      lastTurn = 2;
      lastTurnTime = millis();
      mode = 'R';
    } else if (lastTurn != 0 && millis() - lastTurnTime < TURN_HOLD_MS) {
      // both white, but we were turning a moment ago: keep turning
      if (lastTurn == 1) {
        leftCmd  = INNER_REVERSE ? -INNER_DUTY : 0;
        rightCmd = OUTER_DUTY;
      } else {
        leftCmd  = OUTER_DUTY;
        rightCmd = INNER_REVERSE ? -INNER_DUTY : 0;
      }
      mode = 'H';
    } else {                        // both white: straight
      leftCmd = STRAIGHT_DUTY;
      rightCmd = STRAIGHT_DUTY;
      mode = 'S';
    }
  }

  // ---- OUTPUT: motors ----
  driveLeft(leftCmd);
  driveRight(rightCmd);

  // ---- OUTPUT: LCD ----
  if (millis() - lastLcd >= LCD_MS) {
    lastLcd = millis();
    lcd.setCursor(0, 0);
    lcd.print("L:");
    lcd.print(leftSig == HIGH ? "W" : "B");
    lcd.print(" R:");
    lcd.print(rightSig == HIGH ? "W" : "B");
    lcd.print(" M:");
    lcd.print(mode);
    lcd.print("   ");
    lcd.setCursor(0, 1);
    lcd.print("S");
    lcd.print(STRAIGHT_DUTY);
    lcd.print(" O");
    lcd.print(OUTER_DUTY);
    lcd.print(" I");
    lcd.print(INNER_REVERSE ? "-" : "");
    lcd.print(INNER_DUTY);
    lcd.print("   ");
  }
}

// true during the ON part of the software PWM cycle
bool pwmOn(int duty) {
  return (millis() % PERIOD_MS) < (PERIOD_MS * (unsigned long)duty / 100);
}

// LEFT side: forward = IN3 HIGH / IN4 LOW (tested 19 Nov), backward = opposite
void driveLeft(int cmd) {
  if (cmd > 0 && pwmOn(cmd)) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else if (cmd < 0 && pwmOn(-cmd)) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  } else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
  }
}

// RIGHT side: forward = IN1 HIGH / IN2 LOW (tested 19 Nov), backward = opposite
void driveRight(int cmd) {
  if (cmd > 0 && pwmOn(cmd)) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  } else if (cmd < 0 && pwmOn(-cmd)) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }
}

void stopAll() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}
