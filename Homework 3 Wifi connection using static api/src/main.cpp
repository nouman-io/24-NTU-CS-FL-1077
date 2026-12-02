
#include <Arduino.h>
#include <WiFi.h>

#ifdef WOKWI_SIM

// Wokwi WiFi
const char* WIFI_SSID = "Anonymous";
const char* WIFI_PASSWORD = "nomi1234";

#else

// Physical ESP32 WiFi
const char* WIFI_SSID = "Anonymous";
const char* WIFI_PASSWORD = "nomi1234";

IPAddress staticIP(10, 13, 16, 200);
IPAddress gatewayIP(10, 13, 16, 1);
IPAddress subnetMask(255, 255, 248, 0);
IPAddress primaryDNS(8, 8, 8, 8);
IPAddress secondaryDNS(8, 8, 4, 4);

#endif

const unsigned long CONNECT_TIMEOUT_MS = 20000;
unsigned long lastReconnect = 0;

void printNetworkConfig() {

  Serial.println("\nWiFi Connected Successfully!");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  Serial.print("Gateway: ");
  Serial.println(WiFi.gatewayIP());

  Serial.print("Subnet Mask: ");
  Serial.println(WiFi.subnetMask());

  Serial.print("Primary DNS: ");
  Serial.println(WiFi.dnsIP(0));

  Serial.print("Secondary DNS: ");
  Serial.println(WiFi.dnsIP(1));
}

void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println("\nStarting ESP32 WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

#ifndef WOKWI_SIM

  // Configure Static IP for Physical ESP32
  if (!WiFi.config(staticIP, gatewayIP, subnetMask,
                   primaryDNS, secondaryDNS)) {

    Serial.println("Static IP Configuration Failed!");
  }

#endif

  Serial.println("Connecting to WiFi...");

#ifdef WOKWI_SIM

  // Wokwi uses channel 6
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);

#else

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

#endif

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - startTime < CONNECT_TIMEOUT_MS) {

    Serial.print(".");
    delay(500);
  }

  if (WiFi.status() == WL_CONNECTED) {

    printNetworkConfig();

  } else {

    Serial.println("\nWiFi Connection Failed!");
    Serial.println("Check WiFi settings.");

  }
}

void loop() {

  if (WiFi.status() != WL_CONNECTED) {

    if (millis() - lastReconnect >= 10000) {

      Serial.println("WiFi Disconnected. Reconnecting...");

      WiFi.reconnect();

      lastReconnect = millis();
    }
  }

  delay(1000);
}