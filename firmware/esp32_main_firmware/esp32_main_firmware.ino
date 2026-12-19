#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>

// ==========================================
// WI-FI ACCESS POINT SETTINGS
// ==========================================
const char* AP_SSID = "RC_FPV_CAR";
const char* AP_PASS = "rcfpv2026";
// Change AP_HIDDEN to 1 after testing if you want a hidden SSID
const int   AP_HIDDEN = 0;

WebServer server(80);

// ==========================================
// MASTER AUDITED PIN DEFINITIONS
// ==========================================
const int STBY_PIN      = 4;
const int PWMA_PIN      = 26; // Rear Drive Speed
const int AIN1_PIN      = 27; // Rear Drive Dir 1 (Inverted: LOW=Fwd)
const int AIN2_PIN      = 14; // Rear Drive Dir 2 (Inverted: HIGH=Fwd)
const int PWMB_PIN      = 25; // Front Steer Speed
const int BIN1_PIN      = 33; // Front Steer Dir 1
const int BIN2_PIN      = 23; // Front Steer Dir 2

const int STEER_POT_PIN = 34; // ADC1
const int BATT_ADC_PIN  = 36; // VP - ADC1
const int IR_LEFT_PIN   = 32; // 1 = Black line
const int IR_CENTER_PIN = 35; // 1 = Black line
const int IR_RIGHT_PIN  = 39; // VN - 1 = Black line
const int TRIG_PIN      = 5;  // HY-SRF05 Trig
const int ECHO_PIN      = 18; // HY-SRF05 Echo (via voltage divider)
const int I2C_SDA_PIN   = 21; // MPU-6050 SDA
const int I2C_SCL_PIN   = 22; // MPU-6050 SCL

const int LED_RED       = 2;
const int LED_YEL       = 13;
const int LED_GRN       = 15;
const int BUZZER_PIN    = 19; // KY-012 Active Buzzer
const int FAN_PIN       = 16; // Reserved Low-Side Cooling Fan Switch

// ==========================================
// CALIBRATED CONSTANTS
// ==========================================
const int   STEER_MIN_PHYS      = 1441;
const int   STEER_MAX_PHYS      = 2313;
const int   STEER_SOFT_MIN      = 1465; // ~88% physical lock (low POT)
const int   STEER_SOFT_MAX      = 2290; // ~88% physical lock (high POT)
const int   STEER_CENTER        = 1877;
const int   STEER_SOFT_LEFT     = STEER_SOFT_MIN; // Default Left = 1465
const int   STEER_SOFT_RIGHT    = STEER_SOFT_MAX; // Default Right = 2290
const int   STEER_DEADBAND      = 30;             // Tighter stop for larger angle

const int   BATT_ON_THRESH      = 2200; // Separates USB back-feed (~1500) from 2S pack (~3400)
const float BATT_DIVIDER_RATIO  = 3.0f; // Adjust slightly against multimeter if needed
const float SONAR_NOSE_OFFSET   = 4.5f; // HY-SRF05 sits 45mm behind front IR PCB edge
const float AUTO_BRAKE_CM       = 22.0f;

// ==========================================
// RUNTIME STATE
// ==========================================
bool  invertSteerCmd    = false; // Safe software flip for HUD "Flip Steer" button
bool  steerDirTrueInc   = true;
int   steerTarget       = STEER_CENTER;
int   steerLastDir      = 0;
int   steerInBandCount  = 0;
unsigned long steerBrakeUntil   = 0;
unsigned long steerActiveUntil  = 0;
unsigned long lastSteerLoopMs   = 0;

int   driveSpeedPwm     = 95;   // Safe indoor default (60..180)
int   manualThrottle    = 0;    // -1=Rev, 0=Stop, +1=Fwd
int   manualSteerCmd    = 0;    // -1=Right, 0=Center, +1=Left
unsigned long lastDriveCmdMs    = 0;

