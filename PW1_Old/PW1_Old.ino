// EEEE1027 PW1 - Group E2. Early version: drive forward for 10 s using delay(), then stop.
// Pins: L298N IN1-IN4 = A1-A4, ENB = A5; LCD Keypad Shield LiquidCrystal(8,9,4,5,6,7).

#include <LiquidCrystal.h>
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

#define IN1 A1
#define IN2 A2
#define IN3 A3
#define IN4 A4
#define ENB A5

void setup() {
  lcd.begin(16,2);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);
  digitalWrite(ENB,HIGH);
  lcd.print("Car Ready");
}

void loop() {
  // Drive forward (both sides)
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  lcd.clear();
  lcd.print("Moving 10s");

  delay(10000);  // run for 10 s

  // Stop all motors
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  lcd.clear();
  lcd.print("Stopped");
  
  while(1);  // stay stopped (do not repeat loop)
}
