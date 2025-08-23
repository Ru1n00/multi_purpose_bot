#include <Servo.h>

Servo scanServo;

const int servoPin = 3;
const int fireSensorFront = A0;
const int fireSensorBack = A1;
const int fireThreshold = 500; // Adjust based on testing

// Motor driver pins
const int motorLeft1 = 4;
const int motorLeft2 = 5;
const int motorRight1 = 6;
const int motorRight2 = 7;

// Pump pin
const int pumpPin = 8;

// Fire detection variables
bool fireDetected = false;
int fireAngle = 90; // Default center
int maxFireValue = 0;

void setup() {
  Serial.begin(9600);
  scanServo.attach(servoPin);

  pinMode(motorLeft1, OUTPUT);
  pinMode(motorLeft2, OUTPUT);
  pinMode(motorRight1, OUTPUT);
  pinMode(motorRight2, OUTPUT);
  pinMode(pumpPin, OUTPUT);
  digitalWrite(pumpPin, LOW);
}

void loop() {
  if (!fireDetected) {
    fireDetected = scanForFire();
  } else {
    rotateTowardFire();
    moveTowardFire();
    extinguishFire();
    fireDetected = false;
    maxFireValue = 0;
  }

  delay(100);
}

bool scanForFire() {
  maxFireValue = 0;
  fireAngle = 90;

  for (int angle = 0; angle <= 180; angle += 10) {
    scanServo.write(angle);
    delay(300);

    int frontReading = analogRead(fireSensorFront);
    int backReading = analogRead(fireSensorBack);
    int combined = max(frontReading, backReading);

    Serial.print("Angle: "); Serial.print(angle);
    Serial.print(" | Front: "); Serial.print(frontReading);
    Serial.print(" | Back: "); Serial.print(backReading);
    Serial.print(" | Max: "); Serial.println(combined);

    if (combined > fireThreshold && combined > maxFireValue) {
      maxFireValue = combined;
      fireAngle = angle;
    }
  }

  return (maxFireValue > fireThreshold);
}

void rotateTowardFire() {
  if (fireAngle < 70) {
    Serial.println("Turning LEFT toward fire...");
    turnLeft();
    delay(500); // Adjust based on angle
    stopMotors();
  } else if (fireAngle > 110) {
    Serial.println("Turning RIGHT toward fire...");
    turnRight();
    delay(500); // Adjust based on angle
    stopMotors();
  } else {
    Serial.println("Fire is straight ahead.");
  }
}

void moveTowardFire() {
  Serial.println("Moving forward toward fire...");
  digitalWrite(motorLeft1, HIGH);
  digitalWrite(motorLeft2, LOW);
  digitalWrite(motorRight1, HIGH);
  digitalWrite(motorRight2, LOW);

  delay(2000); // Adjust based on distance
  stopMotors();
}

void extinguishFire() {
  Serial.println("Activating pump...");
  digitalWrite(pumpPin, HIGH);
  delay(3000); // Spray duration
  digitalWrite(pumpPin, LOW);
}

void stopMotors() {
  digitalWrite(motorLeft1, LOW);
  digitalWrite(motorLeft2, LOW);
  digitalWrite(motorRight1, LOW);
  digitalWrite(motorRight2, LOW);
}

void turnLeft() {
  digitalWrite(motorLeft1, LOW);
  digitalWrite(motorLeft2, HIGH);
  digitalWrite(motorRight1, HIGH);
  digitalWrite(motorRight2, LOW);
}

void turnRight() {
  digitalWrite(motorLeft1, HIGH);
  digitalWrite(motorLeft2, LOW);
  digitalWrite(motorRight1, LOW);
  digitalWrite(motorRight2, HIGH);
}
