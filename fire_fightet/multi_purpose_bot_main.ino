#include <Servo.h>
#include <NewPing.h>
#include <SPI.h>
#include <RF24.h>

// --- Pin Configuration (Consistent Across All Modes) ---
// Motor Driver (L298N)
const int LeftMotorForward = 5;
const int LeftMotorBackward = 4;
const int RightMotorForward = 7;
const int RightMotorBackward = 6;

// Servo Motor
const int SERVO_PIN = 3;

// Water Pump Relay
const int PUMP = 8;

// Flame Sensors (Analog)
const int FRONT_FLAME_SENSOR_PIN = A5;
const int BACK_FLAME_SENSOR_PIN = A4;

// Ultrasonic Sensor Pins
const int trig_pin = A1;
const int echo_pin = A2;

// NRF24L01 Radio Pins & Address
RF24 radio(9, 10); // CE, CSN
const byte address[6] = "00001";


// --- Mode & State Variables ---
char currentMode = '1'; // Start in Manual Control mode
char manualCommand;     // Stores command for manual mode ('F', 'B', 'L', 'R')
bool fireAlertSent = false; // Flag to track if fire alert has been sent


// --- Fire Fighter Mode Specific Constants & Variables ---
const int FIRE_DETECTED_THRESHOLD = 400;
const int SAFE_DISTANCE_THRESHOLD = 50;
const int SERVO_LEFT_ANGLE = 135;
const int SERVO_CENTER_ANGLE = 90;
const int SERVO_RIGHT_ANGLE = 45;
const int SERVO_SWEEP_DELAY = 500;


// --- Obstacle Avoidance Mode Specific Constants & Variables ---
#define maximum_distance 200
boolean goesForward = false;
int distance = 100;


// --- Library Object Initialization ---
Servo servo; // Single servo object for all modes
NewPing sonar(trig_pin, echo_pin, maximum_distance);


// =========================================================================
// SETUP FUNCTION - COMBINED INITIALIZATION
// =========================================================================
void setup() {
  // Start Serial for Bluetooth communication and debugging
  Serial.begin(9600);
  Serial.println("Bot Initializing...");

  // Set all motor control pins as outputs
  pinMode(LeftMotorForward, OUTPUT);
  pinMode(LeftMotorBackward, OUTPUT);
  pinMode(RightMotorForward, OUTPUT);
  pinMode(RightMotorBackward, OUTPUT);

  // Set pump pin as an output and ensure it's off
  pinMode(PUMP, OUTPUT);
  digitalWrite(PUMP, LOW);

  // Attach the servo to its pin
  servo.attach(SERVO_PIN);
  servo.write(90); // Start centered

  // <<< NEW: Initialize NRF24L01 Radio as Transmitter >>>
  radio.begin();
  radio.setPALevel(RF24_PA_LOW);
  radio.setChannel(100); // Use a channel away from common Wi-Fi
  radio.openWritingPipe(address);
  radio.stopListening();
  Serial.println("NRF24L01 Radio Initialized.");

  // Initial distance readings (from original obstacle avoidance setup)
  delay(2000);
  distance = obstacle_readPing();
  delay(100);
  distance = obstacle_readPing();
  delay(100);
  distance = obstacle_readPing();
  delay(100);
  distance = obstacle_readPing();
  delay(100);
  
  Serial.println("Initialization Complete. Mode: Manual Control");
}


// =========================================================================
// MAIN LOOP - MODE SWITCHER
// =========================================================================
void loop() {
  // Check for incoming data from Bluetooth
  if (Serial.available() > 0) {
    char receivedChar = Serial.read();

    // Check if the received data is a mode-switching command
    if (receivedChar == '1' || receivedChar == '2' || receivedChar == '3') {
      currentMode = receivedChar;
      common_stopMotors(); // Stop the bot when changing modes
      Serial.print("Mode switched to: ");
      if(currentMode == '1') Serial.println("Manual Control");
      if(currentMode == '2') Serial.println("Fire Fighter");
      if(currentMode == '3') Serial.println("Obstacle Avoidance");
    } else {
      // If not a mode switch, assume it's a command for manual mode
      manualCommand = receivedChar;
    }
  }

  // Execute the function for the currently selected mode
  switch (currentMode) {
    case '1':
      runManualMode();
      break;
    case '2':
      runFireFighterMode();
      break;
    case '3':
      runObstacleAvoidanceMode();
      break;
  }
}

