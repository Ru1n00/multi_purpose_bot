#include <Servo.h>

// -- Pin Configuration --
// Motor Driver (L298N or similar)
const int LeftMotorForward = 5; 
const int LeftMotorBackward = 4; 
const int RightMotorForward = 7; 
const int RightMotorBackward = 6;

// Servo for water pipe
const int SERVO_PIN = 3;

// Water pump relay
const int PUMP_RELAY_PIN = 8;

// Flame Sensors (Analog) - Updated pins as per your code
const int FRONT_FLAME_SENSOR_PIN = A5;
const int BACK_FLAME_SENSOR_PIN = A4;

// -- Threshold Configuration --
// ** IMPORTANT LOGIC UPDATE **
// This code now assumes a LOWER analog value from the sensor means a flame is detected.
// No Fire = High Value (~1023), Strong Fire = Low Value (~0-100).
// You MUST calibrate these values by watching the Serial Monitor.
const int FIRE_DETECTED_THRESHOLD = 800;      // Analog value BELOW which fire is considered present.

// ** CALIBRATION CRITICAL **
// This value determines how close the bot gets to the fire.
// If the bot stops TOO FAR away, DECREASE this value.
// If the bot gets TOO CLOSE, INCREASE this value.
const int SAFE_DISTANCE_THRESHOLD = 50;      // Analog value indicating the bot is very close to the fire.

// -- Servo Configuration --
const int SERVO_LEFT_ANGLE = 135; // Angle for servo to point left
const int SERVO_CENTER_ANGLE = 90;  // Angle for servo to be centered
const int SERVO_RIGHT_ANGLE = 45; // Angle for servo to point right
const int SERVO_SWEEP_DELAY = 500; // Milliseconds to wait at each servo position

// Create a Servo object
Servo pipeServo;

void setup() {
  // Initialize Serial Monitor for debugging
  Serial.begin(9600);
  Serial.println("Firefighter Bot Initializing...");

  // Set motor driver pins as outputs
  pinMode(LeftMotorForward, OUTPUT);
  pinMode(LeftMotorBackward, OUTPUT);
  pinMode(RightMotorForward, OUTPUT);
  pinMode(RightMotorBackward, OUTPUT);

  // Set pump relay pin as an output
  pinMode(PUMP_RELAY_PIN, OUTPUT);
  // Ensure pump is off initially
  digitalWrite(PUMP_RELAY_PIN, LOW);

  // Attach the servo to its pin and set to center position
  pipeServo.attach(SERVO_PIN);
  pipeServo.write(SERVO_CENTER_ANGLE);

  Serial.println("Initialization Complete. Ready for duty.");
}

void loop() {
  // The main loop will continuously call the fireFighterMode function.
  // In a more complex robot, you might have a switch-case here to select different modes.
  fireFighterMode();
  delay(100); // Small delay to prevent serial spamming and jitter
}

/**
 * @brief Main operational function for the firefighter mode.
 * Reads sensors and decides the robot's action based on fire detection.
 */
void fireFighterMode() {
  // Read the analog values from the flame sensors
  int frontFireValue = analogRead(FRONT_FLAME_SENSOR_PIN);
  int backFireValue = analogRead(BACK_FLAME_SENSOR_PIN);

  // Print sensor values for debugging
  Serial.print("Front Sensor: ");
  Serial.print(frontFireValue);
  Serial.print(" | Back Sensor: ");
  Serial.println(backFireValue);

  // --- Decision Logic ---
  // A fire is detected if the sensor value drops BELOW the threshold.
  bool frontFireDetected = frontFireValue < FIRE_DETECTED_THRESHOLD;
  bool backFireDetected = backFireValue < FIRE_DETECTED_THRESHOLD;

  if (frontFireDetected) {
    // Priority 1: Fire detected in the front (or both front and back)
    Serial.println("Action: Front fire detected! Engaging.");
    handleFrontFire();
  } else if (backFireDetected) {
    // Priority 2: Fire detected only in the back
    Serial.println("Action: Back fire detected! Repositioning.");
    // Rotate 180 degrees to face the fire
    rotate180();
    // After rotating, the back fire is now at the front. Handle it.
    handleFrontFire();
  } else {
    // No fire detected
    Serial.println("Status: All clear. Standing by.");
    stopMotors();
    // Ensure pump is off and servo is centered if no fire is found
    digitalWrite(PUMP_RELAY_PIN, LOW);
    pipeServo.write(SERVO_CENTER_ANGLE);
  }
}

