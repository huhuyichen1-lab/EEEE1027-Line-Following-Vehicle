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
  // 前进
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  lcd.clear();
  lcd.print("Moving 10s");

  delay(10000);  // 跑10秒

  // 全部停机，原地停下！
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  lcd.clear();
  lcd.print("Stopped");
  
  while(1);  // 卡在停止状态，不再循环
}
