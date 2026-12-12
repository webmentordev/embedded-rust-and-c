#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>

const char* ap_ssid     = "CM Punjab Free WiFi";
const char* ap_password = "";  // minimum 8 characters

const byte DNS_PORT = 53;
IPAddress apIP(192, 168, 4, 1);

DNSServer dnsServer;
WebServer server(80);

const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>MyESP32</title>
  <style>
    body { font-family: sans-serif; text-align: center; padding-top: 25vh; background:#111; color:#fff; }
    button { font-size: 1.6rem; padding: 16px 48px; border: 0; border-radius: 12px;
             background: #00a86b; color: #fff; }
    button:active { transform: scale(0.96); }
  </style>
</head>
<body>
  <h1>Welcome</h1>
  <button id="btn">Connect</button>
  <p id="msg"></p>

<script>
  document.getElementById('btn').addEventListener('click', function () {
    // Play a short 3-note chime using the Web Audio API (no audio file needed)
    const ctx = new (window.AudioContext || window.webkitAudioContext)();
    const notes = [523.25, 659.25, 783.99]; // C5, E5, G5
    notes.forEach(function (freq, i) {
      const osc = ctx.createOscillator();
      const gain = ctx.createGain();
      osc.type = 'sine';
      osc.frequency.value = freq;
      osc.connect(gain);
      gain.connect(ctx.destination);
      const t = ctx.currentTime + i * 0.25;
      gain.gain.setValueAtTime(0.0001, t);
      gain.gain.exponentialRampToValueAtTime(0.4, t + 0.02);
      gain.gain.exponentialRampToValueAtTime(0.0001, t + 0.24);
      osc.start(t);
      osc.stop(t + 0.25);
    });
    document.getElementById('msg').textContent = 'Connected! 🎵';
  });
</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send_P(200, "text/html", PAGE);
}

void handleRedirect() {
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(ap_ssid, ap_password);

  dnsServer.start(DNS_PORT, "*", apIP);

  server.on("/", handleRoot);
  server.onNotFound(handleRedirect);
  server.begin();

  Serial.println("Access Point started");
  Serial.println("IP: " + WiFi.softAPIP().toString());
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
}