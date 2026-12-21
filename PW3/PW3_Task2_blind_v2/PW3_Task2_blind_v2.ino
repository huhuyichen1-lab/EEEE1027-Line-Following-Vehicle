// PW3_Task2_blind_v2  (3 Dec) = blind_v1 + lower current at top: no brake, spin 45% with slow soft start
// Task II WITHOUT line following: keep straight with the GYRO (heading hold) instead of IR.
//   start (car aimed straight at the ramp) -> drive straight, soft start -> climb (power rises smoothly)
//   -> top detected -> stop 4 s, LCD shows ramp angle -> spin 360 (soft start) -> drive straight down slowly
//   -> back on flat for FLAT_END_MS -> stop, LCD keeps ramp angle.
// IR sensors are NOT used. Heading hold: gyro Z keeps the car pointing where it started.
//
// Wiring (2 Dec): L298N IN1=A1, IN2=A2 (RIGHT), IN3=A3, IN4=A4 (LEFT), ENA/ENB to 5V
//   MPU-6050 software I2C: SDA -> D2, SCL -> D3. LCD RS=8 EN=9 D4-D7=4..7. Nothing on D0/D1/D10.
//
// FIRST TEST ON FLAT GROUND: if the car curves MORE and MORE to one side (instead of going straight),
// the correction sign is wrong -> change YAW_SIGN from 1 to -1.

#include <LiquidCrystal.h>
#include <math.h>
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

#define IN1 A1
#define IN2 A2
#define IN3 A3
#define IN4 A4
#define SDA_PIN 2
#define SCL_PIN 3
const uint8_t MPU_ADDR = 0x68;

// ===== Settings (first guesses) =====
const unsigned long PERIOD_MS = 20;
const float YAW_SIGN = 1.0;          // set to -1.0 if heading hold makes it WORSE
const float K_HEAD = 3.0;            // duty % per degree of heading error
const int MAX_CORR = 30;             // max correction (duty %)
const int APPROACH_DUTY = 45;        // flat approach to the ramp
const int CLIMB_DUTY = 90;           // climbing
const unsigned long CLIMB_RAMP_MS = 600; // smooth rise APPROACH -> CLIMB
const int DOWN_DUTY = 30;            // going down
const float RAMP_ON_DEG = 4.0;       // pitch above this = ramp started
const unsigned long CLIMB_MIN_MS = 1000;
const float TOP_FLAT_DEG = 7.0;      // pitch below this (after climbing) = top
const unsigned long TOP_FLAT_MS = 50;
const int BRAKE_DUTY = 0;            // v2: brake disabled (was 35)
const unsigned long BRAKE_MS = 120;
const unsigned long TOP_HOLD_MS = 4000;  // E2: 4 s at the top
const int SPIN_DUTY = 45;            // v2: 60 -> 45 to cut current
const float SPIN_EARLY_DEG = 15.0;
const unsigned long SPIN_MAX_MS = 14000; // v2: slower spin needs more time
const float DOWN_DEG = -6.0;
const unsigned long FLAT_END_MS = 1500;  // after coming down, drive this long on flat then stop
const unsigned long START_SAFETY_MS = 15000; // stop if no ramp found within this time

// ===== MPU (software I2C) =====
void dly()    { delayMicroseconds(2); }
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
  bool ack = (digitalRead(SDA_PIN) == LOW);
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
  bool ok = i2cWrite(MPU_ADDR << 1) && i2cWrite(reg) && i2cWrite(val);
  i2cStop();
  return ok;
}
bool readRegs(uint8_t reg, uint8_t *buf, uint8_t n) {
  i2cStart();
  if (!(i2cWrite(MPU_ADDR << 1) && i2cWrite(reg))) { i2cStop(); return false; }
  i2cStart();
  if (!i2cWrite((MPU_ADDR << 1) | 1)) { i2cStop(); return false; }
  for (uint8_t i = 0; i < n; i++) buf[i] = i2cRead(i < n - 1);
  i2cStop();
  return true;
}

