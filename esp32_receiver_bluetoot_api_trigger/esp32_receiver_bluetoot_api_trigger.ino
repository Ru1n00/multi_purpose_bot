#include <SPI.h>
#include <RF24.h>
#include "BluetoothSerial.h"

RF24 radio(4, 5); // CE, CSN
BluetoothSerial SerialBT;
const byte address[6] = "00001";

void setup() {
  Serial.begin(115200);
  SerialBT.begin("ESP32-Bot");
  radio.begin();
  delay(50);
  radio.setPALevel(RF24_PA_LOW);
  radio.setChannel(110);
  radio.openReadingPipe(1, address);
  radio.openWritingPipe(address);
  radio.startListening();
}

void loop() {
  // Receive alerts from Uno
  if (radio.available()) {
    char text[32];
    memset(text, 0, sizeof(text));
    radio.read(&text, sizeof(text));
    String msg = String(text);
    Serial.println("Received from Uno: " + msg);
    handleIncomingAlert(msg);
  }

  // Receive Bluetooth commands
  // if (SerialBT.available()) {
  //   String btMsg = SerialBT.readStringUntil('\n');
  //   Serial.println("Bluetooth command: " + btMsg);
  //   sendToUno(btMsg); // e.g., CMD:FORWARD or MODE:FIRE
  // }
  static String btBuffer = "";
  while (SerialBT.available()) {
    char c = SerialBT.read();
    if (c == '\n') {
      btBuffer.trim();
      if (btBuffer.startsWith("CMD:") || btBuffer.startsWith("MODE:")) {
        Serial.println("Bluetooth command: " + btBuffer);
        sendToUno(btBuffer);
      }
      btBuffer = "";
    } else {
      btBuffer += c;
    }
  }
}

void sendToUno(String msg) {
  radio.stopListening();
  bool ok = radio.write(msg.c_str(), msg.length() + 1);
  if (ok) {
    Serial.println("Sent to Uno: " + msg);
  } else {
    Serial.println("Failed to send to Uno");
  }
  radio.startListening();
}

void handleIncomingAlert(String alert) {
  if (alert.startsWith("ALERT:")) {
    // Trigger API call here
    Serial.println("Triggering API for: " + alert);
    // sendAlertToBackend(alert);
  }
}
