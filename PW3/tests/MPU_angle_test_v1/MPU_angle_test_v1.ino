// MPU_angle_test_v1  (2 Dec)
// Purpose: read the MPU-6050 ONLY. Motors are held stopped.
// Shows on LCD:
//   line 1: P = pitch (deg), R = roll (deg)   <- from accelerometer
//   line 2: Y = yaw turned (deg, gyro Z integrated), W = WHO_AM_I or ERR
//
// Wiring (2 Dec, software I2C because A4/A5 are used by IN4 / left IR):
//   MPU SDA -> D2, MPU SCL -> D3, VCC -> 5V, GND -> GND
//   XDA, XCL, AD0, INT not connected (AD0 floating -> address 0x68)
//   HC-05 TX/RX unplugged from D2/D3 for this test
//   L298N IN1=A1, IN2=A2, IN3=A3, IN4=A4 (kept LOW here)
//   LCD Keypad Shield RS=8, EN=9, D4-D7=4,5,6,7.  Nothing on D10.
// No extra library needed: I2C is done in software below.

#include <LiquidCrystal.h>
#include <math.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

#define SDA_PIN 2
#define SCL_PIN 3
#define IN1 A1
#define IN2 A2
#define IN3 A3
#define IN4 A4

const uint8_t MPU_ADDR = 0x68;

// ---------- software I2C (open-drain: release = INPUT, low = OUTPUT LOW) ----------
// The MPU board has its own pull-up resistors, so "release" reads HIGH.
void dly()    { delayMicroseconds(5); }
void sdaLow() { digitalWrite(SDA_PIN, LOW); pinMode(SDA_PIN, OUTPUT); }
void sdaRel() { pinMode(SDA_PIN, INPUT); }
void sclLow() { digitalWrite(SCL_PIN, LOW); pinMode(SCL_PIN, OUTPUT); }
void sclRel() { pinMode(SCL_PIN, INPUT); }

void i2cStart() { sdaRel(); sclRel(); dly(); sdaLow(); dly(); sclLow(); dly(); }
void i2cStop()  { sdaLow(); dly(); sclRel(); dly(); sdaRel(); dly(); }

bool i2cWrite(uint8_t b) {
  for (int i = 7; i >= 0; i--) {
    if (b & (1 << i)) sdaRel(); else sdaLow();
    dly(); sclRel(); dly(); sclLow();
  }
  sdaRel(); dly(); sclRel(); dly();
  bool ack = (digitalRead(SDA_PIN) == LOW);   // slave pulls SDA low = ACK
  sclLow(); dly();
  return ack;
}

uint8_t i2cRead(bool ack) {
  uint8_t b = 0;
  sdaRel();
  for (int i = 7; i >= 0; i--) {
    dly(); sclRel(); dly();
    if (digitalRead(SDA_PIN)) b |= (1 << i);
    sclLow();
  }
  if (ack) sdaLow(); else sdaRel();
  dly(); sclRel(); dly(); sclLow(); sdaRel(); dly();
  return b;
}

bool writeReg(uint8_t reg, uint8_t val) {
  i2cStart();
  bool ok = i2cWrite(MPU_ADDR << 1);
  ok = ok && i2cWrite(reg);
  ok = ok && i2cWrite(val);
  i2cStop();
  return ok;
}

bool readRegs(uint8_t reg, uint8_t *buf, uint8_t n) {
  i2cStart();
  bool ok = i2cWrite(MPU_ADDR << 1);
  ok = ok && i2cWrite(reg);
  if (!ok) { i2cStop(); return false; }
  i2cStart();                               // repeated start
  if (!i2cWrite((MPU_ADDR << 1) | 1)) { i2cStop(); return false; }
  for (uint8_t i = 0; i < n; i++) buf[i] = i2cRead(i < n - 1);
  i2cStop();
  return true;
}

// ---------- program ----------
float gzBias = 0;        // gyro Z offset (deg/s) measured while still
float yawDeg = 0;        // integrated turn angle
unsigned long lastT, lastLcd = 0;
uint8_t who = 0;

void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  stopAll();

  sdaRel(); sclRel();
  lcd.begin(16, 2);
  lcd.print("MPU test v1");
  delay(500);

  bool ok = writeReg(0x6B, 0x00);           // PWR_MGMT_1 = 0 -> wake up
  uint8_t b;
  if (readRegs(0x75, &b, 1)) who = b;       // WHO_AM_I (0x68 on MPU-6050)

  lcd.clear();
  lcd.print(ok ? "Wake OK" : "Wake FAIL");
  lcd.setCursor(0, 1);
  lcd.print("WHO:0x"); lcd.print(who, HEX);
  delay(2000);

  // keep the car STILL: measure gyro Z offset for 1 s
  lcd.clear(); lcd.print("Keep still...");
  long sum = 0; int n = 0;
  uint8_t g[2];
  unsigned long t0 = millis();
  while (millis() - t0 < 1000) {
    if (readRegs(0x47, g, 2)) { sum += (int16_t)((g[0] << 8) | g[1]); n++; }
  }
  if (n > 0) gzBias = (sum / (float)n) / 131.0;
  lcd.clear();
  lastT = millis();
}

void loop() {
  stopAll();
  uint8_t d[14];
  bool ok = readRegs(0x3B, d, 14);          // ACCEL(6) TEMP(2) GYRO(6)
  unsigned long now = millis();
  float dt = (now - lastT) / 1000.0;
  lastT = now;

  if (!ok) {
    lcd.setCursor(0, 0); lcd.print("I2C ERR - check ");
    lcd.setCursor(0, 1); lcd.print("SDA D2 / SCL D3 ");
    delay(200);
    return;
  }

  int16_t ax = (d[0] << 8) | d[1];
  int16_t ay = (d[2] << 8) | d[3];
  int16_t az = (d[4] << 8) | d[5];
  int16_t gz = (d[12] << 8) | d[13];

  // tilt from gravity (only valid when the car is not accelerating)
  float pitch = atan2((float)ax, sqrt((float)ay * ay + (float)az * az)) * 180.0 / PI;
  float roll  = atan2((float)ay, sqrt((float)ax * ax + (float)az * az)) * 180.0 / PI;

  // turn angle: integrate gyro Z (131 LSB per deg/s at default +-250 deg/s)
  yawDeg += (gz / 131.0 - gzBias) * dt;

  if (now - lastLcd >= 200) {
    lastLcd = now;
    lcd.setCursor(0, 0);
    lcd.print("P:"); lcd.print(pitch, 1);
    lcd.print(" R:"); lcd.print(roll, 1); lcd.print("    ");
    lcd.setCursor(0, 1);
    lcd.print("Y:"); lcd.print(yawDeg, 0);
    lcd.print(" W:"); lcd.print(who, HEX); lcd.print("     ");
  }
}

void stopAll() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}
