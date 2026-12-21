// EEEE1027 PW2 - Line following test v5 (Group E2, prepared 19 Nov 2026 night)
//
// v5 = v4 + "corner guard" for BOTH BLACK:
//   Video of 19 Nov (1 of 5 runs): at the 2nd right angle BOTH sensors saw
//   black -> program took it as the finish line -> FINISH (false stop).
//   v5: if both sensors see black within CORNER_GUARD_MS after a turn
//   (L or R), it is treated as a CORNER: keep spinning the same way (mode C).
//   Finish is only accepted when both black comes WITHOUT a recent turn
//   (the finish line is reached after a straight).
//   This rule does not depend on how many turns the track has.
//
// Based on v2 (O60 / I50 / hold 100 / STOP 60), plus "lost-line search":
//   Video of 19 Nov shows: at the 2nd right-angle corner the right sensor
//   saw black, the car started turning right, but before it finished the
//   turn both sensors saw white -> program went STRAIGHT -> off the track.
//   v4: if BOTH sensors stay white for longer than LOST_MS, the car is
//   treated as "lost" and SPINS toward the side that last saw black
//   until a sensor finds the line again (max SEARCH_MAX_MS, then stop).
//
// Step 1 (measure): keep LOST_MS = 60000 (search OFF = same as v2 hold 100).
//   LCD row 2 shows WMx = longest "both white" time (ms) in this run.
//   - run a STRAIGHT, lift the car -> FINISH screen shows WMax  (normal)
//   - run the CORNER, let it run off onto the floor -> WMax     (lost)
// Step 2: set LOST_MS between the two numbers, upload, test 5 runs.
//
// Wiring assumed (as reported 19 Nov afternoon):
//   L298N: IN1=A1, IN2=A2 (RIGHT side), IN3=A3, IN4=A4 (LEFT side)
//   ENA and ENB tied to 5V (always enabled)
//   Left sensor D output -> A5, Right sensor D output -> D13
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
const unsigned long PERIOD_MS = 20;   // software PWM cycle
const int STRAIGHT_DUTY = 60;         // % both white
const int OUTER_DUTY    = 60;         // % outer side forward while turning
const int INNER_DUTY    = 50;         // % inner side backward while turning
const unsigned long TURN_HOLD_MS = 100;  // keep turning after sensor leaves line

const unsigned long LOST_MS = 60000;     // both white longer than this = lost
                                         // 60000 = search OFF (measure first!)
const unsigned long SEARCH_MAX_MS = 1500; // give up searching after this
const int SEARCH_DUTY = 55;              // % spin speed while searching

const unsigned long IGNORE_START_MS = 1000; // no finish detection in first 1 s
const unsigned long STOP_CONFIRM_MS = 60;   // both black this long = finish
const unsigned long CORNER_GUARD_MS = 300;  // both black this soon after a turn = corner
const unsigned long LCD_MS = 200;

unsigned long startTime;
unsigned long bothBlackSince = 0;
unsigned long bothWhiteSince = 0;   // 0 = not both white now
unsigned long maxWhiteDur = 0;      // longest both-white time this run (ms)
bool finished = false;
int lastTurn = 0;                   // 0 none, 1 left, 2 right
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
  lcd.print("Line test v5");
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

  // ---- measure how long both sensors stay white ----
  if (leftSig == HIGH && rightSig == HIGH) {
    if (bothWhiteSince == 0) bothWhiteSince = now;
  } else if (bothWhiteSince != 0) {
    unsigned long dur = now - bothWhiteSince;
    if (dur > maxWhiteDur) maxWhiteDur = dur;
    bothWhiteSince = 0;
  }

  // ---- PROCESSING: command for each side (+fwd, -back, 0 stop) ----
  int leftCmd;
  int rightCmd;
  char mode;   // S straight, L/R turn, C corner, H hold, F find (search), X gave up

  if (leftSig == LOW && rightSig == LOW) {
    if (bothBlackSince == 0) bothBlackSince = now;
    bool recentTurn = (lastTurn != 0 && now - lastTurnTime < CORNER_GUARD_MS);
    if (recentTurn) {
      // both black right after a turn = CORNER, not finish: keep turning
      if (lastTurn == 1) { leftCmd = -INNER_DUTY; rightCmd = OUTER_DUTY; }
      else               { leftCmd = OUTER_DUTY;  rightCmd = -INNER_DUTY; }
      mode = 'C';
    } else if (now - startTime > IGNORE_START_MS &&
        now - bothBlackSince >= STOP_CONFIRM_MS) {
      stopAll();
      finished = true;
      lcd.clear();
      lcd.print("FINISH");
      lcd.setCursor(0, 1);
      lcd.print("WMax:");
      lcd.print(maxWhiteDur);
      lcd.print("ms");
      return;
    } else {
      // both black, not confirmed yet: go straight
      leftCmd = STRAIGHT_DUTY;
      rightCmd = STRAIGHT_DUTY;
      mode = 'S';
    }
  } else {
    bothBlackSince = 0;

    if (leftSig == LOW) {                 // line on the LEFT -> turn left
      leftCmd = -INNER_DUTY;
      rightCmd = OUTER_DUTY;
      lastTurn = 1;
      lastTurnTime = now;
      mode = 'L';
    } else if (rightSig == LOW) {         // line on the RIGHT -> turn right
      leftCmd = OUTER_DUTY;
      rightCmd = -INNER_DUTY;
      lastTurn = 2;
      lastTurnTime = now;
      mode = 'R';
    } else {                              // both white
      unsigned long whiteDur = now - bothWhiteSince;
      if (lastTurn != 0 && now - lastTurnTime < TURN_HOLD_MS) {
        // just left the line: keep turning a little (same as v2)
        if (lastTurn == 1) { leftCmd = -INNER_DUTY; rightCmd = OUTER_DUTY; }
        else               { leftCmd = OUTER_DUTY;  rightCmd = -INNER_DUTY; }
        mode = 'H';
      } else if (lastTurn != 0 && whiteDur >= LOST_MS) {
        if (whiteDur - LOST_MS < SEARCH_MAX_MS) {
          // lost: spin in place toward the side that last saw black
          if (lastTurn == 1) { leftCmd = -SEARCH_DUTY; rightCmd = SEARCH_DUTY; }
          else               { leftCmd = SEARCH_DUTY;  rightCmd = -SEARCH_DUTY; }
          mode = 'F';
        } else {
          // searched too long: stop
          leftCmd = 0;
          rightCmd = 0;
          mode = 'X';
        }
      } else {                            // normal straight
        leftCmd = STRAIGHT_DUTY;
        rightCmd = STRAIGHT_DUTY;
        mode = 'S';
      }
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
    lcd.print("WMx");
    lcd.print(maxWhiteDur);
    lcd.print("ms        ");
  }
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