bool  autoLineMode      = false;
bool  autoBrakeEnabled  = true;
bool  fanEnabled        = false;
bool  obstacleBlocked   = false;
int   lastLineTurnDir   = 0;
unsigned long lastLineSeenMs    = 0;

// Telemetry cache
int   curPot            = STEER_CENTER;
float curBumperDistCm   = 999.0f;
int   curIrL = 0, curIrC = 0, curIrR = 0;
float curPitch = 0.0f, curRoll = 0.0f;
float baseTiltA = 0.0f, baseTiltB = 0.0f;
uint8_t mpuAddr = 0;
float curBattV          = 0.0f;
int   curBattPct        = 0;
bool  isUsbPower        = true;
unsigned long lastSensorMs      = 0;
unsigned long buzzerOffAt       = 0;

// ==========================================
// SENSOR & HARDWARE HELPERS
// ==========================================
int readPotMedian() {
  int s[9];
  for (int i = 0; i < 9; i++) {
    s[i] = analogRead(STEER_POT_PIN);
    delayMicroseconds(100);
  }
  for (int i = 1; i < 9; i++) {
    int key = s[i];
    int j = i - 1;
    while (j >= 0 && s[j] > key) {
      s[j + 1] = s[j];
      j--;
    }
    s[j + 1] = key;
  }
  return s[4];
}

void beep(int ms) {
  digitalWrite(BUZZER_PIN, HIGH);
  buzzerOffAt = millis() + ms;
}

void stopDrive() {
  analogWrite(PWMA_PIN, 0);
  digitalWrite(AIN1_PIN, LOW);
  digitalWrite(AIN2_PIN, LOW);
}

void setDrive(int dir, int pwm) {
  if (dir == 0 || pwm <= 0) {
    stopDrive();
    return;
  }
  digitalWrite(STBY_PIN, HIGH);
  // Software-inverted rear drive: Forward = AIN1 LOW, AIN2 HIGH
  if (dir > 0) {
    digitalWrite(AIN1_PIN, LOW);
    digitalWrite(AIN2_PIN, HIGH);
  } else {
    digitalWrite(AIN1_PIN, HIGH);
    digitalWrite(AIN2_PIN, LOW);
  }
  analogWrite(PWMA_PIN, constrain(pwm, 0, 220));
}

void stopSteer() {
  analogWrite(PWMB_PIN, 0);
  digitalWrite(BIN1_PIN, LOW);
  digitalWrite(BIN2_PIN, LOW);
}

void engageSteerBrake() {
  digitalWrite(STBY_PIN, HIGH);
  digitalWrite(BIN1_PIN, HIGH);
  digitalWrite(BIN2_PIN, HIGH);
  analogWrite(PWMB_PIN, 0);
}

void setSteerRaw(bool dirTrue, int pwm) {
  digitalWrite(STBY_PIN, HIGH);
  digitalWrite(BIN1_PIN, dirTrue ? HIGH : LOW);
  digitalWrite(BIN2_PIN, dirTrue ? LOW : HIGH);
  analogWrite(PWMB_PIN, pwm);
}

void setSteerTarget(int target) {
  int clamped = constrain(target, STEER_SOFT_MIN, STEER_SOFT_MAX);
  if (abs(clamped - steerTarget) > 5 || millis() > steerActiveUntil) {
    steerTarget = clamped;
    steerInBandCount = 0;
    steerActiveUntil = millis() + 1200; // Prevents endless stall if physically blocked
  }
}

void calibrateSteerPolarityOnBoot() {
  int p0 = readPotMedian();

  setSteerRaw(true, 130);
  delay(220);
  engageSteerBrake();
  delay(60);
  stopSteer();
  delay(200);
  int p1 = readPotMedian();

  setSteerRaw(false, 130);
  delay(220);
  engageSteerBrake();
  delay(60);
  stopSteer();
  delay(200);
  int p2 = readPotMedian();

  int d1 = p1 - p0;
  int d2 = p2 - p1;

  if (abs(d1) >= abs(d2) && abs(d1) >= 50) {
    steerDirTrueInc = (d1 > 0);
  } else if (abs(d2) >= 50) {
    steerDirTrueInc = (d2 < 0);
  }

  // Trigger initial smooth self-center
  steerTarget = STEER_CENTER;
  steerActiveUntil = millis() + 1200;
}

