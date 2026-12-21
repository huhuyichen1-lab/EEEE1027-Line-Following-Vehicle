// EEEE1027 PW2 - Line following v7 (Group E2, 20 Nov 2026)
//
// v7 = v6 (STRAIGHT 40, CORNER_GUARD 300, FINISH_LONG off) + "finish arming":
//   Problem: at the T finish bar the car often takes both-black as a corner
//   (one sensor touches the bar first) and spins off.
//   Fix for the KNOWN exam track: after FINISH_ARM_MS from the start
//   (i.e. after the LAST corner has been passed), any both-black lasting
//   STOP_CONFIRM_MS = FINISH, even right after a turn.
//   FINISH_ARM_MS must be MEASURED on the exam track (see notes in chat).
//   If the track changes, FINISH_ARM_MS must be measured again.
//
// v6 = v5 + two changes:
// 1) FINISH fix. In v5, both-black right after a turn = corner (keep turning).
//    At the finish T-line, one sensor usually touches the bar a moment before
//    the other -> counts as a "turn" -> both black looks like a corner -> the
//    car spins and runs off. v6 adds: if both black lasts >= FINISH_LONG_MS
//    (even right after a turn) -> FINISH. Hypothesis: the wide finish bar keeps
//    both sensors black longer than a corner does. MUST be checked with BMx.
// 2) Time + distance on LCD (Rubric "Distance & Time Measuring"):
//    running:  "T:12.3s  M:S"  /  "D:246.0cm B90"
//    finished: "END T:25.4s"   /  "D:508.0cm B150"
//    D = V_CM_PER_S x T  (ESTIMATE; V_CM_PER_S is a PLACEHOLDER until measured)
//    B = BMx = longest both-black time (ms) that has ENDED during this run.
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

// ===== Settings (copy your tested v5 values here if you changed them) =====
const unsigned long PERIOD_MS = 20;   // software PWM cycle
const int STRAIGHT_DUTY = 40;         // % both white (tested 20 Nov)
const int OUTER_DUTY    = 60;         // % outer side forward while turning
const int INNER_DUTY    = 50;         // % inner side backward while turning
const unsigned long TURN_HOLD_MS = 100;  // keep turning after sensor leaves line

const unsigned long LOST_MS = 60000;      // both white longer than this = lost (60000 = OFF)
const unsigned long SEARCH_MAX_MS = 1500; // give up searching after this
const int SEARCH_DUTY = 55;               // % spin speed while searching

const unsigned long IGNORE_START_MS = 1000; // no finish detection in first 1 s
const unsigned long STOP_CONFIRM_MS = 60;   // both black this long (no recent turn) = finish
const unsigned long CORNER_GUARD_MS = 300;  // both black this soon after a turn = corner
const unsigned long FINISH_LONG_MS  = 60000; // OFF (20 Nov test: overlaps with corners)
const unsigned long FINISH_ARM_MS   = 60000; // after this time, both black = finish even after a turn
                                            // 60000 = OFF. Set from measurement on the exam track.

const float V_CM_PER_S = 20.0;        // speed for distance estimate - PLACEHOLDER, NOT MEASURED
const unsigned long LCD_MS = 200;

unsigned long startTime;
unsigned long bothBlackSince = 0;
unsigned long bothWhiteSince = 0;
unsigned long bbMax = 0;              // longest ENDED both-black episode (ms)
bool finished = false;
int lastTurn = 0;                     // 0 none, 1 left, 2 right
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
  lcd.print("Line v7");
  delay(2000);                        // 2 s to put the car on the line
  lcd.clear();
  startTime = millis();               // T starts here
}

