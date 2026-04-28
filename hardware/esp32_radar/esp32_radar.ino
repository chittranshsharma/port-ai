#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>

// --- Config ---
const char* ssid = "ss";
const char* password = "9810173748";
const char* serverUrl = "http://10.88.150.31:8000"; 

// --- Pins ---
const int trigPin = 5;
const int echoPin = 18;

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// --- State ---
int footfallCount = 0;
bool objectPresent = false;
float niftyPrice = 0;
float niftyChange = 0;
unsigned long lastSyncTime = 0;

void setup() {
  Serial.begin(115200);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.display();

  WiFi.begin(ssid, password);
}

void loop() {
  // 1. Read Sensor (Background)
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000);
  float distance = (duration * 0.034) / 2;

  if (distance > 2 && distance < 60) {
    if (!objectPresent) {
      footfallCount++;
      objectPresent = true;
    }
  } else {
    objectPresent = false;
  }

  // 2. Sync with Server (Get Nifty Data)
  if (WiFi.status() == WL_CONNECTED && (millis() - lastSyncTime > 5000)) {
    syncWithServer();
    lastSyncTime = millis();
  }

  // 3. Update OLED (Nifty + Footfall)
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0,0);
  display.println("PORTAI - MARKET NODE");
  display.drawLine(0,10,128,10,WHITE);
  
  display.setCursor(0,20);
  display.print("NIFTY 50: "); 
  display.setTextSize(1);
  display.println(niftyPrice);
  
  display.setCursor(0,32);
  display.print("CHANGE: "); 
  display.print(niftyChange); display.println("%");
  
  display.setCursor(0,48);
  display.setTextSize(1);
  display.print("FOOTFALL: ");
  display.setTextSize(2);
  display.println(footfallCount);
  
  display.display();
  delay(100);
}

void syncWithServer() {
  HTTPClient http;
  http.setTimeout(1000);
  
  // Update footfall AND get Nifty data in one go
  http.begin(String(serverUrl) + "/api/iot/status?count=" + String(footfallCount));
  
  // Note: Your backend handles both update and status. 
  // For now, we'll hit the status endpoint which returns market data.
  int httpCode = http.GET();
  if (httpCode == 200) {
    DynamicJsonDocument doc(512);
    deserializeJson(doc, http.getString());
    niftyPrice = doc["nifty_price"];
    niftyChange = doc["nifty_change"];
  }
  http.end();
  
  // Also send the updated count
  http.begin(String(serverUrl) + "/api/iot/update");
  http.addHeader("Content-Type", "application/json");
  String payload = "{\"value\":" + String(footfallCount) + ",\"device_id\":\"NODE_ALPHA\"}";
  http.POST(payload);
  http.end();
}
