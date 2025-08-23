#include <SPI.h>
#include <RF24.h>

RF24 radio(9, 10); // CE, CSN
const byte address[6] = "00001";

const int PUMP = 8;

void setup() {
  Serial.begin(9600);
  radio.begin();
  radio.setPALevel(RF24_PA_LOW);
  radio.setChannel(100);
  radio.openReadingPipe(1, address);
  radio.openWritingPipe(address);
  radio.startListening();

  pinMode(PUMP, OUTPUT);
}

void loop() {
  digitalWrite(PUMP, LOW);
  if (radio.available()) {
    char text[32] = "";
    radio.read(&text, sizeof(text));
    Serial.print("Received: ");
    Serial.println(text);

    radio.stopListening();
    const char text2[] = "Hello from Uno!";
    bool success = radio.write(&text2, sizeof(text2));
    radio.startListening();
  }
}
