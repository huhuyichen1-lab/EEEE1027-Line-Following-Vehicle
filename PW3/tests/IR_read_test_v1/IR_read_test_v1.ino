// IR_read_test_v1 - print what Arduino actually reads from the two IR sensors
// Pins (same as v6): Left IR -> A5, Right IR -> D13
const int SENSOR_LEFT  = A5;
const int SENSOR_RIGHT = 13;

void setup() {
  Serial.begin(9600);            // must match Serial Monitor baud rate
  pinMode(SENSOR_LEFT, INPUT);
  pinMode(SENSOR_RIGHT, INPUT);
}

void loop() {
  Serial.print("L=");
  Serial.print(digitalRead(SENSOR_LEFT));   // 1 = white, 0 = black
  Serial.print("  R=");
  Serial.println(digitalRead(SENSOR_RIGHT));
  delay(50);                     // about 20 readings per second
}