// Non-blocking 5ms damped closed-loop steering controller
void updateSteeringControl() {
  unsigned long now = millis();
  if (now - lastSteerLoopMs < 5) return;
  lastSteerLoopMs = now;

  if (now < steerBrakeUntil) return;

  curPot = readPotMedian();

  if (now > steerActiveUntil) {
    stopSteer();
    steerLastDir = 0;
    return;
  }

  int err = steerTarget - curPot;
  if (abs(err) <= STEER_DEADBAND) {
    if (steerLastDir != 0) {
      engageSteerBrake();
      steerBrakeUntil = now + 30;
      steerLastDir = 0;
    } else {
      stopSteer();
    }
    steerInBandCount++;
    if (steerInBandCount >= 3) steerActiveUntil = 0;
    return;
  }
  steerInBandCount = 0;

  // Hard physical end-stop guard
  if ((err < 0 && curPot <= STEER_MIN_PHYS + 15) ||
      (err > 0 && curPot >= STEER_MAX_PHYS - 15)) {
    engageSteerBrake();
    steerBrakeUntil = now + 35;
    steerLastDir = 0;
    steerActiveUntil = 0;
    return;
  }

  int wantDir = (err > 0) ? 1 : -1;
  if (steerLastDir != 0 && wantDir != steerLastDir) {
    engageSteerBrake();
    steerBrakeUntil = now + 40;
    steerLastDir = 0;
    return;
  }

  bool wantInc = (wantDir > 0);
  bool dirTrue = (wantInc == steerDirTrueInc);
  int pwm = constrain(90 + (int)(abs(err) * 0.16f), 90, 150);
  setSteerRaw(dirTrue, pwm);
  steerLastDir = wantDir;
}

// ==========================================
// MPU-6050 (VERTICAL MOUNT) & ULTRASONIC
// ==========================================
bool initMPU6050() {
  uint8_t addrs[2] = {0x68, 0x69};
  for (int i = 0; i < 2; i++) {
    Wire.beginTransmission(addrs[i]);
    if (Wire.endTransmission() == 0) {
      mpuAddr = addrs[i];
      Wire.beginTransmission(mpuAddr);
      Wire.write(0x6B);
      Wire.write(0x00);
      Wire.endTransmission();
      return true;
    }
  }
  return false;
}

bool readVerticalTiltRaw(float &tiltA, float &tiltB) {
  if (mpuAddr == 0) return false;
  Wire.beginTransmission(mpuAddr);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)mpuAddr, 6, true) != 6) return false;

  float fax = ((int16_t)((Wire.read() << 8) | Wire.read())) / 16384.0f;
  float fay = ((int16_t)((Wire.read() << 8) | Wire.read())) / 16384.0f;
  float faz = ((int16_t)((Wire.read() << 8) | Wire.read())) / 16384.0f;

  tiltA = atan2(faz, fax) * 57.2958f;                        // Pitch (nose-up positive)
  tiltB = atan2(fay, sqrt(fax * fax + faz * faz)) * 57.2958f; // Roll
  return true;
}

void zeroIMU() {
  float sumA = 0, sumB = 0;
  int cnt = 0;
  for (int i = 0; i < 15; i++) {
    float a, b;
    if (readVerticalTiltRaw(a, b)) {
      sumA += a; sumB += b; cnt++;
    }
    delay(8);
  }
  if (cnt > 0) {
    baseTiltA = sumA / cnt;
    baseTiltB = sumB / cnt;
  }
}

float readBumperDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long dur = pulseIn(ECHO_PIN, HIGH, 15000); // ~2.5m max, low latency
  if (dur == 0) return 999.0f;
  float rawCm = (dur * 0.0343f) / 2.0f;
  float bumperCm = rawCm - SONAR_NOSE_OFFSET;
  return (bumperCm < 0.0f) ? 0.0f : bumperCm;
}

