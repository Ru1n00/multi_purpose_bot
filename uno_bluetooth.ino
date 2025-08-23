
const int PUMP = 8;

void setup() {
  pinMode(PUMP, OUTPUT);
  Serial.begin(9600); // Serial Monitor
  Serial.println("Bluetooth Test Ready");
}

void loop() {
  digitalWrite(PUMP, LOW);
  if (Serial.available()) {
    char c = Serial.read();
    Serial.print("Received via Bluetooth: ");
    Serial.println(c);
  }
}