void loop() {
  if (finished) {
    stopAll();
    return;                           // final values stay on the LCD
  }

  unsigned long now = millis();

  // ---- INPUT ----
  int leftSig  = digitalRead(SENSOR_LEFT);   // HIGH = white, LOW = black
  int rightSig = digitalRead(SENSOR_RIGHT);

  // ---- track how long "both white" lasts ----
  if (leftSig == HIGH && rightSig == HIGH) {
    if (bothWhiteSince == 0) bothWhiteSince = now;
  } else {
    bothWhiteSince = 0;
  }

  // ---- PROCESSING: command for each side (+fwd, -back, 0 stop) ----
  int leftCmd;
  int rightCmd;
  char mode;   // S straight, L/R turn, C corner, H hold, F find, X gave up

  if (leftSig == LOW && rightSig == LOW) {
    if (bothBlackSince == 0) bothBlackSince = now;
    unsigned long bbDur = now - bothBlackSince;
    bool recentTurn = (lastTurn != 0 && now - lastTurnTime < CORNER_GUARD_MS);
    bool armed = (now - startTime >= FINISH_ARM_MS);
    bool finishOK = (now - startTime > IGNORE_START_MS) &&
                    ((!recentTurn && bbDur >= STOP_CONFIRM_MS) ||
                     bbDur >= FINISH_LONG_MS ||
                     (armed && bbDur >= STOP_CONFIRM_MS));

    if (finishOK) {
      stopAll();
      finished = true;
      showFinal(now - startTime);
      return;
    } else if (recentTurn) {
      // short both-black right after a turn = corner: keep turning
      if (lastTurn == 1) { leftCmd = -INNER_DUTY; rightCmd = OUTER_DUTY; }
      else               { leftCmd = OUTER_DUTY;  rightCmd = -INNER_DUTY; }
      mode = 'C';
    } else {
      leftCmd = STRAIGHT_DUTY;        // not confirmed yet: go straight
      rightCmd = STRAIGHT_DUTY;
      mode = 'S';
    }
  } else {
    if (bothBlackSince != 0) {        // a both-black episode just ended: record it
      unsigned long d = now - bothBlackSince;
      if (d > bbMax) bbMax = d;
      bothBlackSince = 0;
    }

    if (leftSig == LOW) {             // line on the LEFT -> turn left
      leftCmd = -INNER_DUTY;
      rightCmd = OUTER_DUTY;
      lastTurn = 1;
      lastTurnTime = now;
      mode = 'L';
    } else if (rightSig == LOW) {     // line on the RIGHT -> turn right
      leftCmd = OUTER_DUTY;
      rightCmd = -INNER_DUTY;
      lastTurn = 2;
      lastTurnTime = now;
      mode = 'R';
    } else {                          // both white
      unsigned long whiteDur = now - bothWhiteSince;
      if (lastTurn != 0 && now - lastTurnTime < TURN_HOLD_MS) {
        if (lastTurn == 1) { leftCmd = -INNER_DUTY; rightCmd = OUTER_DUTY; }
        else               { leftCmd = OUTER_DUTY;  rightCmd = -INNER_DUTY; }
        mode = 'H';
      } else if (lastTurn != 0 && whiteDur >= LOST_MS) {
        if (whiteDur - LOST_MS < SEARCH_MAX_MS) {
          if (lastTurn == 1) { leftCmd = -SEARCH_DUTY; rightCmd = SEARCH_DUTY; }
          else               { leftCmd = SEARCH_DUTY;  rightCmd = -SEARCH_DUTY; }
          mode = 'F';
        } else {
          leftCmd = 0;
          rightCmd = 0;
          mode = 'X';
        }
      } else {
        leftCmd = STRAIGHT_DUTY;
        rightCmd = STRAIGHT_DUTY;
        mode = 'S';
      }
    }
  }

  // ---- OUTPUT: motors ----
  driveLeft(leftCmd);
  driveRight(rightCmd);

  // ---- OUTPUT: LCD (time, distance, mode, BMx) ----
  if (now - lastLcd >= LCD_MS) {
    lastLcd = now;
    float t = (now - startTime) / 1000.0;
    lcd.setCursor(0, 0);
    lcd.print("T:");
    lcd.print(t, 1);
    lcd.print("s  M:");
    lcd.print(mode);
    lcd.print("   ");
    lcd.setCursor(0, 1);
    lcd.print("D:");
    lcd.print(V_CM_PER_S * t, 1);
    lcd.print("cm B");
    lcd.print(bbMax);
    lcd.print("    ");
  }
}

// Final screen: total time, estimated distance, BMx
void showFinal(unsigned long ms) {
  float t = ms / 1000.0;
  lcd.clear();
  lcd.print("END T:");
  lcd.print(t, 1);
  lcd.print("s");
  lcd.setCursor(0, 1);
  lcd.print("D:");
  lcd.print(V_CM_PER_S * t, 1);
  lcd.print("cm B");
  lcd.print(bbMax);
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