// =========================================================================
// NRF24L01 RADIO SEND FUNCTION
// =========================================================================
void sendRadioMessage(const char* message) {
  if (radio.write(message, strlen(message) + 1)) {
    Serial.print("Radio message sent: ");
    Serial.println(message);
  } else {
    Serial.println("Failed to send radio message.");
  }
}

// =========================================================================
// MODE 1: MANUAL CONTROL
// =========================================================================
void runManualMode() {
  digitalWrite(PUMP, LOW); // Ensure pump is always off in this mode

  // Only execute if a new command has been received
  if (manualCommand) {
    switch (manualCommand) {
      case 'F':
        common_moveForward();
        break;
      case 'B':
        common_moveBackward();
        break;
      case 'L':
        common_turnLeft();
        break;
      case 'R':
        common_turnRight();
        break;
      default:
        // If any other character is received, stop.
        common_stopMotors();
        break;
    }
    manualCommand = 0; // Reset command after execution to prevent repeated action
  }
}


// =========================================================================
// MODE 2: FIRE FIGHTER
// =========================================================================
void runFireFighterMode() {
  int frontFireValue = analogRead(FRONT_FLAME_SENSOR_PIN);
  int backFireValue = analogRead(BACK_FLAME_SENSOR_PIN);

  bool frontFireDetected = frontFireValue < FIRE_DETECTED_THRESHOLD;
  bool backFireDetected = backFireValue < FIRE_DETECTED_THRESHOLD;

  if (frontFireDetected || backFireDetected) {
    // <<< Send "fire" alert only once per incident >>>
    if (!fireAlertSent) {
      sendRadioMessage("fire");
      fireAlertSent = true;
    }
    
    if (frontFireDetected) {
      handleFrontFire();
    } else if (backFireDetected) {
      rotate180();
      handleFrontFire();
    }
  } else {
    // If no fire is detected, reset everything
    common_stopMotors();
    digitalWrite(PUMP, LOW);
    servo.write(SERVO_CENTER_ANGLE);
    // Reset the alert flag if there's no fire, allowing new alerts
    fireAlertSent = false; 
  }
  delay(100); // Small delay from original firefighter loop
}

void handleFrontFire() {
  while (analogRead(FRONT_FLAME_SENSOR_PIN) > SAFE_DISTANCE_THRESHOLD) {
    common_moveForward();
    Serial.println("Moving forward");
    if (analogRead(FRONT_FLAME_SENSOR_PIN) > FIRE_DETECTED_THRESHOLD) {
        common_stopMotors();
        sendRadioMessage("extinguished");
        return;
    }
  }
  common_stopMotors();
  extinguishFire();
}

void extinguishFire() {
  digitalWrite(PUMP, HIGH);
  while (analogRead(FRONT_FLAME_SENSOR_PIN) < FIRE_DETECTED_THRESHOLD) {
    servo.write(SERVO_LEFT_ANGLE);
    delay(SERVO_SWEEP_DELAY);
    servo.write(SERVO_CENTER_ANGLE);
    delay(SERVO_SWEEP_DELAY);
    servo.write(SERVO_RIGHT_ANGLE);
    delay(SERVO_SWEEP_DELAY);
    servo.write(SERVO_CENTER_ANGLE);
    delay(SERVO_SWEEP_DELAY);
    Serial.println("Extinguishing");
  }
  // <<< Fire is out, send "extinguished" message >>>
  sendRadioMessage("extinguished");

  digitalWrite(PUMP, LOW);
  servo.write(SERVO_CENTER_ANGLE);
  common_stopMotors();
}

void rotate180() {
    common_turnRight();
    delay(1100);
    common_stopMotors();
    delay(200);
}


// =========================================================================
// MODE 3: OBSTACLE AVOIDANCE
// =========================================================================
void runObstacleAvoidanceMode() {
  digitalWrite(PUMP, LOW); // Ensure pump is always off in this mode
  int distanceRight = 0;
  int distanceLeft = 0;
  delay(50);

  if (distance <= 20) {
    obstacle_stopMotors();
    delay(300);
    obstacle_moveBackward();
    delay(400);
    obstacle_stopMotors();
    delay(300);
    distanceRight = obstacle_lookRight();
    delay(300);
    distanceLeft = obstacle_lookLeft();
    delay(300);

    if (distance >= distanceLeft) { 
      obstacle_turnRight();
      obstacle_stopMotors();
    } else {
      obstacle_turnLeft();
      obstacle_stopMotors();
    }
  } else {
    obstacle_moveForward();
  }
  distance = obstacle_readPing();
}

