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
#define BUZZER_PIN 18

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
DHT dht(DHTPIN, DHTTYPE);

int roadOffset = 0;
int cloudX = 105;
int treeX = 128;
int frame = 0;
int stepCount = 0;

// Asli "Meow! Meow!" awaz nikalne ka function
void playSingleMeow() {
  for (int freq = 620; freq <= 1180; freq += 40) {
    tone(BUZZER_PIN, freq);
    delay(7);
  }
  for (int freq = 1180; freq >= 480; freq -= 30) {
    tone(BUZZER_PIN, freq);
    delay(9);
  }
  noTone(BUZZER_PIN);
}

void drawCat(int x, int y, int stepFrame, int meowState) {
  // Billi ka Body (smooth rounded)
  display.fillRoundRect(x, y, 25, 12, 5, WHITE);

  // Collar (gale ka patta)
  display.drawLine(x + 21, y + 1, x + 21, y + 10, BLACK);

  // Billi ka Sar
  display.fillCircle(x + 25, y - 2, 7, WHITE);

  // Billi ke Kaan (andar se detailed)
  display.fillTriangle(x + 20, y - 7, x + 22, y - 14, x + 25, y - 8, WHITE);
  display.fillTriangle(x + 25, y - 8, x + 28, y - 14, x + 30, y - 7, WHITE);

  // Cute Aankh aur Naak
  display.fillCircle(x + 27, y - 3, 1, BLACK);
  display.drawPixel(x + 31, y - 1, BLACK);

  // Meow state: 1 = Pehla Meow, 2 = Dusra Meow
  if (meowState > 0) {
    display.fillCircle(x + 29, y + 1, 2, BLACK);
    display.setTextSize(1);
    display.setCursor(x + 34, y - 13);
    if (meowState == 1) {
      display.print("Meow!");
    } else {
      display.print("Meow! Meow!");
    }
  } else {
    // Moochain (Whiskers)
    display.drawLine(x + 32, y - 2, x + 37, y - 3, WHITE);
    display.drawLine(x + 32, y, x + 37, y + 1, WHITE);
  }

  // Lahraati hui Dum (Wavy Tail)
  if (stepFrame == 0) {
    display.drawLine(x, y + 2, x - 6, y - 5, WHITE);
    display.drawLine(x - 6, y - 5, x - 4, y - 11, WHITE);
  } else {
    display.drawLine(x, y + 2, x - 8, y - 2, WHITE);
    display.drawLine(x - 8, y - 2, x - 11, y - 7, WHITE);
  }

  // Chalti hui 4 Taangein aur Panje
  if (stepFrame == 0) {
    display.drawLine(x + 4, y + 12, x + 1, y + 18, WHITE);
    display.drawLine(x + 8, y + 12, x + 11, y + 18, WHITE);
    display.drawLine(x + 17, y + 12, x + 14, y + 18, WHITE);
    display.drawLine(x + 21, y + 12, x + 24, y + 18, WHITE);
  } else {
    display.drawLine(x + 4, y + 12, x + 8, y + 18, WHITE);
    display.drawLine(x + 8, y + 12, x + 4, y + 18, WHITE);
    display.drawLine(x + 17, y + 12, x + 21, y + 18, WHITE);
    display.drawLine(x + 21, y + 12, x + 17, y + 18, WHITE);
  }
}

void drawScenery(int offset, int cX, int tX) {
  // Chaand aur Sitare (Moon & Stars)
  display.fillCircle(14, 18, 4, WHITE);
  display.fillCircle(16, 17, 3, BLACK);
  display.drawPixel(52, 14, WHITE);
  display.drawPixel(85, 16, WHITE);
  display.drawPixel(118, 13, WHITE);

  // Chalta hua Baadal
  display.fillCircle(cX, 19, 3, WHITE);
  display.fillCircle(cX + 4, 17, 4, WHITE);
  display.fillCircle(cX + 8, 19, 3, WHITE);

  // Sadak ke kinare chalta hua Chota Tree/Bush
  display.drawLine(tX, 44, tX, 50, WHITE);
  display.fillCircle(tX, 42, 4, WHITE);

  // Sadak ki lines
  display.drawLine(0, 50, 128, 50, WHITE);
  display.drawLine(0, 63, 128, 63, WHITE);

  // Sadak ki chalti hui pattiyan
  for (int i = -20; i < 140; i += 22) {
    display.fillRect(i + offset, 56, 12, 2, WHITE);
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(BUZZER_PIN, OUTPUT);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for (;;);
  }

  // Wi-Fi connect karein (maximum 6 second wait karega taake animation na ruke)
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(15, 28);
  display.println("Connecting WiFi...");
  display.display();

  WiFi.begin(ssid, password);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 12) {
    delay(500);
    tries++;
  }
}

void loop() {
  static float t = 25.0;
  static float h = 50.0;
  static unsigned long lastSensorRead = 0;

  if (millis() - lastSensorRead > 2000) {
    float newT = dht.readTemperature();
    float newH = dht.readHumidity();
    if (!isnan(newT)) t = newT;
    if (!isnan(newH)) h = newH;
    lastSensorRead = millis();
  }

  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);

  // Top Bar: WiFi Status + Temp + Humidity ek hi line mein
  display.setCursor(0, 0);
  if (WiFi.status() == WL_CONNECTED) {
    display.print("WiFi:OK");
  } else {
    display.print("NoWiFi");
  }

  display.setCursor(54, 0);
  display.print("T:");
  display.print(t, 0);
  display.print("C");

  display.setCursor(92, 0);
  display.print("H:");
  display.print(h, 0);
  display.print("%");

  display.drawLine(0, 9, 128, 9, WHITE);

  // Scenery (Moon, Cloud, Tree, Road)
  drawScenery(roadOffset, cloudX, treeX);
  roadOffset -= 4;
  if (roadOffset <= -22) roadOffset = 0;

  cloudX -= 1;
  if (cloudX < -12) cloudX = 135;

  treeX -= 3;
  if (treeX < -8) treeX = 135;

  int bounceY = (frame == 0) ? 31 : 32;
  stepCount++;

  // Har 28 kadam baad billi 2 baar "Meow! Meow!" karegi
  if (stepCount >= 28) {
    // Pehla Meow
    drawCat(34, bounceY, frame, 1);
    display.display();
    playSingleMeow();
    delay(120);

    // Dusra Meow
    display.clearDisplay();
    display.setCursor(0, 0);
    display.print(WiFi.status() == WL_CONNECTED ? "WiFi:OK" : "NoWiFi");
    display.setCursor(54, 0);
    display.print("T:"); display.print(t, 0); display.print("C");
    display.setCursor(92, 0);
    display.print("H:"); display.print(h, 0); display.print("%");
    display.drawLine(0, 9, 128, 9, WHITE);
    drawScenery(roadOffset, cloudX, treeX);
    drawCat(34, bounceY, !frame, 2);
    display.display();
    playSingleMeow();

    stepCount = 0;
  } else {
    drawCat(34, bounceY, frame, 0);
    display.display();
  }

  frame = !frame;
  delay(120);
}