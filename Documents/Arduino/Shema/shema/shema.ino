#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <DHT.h>
#include <ArduinoJson.h>

// ===== WiFi =====
const char* ssid = "uwase";
const char* password = "123456789";

// ===== Server endpoint =====
const char* endpointName = "http://192.168.137.1/kevine/backup.php";

// ===== DHT11 settings =====
#define DHTPIN D7   // GPIO4 on ESP8266 (NodeMCU)
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

WiFiClient client;

void setup() {
  Serial.begin(115200);
  dht.begin();

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected to WiFi");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {

    // ===== Read DHT11 sensor =====
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    if (isnan(temperature) || isnan(humidity)) {
      Serial.println("Failed to read from DHT sensor!");
      delay(2000);
      return;
    }

    Serial.print("Temperature: "); Serial.println(temperature);
    Serial.print("Humidity: "); Serial.println(humidity);

    // ===== Prepare JSON =====
    StaticJsonDocument<200> doc;
    doc["temperature"] = temperature;
    doc["humidity"] = humidity;

    String jsonString;
    serializeJson(doc, jsonString);

    Serial.println("Sending JSON:");
    Serial.println(jsonString);

    // ===== HTTP POST =====
    HTTPClient http;
    http.begin(client, endpointName);   // IMPORTANT for ESP8266
    http.addHeader("Content-Type", "application/json");

    int httpResponseCode = http.POST(jsonString);

    Serial.print("HTTP Response: ");
    Serial.println(httpResponseCode);

    http.end();
  }

  delay(10000);
}
