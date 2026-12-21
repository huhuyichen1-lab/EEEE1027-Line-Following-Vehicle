# EEEE1027 – Line Following Vehicle (Group E2)

Arduino source code for the Autumn 2026 EEEE1027 Applied Electrical and Electronic Engineering:
Construction Project, University of Nottingham Malaysia.
Group E2: Hu Yichen, Wang Junrui.

All source files were recovered from archived copies of the project records and uploaded on
21 December 2026. The firmware was never read back from the Arduino, so exact identity with the
uploaded binaries cannot be proven. Only comments were edited (translated to English, headers
corrected); program logic is unchanged.

## Hardware

- Arduino Uno + LCD Keypad Shield (16x2 LCD; uses D4–D9, D10 backlight, A0 buttons)
- L298N dual H-bridge motor driver, four DC gear motors, four-wheel acrylic chassis
- Two 18650 Li-ion cells (series)
- Two home-made IR line sensors on Veroboard (IR LED, photodiode, LM358 transimpedance amplifier + comparator)
- HC-SR04 ultrasonic sensor (PW3 Task III), MPU-6050 IMU (PW3 Task II), HC-05 Bluetooth module (PW3 Task IV)

## Pin map (PW2–PW3)

| Arduino pin | Connection |
|---|---|
| A1 / A2 | L298N IN1 / IN2 (right-side motors) |
| A3 / A4 | L298N IN3 / IN4 (left-side motors) |
| A5 / D13 | Left / right IR sensor digital output (WHITE = HIGH, BLACK = LOW) |
| D2 / D3 | Task II: MPU-6050 software I2C (SDA D2, SCL D3) |
| D3 / D2 | Task III: HC-SR04 Trig D3, Echo D2 |
| D2 / D3 | Task IV: SoftwareSerial RX D2 ← HC-05 TX; TX D3 → 1 kΩ/2 kΩ divider → HC-05 RX |
| D4–D10, A0 | LCD Keypad Shield |
| D0 / D1 | Left free for USB upload |

ENA/ENB are tied to 5 V, so motor speed is set by software PWM on IN1–IN4 (20 ms period).
The three PW3 modules were connected one task at a time, never together.

## Programs

| Folder | Purpose | Status (reported) |
|---|---|---|
| `PW1_Old`, `PW1_New` | PW1 early versions: drive forward 10 s with `delay()` | Development versions |
| `PW1_Final` | PW1: drive forward ~10 s, LCD shows elapsed seconds | PW1 Tasks III–V passed, 28 Oct |
| `PW2/PW2_LineFollow_final_20Nov` | PW2 line following, finish-line stop, LCD time and estimated distance | Track Challenge 1 demonstration, 20 Nov |
| `PW2/history/` | PW2 development versions v1–v7 and LCD test | History only (v7 not confirmed as uploaded) |
| `PW3/PW3_Task1_v3` | Task I: line following, stop 3 s at estimated 20 cm, LCD time/distance | Verified 1 Dec |
| `PW3/PW3_Task2_blind_v2` | Task II: MPU-6050 pitch and gyro heading hold, stop 4 s at ramp top, rotate 360° | Verified 3 Dec |
| `PW3/PW3_Task3_stop_v5` | Task III: HC-SR04 stop below 10 cm, continue when obstacle removed | Verified 1 Dec |
| `PW3/PW3_Task4_BT_drive_v1` | Task IV: HC-05 Bluetooth control with single letters F/B/L/R/S | Verified 1 Dec |
| `PW3/tests/` | IR, motor and MPU-6050 test programs | Bench tests |

The four PW3 tasks are separate programs and were demonstrated separately.

## Notes on estimated values

- Distance shown on the LCD is estimated as speed × time. `V_CM_PER_S` (20.0 in PW2, 19.0 in PW3 Task I) was not calibrated.
- The rotary encoder modules were not used in this project.
