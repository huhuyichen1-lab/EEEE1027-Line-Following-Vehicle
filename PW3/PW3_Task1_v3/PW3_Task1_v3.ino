// EEEE1027 PW3 Task I - Line following with timed stop and LCD display (Group E2)
// Verified on 1 Dec 2026 (reported). Based on the PW2 line-following program (modified v6).
// Task I: follow the line; when the ESTIMATED distance reaches STOP_AT_CM (20 cm, counted
//   from the start), stop for STOP_HOLD_MS (3 s), show time and distance on the LCD,
//   then continue line following.
// Distance D = V_CM_PER_S x T. V_CM_PER_S = 19.0 is an ESTIMATE for STRAIGHT_DUTY 32,
//   it was NOT measured. The stop time is not counted in T.
// Wiring: L298N IN1=A1, IN2=A2 (RIGHT side), IN3=A3, IN4=A4 (LEFT side); ENA/ENB tied to 5V
//   (speed set by software PWM). Left IR sensor D output -> A5, right -> D13.
//   LCD Keypad Shield: RS=8, EN=9, D4-D7 = 4,5,6,7. Nothing on D0/D1 (upload).
// Sensor rule: WHITE = HIGH, BLACK = LOW.
// Display: running "T:x.xs M:<mode>" / "D:x.xcm B<ms>"; B = longest finished both-black time (ms).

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
const int STRAIGHT_DUTY = 32;         // v3: was 40 (slower into corners)
const int OUTER_DUTY    = 70;         // v2: was 60 (stronger turn, low battery)
const int INNER_DUTY    = 65;         // v2: was 50 (stronger reverse on inner wheel)
const unsigned long TURN_HOLD_MS = 100;  // keep turning after sensor leaves line

const unsigned long LOST_MS = 60000;      // both white longer than this = lost (60000 = OFF)
const unsigned long SEARCH_MAX_MS = 1500; // give up searching after this
const int SEARCH_DUTY = 55;               // % spin speed while searching

const unsigned long IGNORE_START_MS = 1000; // no finish detection in first 1 s
const unsigned long STOP_CONFIRM_MS = 60;   // both black this long (no recent turn) = finish
const unsigned long CORNER_GUARD_MS = 300;  // both black this soon after a turn = corner
const unsigned long FINISH_LONG_MS  = 60000;// both black this long = finish EVEN after a turn
                                            // (guess - set it from BMx measurements)

const float V_CM_PER_S = 19.0;        // v3: GUESS for duty 32 - RE-MEASURE (180 cm / time)

// ===== Task I settings =====
const float STOP_AT_CM = 20.0;          // stop after this driving distance
const unsigned long STOP_HOLD_MS = 3000; // stop time
bool stopDone = false;                  // the 20 cm stop happens only once
bool holding = false;
unsigned long holdStart = 0;
unsigned long pausedTotal = 0;          // total stopped time, removed from T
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
  lcd.print("Task1 v3");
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
  unsigned long driveMs = now - startTime - pausedTotal;   // T without stops

  // ---- NEW: Task I 3 s stop ----
  if (holding) {
    stopAll();
    if (now - holdStart >= STOP_HOLD_MS) {
      holding = false;
      stopDone = true;
      pausedTotal += now - holdStart;    // remove stop from T
      bothBlackSince = 0;                // stop must not count as finish
      bothWhiteSince = 0;
      lcd.clear();
    }
    return;
  }
  if (!stopDone && V_CM_PER_S * driveMs / 1000.0 >= STOP_AT_CM) {
    holding = true;
    holdStart = now;
    stopAll();
    lcd.clear();
    lcd.print("STOP 3s T:");
    lcd.print(driveMs / 1000.0, 1);
    lcd.print("s");
    lcd.setCursor(0, 1);
    lcd.print("D:");
    lcd.print(V_CM_PER_S * driveMs / 1000.0, 1);
    lcd.print("cm");
    return;
  }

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
    bool finishOK = (now - startTime > IGNORE_START_MS) &&
                    ((!recentTurn && bbDur >= STOP_CONFIRM_MS) ||
                     bbDur >= FINISH_LONG_MS);

    if (finishOK) {
      stopAll();
      finished = true;
      showFinal(driveMs);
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
    float t = driveMs / 1000.0;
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