float pitchOffset = 0, gzBias = 0;
float pitchF = 0;          // filtered pitch (deg), nose up = positive
float yawDeg = 0;          // integrated turn (deg)
unsigned long lastImu = 0;
bool imuOk = false;

float rawPitch(uint8_t *d) {
  int16_t ax = (d[0] << 8) | d[1];
  int16_t ay = (d[2] << 8) | d[3];
  int16_t az = (d[4] << 8) | d[5];
  return atan2((float)ax, sqrt((float)ay * ay + (float)az * az)) * 180.0 / PI;
}

void updateImu() {
  unsigned long now = millis();
  if (now - lastImu < 25) return;          // read every 25 ms
  float dt = (now - lastImu) / 1000.0;
  lastImu = now;
  uint8_t d[14];
  imuOk = readRegs(0x3B, d, 14);
  if (!imuOk) return;
  float p = rawPitch(d) - pitchOffset;
  pitchF = 0.7 * pitchF + 0.3 * p;         // low-pass: smooth out bumps
  int16_t gz = (d[12] << 8) | d[13];
  yawDeg += (gz / 131.0 - gzBias) * dt;
}

// ===== state =====
char state = 'A';   // A approach, C climb, T top stop, S spin, W wait, D down, E end
unsigned long stateStart = 0, condSince = 0, lastLcd = 0, startTime = 0;
float angleSum = 0; long angleN = 0; float rampAngle = 0;
float headTarget = 0, spinStartYaw = 0;
bool sawDown = false;

void setState(char s) { state = s; stateStart = millis(); condSince = 0; lcd.clear(); }

bool pwmOn(int duty) { return (millis() % PERIOD_MS) < (PERIOD_MS * (unsigned long)duty / 100); }
void driveLeft(int cmd) {
  if (cmd > 100) cmd = 100; if (cmd < -100) cmd = -100;
  if (cmd > 0 && pwmOn(cmd))       { digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); }
  else if (cmd < 0 && pwmOn(-cmd)) { digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); }
  else                             { digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW); }
}
void driveRight(int cmd) {
  if (cmd > 100) cmd = 100; if (cmd < -100) cmd = -100;
  if (cmd > 0 && pwmOn(cmd))       { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); }
  else if (cmd < 0 && pwmOn(-cmd)) { digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH); }
  else                             { digitalWrite(IN1, LOW);  digitalWrite(IN2, LOW); }
}
void stopAll() { digitalWrite(IN1, LOW); digitalWrite(IN2, LOW); digitalWrite(IN3, LOW); digitalWrite(IN4, LOW); }

// drive straight at 'base' duty, holding heading headTarget with the gyro
void driveStraight(int base) {
  float err = YAW_SIGN * (yawDeg - headTarget);   // >0 = turned one way
  int corr = (int)(K_HEAD * err);
  if (corr > MAX_CORR) corr = MAX_CORR;
  if (corr < -MAX_CORR) corr = -MAX_CORR;
  driveLeft(base + corr);
  driveRight(base - corr);
}

void brake() {
  unsigned long b0 = millis();
  while (millis() - b0 < BRAKE_MS) { driveLeft(-BRAKE_DUTY); driveRight(-BRAKE_DUTY); }
  stopAll();
}

void setup() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  stopAll();
  sdaRel(); sclRel();
  lcd.begin(16, 2);
  lcd.print("Blind v2");
  bool ok = writeReg(0x6B, 0x00);
  lcd.setCursor(0, 1); lcd.print(ok ? "MPU OK" : "MPU FAIL");
  delay(1000);
  lcd.clear(); lcd.print("Flat & still...");
  float pSum = 0; long gSum = 0; int n = 0; uint8_t d[14];
  unsigned long t0 = millis();
  while (millis() - t0 < 1000) {
    if (readRegs(0x3B, d, 14)) { pSum += rawPitch(d); gSum += (int16_t)((d[12] << 8) | d[13]); n++; }
  }
  if (n > 0) { pitchOffset = pSum / n; gzBias = (gSum / (float)n) / 131.0; }
  lcd.clear(); lcd.print("Aim at ramp...");
  delay(1000);
  yawDeg = 0; headTarget = 0;     // heading at start = straight ahead
  lastImu = millis();
  startTime = millis();
  setState('A');
}

