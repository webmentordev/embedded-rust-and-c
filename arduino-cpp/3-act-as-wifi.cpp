#include <WiFi.h>

const char* ap_ssid = "MyESP32";
const char* ap_password = "12345678";  // minimum 8 characters

void setup() {
  Serial.begin(115200);
  WiFi.softAP(ap_ssid, ap_password);
  Serial.println("Access Point started");
  Serial.println("IP: " + WiFi.softAPIP().toString());  // usually 192.168.4.1
}

void loop() {}

// Turn ON your mobile-phone's WIFI, this MyESP32 will apprear.