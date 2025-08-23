#include <SPI.h>
#include <RF24.h>


RF24 radio(9, 10); // CE, CSN
const byte address[6] = "00001";

enum Mode { MANUAL, AVOID, FIRE };
Mode currentMode = MANUAL;

void setup() {
  Serial.begin(9600);
  radio.begin();
  radio.setPALevel(RF24_PA_LOW);
  radio.setChannel(110);
  radio.openWritingPipe(address);
  radio.openReadingPipe(1, address);
  radio.startListening();
}

void loop() {
  // Listen for incoming messages from ESP32
  if (radio.available()) {
    char text[32] = "";
    radio.read(&text, sizeof(text));
    String msg = String(text);
    
    Serial.println("Received from ESP32: " + msg);

    if (msg.startsWith("MODE:")) {
      String modeStr = msg.substring(5);
      if (modeStr == "MANUAL") currentMode = MANUAL;
      else if (modeStr == "AVOID") currentMode = AVOID;
      else if (modeStr == "FIRE") currentMode = FIRE;
    } else if (msg.startsWith("CMD:") && currentMode == MANUAL) {
      String command = msg.substring(4);
      handleManualCommand(command);
    }
  }

  // Run mode-specific logic
  switch (currentMode) {
    case MANUAL:
      // Wait for CMD from ESP32
      break;
    case AVOID:
      if (detectObstacle()) {
        sendAlert("ALERT:OBSTACLE");
      }
      break;
    case FIRE:
      if (detectFire()) {
        activatePump();
        sendAlert("ALERT:FIRE1");
      }
      break;
  }
}

void sendAlert(String alert) {
  radio.stopListening();
  bool ok = radio.write(alert.c_str(), alert.length() + 1);
  radio.startListening();

  if (ok) {
    Serial.println("Alert sent: " + alert);
  } else {
    Serial.println("Failed to send alert: " + alert);
  }
}

bool detectObstacle() {
  // Sonar logic here
  return false;
}

bool detectFire() {
  // Fire sensor logic here
  return false;
}

void activatePump() {
  // Relay control logic
}

void handleManualCommand(String cmd) {
  // Drive motors based on cmd: FORWARD, BACKWARD, LEFT, RIGHT, STOP
}
