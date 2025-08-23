#include <SPI.h>
#include <RF24.h>

RF24 radio(4, 5); // CE, CSN
const byte address[6] = "00001";

void setup() {
  // nrf24L01 transmitter
  Serial.begin(115200);
  radio.begin();
  radio.setPALevel(RF24_PA_LOW);
  radio.setChannel(100); // Avoid Wi-Fi overlap
  radio.openWritingPipe(address);
  radio.stopListening();
}

void loop() {
  const char text[] = "Hello from Esp!";
  bool success = radio.write(&text, sizeof(text));
  
  if (success) {
    Serial.println("Message sent successfully");
  } else {
    Serial.println("Failed to send message");
  }

  delay(1000);
  radio.startListening();
  if(radio.available()) {
    char text2[32] = "";
    radio.read(&text2, sizeof(text2));
    Serial.print("Received: ");
    Serial.println(text2);
  }
}
