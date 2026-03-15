#include <DHT.h>
#include <WiFi.h>
#include <HTTPClient.h>

// ---------- WiFi Config ----------
const char* ssid = "motoedge60fusion_4074";
const char* password = "12345678";

// ---------- ThinkSpeak Config ----------
String writeAPIKey = "G2ILBTVQ7MQQTL70";
String server = "http://api.thingspeak.com/update";

// ---------- DHT22 SENSOR SETUP ----------
#define DHTPIN 5 // ESP32 D5 pin = GPIO5
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// ---------- MQ-2 SENSOR SETUP ----------
#define MQ2_PIN 32 // AO pin of MQ2 connected to ESP32 GPIO32

// ---------- MQ-135 SENSOR SETUP ----------
#define MQ135_PIN 34 // AO pin of MQ-135 connected to ESP32 GPIO34

// ----------------------------------------------------------------------
// SETUP FUNCTION
// ----------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  Serial.println("\n\n****************************************************");
  Serial.println("🔥🌡️💧 Integrated Sensor Test on ESP32 (3.3V/GND Power)");
  Serial.println("Baud Rate: 115200");
  Serial.println("****************************************************");

  // Initialize DHT22 sensor
  Serial.print("🌡️ Initializing DHT22 on GPIO");
  Serial.print(DHTPIN);
  Serial.println("...");
  dht.begin();

  // MQ sensors are simple analog reads, no 'begin' needed.
  Serial.println("🔥 MQ-2 on GPIO32 and 💨 MQ-135 on GPIO34 ready.");

  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
}

// ----------------------------------------------------------------------
// LOOP FUNCTION
// ----------------------------------------------------------------------
void loop() {
  // Delay for reading interval, respecting DHT22's minimum 2-second interval
  delay(2000);

  Serial.println("\n--- New Reading Cycle ---");

  // ====================================================================
  // 1. DHT22 Sensor Reading (Temperature and Humidity)
  // ====================================================================
  float humi = dht.readHumidity();
  float tempC = dht.readTemperature();
  float tempF = dht.readTemperature(true);

  // Check if any reading failed
  if (isnan(humi) || isnan(tempC) || isnan(tempF)) {
    Serial.println("❌ Failed to read from DHT22 sensor! Check wiring and power.");
  } else {
    Serial.print("💧 Humidity: ");
    Serial.print(humi, 1);
    Serial.println(" %");

    Serial.print("🌡 Temperature: ");
    Serial.print(tempC, 1);
    Serial.print(" °C | ");
    Serial.print(tempF, 1);
    Serial.println(" °F");
  }

  // ====================================================================
  // 2. MQ-2 Sensor Reading (Gas/Smoke)
  // ====================================================================
  int mq2SensorValue = analogRead(MQ2_PIN);
  float mq2Voltage = mq2SensorValue * (3.3 / 4095.0);

  Serial.print("\n🔥 MQ-2 Analog Value: ");
  Serial.print(mq2SensorValue);
  Serial.print(" | Voltage: ");
  Serial.print(mq2Voltage, 2);
  Serial.println(" V");

  if (mq2SensorValue > 800) {
    Serial.println("⚠️ MQ-2: Gas Detected!");
  } else {
    Serial.println("✅ MQ-2: Air is Normal");
  }

  // ====================================================================
  // 3. MQ-135 Sensor Reading (Air Quality / AQI)
  // ====================================================================
  int mq135SensorValue = analogRead(MQ135_PIN);
  float mq135Voltage = mq135SensorValue * (3.3 / 4095.0);

  Serial.print("\n💨 MQ-135 Analog Value: ");
  Serial.print(mq135SensorValue);
  Serial.print(" | Voltage: ");
  Serial.print(mq135Voltage, 2);
  Serial.println(" V");

  // Simple AQI mapping 0-500
  int aqi = map(mq135SensorValue, 0, 4095, 0, 500);
  if (aqi > 500) aqi = 500;

  if (mq135SensorValue > 1000) {
    Serial.println("⚠️ MQ-135: Poor Air Quality Detected!");
  } else {
    Serial.println("✅ MQ-135: Air Quality is Good");
  }

  Serial.println("------------------------------------");

  // ====================================================================
  // Send Data to ThingSpeak
  // ====================================================================
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;

    String url = server + "?api_key=" + writeAPIKey +
                 "&field1=" + String(tempC, 1) +
                 "&field2=" + String(humi, 1) +
                 "&field3=" + String(mq2SensorValue) +
                 "&field4=" + String(aqi);

    http.begin(url);
    int httpCode = http.GET();
    if (httpCode > 0) {
      Serial.print("Data sent to ThingSpeak, HTTP code: ");
      Serial.println(httpCode);
    } else {
      Serial.print("Error sending data: ");
      Serial.println(http.errorToString(httpCode));
    }
    http.end();
  }

  // Wait 15 sec before next update (ThinkSpeak limit)
  delay(15000);
}