void updateSensorsAndControl() {
  unsigned long now = millis();
  if (now - lastSensorMs < 120) return;
  lastSensorMs = now;

  // IR sensors (1 = Black line)
  curIrL = digitalRead(IR_LEFT_PIN);
  curIrC = digitalRead(IR_CENTER_PIN);
  curIrR = digitalRead(IR_RIGHT_PIN);

  // Ultrasonic with 4.5 cm nose offset
  curBumperDistCm = readBumperDistanceCm();

  // IMU
  float a, b;
  if (readVerticalTiltRaw(a, b)) {
    curPitch = a - baseTiltA;
    curRoll  = b - baseTiltB;
  }

  // Battery telemetry
  int battRaw = analogRead(BATT_ADC_PIN);
  int battMv  = analogReadMilliVolts(BATT_ADC_PIN);
  isUsbPower  = (battRaw <= BATT_ON_THRESH);
  curBattV    = (battMv / 1000.0f) * BATT_DIVIDER_RATIO;
  curBattPct  = isUsbPower ? 0 : constrain((int)(((curBattV - 6.4f) / 2.0f) * 100.0f), 0, 100);

  // Obstacle auto-brake check
  bool prevBlocked = obstacleBlocked;
  obstacleBlocked = (autoBrakeEnabled && curBumperDistCm < AUTO_BRAKE_CM);
  if (obstacleBlocked && !prevBlocked && (manualThrottle > 0 || autoLineMode)) {
    beep(120);
  }

  // Drive execution: Autonomous Line-Follower vs. Manual
  if (autoLineMode) {
    if (obstacleBlocked || (curIrL && curIrC && curIrR)) {
      stopDrive();
    } else if (curIrL || curIrC || curIrR) {
      lastLineSeenMs = now;
      if (curIrL && !curIrC && !curIrR) {
        setSteerTarget(STEER_SOFT_LEFT);
        lastLineTurnDir = 1;
      } else if (curIrL && curIrC && !curIrR) {
        setSteerTarget((STEER_CENTER + STEER_SOFT_LEFT) / 2);
        lastLineTurnDir = 1;
      } else if (!curIrL && curIrC && !curIrR) {
        setSteerTarget(STEER_CENTER);
        lastLineTurnDir = 0;
      } else if (!curIrL && curIrC && curIrR) {
        setSteerTarget((STEER_CENTER + STEER_SOFT_RIGHT) / 2);
        lastLineTurnDir = -1;
      } else if (!curIrL && !curIrC && curIrR) {
        setSteerTarget(STEER_SOFT_RIGHT);
        lastLineTurnDir = -1;
      }
      setDrive(1, min(driveSpeedPwm, 95));
    } else {
      // Line temporarily lost: continue gentle search for 1.2s, then stop safely
      if (now - lastLineSeenMs < 1200 && lastLineTurnDir != 0) {
        setSteerTarget(lastLineTurnDir > 0 ? STEER_SOFT_LEFT : STEER_SOFT_RIGHT);
        setDrive(1, 80);
      } else {
        stopDrive();
      }
    }
  } else {
    // Manual mode with 700ms deadman watchdog
    if (manualThrottle != 0 && (now - lastDriveCmdMs > 700)) {
      manualThrottle = 0;
      manualSteerCmd = 0;
      setSteerTarget(STEER_CENTER);
    }

    if (manualThrottle > 0 && obstacleBlocked) {
      stopDrive(); // Block forward collision, still allow reverse
    } else {
      setDrive(manualThrottle, driveSpeedPwm);
    }
  }

  // Status LEDs
  bool lowBatt = (!isUsbPower && curBattV < 6.8f);
  digitalWrite(LED_RED, (obstacleBlocked || lowBatt || manualThrottle < 0) ? HIGH : LOW);
  digitalWrite(LED_YEL, (autoLineMode || manualSteerCmd != 0) ? HIGH : LOW);
  digitalWrite(LED_GRN, (!obstacleBlocked && !lowBatt) ? HIGH : LOW);
}

