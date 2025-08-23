#include <SPI.h>
#include <RF24.h>
#include <WiFi.h>
#include <HTTPClient.h>

// --- Wi-Fi Configuration ---
const char* ssid = "Ruhul";
const char* password = "123456789";

// --- NRF24L01 Radio Configuration ---
RF24 radio(4, 5); // CE, CSN
const byte address[6] = "00001";

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32 Receiver Initializing...");

  // --- Connect to Wi-Fi ---
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // --- Initialize NRF24L01 Radio as Receiver ---
  radio.begin();
  radio.setPALevel(RF24_PA_LOW);
  radio.setChannel(100); // Must be the same channel as the transmitter
  radio.openReadingPipe(1, address); // Use pipe 1 for receiving
  radio.startListening();
  Serial.println("NRF24L01 Radio Initialized. Listening for messages...");
}

void loop() {
  // Check if there is a message from the bot
  if (radio.available()) {
    char text[32] = ""; // Buffer to hold the incoming message
    radio.read(&text, sizeof(text));
    Serial.print("Received message: ");
    Serial.println(text);

    // Compare the received text and call the appropriate API
    if (strcmp(text, "fire") == 0) {
      callApi("http://bot.eruditech.com/fire_alert");
    } else if (strcmp(text, "extinguished") == 0) {
      callApi("http://bot.eruditech.com/fire_extinguished");
    }
  }
}

// --- Function to make the API call ---
void callApi(String url) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;

    Serial.print("Making API call to: ");
    Serial.println(url);
    
    http.begin(url); // Specify the URL
    int httpCode = http.GET(); // Make the request

    if (httpCode > 0) { // Check for the returning code
      String payload = http.getString();
      Serial.print("HTTP Response code: ");
      Serial.println(httpCode);
      Serial.print("Response payload: ");
      Serial.println(payload);
    } else {
      Serial.print("Error on HTTP request. Code: ");
      Serial.println(httpCode);
    }

    http.end(); // Free the resources
  } else {
    Serial.println("WiFi Disconnected. Cannot make API call.");
  }
}