// EEEE1027 PW2 - Task III test: LCD shows time T and estimated distance D
// Group E2. Test version written 19 Nov 2026.
//
// Wiring assumed (from 16 Nov code + 19 Nov change):
//   LCD Keypad Shield: RS=8, EN=9, D4-D7 = 4,5,6,7
//   L298N: IN1=A1, IN2=A2, IN3=A3, IN4=A4
//   ENA and ENB are tied to 5V (always enabled) -> NOT controlled by this code
//   A5 is no longer used.
//
// Distance is ESTIMATED: D = V_CM_PER_S x T.
// V_CM_PER_S below is a PLACEHOLDER (not measured yet).

#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);   // RS, EN, D4, D5, D6, D7

#define IN1 A1
#define IN2 A2
#define IN3 A3
#define IN4 A4

// ===== Settings =====
const bool MOTORS_ON = false;       // false = LCD test only, motors never commanded.
                                    // Set to true ONLY after TA safety check.
const unsigned long RUN_MS = 5000;  // run time in ms (5 s)
const float V_CM_PER_S = 20.0;      // speed in cm/s -- PLACEHOLDER, NOT MEASURED
const unsigned long LCD_MS = 200;   // LCD refresh interval in ms

unsigned long startTime;
unsigned long lastLcd = 0;
bool finished = false;

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  stopMotors();                     // make sure motors are off at start

  lcd.begin(16, 2);

  // 3-second countdown so the car can be put down
  for (int i = 3; i > 0; i--) {
    lcd.clear();
    lcd.print("Start in ");
    lcd.print(i);
    delay(1000);
  }
  lcd.clear();

  startTime = millis();
  if (MOTORS_ON) {
    forward();
  }
}

void loop() {
  if (finished) {
    return;                         // keep final values on screen
  }

  unsigned long elapsed = millis() - startTime;

  if (elapsed >= RUN_MS) {          // time is up -> stop and freeze display
    stopMotors();
    showValues(RUN_MS, true);
    finished = true;
    return;
  }

  if (millis() - lastLcd >= LCD_MS) {   // refresh LCD every LCD_MS
    lastLcd = millis();
    showValues(elapsed, false);
  }
}

// Row 0: "RUN T:x.xs"  or  "END T:x.xs"
// Row 1: "D:xx.xcm"
void showValues(unsigned long ms, bool isFinal) {
  float t = ms / 1000.0;            // ms -> s
  float d = V_CM_PER_S * t;         // estimated distance in cm

  lcd.setCursor(0, 0);
  if (isFinal) {
    lcd.print("END ");
  } else {
    lcd.print("RUN ");
  }
  lcd.print("T:");
  lcd.print(t, 1);                  // 1 decimal place
  lcd.print("s   ");                // spaces clear old characters

  lcd.setCursor(0, 1);
  lcd.print("D:");
  lcd.print(d, 1);
  lcd.print("cm      ");
}

// Same direction as the 16 Nov code (car moved forward with this)
void forward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}
