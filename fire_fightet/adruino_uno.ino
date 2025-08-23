#include <SPI.h>
#include <RF24.h>
#include <Servo.h>

RF24 radio(9, 10); // CE, CSN
const byte address[6] = "00001";

Servo scanServo;

enum Mode { MANUAL, AVOID, FIRE };
Mode currentMode = MANUAL;

// Pin Definitions
const int fireFrontPin = A0;
const int fireBackPin = A1;
const int sonarTrigPin = A2;
const int smokePin = A3;
const int servoPin = 3;
const int pumpPin = 8;
const int motorPins[] = {5, 4, 6, 7}; // IN1, IN2, IN3, IN4

void setup() {
  Serial.begin(9600);
  radio.begin();
  radio.setPALevel(RF24_PA_LOW);
  radio.setChannel(100);
  radio.openWritingPipe(address);
  radio.openReadingPipe(1, address);
  radio.startListening();

  scanServo.attach(servoPin);
  pinMode(pumpPin, OUTPUT);
  for (int i = 0; i < 4; i++) pinMode(motorPins[i], OUTPUT);
  pinMode(sonarTrigPin, OUTPUT);
}

void loop() {
  if (radio.available()) {
    char text[32] = "";
    radio.read(&text, sizeof(text));
    String msg = String(text);

    if (msg.startsWith("MODE:")) {
      String modeStr = msg.substring(5);
      if (modeStr == "MANUAL") currentMode = MANUAL;
      else if (modeStr == "AVOID") currentMode = AVOID;
      else if (modeStr == "FIRE") currentMode = FIRE;
    } else if (msg.startsWith("CMD:") && currentMode == MANUAL) {
      handleManualCommand(msg.substring(4));
    }
  }

  switch (currentMode) {
    case MANUAL:
      // Wait for CMD from ESP32
      break;
    case AVOID:
      obstacleAvoidance();
      break;
    case FIRE:
      fireFighting();
      break;
  }
}

void handleManualCommand(String cmd) {
  if (cmd == "FORWARD") moveMotors(HIGH, LOW, HIGH, LOW);
  else if (cmd == "BACKWARD") moveMotors(LOW, HIGH, LOW, HIGH);
  else if (cmd == "LEFT") moveMotors(LOW, HIGH, HIGH, LOW);
  else if (cmd == "RIGHT") moveMotors(HIGH, LOW, LOW, HIGH);
  else if (cmd == "STOP") moveMotors(LOW, LOW, LOW, LOW);
}

void moveMotors(int in1, int in2, int in3, int in4) {
  digitalWrite(motorPins[0], in1);
  digitalWrite(motorPins[1], in2);
  digitalWrite(motorPins[2], in3);
  digitalWrite(motorPins[3], in4);
}

void obstacleAvoidance() {
  for (int angle = 45; angle <= 135; angle += 15) {
    scanServo.write(angle);
    delay(200);
    long distance = readSonar();
    if (distance < 20) {
      sendAlert("ALERT:OBSTACLE");
      moveMotors(LOW, HIGH, LOW, HIGH); // Backward
      delay(500);
      moveMotors(HIGH, LOW, LOW, HIGH); // Turn
      delay(500);
      break;
    }
  }
}

long readSonar() {
  pinMode(sonarTrigPin, OUTPUT);
  digitalWrite(sonarTrigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(sonarTrigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(sonarTrigPin, LOW);
  pinMode(sonarTrigPin, INPUT);
  long duration = pulseIn(sonarTrigPin, HIGH);
  return duration / 58; // Convert to cm
}

void fireFighting() {
  int fireFront = analogRead(fireFrontPin);
  int fireBack = analogRead(fireBackPin);
  int smoke = analogRead(smokePin);

  if (fireFront > 500 || fireBack > 500 || smoke > 500) {
    sendAlert("ALERT:FIRE");
    digitalWrite(pumpPin, HIGH);
    scanServo.write(90); delay(1000);
    scanServo.write(45); delay(1000);
    scanServo.write(135); delay(1000);
    digitalWrite(pumpPin, LOW);
  }
}

void sendAlert(String alert) {
  radio.stopListening();
  radio.write(alert.c_str(), alert.length() + 1);
  radio.startListening();
}
