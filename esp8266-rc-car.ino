#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ==================== USER CONFIG ====================
// WiFi Access Point (ESP8266 creates its own WiFi network)
const char* AP_SSID = "RC-CAR";
const char* AP_PASS = "12345678"; // minimum 8 chars

// Motor driver pins (NodeMCU labels -> GPIO)
// MX1508 Motor A = Rear drive (forward/backward)
const uint8_t DRIVE_IN1 = D1; // GPIO5  - forward
const uint8_t DRIVE_IN2 = D2; // GPIO4  - backward

// MX1508 Motor B = Front steering (left/right)
const uint8_t STEER_IN3 = D5; // GPIO14 - left
const uint8_t STEER_IN4 = D6; // GPIO12 - right

// IR line sensor pins (digital output from sensor modules like TCRT5000)
// LOW/HIGH depends on your sensor module; adjust LINE_DETECTED below.
const uint8_t SENSOR_LEFT  = D7; // GPIO13
const uint8_t SENSOR_RIGHT = D0; // GPIO16

// Set this to the sensor reading that means "line detected"
// Common: LOW = line detected (black), HIGH = no line (white)
const int LINE_DETECTED = LOW;

// Speed: 0-1023 (ESP8266 PWM range)
int driveSpeed = 700;   // normal drive speed
int steerSpeed = 1023;  // steering usually benefits from full power
int followSpeed = 650;  // speed used in line-follow mode

// Safety: stop motors if no command received within this time (ms) (manual mode)
const unsigned long COMMAND_TIMEOUT_MS = 2000;
// =====================================================

ESP8266WebServer server(80);
unsigned long lastCommandMs = 0;
String currentState = "STOP";
bool lineFollowMode = false;

void stopDrive() {
  analogWrite(DRIVE_IN1, 0);
  analogWrite(DRIVE_IN2, 0);
  digitalWrite(DRIVE_IN1, LOW);
  digitalWrite(DRIVE_IN2, LOW);
}

void stopSteer() {
  analogWrite(STEER_IN3, 0);
  analogWrite(STEER_IN4, 0);
  digitalWrite(STEER_IN3, LOW);
  digitalWrite(STEER_IN4, LOW);
}

void stopAll() {
  stopDrive();
  stopSteer();
  currentState = "STOP";
}

void driveForward(int speed) {
  analogWrite(DRIVE_IN2, 0);
  digitalWrite(DRIVE_IN2, LOW);
  analogWrite(DRIVE_IN1, speed);
  currentState = "FORWARD";
}

void driveBackward(int speed) {
  analogWrite(DRIVE_IN1, 0);
  digitalWrite(DRIVE_IN1, LOW);
  analogWrite(DRIVE_IN2, speed);
  currentState = "BACKWARD";
}

void steerLeft() {
  analogWrite(STEER_IN4, 0);
  digitalWrite(STEER_IN4, LOW);
  analogWrite(STEER_IN3, steerSpeed);
  currentState = "LEFT";
}

void steerRight() {
  analogWrite(STEER_IN3, 0);
  digitalWrite(STEER_IN3, LOW);
  analogWrite(STEER_IN4, steerSpeed);
  currentState = "RIGHT";
}

void steerCenter() {
  stopSteer();
}

