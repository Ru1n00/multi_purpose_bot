// Define the motor control pins
const int LeftMotorForward = 5;
const int LeftMotorBackward = 4;
const int RightMotorForward = 7;
const int RightMotorBackward = 6;

const int PUMP = 8;

char command; // Variable to store the received command

void setup() {
  // Set all motor control pins as outputs
  pinMode(LeftMotorForward, OUTPUT);
  pinMode(LeftMotorBackward, OUTPUT);
  pinMode(RightMotorForward, OUTPUT);
  pinMode(RightMotorBackward, OUTPUT);
  pinMode(PUMP, OUTPUT);

  // Start serial communication for Bluetooth
  // The default baud rate for many Bluetooth modules is 9600
  Serial.begin(9600);
}

void loop() {
  digitalWrite(PUMP, LOW);
  // Check if data is available from the Bluetooth module
  if (Serial.available() > 0) {
    command = Serial.read(); // Read the incoming character

    // Stop the motors by default
    stopMotors();

    // Change motor direction based on the received command
    switch (command) {
      case 'F':
        moveForward();
        break;
      case 'B':
        moveBackward();
        break;
      case 'L':
        turnLeft();
        break;
      case 'R':
        turnRight();
        break;
    }
  }
}

// --- Provided Motor Control Functions ---

void moveForward() {
  // Right Wheel Forward
  digitalWrite(LeftMotorForward, HIGH);
  digitalWrite(LeftMotorBackward, LOW);
  // Left Wheel Forward
  digitalWrite(RightMotorForward, HIGH);
  digitalWrite(RightMotorBackward, LOW);
}

void moveBackward() {
  // Right Wheel Backward
  digitalWrite(LeftMotorForward, LOW);
  digitalWrite(LeftMotorBackward, HIGH);
  // Left Wheel Backward
  digitalWrite(RightMotorForward, LOW);
  digitalWrite(RightMotorBackward, HIGH);
}

void turnRight() {
  // Right Wheel Backward
  digitalWrite(LeftMotorForward, HIGH);
  digitalWrite(LeftMotorBackward, LOW);
  // Left Wheel Forward
  digitalWrite(RightMotorForward, LOW);
  digitalWrite(RightMotorBackward, HIGH);
}

void turnLeft() {
  // Right Wheel Forward
  digitalWrite(LeftMotorForward, LOW);
  digitalWrite(LeftMotorBackward, HIGH);
  // Left Wheel Forward
  digitalWrite(RightMotorForward, HIGH);
  digitalWrite(RightMotorBackward, LOW);
}

void stopMotors() {
  // Stop both wheels
  digitalWrite(LeftMotorForward, LOW);
  digitalWrite(LeftMotorBackward, LOW);
  digitalWrite(RightMotorForward, LOW);
  digitalWrite(RightMotorBackward, LOW);
}