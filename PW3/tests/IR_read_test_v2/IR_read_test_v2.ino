// IR_read_test_v2  (2 Dec) - show both IR sensors on the LCD. Motors held stopped.
// Left IR -> A5, Right IR -> D13. WHITE = HIGH (1), BLACK = LOW (0).
// Test ON THE TRACK (car on the floor), not lifted.
#include <LiquidCrystal.h>
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
#define IN1 A1
#define IN2 A2
#define IN3 A3
#define IN4 A4
#define SENSOR_LEFT  A5
#define SENSOR_RIGHT 13

void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  pinMode(SENSOR_LEFT, INPUT); pinMode(SENSOR_RIGHT, INPUT);
  lcd.begin(16, 2);
}

void loop() {
  int l = digitalRead(SENSOR_LEFT);
  int r = digitalRead(SENSOR_RIGHT);
  lcd.setCursor(0, 0);
  lcd.print("L:"); lcd.print(l ? "WHITE" : "BLACK");
  lcd.print(" R:"); lcd.print(r ? "WHITE" : "BLACK"); lcd.print(" ");
  lcd.setCursor(0, 1);
  lcd.print("1=white 0=black ");
  delay(100);
}
