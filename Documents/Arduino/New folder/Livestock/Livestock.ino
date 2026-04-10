#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// WIFI & Server
const char* ssid = "uwase";
const char* password = "123456789";
const char* serverUrl = "http://192.168.137.1/Project";

// Pins
#define RST_PIN     15
#define SS_PIN      5
#define GREEN_LED   27
#define RED_LED     26
#define BUTTON_PIN  33

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// Objects
MFRC522 mfrc522(SS_PIN, RST_PIN);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
HTTPClient http;

// Variables
String currentTagId = "";
unsigned long lastScanTime = 0;
int registerMode = 0;

// ---------------- DISPLAY ----------------
void displayMessage(String l1, String l2) {
  display.clearDisplay();
  display.setCursor(0,0);
  display.println(l1);
  display.println(l2);
  display.display();
}

// ---------------- READY SCREEN ----------------
void showReadyScreen() {
  displayMessage("Smart Livestock", "Ready to scan");
}

// ---------------- RESET OUTPUT ----------------
void resetOutputs() {
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  showReadyScreen();
}

// ---------------- RESET SYSTEM ----------------
void resetSystem() {
  Serial.println("System Reset!");
  resetOutputs();
}

// ---------------- GET TAG ----------------
String getTagId() {
  String tagId = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) tagId += "0";
    tagId += String(mfrc522.uid.uidByte[i], HEX);
  }
  tagId.toUpperCase();
  return tagId;
}

// ---------------- HANDLE SCAN ----------------
void handleScan() {

  displayMessage("Scanning...", currentTagId);

  if (WiFi.status() == WL_CONNECTED) {

    String url = String(serverUrl) + "/GET.php?tagId=" + currentTagId;

    http.begin(url);
    int httpCode = http.GET();

    if (httpCode == 200) {

      String response = http.getString();
      Serial.println(response);

      DynamicJsonDocument doc(1024);
      DeserializationError error = deserializeJson(doc, response);

      if(error){
        displayMessage("JSON ERROR", "");
        return;
      }

      if(doc.containsKey("error")){
        displayMessage("NOT FOUND", currentTagId);
        digitalWrite(RED_LED, HIGH);
        return;
      }

      String name = doc["name"] | "Unknown";
      bool isSick = doc["isSick"] | false;
      String animalType = doc["animalType"] | "Unknown";
      bool isPregnant = doc["isPregnant"] | false;

      display.clearDisplay();
      display.setCursor(0,0);
      display.println("Animal: " + name);
      display.println("Tag: " + currentTagId);
      display.println("Type: " + animalType);

      if (isSick) {
        display.println("STATUS: SICK");
        digitalWrite(GREEN_LED, LOW);
        digitalWrite(RED_LED, HIGH);
      } else {
        display.println("STATUS: HEALTHY");
        digitalWrite(RED_LED, LOW);
        digitalWrite(GREEN_LED, HIGH);
      }

      display.display();

    } else {
      displayMessage("HTTP ERROR", "Server issue");
      digitalWrite(RED_LED, HIGH);
    }

    http.end();
  }

  delay(2000);
  resetOutputs();
}

// ---------------- SETUP ----------------
void setup() {

  Serial.begin(115200);
  Wire.begin(21,22);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  SPI.begin(18,19,23);
  mfrc522.PCD_Init();

  display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  showReadyScreen();

  WiFi.begin(ssid, password);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    displayMessage("WiFi Connected", "Ready");
  } else {
    displayMessage("WiFi Failed", "Offline");
  }

  delay(2000);
  showReadyScreen();
}

// ---------------- LOOP ----------------
void loop() {

  // BUTTON (register mode toggle)
  if(digitalRead(BUTTON_PIN) == LOW) {
    delay(300);

    registerMode = !registerMode;

    if(registerMode){
      displayMessage("REGISTER MODE", "Scan tag");
    } else {
      displayMessage("NORMAL MODE", "Scan animal");
    }

    delay(1000);
  }

  // RFID SCAN
  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {

    if (millis() - lastScanTime > 2000) {
      lastScanTime = millis();

      currentTagId = getTagId();
      Serial.println("Scanned: " + currentTagId);

      handleScan();
    }

    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
  }

  delay(50);
}
