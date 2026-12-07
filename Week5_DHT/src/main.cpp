#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// Apne Wi-Fi ka naam aur password yahan likhein
const char* ssid = "O";
const char* password = "12345678910";

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define DHTPIN 4
#define DHTTYPE DHT11

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED screen nahi mili!");
    for (;;);
  }

  // Wi-Fi connect hone ka message screen par dikhayein
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(0, 15);
  display.println("Connecting to WiFi...");
  display.setCursor(0, 30);
  display.println(ssid);
  display.display();

  WiFi.begin(ssid, password);

  // Jab tak Wi-Fi connect na ho, dots print karein
  int dots = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    display.setCursor(dots * 6, 45);
    display.print(".");
    display.display();
    dots++;
    if (dots > 20) dots = 0;
  }

  // Wi-Fi connect hone par OLED par show karein
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 10);
  display.println("WiFi Connected!");
  display.setCursor(0, 28);
  display.print("IP: ");
  display.println(WiFi.localIP());
  display.display();
  delay(2500);
}

void loop() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  display.clearDisplay();

  // Top bar par Wi-Fi status dikhayein
  display.setTextSize(1);
  display.setCursor(0, 0);
  if (WiFi.status() == WL_CONNECTED) {
    display.println("WiFi: Connected");
  } else {
    display.println("WiFi: Disconnected");
  }
  display.drawLine(0, 10, 128, 10, WHITE);

  if (isnan(h) || isnan(t)) {
    display.setCursor(0, 28);
    display.println("DHT11 Sensor Error!");
    display.display();
    delay(2000);
    return;
  }

  // Temperature show karein
  display.setTextSize(1);
  display.setCursor(0, 16);
  display.print("Temp: ");
  display.setTextSize(2);
  display.setCursor(42, 14);
  display.print(t, 1);
  display.println(" C");

  // Humidity show karein
  display.setTextSize(1);
  display.setCursor(0, 42);
  display.print("Hum:  ");
  display.setTextSize(2);
  display.setCursor(42, 40);
  display.print(h, 1);
  display.println(" %");

  display.display();
  delay(2000);
}