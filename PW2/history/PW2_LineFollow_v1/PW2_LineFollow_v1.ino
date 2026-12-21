// EEEE1027 PW2 - Line following test v1 (Group E2, 19 Nov 2026)
//
// Wiring assumed (as reported 19 Nov afternoon):
//   L298N: IN1=A1, IN2=A2 (RIGHT side), IN3=A3, IN4=A4 (LEFT side)
//   ENA and ENB tied to 5V (always enabled)
//   Left sensor D output  -> A5
//   Right sensor D output -> D13
//   LCD Keypad Shield: RS=8, EN=9, D4-D7 = 4,5,6,7
//   NOTHING on D0 / D1 (needed for upload)
//
// Sensor rule (our circuit): WHITE = LED on = HIGH, BLACK = LED off = LOW
// Steering rule: a sensor that sees BLACK stops the wheels on ITS side,
//                so the car turns toward the line.
//
// Speed control: "software PWM" on IN1 / IN3, because A1..A4 are not
// hardware PWM pins (analogWrite would not work there).

#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

#define IN1 A1
#define IN2 A2
#define IN3 A3
#define IN4 A4
#define SENSOR_LEFT  A5
#define SENSOR_RIGHT 13

// ===== Settings you can change =====
const unsigned long PERIOD_MS = 20;  // one PWM cycle = 20 ms
const unsigned long DUTY_PERCENT = 60; // % of each cycle the motors are ON (try 50-80)
const unsigned long LCD_MS = 200;    // LCD refresh interval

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
  lcd.print("Line test v1");
  lcd.setCursor(0, 1);
  lcd.print("Duty ");
  lcd.print(DUTY_PERCENT);
  lcd.print("%");
  delay(2000);                       // 2 s to put the car on the line
  lcd.clear();
}

void loop() {
  // ---- INPUT: read both sensors (no delay in loop -> fast reaction) ----
  int leftSig  = digitalRead(SENSOR_LEFT);   // HIGH = white, LOW = black
  int rightSig = digitalRead(SENSOR_RIGHT);

  // ---- PROCESSING ----
  // 1) Software PWM: are we in the ON part of the 20 ms cycle?
  bool pwmOn = (millis() % PERIOD_MS) < (PERIOD_MS * DUTY_PERCENT / 100);

  // 2) Decide which side may run
  bool leftRun;
  bool rightRun;
  if (leftSig == LOW && rightSig == LOW) {
    // both see black (e.g. crossing / wide line): keep going straight
    leftRun = true;
    rightRun = true;
  } else {
    leftRun  = (leftSig == HIGH);    // left sees black -> left wheels stop
    rightRun = (rightSig == HIGH);   // right sees black -> right wheels stop
  }

  // ---- OUTPUT: motors ----
  setLeft(leftRun && pwmOn);
  setRight(rightRun && pwmOn);

  // ---- OUTPUT: LCD shows what the Arduino actually reads ----
  if (millis() - lastLcd >= LCD_MS) {
    lastLcd = millis();
    lcd.setCursor(0, 0);
    lcd.print("L:");
    lcd.print(leftSig == HIGH ? "W" : "B");  // W = white, B = black
    lcd.print("  R:");
    lcd.print(rightSig == HIGH ? "W" : "B");
    lcd.print("    ");
    lcd.setCursor(0, 1);
    lcd.print("Duty ");
    lcd.print(DUTY_PERCENT);
    lcd.print("%   ");
  }
}

// Left wheels: forward when on == true, stop otherwise
void setLeft(bool on) {
  digitalWrite(IN3, on ? HIGH : LOW);
  digitalWrite(IN4, LOW);
}

// Right wheels: forward when on == true, stop otherwise
void setRight(bool on) {
  digitalWrite(IN1, on ? HIGH : LOW);
  digitalWrite(IN2, LOW);
}

void stopAll() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}