// ==========================================
// UNIFIED WEB HUD (HTML + CSS + JS)
// ==========================================
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>RC FPV Unified HUD</title>
<style>
  :root { --bg:#0d1117; --card:#161b22; --bd:#30363d; --acc:#2f81f7; --ok:#2ea043; --warn:#d29922; --err:#f85149; --txt:#e6edf3; }
  * { box-sizing:border-box; user-select:none; -webkit-user-select:none; }
  body { margin:0; padding:10px; background:var(--bg); color:var(--txt); font-family:system-ui,sans-serif; }
  .wrap { max-width:980px; margin:0 auto; display:grid; gap:10px; }
  .top { display:grid; grid-template-columns:repeat(auto-fit,minmax(130px,1fr)); gap:8px; }
  .stat { background:var(--card); border:1px solid var(--bd); border-radius:8px; padding:8px 10px; font-size:13px; }
  .stat b { display:block; font-size:17px; margin-top:2px; }
  .main { display:grid; grid-template-columns:1.35fr 1fr; gap:10px; }
  @media (max-width:760px){ .main { grid-template-columns:1fr; } }
  .card { background:var(--card); border:1px solid var(--bd); border-radius:10px; padding:10px; }
  .vidbox { position:relative; width:100%; aspect-ratio:4/3; background:#000; border-radius:8px; overflow:hidden; display:flex; align-items:center; justify-content:center; }
  #stream { max-width:100%; max-height:100%; object-fit:contain; transition:transform .15s; }
  .row { display:flex; flex-wrap:wrap; gap:6px; margin-top:8px; align-items:center; }
  button, select { background:#21262d; color:var(--txt); border:1px solid var(--bd); border-radius:7px; padding:8px 10px; font-size:13px; cursor:pointer; }
  button:active { opacity:.8; }
  .on { background:var(--ok)!important; border-color:var(--ok)!important; }
  .warn { background:var(--warn)!important; border-color:var(--warn)!important; color:#000!important; font-weight:600; }
  .danger { background:var(--err)!important; border-color:var(--err)!important; font-weight:600; }
  .dpad { display:grid; grid-template-columns:repeat(3,1fr); gap:8px; margin-top:8px; }
  .btn-drv { padding:20px 8px; font-size:16px; font-weight:700; touch-action:none; }
  .btn-drv.active { background:var(--acc); border-color:var(--acc); }
  .ir-dots { display:inline-flex; gap:6px; margin-top:4px; }
  .dot { width:16px; height:16px; border-radius:50%; background:#30363d; display:inline-block; border:1px solid #555; }
  .dot.blk { background:#f85149; border-color:#ff7b72; }
  input[type=range] { flex:1; min-width:110px; }
</style>
</head>
<body>
<div class="wrap">
  <div class="top">
    <div class="stat">Battery <b id="batt">--</b></div>
    <div class="stat">Bumper Dist <b id="dist">--</b></div>
    <div class="stat">IMU Pitch / Roll <b id="imu">--</b></div>
    <div class="stat">Steer POT <b id="pot">--</b></div>
    <div class="stat">IR [L C R] <div class="ir-dots"><span id="irL" class="dot"></span><span id="irC" class="dot"></span><span id="irR" class="dot"></span></div></div>
  </div>

  <div class="main">
    <div class="card">
      <div class="vidbox">
        <img id="stream" src="http://192.168.4.2:81/stream" alt="ESP32-CAM Stream">
      </div>
      <div class="row">
        <button onclick="rotCam()">Rotate: <span id="rotLbl">90°</span></button>
        <select id="resSel" onchange="camCmd('framesize',this.value)">
          <option value="5" selected>QVGA (Fast)</option>
          <option value="8">VGA</option>
          <option value="9">SVGA (HD)</option>
        </select>
        <button id="btnFlash" onclick="toggleFlash()">Flash LED</button>
        <button onclick="camFlip('hmirror')">H-Mir</button>
        <button onclick="camFlip('vflip')">V-Flip</button>
        <button onclick="reloadCam()">Reload Cam</button>
      </div>
    </div>

    <div class="card">
      <div class="row" style="margin-top:0">
        <span>Speed: <b id="spdLbl">95</b></span>
        <input id="spd" type="range" min="60" max="180" value="95" oninput="setSpeed(this.value)">
      </div>

      <div class="dpad">
        <div></div>
        <button class="btn-drv" id="bFwd" data-t="1">FWD (W)</button>
        <div></div>
        <button class="btn-drv" id="bLeft" data-s="1">LEFT (A)</button>
        <button class="btn-drv danger" onclick="eStop()">STOP</button>
        <button class="btn-drv" id="bRight" data-s="-1">RIGHT (D)</button>
        <div></div>
        <button class="btn-drv" id="bRev" data-t="-1">REV (S)</button>
        <div></div>
      </div>

      <div class="row">
        <button id="btnAuto" onclick="toggleCfg('mode')">Line Auto: OFF</button>
        <button id="btnAB" class="on" onclick="toggleCfg('ab')">Auto-Brake: ON</button>
        <button id="btnFan" onclick="toggleCfg('fan')">Fan (G16): OFF</button>
        <button onclick="fetch('/horn')">Horn</button>
        <button onclick="fetch('/zeroimu')">Zero IMU</button>
        <button id="btnSFlip" onclick="toggleCfg('sflip')">Flip Steer</button>
      </div>
    </div>
  </div>
</div>

<script>
let thr=0, str=0, rot=90, flashOn=0, hmir=0, vflp=0;
let cfg={mode:0,ab:1,fan:0,sflip:0};

const applyRot = () => {
  const img=document.getElementById('stream');
  img.style.transform=`rotate(${rot}deg)`;
  document.getElementById('rotLbl').textContent=rot+'°';
};
applyRot();

window.rotCam = () => { rot=(rot+90)%360; applyRot(); };
window.reloadCam = () => { document.getElementById('stream').src='http://192.168.4.2:81/stream?t='+Date.now(); };
window.camCmd = (v,val) => { fetch(`http://192.168.4.2/cmd?var=${v}&val=${val}`).catch(()=>{}); };
window.toggleFlash = () => {
  flashOn=flashOn?0:1;
  document.getElementById('btnFlash').classList.toggle('warn',!!flashOn);
  camCmd('flash',flashOn);
};
window.camFlip = (v) => {
  if(v==='hmirror'){ hmir=hmir?0:1; camCmd(v,hmir); }
  else { vflp=vflp?0:1; camCmd(v,vflp); }
};

const sendDrive = () => { fetch(`/drive?t=${thr}&s=${str}`).catch(()=>{}); };
window.eStop = () => { thr=0; str=0; sendDrive(); fetch('/cfg?mode=0').catch(()=>{}); };
window.setSpeed = (v) => {
  document.getElementById('spdLbl').textContent=v;
  fetch('/cfg?spd='+v).catch(()=>{});
};
window.toggleCfg = (k) => {
  const nv = cfg[k] ? 0 : 1;
  fetch(`/cfg?${k}=${nv}`).catch(()=>{});
};

// Hold-to-drive pointer bindings (touch + mouse)
const bindHold = (id, type, val) => {
  const el=document.getElementById(id);
  const on=(e)=>{ e.preventDefault(); el.classList.add('active'); if(type==='t') thr=val; else str=val; sendDrive(); };
  const off=(e)=>{ e.preventDefault(); el.classList.remove('active'); if(type==='t'&&thr===val) thr=0; if(type==='s'&&str===val) str=0; sendDrive(); };
  el.addEventListener('pointerdown',on);
  el.addEventListener('pointerup',off);
  el.addEventListener('pointerleave',off);
  el.addEventListener('pointercancel',off);
};
bindHold('bFwd','t',1); bindHold('bRev','t',-1);
bindHold('bLeft','s',1); bindHold('bRight','s',-1);

// Keyboard WASD / Arrow controls
const keys={};
window.addEventListener('keydown',e=>{
  const k=e.key.toLowerCase();
  if(keys[k]) return; keys[k]=true;
  if(k==='w'||k==='arrowup') thr=1;
  else if(k==='s'||k==='arrowdown') thr=-1;
  else if(k==='a'||k==='arrowleft') str=1;
  else if(k==='d'||k==='arrowright') str=-1;
  else if(k===' ') { eStop(); return; }
  else return;
  sendDrive();
});
window.addEventListener('keyup',e=>{
  const k=e.key.toLowerCase(); keys[k]=false;
  if((k==='w'||k==='arrowup')&&thr===1) thr=0;
  if((k==='s'||k==='arrowdown')&&thr===-1) thr=0;
  if((k==='a'||k==='arrowleft')&&str===1) str=0;
  if((k==='d'||k==='arrowright')&&str===-1) str=0;
  sendDrive();
});

// Deadman heartbeat while driving
setInterval(()=>{ if(thr!==0) sendDrive(); }, 250);

// Live telemetry polling
setInterval(()=>{
  fetch('/status').then(r=>r.json()).then(d=>{
    document.getElementById('batt').textContent = d.usb ? 'USB Mode' : `${d.battV.toFixed(2)}V (${d.battPct}%)`;
    document.getElementById('dist').textContent = d.dist > 250 ? '>250 cm' : `${d.dist.toFixed(1)} cm`;
    document.getElementById('imu').textContent  = `${d.pitch>=0?'+':''}${d.pitch.toFixed(1)}° / ${d.roll>=0?'+':''}${d.roll.toFixed(1)}°`;
    document.getElementById('pot').textContent  = d.pot;
    document.getElementById('irL').classList.toggle('blk',!!d.ir[0]);
    document.getElementById('irC').classList.toggle('blk',!!d.ir[1]);
    document.getElementById('irR').classList.toggle('blk',!!d.ir[2]);
    cfg.mode=d.mode; cfg.ab=d.ab; cfg.fan=d.fan; cfg.sflip=d.sflip;
    const bA=document.getElementById('btnAuto');
    bA.textContent='Line Auto: '+(d.mode?'ON':'OFF'); bA.classList.toggle('warn',!!d.mode);
    const bB=document.getElementById('btnAB');
    bB.textContent='Auto-Brake: '+(d.ab?'ON':'OFF'); bB.classList.toggle('on',!!d.ab);
    const bF=document.getElementById('btnFan');
    bF.textContent='Fan (G16): '+(d.fan?'ON':'OFF'); bF.classList.toggle('on',!!d.fan);
    document.getElementById('btnSFlip').classList.toggle('warn',!!d.sflip);
  }).catch(()=>{});
}, 300);
</script>
</body>
</html>
)rawliteral";

// ==========================================
// HTTP HANDLERS
// ==========================================
void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleDrive() {
  if (autoLineMode) autoLineMode = false; // Manual input immediately overrides Auto

  if (server.hasArg("t")) manualThrottle = constrain(server.arg("t").toInt(), -1, 1);
  if (server.hasArg("s")) {
    manualSteerCmd = constrain(server.arg("s").toInt(), -1, 1);
    int dir = invertSteerCmd ? -manualSteerCmd : manualSteerCmd;
    if (dir > 0)      setSteerTarget(STEER_SOFT_LEFT);
    else if (dir < 0) setSteerTarget(STEER_SOFT_RIGHT);
    else              setSteerTarget(STEER_CENTER);
  }
  lastDriveCmdMs = millis();
  server.send(200, "text/plain", "OK");
}

void handleCfg() {
  if (server.hasArg("spd")) {
    driveSpeedPwm = constrain(server.arg("spd").toInt(), 60, 180);
  }
  if (server.hasArg("mode")) {
    autoLineMode = (server.arg("mode").toInt() != 0);
    manualThrottle = 0;
    lastLineSeenMs = millis();
    if (!autoLineMode) {
      stopDrive();
      setSteerTarget(STEER_CENTER);
    }
  }
  if (server.hasArg("ab")) {
    autoBrakeEnabled = (server.arg("ab").toInt() != 0);
  }
  if (server.hasArg("fan")) {
    fanEnabled = (server.arg("fan").toInt() != 0);
    digitalWrite(FAN_PIN, fanEnabled ? HIGH : LOW);
  }
  if (server.hasArg("sflip")) {
    invertSteerCmd = (server.arg("sflip").toInt() != 0);
    setSteerTarget(STEER_CENTER);
  }
  server.send(200, "text/plain", "OK");
}

void handleHorn() {
  beep(180);
  server.send(200, "text/plain", "OK");
}

void handleZeroIMU() {
  zeroIMU();
  server.send(200, "text/plain", "OK");
}

void handleStatus() {
  char json[260];
  snprintf(json, sizeof(json),
    "{\"pot\":%d,\"dist\":%.1f,\"ir\":[%d,%d,%d],\"pitch\":%.1f,\"roll\":%.1f,"
    "\"battV\":%.2f,\"battPct\":%d,\"usb\":%s,\"mode\":%d,\"ab\":%d,\"fan\":%d,\"sflip\":%d}",
    curPot, curBumperDistCm, curIrL, curIrC, curIrR, curPitch, curRoll,
    curBattV, curBattPct, isUsbPower ? "true" : "false",
    autoLineMode ? 1 : 0, autoBrakeEnabled ? 1 : 0, fanEnabled ? 1 : 0,
    invertSteerCmd ? 1 : 0);
  server.send(200, "application/json", json);
}

// ==========================================
// SETUP & LOOP
// ==========================================
void setup() {
  Serial.begin(115200);

  pinMode(STBY_PIN, OUTPUT);
  pinMode(PWMA_PIN, OUTPUT);
  pinMode(AIN1_PIN, OUTPUT);
  pinMode(AIN2_PIN, OUTPUT);
  pinMode(PWMB_PIN, OUTPUT);
  pinMode(BIN1_PIN, OUTPUT);
  pinMode(BIN2_PIN, OUTPUT);
  stopDrive();
  stopSteer();
  digitalWrite(STBY_PIN, LOW);

  pinMode(IR_LEFT_PIN, INPUT);
  pinMode(IR_CENTER_PIN, INPUT);
  pinMode(IR_RIGHT_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YEL, OUTPUT);
  pinMode(LED_GRN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_YEL, LOW);
  digitalWrite(LED_GRN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(FAN_PIN, LOW);

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  if (initMPU6050()) {
    zeroIMU();
  }

  // Auto-calibrate steering polarity & center only when running on 2S battery
  delay(300);
  if (analogRead(BATT_ADC_PIN) > BATT_ON_THRESH) {
    calibrateSteerPolarityOnBoot();
    beep(80);
  }

  // Start Main ESP32 SoftAP
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1),
                    IPAddress(192, 168, 4, 1),
                    IPAddress(255, 255, 255, 0));
  WiFi.softAP(AP_SSID, AP_PASS, 1, AP_HIDDEN, 4);

  server.on("/",        handleRoot);
  server.on("/drive",   handleDrive);
  server.on("/cfg",     handleCfg);
  server.on("/horn",    handleHorn);
  server.on("/zeroimu", handleZeroIMU);
  server.on("/status",  handleStatus);
  server.begin();

  Serial.println("Unified Web HUD ready at http://192.168.4.1");
}

void loop() {
  server.handleClient();
  updateSteeringControl();
  updateSensorsAndControl();

  if (buzzerOffAt > 0 && millis() >= buzzerOffAt) {
    digitalWrite(BUZZER_PIN, LOW);
    buzzerOffAt = 0;
  }
}