// --- DUPLICATE FUNCTIONS FOR OBSTACLE AVOIDANCE (to preserve original logic) ---

int obstacle_lookRight() {
  servo.write(10);
  delay(500);
  int distance = obstacle_readPing();
  delay(100);
  servo.write(90);
  return distance;
}

int obstacle_lookLeft() {
  servo.write(170);
  delay(500);
  int distance = obstacle_readPing();
  delay(100);
  servo.write(90);
  return distance;
  delay(100);
}

int obstacle_readPing() {
  delay(70);
  int cm = sonar.ping_cm();
  if (cm == 0) {
    cm = 250;
  }
  return cm;
}

void obstacle_stopMotors() {
  digitalWrite(RightMotorForward, LOW);
  digitalWrite(LeftMotorForward, LOW);
  digitalWrite(RightMotorBackward, LOW);
  digitalWrite(LeftMotorBackward, LOW);
}

void obstacle_moveForward() {
  if (!goesForward) {
    goesForward = true;
    digitalWrite(LeftMotorForward, HIGH);
    digitalWrite(RightMotorForward, HIGH);
    digitalWrite(LeftMotorBackward, LOW);
    digitalWrite(RightMotorBackward, LOW);
  }
}

void obstacle_moveBackward() {
  goesForward = false;
  digitalWrite(LeftMotorBackward, HIGH);
  digitalWrite(RightMotorBackward, HIGH);
  digitalWrite(LeftMotorForward, LOW);
  digitalWrite(RightMotorForward, LOW);
}

void obstacle_turnRight() {
  digitalWrite(LeftMotorForward, HIGH);
  digitalWrite(RightMotorBackward, HIGH);
  digitalWrite(LeftMotorBackward, LOW);
  digitalWrite(RightMotorForward, LOW);
  delay(500);
  digitalWrite(LeftMotorForward, HIGH);
  digitalWrite(RightMotorForward, HIGH);
  digitalWrite(LeftMotorBackward, LOW);
  digitalWrite(RightMotorBackward, LOW);
}

void obstacle_turnLeft() {
  digitalWrite(LeftMotorBackward, HIGH);
  digitalWrite(RightMotorForward, HIGH);
  digitalWrite(LeftMotorForward, LOW);
  digitalWrite(RightMotorBackward, LOW);
  delay(500);
  digitalWrite(LeftMotorForward, HIGH);
  digitalWrite(RightMotorForward, HIGH);
  digitalWrite(LeftMotorBackward, LOW);
  digitalWrite(RightMotorBackward, LOW);
}


// =========================================================================
// COMMON MOVEMENT FUNCTIONS (for Manual and Fire Fighter Modes)
// =========================================================================
void common_moveForward() {
  digitalWrite(LeftMotorForward, HIGH);
  digitalWrite(LeftMotorBackward, LOW);
  digitalWrite(RightMotorForward, HIGH);
  digitalWrite(RightMotorBackward, LOW);
}

void common_moveBackward() {
  digitalWrite(LeftMotorForward, LOW);
  digitalWrite(LeftMotorBackward, HIGH);
  digitalWrite(RightMotorForward, LOW);
  digitalWrite(RightMotorBackward, HIGH);
}

void common_turnRight() {
  digitalWrite(LeftMotorForward, HIGH);
  digitalWrite(LeftMotorBackward, LOW);
  digitalWrite(RightMotorForward, LOW);
  digitalWrite(RightMotorBackward, HIGH);
}

void common_turnLeft() {
  digitalWrite(LeftMotorForward, LOW);
  digitalWrite(LeftMotorBackward, HIGH);
  digitalWrite(RightMotorForward, HIGH);
  digitalWrite(RightMotorBackward, LOW);
}

void common_stopMotors() {
  digitalWrite(LeftMotorForward, LOW);
  digitalWrite(LeftMotorBackward, LOW);
  digitalWrite(RightMotorForward, LOW);
  digitalWrite(RightMotorBackward, LOW);
}