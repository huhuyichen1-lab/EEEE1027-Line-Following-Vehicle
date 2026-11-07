#include <LiquidCrystal.h>
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

#define IN1 A1
#define IN2 A2
#define IN3 A3
#define IN4 A4
#define ENB A5

unsigned long start_time;
int second;

void setup() {
  lcd.begin(16,2);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);
  digitalWrite(ENB, HIGH);

  // 你原本可以直行的配置！不要改！
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  start_time = millis();
}

void loop() {
  unsigned long current = millis();
  second = (current - start_time) / 1000;

  if (second <= 10)
  {
    lcd.clear();
    lcd.print("Moving ");
    lcd.print(second);
    lcd.print(" s");
  }
  else
  {
    // 时间到，全部停机
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    lcd.clear();
    lcd.print("Stopped");
    while(1); // 卡住，保持停止
  }
  delay(100);
}
