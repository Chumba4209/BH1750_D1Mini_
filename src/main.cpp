#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <Wire.h>
#include <BH1750.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

//  WiFi 
const char* ssid = "Lukrasta";
const char* password = "Cycy12345";

//  Flask Server 
String serverURL = "http://192.168.100.4:5000/api/bh1750";

//  OLED 
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

//  BH1750 
// Most modules use 0x23; try 0x5C if yours differs
BH1750 lightMeter(0x23);

void setup() {
  Serial.begin(115200);

  // I2C for D1 Mini
  Wire.begin(D2, D1); // SDA, SCL

  // WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  // OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("OLED init failed!");
    while (1);
  }
  display.clearDisplay();
  display.display();

  // BH1750
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
    Serial.println("BH1750 ready");
  } else {
    Serial.println("BH1750 init error!");
  }
}

void loop() {

  uint16_t lux = lightMeter.readLightLevel();

  //  Serial 
  Serial.print("Light: ");
  Serial.print(lux);
  Serial.println(" lx");

  //  OLED 
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println("BH1750");

  display.setCursor(0, 25);
  display.printf("Light: %u lx", lux);

  display.display();

  //  Send to MongoDB 
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    WiFiClient client;

    http.begin(client, serverURL);
    http.addHeader("Content-Type", "application/json");

    String jsonData = "{"
                      "\"lux\":" + String(lux) +
                      "}";

    int httpResponseCode = http.POST(jsonData);

    Serial.print("Server response: ");
    Serial.println(httpResponseCode);

    if (httpResponseCode > 0) {
      Serial.println(http.getString());
    }

    http.end();
  }

  delay(1000);
}
