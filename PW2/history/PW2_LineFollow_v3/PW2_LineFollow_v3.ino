// EEEE1027 PW2 - Line following test v3 (Group E2, 19 Nov 2026)
//
// Idea (hypothesis, to be checked with the LCD numbers):
//   On a straight, a sensor only touches the line edge for a SHORT time.
//   At a sharp corner, a sensor stays on black for a LONGER time.
//   So:
//     black shorter than SHARP_MS -> GENTLE turn (inner side stops), no hold
//     black longer  than SHARP_MS -> SHARP turn (inner side reverses),
//                                    and keep turning CORNER_HOLD_MS after
//                                    the sensor leaves the line
//   -> less wiggling on straights, stronger turning at corners.
//
// LCD row 2 shows MAX black time (ms) and LAST black time (ms),
// so you can MEASURE the straight / corner difference and set SHARP_MS.
//
// Wiring assumed (as reported 19 Nov afternoon):
//   L298N: IN1=A1, IN2=A2 (RIGHT side), IN3=A3, IN4=A4 (LEFT side)
//   ENA and ENB tied to 5V (always enabled)
//   Left sensor D output  -> A5,  Right sensor D output -> D13
//   LCD Keypad Shield: RS=8, EN=9, D4-D7 = 4,5,6,7
//   NOTHING on D0 / D1 (needed for upload)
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
const unsigned long PERIOD_MS = 20;    // software PWM cycle
const int STRAIGHT_DUTY = 60;          // % both sides, both white
const int OUTER_DUTY    = 60;          // % outer side (forward) while turning
const int INNER_DUTY    = 50;          // % inner side (backward) in SHARP turn
const unsigned long SHARP_MS = 40;     // black longer than this = corner
const unsigned long CORNER_HOLD_MS = 150; // keep sharp-turning after corner

const unsigned long IGNORE_START_MS = 1000; // no finish detection in first 1 s
const unsigned long STOP_CONFIRM_MS = 20;   // both black this long = finish
const unsigned long LCD_MS = 200;

unsigned long startTime;
unsigned long bothBlackSince = 0;
bool finished = false;

unsigned long leftBlackStart = 0;   // 0 = left sensor currently white
unsigned long rightBlackStart = 0;  // 0 = right sensor currently white
unsigned long lastBlackDur = 0;     // last black contact length (ms)
unsigned long maxBlackDur = 0;      // longest black contact since reset (ms)

int holdDir = 0;                    // 0 = none, 1 = left, 2 = right
unsigned long holdStart = 0;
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
  lcd.print("Line test v3");
  delay(2000);                       // 2 s to put the car on the line
  lcd.clear();
  startTime = millis();
}

void loop() {
  if (finished) {
    stopAll();
    return;
  }

  unsigned long now = millis();

  // ---- INPUT ----
  int leftSig  = digitalRead(SENSOR_LEFT);   // HIGH = white, LOW = black
  int rightSig = digitalRead(SENSOR_RIGHT);

  // ---- measure how long each sensor stays on black ----
  if (leftSig == LOW) {
    if (leftBlackStart == 0) leftBlackStart = now;
  } else if (leftBlackStart != 0) {          // just left the line
    recordBlack(now - leftBlackStart);
    leftBlackStart = 0;
  }
  if (rightSig == LOW) {
    if (rightBlackStart == 0) rightBlackStart = now;
  } else if (rightBlackStart != 0) {
    recordBlack(now - rightBlackStart);
    rightBlackStart = 0;
  }

  // ---- PROCESSING: command for each side (+fwd, -back, 0 stop) ----
  int leftCmd;
  int rightCmd;
  char mode;   // S straight, l/r gentle, L/R sharp, H hold

  if (leftSig == LOW && rightSig == LOW) {
    // both black: finish line? (must last STOP_CONFIRM_MS)
    if (bothBlackSince == 0) bothBlackSince = now;
    if (now - startTime > IGNORE_START_MS &&
        now - bothBlackSince >= STOP_CONFIRM_MS) {
      stopAll();
      finished = true;
      lcd.clear();
      lcd.print("FINISH");
      lcd.setCursor(0, 1);
      lcd.print("Max:");
      lcd.print(maxBlackDur);
      lcd.print("ms");
      return;
    }
    leftCmd = STRAIGHT_DUTY;
    rightCmd = STRAIGHT_DUTY;
    mode = 'S';
  } else {
    bothBlackSince = 0;

    if (leftSig == LOW) {                          // line on the LEFT
      if (now - leftBlackStart >= SHARP_MS) {      // long black -> corner
        leftCmd = -INNER_DUTY;
        rightCmd = OUTER_DUTY;
        holdDir = 1;
        holdStart = now;
        mode = 'L';
      } else {                                     // short black -> gentle
        leftCmd = 0;
        rightCmd = OUTER_DUTY;
        mode = 'l';
      }
    } else if (rightSig == LOW) {                  // line on the RIGHT
      if (now - rightBlackStart >= SHARP_MS) {
        leftCmd = OUTER_DUTY;
        rightCmd = -INNER_DUTY;
        holdDir = 2;
        holdStart = now;
        mode = 'R';
      } else {
        leftCmd = OUTER_DUTY;
        rightCmd = 0;
        mode = 'r';
      }
    } else if (holdDir != 0 && now - holdStart < CORNER_HOLD_MS) {
      // both white just after a SHARP turn: keep turning the same way
      if (holdDir == 1) {
        leftCmd = -INNER_DUTY;
        rightCmd = OUTER_DUTY;
      } else {
        leftCmd = OUTER_DUTY;
        rightCmd = -INNER_DUTY;
      }
      mode = 'H';
    } else {                                       // both white: straight
      holdDir = 0;
      leftCmd = STRAIGHT_DUTY;
      rightCmd = STRAIGHT_DUTY;
      mode = 'S';
    }
  }

  // ---- OUTPUT: motors ----
  driveLeft(leftCmd);
  driveRight(rightCmd);

  // ---- OUTPUT: LCD ----
  if (now - lastLcd >= LCD_MS) {
    lastLcd = now;
    lcd.setCursor(0, 0);
    lcd.print("L:");
    lcd.print(leftSig == HIGH ? "W" : "B");
    lcd.print(" R:");
    lcd.print(rightSig == HIGH ? "W" : "B");
    lcd.print(" M:");
    lcd.print(mode);
    lcd.print("    ");
    lcd.setCursor(0, 1);
    lcd.print("Mx");
    lcd.print(maxBlackDur);
    lcd.print(" La");
    lcd.print(lastBlackDur);
    lcd.print("      ");
  }
}

void recordBlack(unsigned long dur) {
  lastBlackDur = dur;
  if (dur > maxBlackDur) maxBlackDur = dur;
}

// true during the ON part of the software PWM cycle
bool pwmOn(int duty) {
  return (millis() % PERIOD_MS) < (PERIOD_MS * (unsigned long)duty / 100);
}

// LEFT side: forward = IN3 HIGH / IN4 LOW, backward = opposite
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

// RIGHT side: forward = IN1 HIGH / IN2 LOW, backward = opposite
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
