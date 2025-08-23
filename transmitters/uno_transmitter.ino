#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10); // CE, CSN
const byte address[6] = "00001";

const int PUMP = 8;

void setup() {
  // nrf24L01 transmitter
  Serial.begin(9600);
  radio.begin();
  radio.setPALevel(RF24_PA_LOW);
  radio.setChannel(100); // Avoid Wi-Fi overlap
  radio.openWritingPipe(address);
  radio.stopListening();

  pinMode(PUMP, OUTPUT);

}

void loop() {
  digitalWrite(PUMP, LOW);

  const char text[] = "Hello from Uno!";
  bool success = radio.write(&text, sizeof(text));
  
  if (success) {
    Serial.println("Message sent successfully");
  } else {
    Serial.println("Failed to send message");
  }

  delay(1000);
}