/**
 * @brief Handles the procedure for approaching and extinguishing a fire detected by the front sensor.
 */
void handleFrontFire() {
  // Approach the fire. The sensor value will get lower as the bot gets closer.
  // Move forward as long as the value is HIGHER than the safe distance threshold.
  Serial.println("  -> Approaching fire...");
  while (analogRead(FRONT_FLAME_SENSOR_PIN) > SAFE_DISTANCE_THRESHOLD) {
    moveForward();
    // Continuously check if fire is still present while approaching
    if (analogRead(FRONT_FLAME_SENSOR_PIN) > FIRE_DETECTED_THRESHOLD) {
        Serial.println("  -> Fire extinguished while approaching. Stopping.");
        stopMotors();
        return; // Exit the function if fire is gone
    }
  }

  // Stop the robot once it's at a safe distance
  Serial.println("  -> Safe distance reached. Stopping motors.");
  stopMotors();
  
  // Extinguish the fire
  extinguishFire();
}


/**
 * @brief Activates the pump and sweeps the servo to put out a fire.
 * Continues until the front sensor no longer detects a fire.
 */
void extinguishFire() {
  Serial.println("  -> Extinguishing fire procedure started.");
  // Turn on the water pump
  digitalWrite(PUMP_RELAY_PIN, HIGH);

  // Loop as long as fire is detected (value is below the threshold)
  while (analogRead(FRONT_FLAME_SENSOR_PIN) < FIRE_DETECTED_THRESHOLD) {
    Serial.println("    -> Sweeping servo...");
    // Sweep servo from left to right and back
    pipeServo.write(SERVO_LEFT_ANGLE);
    delay(SERVO_SWEEP_DELAY);
    pipeServo.write(SERVO_CENTER_ANGLE);
    delay(SERVO_SWEEP_DELAY);
    pipeServo.write(SERVO_RIGHT_ANGLE);
    delay(SERVO_SWEEP_DELAY);
    pipeServo.write(SERVO_CENTER_ANGLE);
    delay(SERVO_SWEEP_DELAY);
  }

  // Once the loop finishes, the fire is extinguished
  Serial.println("  -> Fire extinguished! Ceasing operations.");
  // Turn off the water pump
  digitalWrite(PUMP_RELAY_PIN, LOW);
  // Center the servo
  pipeServo.write(SERVO_CENTER_ANGLE);
  // Stop motors as a final safety measure
  stopMotors();
}


// --- Basic Movement Functions ---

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
  digitalWrite(LeftMotorForward, LOW);
  digitalWrite(LeftMotorBackward, HIGH);
  // Left Wheel Forward
  digitalWrite(RightMotorForward, HIGH);
  digitalWrite(RightMotorBackward, LOW);
}

void turnLeft() {
  // Right Wheel Forward
  digitalWrite(LeftMotorForward, HIGH);
  digitalWrite(LeftMotorBackward, LOW);
  // Left Wheel Backward
  digitalWrite(RightMotorForward, LOW);
  digitalWrite(RightMotorBackward, HIGH);
}

void stopMotors() {
  // Stop both wheels
  digitalWrite(LeftMotorForward, LOW);
  digitalWrite(LeftMotorBackward, LOW);
  digitalWrite(RightMotorForward, LOW);
  digitalWrite(RightMotorBackward, LOW);
}

/**
 * @brief Performs a 180-degree turn.
 * Note: The delay value needs to be calibrated for your specific robot.
 */
void rotate180() {
    Serial.println("  -> Executing 180-degree turn.");
    turnRight(); // Or turnLeft()
    delay(1200); // Adjust this value until the robot turns ~180 degrees
    stopMotors();
    delay(200); // Brief pause after turning
}
