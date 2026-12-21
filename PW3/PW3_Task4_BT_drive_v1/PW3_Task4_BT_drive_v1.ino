// EEEE1027 PW3 - Task IV: Bluetooth drive v1 (Group E2, 1 Dec 2026)
// Phone app (Android): Serial Bluetooth Terminal. Send ONE letter:
//   F = forward, B = backward, L = turn left (pivot), R = turn right (pivot), S = stop
//   Command is LATCHED: car keeps doing it until the next letter.
// Pins:
//   HC-05 TX -> D2 (Uno RX), Uno D3 -> 1k -> HC-05 RX, HC-05 RX -> 2k -> GND
//   HC-05 +5V -> 5V, GND -> GND.  (Ultrasonic unplugged from D2/D3.)
//   L298N: IN1=A1, IN2=A2 (RIGHT), IN3=A3, IN4=A4 (LEFT), ENA/ENB tied to 5V
//   LCD Keypad Shield RS=8 EN=9 D4-D7=4-7. D0/D1 free for upload.
// STATUS: uploaded and tested; verified on 1 Dec 2026 (reported).

#include <LiquidCrystal.h>
#include <SoftwareSerial.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
SoftwareSerial bt(2, 3);              // (Uno RX, Uno TX)

#define IN1 A1
#define IN2 A2
#define IN3 A3
#define IN4 A4

const unsigned long PERIOD_MS = 20;   // software PWM cycle
const int DRIVE_DUTY = 50;            // % forward / backward speed
const int TURN_DUTY  = 50;            // % pivot speed

char cmd = 'S';
int count = 0;

void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  stopAll();
  bt.begin(9600);                     // HC-05 default
  lcd.begin(16, 2);
  lcd.print("BT drive v1");
  lcd.setCursor(0, 1);
  lcd.print("cmd:S");
}

void loop() {
  // ---- INPUT: read phone command ----
  if (bt.available()) {
    char c = bt.read();
    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';   // accept lower case
    if (c == 'F' || c == 'B' || c == 'L' || c == 'R' || c == 'S') {
      cmd = c;
      count++;
      lcd.setCursor(0, 1);
      lcd.print("cmd:");
      lcd.print(cmd);
      lcd.print(" n:");
      lcd.print(count);
      lcd.print("     ");
      bt.print("OK ");
      bt.println(cmd);                // reply to phone
    }
  }

  // ---- PROCESSING + OUTPUT: motors ----
  int leftCmd = 0, rightCmd = 0;
  if      (cmd == 'F') { leftCmd =  DRIVE_DUTY; rightCmd =  DRIVE_DUTY; }
  else if (cmd == 'B') { leftCmd = -DRIVE_DUTY; rightCmd = -DRIVE_DUTY; }
  else if (cmd == 'L') { leftCmd = -TURN_DUTY;  rightCmd =  TURN_DUTY;  }
  else if (cmd == 'R') { leftCmd =  TURN_DUTY;  rightCmd = -TURN_DUTY;  }
  driveLeft(leftCmd);
  driveRight(rightCmd);
}

bool pwmOn(int duty) {
  return (millis() % PERIOD_MS) < (PERIOD_MS * (unsigned long)duty / 100);
}

// LEFT side: forward = IN3 HIGH / IN4 LOW (same as v6)
void driveLeft(int c) {
  if (c > 0 && pwmOn(c))       { digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); }
  else if (c < 0 && pwmOn(-c)) { digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); }
  else                         { digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW); }
}

// RIGHT side: forward = IN1 HIGH / IN2 LOW (same as v6)
void driveRight(int c) {
  if (c > 0 && pwmOn(c))       { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); }
  else if (c < 0 && pwmOn(-c)) { digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH); }
  else                         { digitalWrite(IN1, LOW);  digitalWrite(IN2, LOW); }
}

void stopAll() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}