void handleRoot() {
  String html = R"HTML(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1, user-scalable=no">
  <title>ESP8266 RC Car</title>
  <style>
    :root { --bg:#0f1720; --card:#18232f; --btn:#243447; --btn-text:#eef5ff; --accent:#3b82f6; --muted:#9fb0c3; }
    * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
    body { margin:0; min-height:100vh; display:flex; align-items:center; justify-content:center; background:radial-gradient(circle at top,#1a2a3a 0%,var(--bg) 60%); color:#eef5ff; font-family:"Segoe UI",Arial,sans-serif; padding:16px; }
    .card { width:min(420px,100%); background:rgba(24,35,47,0.96); border:1px solid rgba(255,255,255,0.06); border-radius:24px; padding:22px 18px 18px; box-shadow:0 18px 50px rgba(0,0,0,0.35); text-align:center; }
    h1 { margin:0; font-size:26px; letter-spacing:0.5px; }
    .sub { margin-top:6px; color:var(--muted); font-size:13px; }
    #status { margin:14px auto 10px; display:inline-block; min-width:140px; padding:8px 14px; border-radius:999px; background:rgba(59,130,246,0.12); color:#8ec5ff; font-weight:600; font-size:14px; border:1px solid rgba(59,130,246,0.25); }
    .mode-row { margin: 8px 0 14px; display:flex; gap:8px; justify-content:center; }
    .mode-btn { border:1px solid rgba(255,255,255,0.1); background:#243447; color:#eef5ff; padding:10px 14px; border-radius:10px; font-weight:600; cursor:pointer; }
    .mode-btn.active { background:#2f74df; border-color:#4a93ff; }
    .pad { display:grid; grid-template-columns:92px 92px 92px; grid-template-rows:92px 92px 92px; gap:12px; justify-content:center; margin:8px auto 10px; }
    .btn { border:none; border-radius:22px; background:linear-gradient(180deg,#2b3f55 0%,var(--btn) 100%); color:var(--btn-text); font-size:16px; font-weight:700; cursor:pointer; box-shadow:0 6px 14px rgba(0,0,0,0.25), inset 0 1px 0 rgba(255,255,255,0.08); transition:transform 0.08s ease, background 0.12s ease; touch-action:none; user-select:none; -webkit-user-select:none; }
    .btn:active, .btn.pressed { transform:translateY(2px) scale(0.98); background:linear-gradient(180deg,#4a93ff 0%,#2f74df 100%); }
    .btn.stop { background:linear-gradient(180deg,#f06a6a 0%,#d84e4e 100%); touch-action:manipulation; }
    .arrow { display:block; font-size:26px; line-height:1; margin-bottom:4px; }
    .lbl { display:block; font-size:11px; letter-spacing:1px; opacity:0.9; }
    .empty { visibility:hidden; }
    .panel { margin-top:16px; padding:14px 14px 10px; background:rgba(255,255,255,0.03); border-radius:14px; border:1px solid rgba(255,255,255,0.05); }
    .label { color:var(--muted); font-size:13px; margin-bottom:8px; display:flex; justify-content:space-between; align-items:center; }
    .label strong { color:#eef5ff; font-size:14px; }
    input[type=range] { width:100%; accent-color:var(--accent); cursor:pointer; }
    .hint { margin-top:14px; color:#7f93a8; font-size:12px; line-height:1.5; }
    .sensors { margin-top:10px; color:#9fb0c3; font-size:12px; }
    .dot { display:inline-block; width:10px; height:10px; border-radius:50%; background:#475569; vertical-align:middle; margin-right:4px; }
    .dot.on { background:#22c55e; box-shadow:0 0 8px rgba(34,197,94,0.8); }
  </style>
</head>
<body>
  <div class="card">
    <h1>RC Car</h1>
    <div class="sub">ESP8266 Wi-Fi Remote + Line Follower</div>
    <div id="status">STOP</div>

    <div class="mode-row">
      <button id="modeManual" class="mode-btn active" onclick="setMode('manual')">Manual</button>
      <button id="modeFollow" class="mode-btn" onclick="setMode('follow')">Line Follow</button>
    </div>

    <div class="pad" id="manualPad">
      <div class="empty"></div>
      <button class="btn" id="btn-forward" onpointerdown="press('forward','drive')" onpointerup="release('drive')" onpointerleave="release('drive')" onpointercancel="release('drive')"><span class="arrow">&#9650;</span><span class="lbl">FORWARD</span></button>
      <div class="empty"></div>
      <button class="btn" id="btn-left" onpointerdown="press('left','steer')" onpointerup="release('steer')" onpointerleave="release('steer')" onpointercancel="release('steer')"><span class="arrow">&#9664;</span><span class="lbl">LEFT</span></button>
      <button class="btn stop" id="btn-stop" onclick="stopNow()"><span class="arrow">&#9632;</span><span class="lbl">STOP</span></button>
      <button class="btn" id="btn-right" onpointerdown="press('right','steer')" onpointerup="release('steer')" onpointerleave="release('steer')" onpointercancel="release('steer')"><span class="arrow">&#9654;</span><span class="lbl">RIGHT</span></button>
      <div class="empty"></div>
      <button class="btn" id="btn-backward" onpointerdown="press('backward','drive')" onpointerup="release('drive')" onpointerleave="release('drive')" onpointercancel="release('drive')"><span class="arrow">&#9660;</span><span class="lbl">BACK</span></button>
      <div class="empty"></div>
    </div>

    <div class="panel">
      <div class="label"><span>Drive speed</span><strong><span id="speedVal">)HTML";
  html += String(driveSpeed);
  html += R"HTML(</span> / 1023</strong></div>
      <input id="speed" type="range" min="250" max="1023" value=")HTML";
  html += String(driveSpeed);
  html += R"HTML(" oninput="document.getElementById('speedVal').innerText=this.value" onchange="setSpeed(this.value)">
      <div class="sensors">Sensors: <span class="dot" id="dotL"></span>Left <span style="margin-left:10px" class="dot" id="dotR"></span>Right</div>
    </div>

    <div class="hint" id="hint">Manual mode: hold a button to move, release to stop.</div>
  </div>

<script>
  let active = { drive: null, steer: null };
  let keepAliveTimer = null;
  let mode = 'manual';

  function setStatus(text) { document.getElementById('status').innerText = text; }
  function refreshPressed() {
    ['forward','backward','left','right'].forEach(a => {
      const btn = document.getElementById('btn-' + a);
      if (btn) btn.classList.toggle('pressed', active.drive === a || active.steer === a);
    });
  }
  function send(action) {
    return fetch('/' + action).then(r => r.text()).then(t => { setStatus(t); return t; }).catch(() => { setStatus('DISCONNECTED'); });
  }
  function startKeepAlive() {
    if (keepAliveTimer) return;
    keepAliveTimer = setInterval(() => {
      if (mode !== 'manual') return;
      if (active.drive) fetch('/' + active.drive).catch(() => {});
      if (active.steer) fetch('/' + active.steer).catch(() => {});
    }, 300);
  }
  function stopKeepAliveIfIdle() {
    if (!active.drive && !active.steer && keepAliveTimer) { clearInterval(keepAliveTimer); keepAliveTimer = null; }
  }
  function press(action, group) {
    if (mode !== 'manual') return;
    active[group] = action; refreshPressed(); startKeepAlive(); send(action);
  }
  function release(group) {
    if (!active[group]) return;
    active[group] = null; refreshPressed(); stopKeepAliveIfIdle();
    if (group === 'drive') send('stopDrive'); else send('stopSteer');
  }
  function stopNow() { active.drive=null; active.steer=null; refreshPressed(); stopKeepAliveIfIdle(); send('stop'); }
  function setSpeed(v) { fetch('/speed?value=' + v).then(r => r.text()).then(t => setStatus(t)); }

  function setMode(m) {
    mode = m;
    document.getElementById('modeManual').classList.toggle('active', m === 'manual');
    document.getElementById('modeFollow').classList.toggle('active', m === 'follow');
    document.getElementById('manualPad').style.opacity = (m === 'manual') ? '1' : '0.35';
    document.getElementById('hint').innerText = (m === 'manual')
      ? 'Manual mode: hold a button to move, release to stop.'
      : 'Line follow mode: car follows the line automatically using IR sensors.';
    stopNow();
    fetch('/mode?value=' + m).then(r => r.text()).then(t => setStatus(t));
  }

  async function pollSensors() {
    try {
      const r = await fetch('/sensors');
      const j = await r.json();
      document.getElementById('dotL').classList.toggle('on', !!j.left);
      document.getElementById('dotR').classList.toggle('on', !!j.right);
      if (j.mode) {
        mode = j.mode;
        document.getElementById('modeManual').classList.toggle('active', mode === 'manual');
        document.getElementById('modeFollow').classList.toggle('active', mode === 'follow');
        document.getElementById('manualPad').style.opacity = (mode === 'manual') ? '1' : '0.35';
      }
      if (j.state) setStatus(j.state);
    } catch (e) {}
  }
  setInterval(pollSensors, 800);

  const keyMap = { ArrowUp:{action:'forward',group:'drive'}, ArrowDown:{action:'backward',group:'drive'}, ArrowLeft:{action:'left',group:'steer'}, ArrowRight:{action:'right',group:'steer'} };
  const heldKeys = {};
  document.addEventListener('keydown', (e) => {
    if (e.repeat) return;
    if (e.key === ' ') { e.preventDefault(); stopNow(); return; }
    const m = keyMap[e.key]; if (!m) return; e.preventDefault();
    heldKeys[e.key]=m.group; press(m.action,m.group);
  });
  document.addEventListener('keyup', (e) => {
    const m = keyMap[e.key]; if (!m) return; e.preventDefault();
    if (heldKeys[e.key]) { delete heldKeys[e.key]; release(m.group); }
  });
  window.addEventListener('blur', () => { if (active.drive) release('drive'); if (active.steer) release('steer'); });
</script>
</body>
</html>
)HTML";
  server.send(200, "text/html", html);
}

void handleForward()   { if (lineFollowMode) return server.send(409, "text/plain", "IN_LINE_FOLLOW_MODE"); lastCommandMs = millis(); driveForward(driveSpeed);  server.send(200, "text/plain", "FORWARD"); }
void handleBackward()  { if (lineFollowMode) return server.send(409, "text/plain", "IN_LINE_FOLLOW_MODE"); lastCommandMs = millis(); driveBackward(driveSpeed); server.send(200, "text/plain", "BACKWARD"); }
void handleLeft()      { if (lineFollowMode) return server.send(409, "text/plain", "IN_LINE_FOLLOW_MODE"); lastCommandMs = millis(); steerLeft();    server.send(200, "text/plain", "LEFT"); }
void handleRight()     { if (lineFollowMode) return server.send(409, "text/plain", "IN_LINE_FOLLOW_MODE"); lastCommandMs = millis(); steerRight();   server.send(200, "text/plain", "RIGHT"); }
void handleStop()      { lastCommandMs = millis(); stopAll();      server.send(200, "text/plain", "STOP"); }
void handleStopDrive() { if (lineFollowMode) return server.send(409, "text/plain", "IN_LINE_FOLLOW_MODE"); lastCommandMs = millis(); stopDrive();    currentState = "STOP_DRIVE"; server.send(200, "text/plain", "STOP_DRIVE"); }
void handleStopSteer() { if (lineFollowMode) return server.send(409, "text/plain", "IN_LINE_FOLLOW_MODE"); lastCommandMs = millis(); stopSteer();    currentState = "STOP_STEER"; server.send(200, "text/plain", "STOP_STEER"); }

void handleSpeed() {
  if (server.hasArg("value")) {
    int v = server.arg("value").toInt();
    if (v < 0) v = 0;
    if (v > 1023) v = 1023;
    driveSpeed = v;
    lastCommandMs = millis();
    server.send(200, "text/plain", "SPEED " + String(driveSpeed));
  } else {
    server.send(400, "text/plain", "Missing value");
  }
}

void handleMode() {
  String mode = server.arg("value");
  if (mode == "follow") {
    lineFollowMode = true;
    stopAll();
    server.send(200, "text/plain", "LINE_FOLLOW");
  } else {
    lineFollowMode = false;
    stopAll();
    server.send(200, "text/plain", "MANUAL");
  }
}

void handleSensors() {
  int left = digitalRead(SENSOR_LEFT);
  int right = digitalRead(SENSOR_RIGHT);
  bool leftOnLine = (left == LINE_DETECTED);
  bool rightOnLine = (right == LINE_DETECTED);
  String json = "{";
  json += "\"left\":" + String(leftOnLine ? "true" : "false") + ",";
  json += "\"right\":" + String(rightOnLine ? "true" : "false") + ",";
  json += "\"mode\":\"" + String(lineFollowMode ? "follow" : "manual") + "\",";
  json += "\"state\":\"" + currentState + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

void runLineFollower() {
  int left = digitalRead(SENSOR_LEFT);
  int right = digitalRead(SENSOR_RIGHT);
  bool leftOnLine = (left == LINE_DETECTED);
  bool rightOnLine = (right == LINE_DETECTED);

  if (!leftOnLine && !rightOnLine) {
    // No line detected: go straight
    steerCenter();
    driveForward(followSpeed);
  } else if (leftOnLine && !rightOnLine) {
    // Line on left: steer left
    steerLeft();
    driveForward(followSpeed);
  } else if (!leftOnLine && rightOnLine) {
    // Line on right: steer right
    steerRight();
    driveForward(followSpeed);
  } else {
    // Both sensors on line (intersection/end): stop
    stopAll();
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(DRIVE_IN1, OUTPUT);
  pinMode(DRIVE_IN2, OUTPUT);
  pinMode(STEER_IN3, OUTPUT);
  pinMode(STEER_IN4, OUTPUT);
  pinMode(SENSOR_LEFT, INPUT);
  pinMode(SENSOR_RIGHT, INPUT);
  stopAll();

  // ESP8266 PWM defaults: range 0-1023, freq ~1kHz
  analogWriteRange(1023);
  analogWriteFreq(1000);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);

  IPAddress ip = WiFi.softAPIP();
  Serial.println();
  Serial.println("=== ESP8266 RC Car ===");
  Serial.print("AP SSID: "); Serial.println(AP_SSID);
  Serial.print("AP PASS: "); Serial.println(AP_PASS);
  Serial.print("Open: http://"); Serial.println(ip);

  server.on("/", handleRoot);
  server.on("/forward", handleForward);
  server.on("/backward", handleBackward);
  server.on("/left", handleLeft);
  server.on("/right", handleRight);
  server.on("/stop", handleStop);
  server.on("/stopDrive", handleStopDrive);
  server.on("/stopSteer", handleStopSteer);
  server.on("/speed", handleSpeed);
  server.on("/mode", handleMode);
  server.on("/sensors", handleSensors);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started");

  lastCommandMs = millis();
}

void loop() {
  server.handleClient();

  if (lineFollowMode) {
    runLineFollower();
    delay(10);
    return;
  }

  // Safety timeout: stop if connection/commands stall (manual mode)
  if (currentState != "STOP" && (millis() - lastCommandMs > COMMAND_TIMEOUT_MS)) {
    stopAll();
    Serial.println("Safety timeout: motors stopped");
  }
}
