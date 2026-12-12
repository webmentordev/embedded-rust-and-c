#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include "sound.h"

const char* ap_ssid = "CM Punjab Free Wifi";

IPAddress apIP(192, 168, 4, 1);
DNSServer dnsServer;
WebServer server(80);

const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>CM Punjab Free Wifi</title>
  <style>
    * { box-sizing: border-box; }
    body {
      font-family: "Segoe UI", Tahoma, Arial, sans-serif;
      margin: 0;
      background: #eef1f4;
      color: #1a1a1a;
    }
    header {
      background: #0b4f2e;
      color: #fff;
      padding: 14px 20px;
      display: flex;
      align-items: center;
      gap: 12px;
      border-bottom: 4px solid #d4af37;
    }
    header .crest {
      width: 40px;
      height: 40px;
      border-radius: 50%;
      background: #d4af37;
      display: flex;
      align-items: center;
      justify-content: center;
      font-size: 20px;
      flex-shrink: 0;
    }
    header .title {
      line-height: 1.2;
    }
    header .title .big { font-size: 1.05rem; font-weight: 600; }
    header .title .small { font-size: 0.75rem; opacity: 0.85; }
    main {
      max-width: 480px;
      margin: 40px auto;
      background: #fff;
      border: 1px solid #ccd3d8;
      border-radius: 4px;
      box-shadow: 0 1px 3px rgba(0,0,0,0.12);
      padding: 28px 24px;
      text-align: center;
    }
    main h1 {
      font-size: 1.3rem;
      margin: 0 0 6px;
      color: #0b4f2e;
    }
    main p.sub {
      font-size: 0.9rem;
      color: #555;
      margin: 0 0 22px;
    }
    button {
      font-size: 1.1rem;
      font-weight: 600;
      padding: 12px 40px;
      border: 0;
      border-radius: 3px;
      background: #0b4f2e;
      color: #fff;
      cursor: pointer;
    }
    button:active { background: #083b22; }
    #msg {
      margin-top: 16px;
      font-size: 0.85rem;
      color: #0b4f2e;
      min-height: 1.2em;
    }
    footer {
      text-align: center;
      font-size: 0.7rem;
      color: #888;
      padding: 16px;
    }
  </style>
</head>
<body>
  <header>
    <div class="crest">&#9733;</div>
    <div class="title">
      <div class="big">CM Punjab Free Wifi</div>
      <div class="small">Public Wireless Access Portal</div>
    </div>
  </header>

  <main>
    <h1>Network Authentication</h1>
    <p class="sub">Please tap Connect below to access this network.</p>
    <button id="btn">Connect</button>
    <p id="msg"></p>
  </main>

  <footer>This network is provided for public use. By connecting you agree to the usage terms.</footer>

<script>
  const ctx = new (window.AudioContext || window.webkitAudioContext)();
  const msg = document.getElementById('msg');
  let sound = null;
  msg.textContent = 'Loading sound...';

  fetch('/sound.mp3')
    .then(r => {
      if (!r.ok) throw new Error('HTTP ' + r.status);
      return r.arrayBuffer();
    })
    .then(b => new Promise((res, rej) => ctx.decodeAudioData(b, res, rej)))
    .then(buf => { sound = buf; msg.textContent = ''; })
    .catch(e => { msg.textContent = 'Error: ' + (e && e.message ? e.message : e); });

  document.getElementById('btn').addEventListener('click', function () {
    ctx.resume();
    if (sound) {
      const src = ctx.createBufferSource();
      src.buffer = sound;
      src.connect(ctx.destination);
      src.start();
      msg.textContent = 'Connected!';
    }
  });
</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send_P(200, "text/html", PAGE);
}

void handleAudio() {
  server.send_P(200, "audio/mpeg", (const char*)sound_mp3, sound_mp3_len);
}

void handleRedirect() {
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(ap_ssid);

  dnsServer.start(53, "*", apIP);

  server.on("/", handleRoot);
  server.on("/sound.mp3", handleAudio);
  server.onNotFound(handleRedirect);
  server.begin();
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
}