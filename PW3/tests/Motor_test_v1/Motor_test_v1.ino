// Motor_test_v1  (2 Dec) - check each motor side alone at FULL power. No sensors used.
// Car must be LIFTED (wheels off the ground).
// Sequence (repeats): LEFT fwd 2 s -> stop 1 s -> LEFT back 2 s -> stop 1 s
//                     RIGHT fwd 2 s -> stop 1 s -> RIGHT back 2 s -> stop 2 s
// Wiring: L298N IN1=A1, IN2=A2 (RIGHT), IN3=A3, IN4=A4 (LEFT). LCD RS=8 EN=9 D4-D7=4..7

#include <LiquidCrystal.h>
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

#define IN1 A1
#define IN2 A2
#define IN3 A3
#define IN4 A4

void setPins(int a, int b, int c, int d, const char *msg) {
  digitalWrite(IN1, a); digitalWrite(IN2, b);
  digitalWrite(IN3, c); digitalWrite(IN4, d);
  lcd.clear(); lcd.print(msg);
}

void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  lcd.begin(16, 2);
  setPins(LOW, LOW, LOW, LOW, "Motor test v1");
  delay(2000);
}

void loop() {
  setPins(LOW, LOW, HIGH, LOW, "LEFT FWD  A3=H");  delay(2000);
  setPins(LOW, LOW, LOW, LOW,  "stop");            delay(1000);
  setPins(LOW, LOW, LOW, HIGH, "LEFT BACK A4=H");  delay(2000);
  setPins(LOW, LOW, LOW, LOW,  "stop");            delay(1000);
  setPins(HIGH, LOW, LOW, LOW, "RIGHT FWD A1=H");  delay(2000);
  setPins(LOW, LOW, LOW, LOW,  "stop");            delay(1000);
  setPins(LOW, HIGH, LOW, LOW, "RIGHT BACK A2=H"); delay(2000);
  setPins(LOW, LOW, LOW, LOW,  "stop");            delay(2000);
}
