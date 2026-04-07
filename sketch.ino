#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "DHT.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// Pins
#define DHTPIN 15
#define DHTTYPE DHT22
#define LDR_PIN 35
#define PUMP_PIN 2

// OLED Setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

DHT dht(DHTPIN, DHTTYPE);

// Network & API Keys
const char* ssid = "Wokwi-GUEST";
const char* password = "";
String weatherApiKey = "8b940b956f9aaae29f34ad91d1559448"; // <-- Paste Weather Key
String city = "Hamirpur,IN"; 

// Firebase Setup (Make sure it ends in .json)
// Example: "https://your-project-default-rtdb.firebaseio.com/sensor_data.json"
String firebaseUrl = "https://smart-irrigation-9866c-default-rtdb.firebaseio.com/sensor_data.json"; // <-- Paste Firebase URL + /sensor_data.json

// System Variables
String weatherCondition = "Clear"; 
float simulatedMoisture = 1000.0; // Starting moisture (0 = bone dry, 4095 = flooded)
const int dryThreshold = 1500;
const int daylightThreshold = 2000; 

// Timers
unsigned long lastWeatherCheck = 0;
unsigned long lastFirebaseUpdate = 0;
const unsigned long weatherCheckInterval = 60000; 
const unsigned long firebaseUpdateInterval = 5000; // Send to cloud every 5 seconds

void setup() {
  Serial.begin(115200);
  pinMode(PUMP_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, LOW); 
  dht.begin();

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED failed!");
    for(;;); 
  }
  
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.println("Connecting Cloud...");
  display.display();

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  
  checkWeatherAPI(); 
}

void loop() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  int lightValue = analogRead(LDR_PIN); 

  // --- MATHEMATICAL SOIL SIMULATION ---
  bool pumpIsOn = digitalRead(PUMP_PIN) == HIGH;
  
  if (pumpIsOn) {
    // If watering, moisture rises rapidly
    simulatedMoisture += 150.0; 
  } else {
    // If off, soil slowly dries out based on temperature and sunlight
    float evaporationRate = (t * 0.1) + (lightValue * 0.005);
    simulatedMoisture -= evaporationRate; 
  }

  // Constrain moisture to realistic bounds (0 to 4095)
  if (simulatedMoisture > 4095) simulatedMoisture = 4095;
  if (simulatedMoisture < 0) simulatedMoisture = 0;
  // ------------------------------------

  // Check weather API periodically
  if (millis() - lastWeatherCheck >= weatherCheckInterval) {
    checkWeatherAPI();
    lastWeatherCheck = millis();
  }

  String pumpStatus = "OFF";
  
  // Advanced Control Logic
  if (simulatedMoisture < dryThreshold) { 
    if (weatherCondition == "Rain") {
      digitalWrite(PUMP_PIN, LOW);
      pumpStatus = "WAIT (Rain)";
    } else if (lightValue >= daylightThreshold) {
      digitalWrite(PUMP_PIN, LOW);
      pumpStatus = "WAIT (Sunny)";
    } else {
      digitalWrite(PUMP_PIN, HIGH); 
      pumpStatus = "ON (Watering)";
    }
  } else {
    digitalWrite(PUMP_PIN, LOW);  
    pumpStatus = "OFF (Soil OK)";
  }

  // Send Data to Firebase Cloud
  if (millis() - lastFirebaseUpdate >= firebaseUpdateInterval) {
    sendToFirebase(t, h, simulatedMoisture, lightValue, pumpStatus);
    lastFirebaseUpdate = millis();
  }

  // Update OLED (Slightly faster refresh for smooth animation)
  display.clearDisplay();
  display.setCursor(0, 0);
  display.print("CLOUD IRRIGATION");
  display.drawLine(0, 10, 128, 10, WHITE);
  
  display.setCursor(0, 15);
  display.print("Temp: "); display.print(t, 1); display.println("C");
  display.setCursor(0, 25);
  display.print("Moist: "); display.print((int)simulatedMoisture); display.println("/4095");
  display.setCursor(0, 35);
  display.print("Light: "); display.println(lightValue);
  display.setCursor(0, 45);
  display.print("Weather: "); display.println(weatherCondition);
  
  display.drawLine(0, 54, 128, 54, WHITE);
  display.setCursor(0, 56);
  display.print("PUMP: "); display.print(pumpStatus);
  display.display(); 
  
  delay(500); // 500ms loop makes the moisture incrementing look smooth
}

// Function to send data to Firebase
void sendToFirebase(float temp, float hum, float moist, int light, String status) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(firebaseUrl);
    http.addHeader("Content-Type", "application/json");

    // Create a JSON payload
    String jsonPayload = "{\"temperature\":" + String(temp) + 
                         ",\"humidity\":" + String(hum) + 
                         ",\"moisture\":" + String((int)moist) + 
                         ",\"light\":" + String(light) + 
                         ",\"pump_status\":\"" + status + "\"}";

    // Use PUT to overwrite the existing node with fresh data
    int httpResponseCode = http.PUT(jsonPayload);
    
    if (httpResponseCode > 0) {
      Serial.println("Cloud Synced: " + String(httpResponseCode));
    } else {
      Serial.println("Cloud Sync Error: " + String(httpResponseCode));
    }
    http.end();
  }
}

// Function to check OpenWeatherMap
void checkWeatherAPI() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = "http://api.openweathermap.org/data/2.5/weather?q=" + city + "&appid=" + weatherApiKey;
    http.begin(url);
    int httpCode = http.GET();
    if (httpCode > 0) {
      String payload = http.getString();
      JsonDocument doc;
      deserializeJson(doc, payload);
      weatherCondition = doc["weather"][0]["main"].as<String>();
    }
    http.end();
  }
}