void loop() {
  updateImu();
  unsigned long now = millis();
  unsigned long inState = now - stateStart;

  switch (state) {
    case 'A': {   // approach: soft start up to APPROACH_DUTY, straight
      int d = 25 + (int)(inState / 20); if (d > APPROACH_DUTY) d = APPROACH_DUTY;
      driveStraight(d);
      if (pitchF > RAMP_ON_DEG) { angleSum = 0; angleN = 0; setState('C'); }
      if (inState > START_SAFETY_MS) { stopAll(); setState('E'); }
      break;
    }
    case 'C': {   // climb: power rises smoothly, heading hold
      long p = APPROACH_DUTY + (long)(CLIMB_DUTY - APPROACH_DUTY) * (long)inState / (long)CLIMB_RAMP_MS;
      if (p > CLIMB_DUTY) p = CLIMB_DUTY;
      driveStraight((int)p);
      if (inState > 300 && pitchF > RAMP_ON_DEG) { angleSum += pitchF; angleN++; }
      if (angleN > 0) rampAngle = angleSum / angleN;
      if (inState > CLIMB_MIN_MS && pitchF < TOP_FLAT_DEG) {
        if (condSince == 0) condSince = now;
        if (now - condSince >= TOP_FLAT_MS) { brake(); setState('T'); }
      } else condSince = 0;
      break;
    }
    case 'T':     // top: stop 4 s
      stopAll();
      if (inState >= TOP_HOLD_MS) { spinStartYaw = yawDeg; setState('S'); }
      break;
    case 'S': {   // spin 360 with soft start
      float turned = fabs(yawDeg - spinStartYaw);
      if (turned >= 360.0 - SPIN_EARLY_DEG || inState > SPIN_MAX_MS) { stopAll(); setState('W'); }
      else { int d = 15 + (int)(inState / 40); if (d > SPIN_DUTY) d = SPIN_DUTY; driveLeft(-d); driveRight(d); }  // v2: slower soft start (~1.2 s)
      break;
    }
    case 'W':     // pause, then keep the heading we have now
      stopAll();
      if (inState >= 500) { headTarget = yawDeg; sawDown = false; setState('D'); }
      break;
    case 'D': {   // down slowly, then a short flat run, then stop
      driveStraight(DOWN_DUTY);
      if (pitchF < DOWN_DEG) { sawDown = true; condSince = 0; }
      else if (sawDown && fabs(pitchF) < 4.0) {
        if (condSince == 0) condSince = now;
        if (now - condSince >= FLAT_END_MS) { stopAll(); setState('E'); }
      }
      if (inState > START_SAFETY_MS) { stopAll(); setState('E'); }
      break;
    }
    case 'E':
      stopAll();
      break;
  }

  if (now - lastLcd >= 400) {
    lastLcd = now;
    lcd.setCursor(0, 0);
    lcd.print("Ramp:"); lcd.print(rampAngle, 1); lcd.print((char)223);
    lcd.print(" M:"); lcd.print(state); lcd.print("   ");
    lcd.setCursor(0, 1);
    if (!imuOk) lcd.print("MPU ERR         ");
    else if (state == 'T') { lcd.print("STOP 4s "); lcd.print((TOP_HOLD_MS - min(inState, TOP_HOLD_MS)) / 1000.0, 1); lcd.print("s  "); }
    else if (state == 'S' || state == 'W') { lcd.print("Spin:"); lcd.print(fabs(yawDeg - spinStartYaw), 0); lcd.print((char)223); lcd.print("      "); }
    else { lcd.print("P:"); lcd.print(pitchF, 1); lcd.print(" H:"); lcd.print(YAW_SIGN * (yawDeg - headTarget), 0); lcd.print("   "); }
  }
}
