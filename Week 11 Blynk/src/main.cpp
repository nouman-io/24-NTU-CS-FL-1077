#define BLYNK_TEMPLATE_ID "TMPL6Pt60546R"
#define BLYNK_TEMPLATE_NAME "Week11 blynk DHT"
#define BLYNK_AUTH_TOKEN "6xHzY_B8HAWTmb00cX1bQsR0kBubJpQs"
#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <math.h>

// 2. Apne Wi-Fi ka naam aur password yahan likhein:
char ssid[] = "O";
char pass[] = "12345678910";

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define DHTPIN 4
#define DHTTYPE DHT11
#define BUZZER_PIN 18

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
DHT dht(DHTPIN, DHTTYPE);
BlynkTimer timer;

const int WINDOW_SIZE = 20;
float tempHistory[WINDOW_SIZE];
int dataCount = 0;

float currentTemp = 0.0;
float currentHum = 0.0;
float predictedTemp = 0.0;
float zScore = 0.0;
bool anomalyDetected = false;
bool remoteBuzzer = false;

// Blynk Dashboard ke Switch (V3) se Buzzer control hoga
BLYNK_WRITE(V4) {
  remoteBuzzer = param.asInt();
  if (remoteBuzzer) {
    tone(BUZZER_PIN, 2000);
  } else {
    noTone(BUZZER_PIN);
  }
}

// Linear Regression Algorithm: Agle 10 minute ka Temperature Forecast
float predictFutureTemp() {
  if (dataCount < 5) return currentTemp;
  int n = dataCount;
  float sumX = 0, sumY = 0, sumXY = 0, sumX2 = 0;
  for (int i = 0; i < n; i++) {
    sumX += i;
    sumY += tempHistory[i];
    sumXY += i * tempHistory[i];
    sumX2 += i * i;
  }
  float slope = (n * sumXY - sumX * sumY) / (n * sumX2 - sumX * sumX);
  float intercept = (sumY - slope * sumX) / n;
  return intercept + slope * (n + 10);
}

// Statistical Z-Score Algorithm: Sudden Spike/Heat Anomaly Detection
float calculateZScore(float newVal) {
  if (dataCount < 5) return 0.0;
  float sum = 0;
  for (int i = 0; i < dataCount; i++) sum += tempHistory[i];
  float mean = sum / dataCount;

  float variance = 0;
  for (int i = 0; i < dataCount; i++) variance += pow(tempHistory[i] - mean, 2);
  float stdDev = sqrt(variance / dataCount);
  if (stdDev < 0.15) stdDev = 0.15;
  return abs(newVal - mean) / stdDev;
}

void runEdgeAIAndSync() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (!isnan(t) && !isnan(h)) {
    currentTemp = t;
    currentHum = h;
    zScore = calculateZScore(t);
    anomalyDetected = (zScore > 2.5);

    if (dataCount < WINDOW_SIZE) {
      tempHistory[dataCount++] = t;
    } else {
      for (int i = 1; i < WINDOW_SIZE; i++) tempHistory[i - 1] = tempHistory[i];
      tempHistory[WINDOW_SIZE - 1] = t;
    }
    predictedTemp = predictFutureTemp();

    // Blynk Cloud par live data bhejein (V0 = Temp, V1 = Hum, V2 = AI Forecast)
    Blynk.virtualWrite(V0, currentTemp);
    Blynk.virtualWrite(V1, currentHum);
    Blynk.virtualWrite(V2, predictedTemp);
  }

  // OLED Engineering HUD Update
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print(Blynk.connected() ? "BLYNK: ONLINE" : "BLYNK: OFFLINE");
  display.drawLine(0, 9, 128, 9, WHITE);

  display.setCursor(0, 13);
  display.print("Temp:"); display.print(currentTemp, 1); display.print("C H:"); display.print(currentHum, 0); display.println("%");

  display.setCursor(0, 26);
  display.print("AI +10m: "); display.print(predictedTemp, 1); display.println(" C");

  display.setCursor(0, 39);
  display.print("Z-Score: "); display.print(zScore, 2);

  display.setCursor(0, 53);
  if (anomalyDetected || remoteBuzzer) {
    display.println("!! ANOMALY ALERT !!");
    tone(BUZZER_PIN, 2200, 200);
  } else {
    display.println("Edge-AI Status: OK");
  }
  display.display();
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(BUZZER_PIN, OUTPUT);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) for (;;);

  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(10, 28);
  display.println("Connecting Blynk...");
  display.display();

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  timer.setInterval(2000L, runEdgeAIAndSync);
}

void loop() {
  Blynk.run();
  timer.run();
}
