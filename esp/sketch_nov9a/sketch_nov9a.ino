#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// ------------------------
// 🔹 WiFi Credentials
// ------------------------
const char* ssid = "umang";
const char* password = "omfooooo";

// 🔹 Server URL (change to your backend IP)
const char* serverURL = "http://10.152.81.238:3000/api/data";

// ------------------------
// 🔹 Ultrasonic Sensor Pins
// ------------------------
const int trigPin = 12;
const int echoPin = 14;

// ------------------------
// 🔹 Trash Can Configuration 
// ------------------------
const float TRASH_HEIGHT = 25.0;   // cm
const float SENSOR_HEIGHT = 25.0;  // cm
const float SOUND_SPEED = 0.034;   // cm/μs

// ------------------------
// 🔹 Function Declarations
// ------------------------
float measureDistance();
float calculateFillLevel(float distance);
void sendToServer(float fillLevel, float distance);
void connectWiFi();
void logWiFiStatus();

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n============================");
  Serial.println("🚀 Smart Trash Monitor Booting...");
  Serial.println("============================\n");

  // Set up pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Connect WiFi
  connectWiFi();
}

void loop() {
  float distance = measureDistance();

  // Validate measurement
  if (distance > 0 && distance < 500) {
    float fillLevel = calculateFillLevel(distance);
    sendToServer(fillLevel, distance);
  } else {
    Serial.println("⚠️ Invalid distance measurement (out of range)");
  }

  delay(5000); // Wait 5 seconds between readings
}

// ------------------------
// 📏 Measure Distance Function
// ------------------------
float measureDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // 30 ms timeout

  if (duration == 0) {
    Serial.println("❌ Measurement timeout (no echo)");
    return -1;
  }

  float distance = duration * SOUND_SPEED / 2.0;

  if (isnan(distance) || distance <= 0) {
    Serial.println("❌ Invalid distance (NaN or negative)");
    return -1;
  }

  Serial.print("📏 Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  return distance;
}

// ------------------------
// 🧮 Calculate Fill Level Function
// ------------------------
float calculateFillLevel(float distance) {
  float emptySpace = distance;
  float filledHeight = SENSOR_HEIGHT - emptySpace;

  if (filledHeight < 0) filledHeight = 0;
  if (filledHeight > TRASH_HEIGHT) filledHeight = TRASH_HEIGHT;

  float fillLevel = (filledHeight / TRASH_HEIGHT) * 100;

  Serial.print("🗑️  Filled Height: ");
  Serial.print(filledHeight);
  Serial.print(" cm | Fill Level: ");
  Serial.print(fillLevel);
  Serial.println("%");

  return fillLevel;
}

// ------------------------
// 🌐 Send Data to Server Function
// ------------------------
void sendToServer(float fillLevel, float distance) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("📡 WiFi disconnected, reconnecting...");
    connectWiFi();
    return;
  }

  logWiFiStatus();

  WiFiClient client;
  HTTPClient http;

  Serial.print("🌐 Preparing POST to: ");
  Serial.println(serverURL);

  if (!http.begin(client, serverURL)) {
    Serial.println("❌ http.begin() failed – check URL scheme/format");
    return;
  }

  http.addHeader("Content-Type", "application/json");
  http.setTimeout(5000);

  DynamicJsonDocument doc(256);
  doc["fillLevel"] = round(fillLevel * 10) / 10.0;
  doc["distance"] = round(distance * 10) / 10.0;

  String payload;
  serializeJson(doc, payload);

  Serial.print("➡️ Sending Data: ");
  Serial.println(payload);

  int httpResponseCode = http.POST(payload);

  if (httpResponseCode > 0) {
    Serial.print("✅ HTTP Response Code: ");
    Serial.println(httpResponseCode);
    String response = http.getString();
    Serial.print("🔁 Server Response: ");
    Serial.println(response);
  } else {
    Serial.print("❌ HTTP Error: ");
    Serial.println(httpResponseCode);
    Serial.print("   ↳ Description: ");
    Serial.println(http.errorToString(httpResponseCode));
    Serial.print("   ↳ Client connected: ");
    Serial.println(client.connected() ? "yes" : "no");
  }

  http.end();
}

// ------------------------
// 📶 WiFi Connection Function
// ------------------------
void connectWiFi() {
  Serial.print("📡 Connecting to WiFi: ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  unsigned long startAttemptTime = millis();
  const unsigned long timeout = 15000; // 15 sec timeout

  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < timeout) {
    Serial.print(".");
    delay(500);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Connected to WiFi!");
    Serial.print("📶 IP Address: ");
    Serial.println(WiFi.localIP());
    logWiFiStatus();
  } else {
    Serial.println("\n❌ WiFi Connection Failed!");
    WiFi.disconnect(true);
    delay(5000);
  }
}

void logWiFiStatus() {
  Serial.print("   • WiFi status: ");
  Serial.println(WiFi.status());
  Serial.print("   • WiFi RSSI: ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");
  Serial.print("   • ESP32 IP: ");
  Serial.println(WiFi.localIP());
  Serial.print("   • Gateway: ");
  Serial.println(WiFi.gatewayIP());
}