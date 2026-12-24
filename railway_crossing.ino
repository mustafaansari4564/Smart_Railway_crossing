#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>

// ---------- WiFi settings ----------
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// ---------- Pins ----------
const int fsrPin   = A0;
const int servoPin = D4;
const int buzzerPin = D5;
const int redLed    = D6;
const int greenLed  = D7;

// ---------- Tuning ----------
int threshold = 200;      // change this after watching Serial Monitor readings
const int gateOpenAngle   = 0;
const int gateClosedAngle = 90;
const unsigned long gateOpenDelay = 30000; // wait 30 seconds after pressure releases before opening
const int servoStepDelay = 25;   // ms pause between each degree of movement — bigger number = slower gate
const int beepEveryNDegrees = 6; // buzzer toggles on/off every this many degrees while gate moves

// ---------- State ----------
ESP8266WebServer server(80);
Servo gateServo;
bool trainDetected = false;   // true while pressure is on the FSR
bool waitingToOpen = false;   // true during the 30-second countdown after release
unsigned long releaseTime = 0;
int lastFsrValue = 0;
unsigned long trainCount = 0;
int currentGateAngle = 0;

void handleRoot() {
  String html = R"HTMLPAGE(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Smart Railway Crossing</title>
<style>
  :root{
    --bg:#0d1117; --panel:#161b22; --border:#2a313c;
    --text:#e6edf3; --muted:#8b949e;
    --red:#ff5252; --green:#4dd05a; --amber:#ffb347; --cyan:#4dd0e1;
  }
  *{box-sizing:border-box}
  body{margin:0;background:var(--bg);color:var(--text);font-family:'Segoe UI',Arial,sans-serif;padding:20px}
  h1{text-align:center;color:var(--cyan);margin-bottom:4px}
  .subtitle{text-align:center;color:var(--muted);margin-bottom:24px;font-size:14px}
  .live{display:inline-block;width:9px;height:9px;border-radius:50%;background:var(--green);margin-right:6px;animation:pulse 1.4s infinite}
  @keyframes pulse{0%{opacity:1}50%{opacity:.3}100%{opacity:1}}
  .wrap{max-width:640px;margin:0 auto}
  .card{background:var(--panel);border:1px solid var(--border);border-radius:14px;padding:18px 20px;margin-bottom:16px}
  .row{display:flex;justify-content:space-between;align-items:center;padding:8px 0}
  .label{color:var(--muted);font-size:14px}
  .value{font-size:18px;font-weight:600}
  .pill{padding:4px 12px;border-radius:20px;font-size:14px;font-weight:600}
  .pill-red{background:rgba(255,82,82,.15);color:var(--red)}
  .pill-green{background:rgba(77,208,90,.15);color:var(--green)}
  .pill-amber{background:rgba(255,179,71,.15);color:var(--amber)}
  .gate-box{display:flex;flex-direction:column;align-items:center;padding:10px 0 4px}
  .track{width:220px;height:6px;background:#333;border-radius:3px;position:relative;margin-top:60px}
  .barrier{position:absolute;left:6px;bottom:0;width:100px;height:8px;border-radius:4px;background:var(--amber);
    transform-origin:left center;transition:transform 0.15s linear;transform:rotate(0deg)}
  .post{position:absolute;left:0;bottom:-4px;width:10px;height:14px;background:#555;border-radius:2px}
  .bar-bg{width:100%;height:10px;background:#0a0e14;border-radius:6px;overflow:hidden;margin-top:6px}
  .bar-fill{height:100%;background:var(--cyan);width:0%;transition:width .2s linear}
  .footer-note{text-align:center;color:var(--muted);font-size:12px;margin-top:6px}
  ul{color:var(--muted);font-size:14px;line-height:1.7;margin:6px 0 0 18px;padding:0}
</style>
</head>
<body>
<div class="wrap">
  <h1>Smart Railway Crossing</h1>
  <div class="subtitle"><span class="live"></span>Live dashboard &middot; updates every second</div>

  <div class="card gate-box">
    <div class="track">
      <div class="post"></div>
      <div class="barrier" id="barrier"></div>
    </div>
    <div class="row" style="width:100%;margin-top:14px">
      <span class="label">Gate angle</span>
      <span class="value" id="angleText">0&deg;</span>
    </div>
  </div>

  <div class="card">
    <div class="row"><span class="label">Train</span><span class="pill" id="trainPill">CLEAR</span></div>
    <div class="row"><span class="label">Gate</span><span class="pill" id="gatePill">OPEN</span></div>
    <div class="row"><span class="label">Warning</span><span class="pill" id="warnPill">OFF</span></div>
    <div class="row"><span class="label">Reopen countdown</span><span class="value" id="countdown">&mdash;</span></div>
  </div>

  <div class="card">
    <div class="row"><span class="label">Live pressure sensor reading</span><span class="value" id="fsrText">0</span></div>
    <div class="bar-bg"><div class="bar-fill" id="fsrBar"></div></div>
    <div class="footer-note" id="thresholdNote"></div>
  </div>

  <div class="card">
    <div class="row"><span class="label">Trains detected so far</span><span class="value" id="trainCount">0</span></div>
  </div>

  <div class="card">
    <div class="label" style="margin-bottom:6px">About this project</div>
    <ul>
      <li>ESP8266 NodeMCU reads an FSR pressure sensor to detect an approaching train</li>
      <li>SG90 servo eases the barrier open/closed with a live beeping buzzer</li>
      <li>Red/green LEDs mirror road-traffic signal state</li>
      <li>Gate re-opens automatically 30 seconds after the sensor clears</li>
    </ul>
  </div>
  <div class="card">
    <div class="label" style="margin-bottom:10px">Live circuit view</div>
    <svg viewBox="0 0 520 230" style="width:100%;height:auto">
      <rect x="210" y="75" width="100" height="80" rx="10" fill="#1f6feb" fill-opacity="0.22" stroke="#1f6feb" stroke-width="1.5"/>
      <text x="260" y="120" text-anchor="middle" fill="#e6edf3" font-size="12" font-family="monospace">NodeMCU</text>

      <line x1="210" y1="95" x2="85" y2="35" stroke="#2a313c" stroke-width="2"/>
      <line x1="210" y1="135" x2="85" y2="185" stroke="#2a313c" stroke-width="2"/>
      <line x1="310" y1="95" x2="435" y2="35" stroke="#2a313c" stroke-width="2"/>
      <line x1="310" y1="115" x2="435" y2="120" stroke="#2a313c" stroke-width="2"/>
      <line x1="310" y1="140" x2="435" y2="195" stroke="#2a313c" stroke-width="2"/>

      <circle id="fsrDot" cx="75" cy="25" r="18" fill="#4dd0e1" fill-opacity="0.2" stroke="#4dd0e1" stroke-width="1.5"/>
      <text x="75" y="3" text-anchor="middle" fill="#8b949e" font-size="11">FSR</text>

      <rect id="servoBox" x="35" y="170" width="80" height="32" rx="6" fill="#ffb347" fill-opacity="0.2" stroke="#ffb347" stroke-width="1.5"/>
      <text x="75" y="218" text-anchor="middle" fill="#8b949e" font-size="11">Servo</text>

      <circle id="buzzerDot" cx="445" cy="25" r="16" fill="#ff5252" fill-opacity="0.15" stroke="#ff5252" stroke-width="1.5"/>
      <text x="445" y="3" text-anchor="middle" fill="#8b949e" font-size="11">Buzzer</text>

      <circle id="ledRedDot" cx="445" cy="120" r="12" fill="#3a1414" stroke="#ff5252" stroke-width="1.5"/>
      <text x="445" y="145" text-anchor="middle" fill="#8b949e" font-size="10">Red LED</text>

      <circle id="ledGreenDot" cx="445" cy="195" r="12" fill="#123018" stroke="#4dd05a" stroke-width="1.5"/>
      <text x="445" y="220" text-anchor="middle" fill="#8b949e" font-size="10">Green LED</text>
    </svg>
    <div class="footer-note">Colors update live to match your actual board</div>
  </div>

</div>

<script>
let buzzerBlink = false;
async function refresh(){
  try{
    const r = await fetch('/status');
    const d = await r.json();

    document.getElementById('trainPill').textContent = d.trainDetected ? 'DETECTED' : 'CLEAR';
    document.getElementById('trainPill').className = 'pill ' + (d.trainDetected ? 'pill-red' : 'pill-green');

    let gateLabel = d.gateAngle >= 85 ? 'CLOSED' : (d.gateAngle <= 5 ? 'OPEN' : 'MOVING');
    document.getElementById('gatePill').textContent = gateLabel;
    document.getElementById('gatePill').className = 'pill ' + (gateLabel === 'OPEN' ? 'pill-green' : (gateLabel === 'MOVING' ? 'pill-amber' : 'pill-red'));

    const warnOn = d.trainDetected || d.waitingToOpen || (d.gateAngle > 5 && d.gateAngle < 95);
    document.getElementById('warnPill').textContent = warnOn ? 'ON' : 'OFF';
    document.getElementById('warnPill').className = 'pill ' + (warnOn ? 'pill-red' : 'pill-green');

    document.getElementById('countdown').textContent = d.waitingToOpen ? (d.secondsLeft + 's') : '—';

    document.getElementById('barrier').style.transform = 'rotate(' + d.gateAngle + 'deg)';
    document.getElementById('angleText').textContent = d.gateAngle + '\u00b0';

    document.getElementById('fsrText').textContent = d.fsrValue;
    document.getElementById('fsrBar').style.width = Math.min(100, (d.fsrValue/1023)*100) + '%';
    document.getElementById('thresholdNote').textContent = 'Trigger threshold: ' + d.threshold;

    document.getElementById('trainCount').textContent = d.trainCount;

    const moving = d.gateAngle > 5 && d.gateAngle < 95;

    document.getElementById('fsrDot').setAttribute('fill-opacity', Math.min(1, 0.15 + (d.fsrValue/1023)*0.85));
    document.getElementById('ledRedDot').setAttribute('fill', d.trainDetected ? '#ff5252' : '#3a1414');
    document.getElementById('ledGreenDot').setAttribute('fill', !d.trainDetected ? '#4dd05a' : '#123018');
    document.getElementById('servoBox').setAttribute('fill-opacity', moving ? 0.55 : 0.2);

    buzzerBlink = moving ? !buzzerBlink : false;
    document.getElementById('buzzerDot').setAttribute('fill-opacity', buzzerBlink ? 0.9 : 0.15);
  }catch(e){
    document.querySelector('.subtitle').innerHTML = 'Connection lost — retrying...';
  }
}
refresh();
setInterval(refresh, 1000);
</script>
</body>
</html>
)HTMLPAGE";
  server.send(200, "text/html", html);
}

void handleStatus() {
  unsigned long secondsLeft = 0;
  if (waitingToOpen) {
    unsigned long elapsed = millis() - releaseTime;
    secondsLeft = (elapsed >= gateOpenDelay) ? 0 : (gateOpenDelay - elapsed) / 1000;
  }

  String json = "{";
  json += "\"trainDetected\":" + String(trainDetected ? "true" : "false") + ",";
  json += "\"waitingToOpen\":" + String(waitingToOpen ? "true" : "false") + ",";
  json += "\"secondsLeft\":" + String(secondsLeft) + ",";
  json += "\"gateAngle\":" + String(currentGateAngle) + ",";
  json += "\"fsrValue\":" + String(lastFsrValue) + ",";
  json += "\"threshold\":" + String(threshold) + ",";
  json += "\"trainCount\":" + String(trainCount);
  json += "}";

  server.send(200, "application/json", json);
}

// Moves the gate one degree at a time (instead of snapping instantly) and
// beeps the buzzer on and off while it travels, then leaves the buzzer off.
void moveGateSlowly(int targetAngle) {
  int step = (targetAngle > currentGateAngle) ? 1 : -1;
  int degreesMoved = 0;

  while (currentGateAngle != targetAngle) {
    currentGateAngle += step;
    gateServo.write(currentGateAngle);

    degreesMoved++;
    if (degreesMoved % beepEveryNDegrees == 0) {
      digitalWrite(buzzerPin, !digitalRead(buzzerPin)); // flip buzzer on/off
    }

    server.handleClient();   // keep the dashboard updating while the gate moves
    delay(servoStepDelay);
  }

  digitalWrite(buzzerPin, LOW); // make sure it ends silent
}

void setup() {
  Serial.begin(115200);

  gateServo.attach(servoPin);
  currentGateAngle = gateOpenAngle;
  gateServo.write(currentGateAngle);

  pinMode(buzzerPin, OUTPUT);
  pinMode(redLed, OUTPUT);
  pinMode(greenLed, OUTPUT);
  digitalWrite(greenLed, HIGH);
  digitalWrite(redLed, LOW);
  digitalWrite(buzzerPin, LOW);

  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Connected! Dashboard IP address: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/status", handleStatus);
  server.begin();
}

void loop() {
  server.handleClient();

  lastFsrValue = analogRead(fsrPin);
  // Uncomment the next line while calibrating your threshold:
  // Serial.println(lastFsrValue);

  if (lastFsrValue > threshold && !trainDetected) {
    // Train has just arrived (or pressed again during the wait period)
    trainDetected = true;
    waitingToOpen = false;   // cancel any pending gate-open countdown
    trainCount++;

    digitalWrite(greenLed, LOW);
    digitalWrite(redLed, HIGH);
    digitalWrite(buzzerPin, HIGH);
    delay(800);            // short steady warning beep before the gate starts moving
    digitalWrite(buzzerPin, LOW);

    moveGateSlowly(gateClosedAngle);   // gate eases shut, beeping as it moves
  }

  if (lastFsrValue <= threshold && trainDetected) {
    // Pressure just released: start the 30-second countdown, gate stays closed for now
    trainDetected = false;
    waitingToOpen = true;
    releaseTime = millis();
  }

  if (waitingToOpen && (millis() - releaseTime >= gateOpenDelay)) {
    // 30 seconds have passed with no new pressure: safe to open now
    waitingToOpen = false;
    moveGateSlowly(gateOpenAngle);   // gate eases open, beeping as it moves
    digitalWrite(redLed, LOW);
    digitalWrite(greenLed, HIGH);
  }

  delay(200);
}
