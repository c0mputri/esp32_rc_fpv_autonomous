// ============================================================
// ESP32 FPV & AUTONOMOUS ROVER — WOKWI DIGITAL TWIN
// Exact GPIO mapping & control logic matching physical rover.
// Uses Serial HUD commands in place of SoftAP Web HUD for
// free-tier Wokwi browser simulation.
// ============================================================
#include <Wire.h>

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

const int STEER_POT_PIN = 34; // Top pot: Steering feedback (1441..2313)
const int BATT_ADC_PIN  = 36; // Bottom pot (VP): 2S Battery voltage divider
const int IR_LEFT_PIN   = 32; // Slide switch Left  (Right=1=Black)
const int IR_CENTER_PIN = 35; // Slide switch Center (Right=1=Black)
const int IR_RIGHT_PIN  = 39; // Slide switch Right (VN, Right=1=Black)
const int TRIG_PIN      = 5;  // HY-SRF05 / HC-SR04 Trig
const int ECHO_PIN      = 18; // HY-SRF05 / HC-SR04 Echo
const int I2C_SDA_PIN   = 21; // MPU-6050 SDA
const int I2C_SCL_PIN   = 22; // MPU-6050 SCL

const int LED_RED       = 2;
const int LED_YEL       = 13;
const int LED_GRN       = 15;
const int BUZZER_PIN    = 19; // Passive tone() in Wokwi; Active KY-012 on car
const int FAN_PIN       = 16; // Reserved Low-Side Cooling Fan MOSFET

// ==========================================
// CALIBRATED CONSTANTS (IDENTICAL TO CAR)
// ==========================================
const int   STEER_MIN_PHYS      = 1441;
const int   STEER_MAX_PHYS      = 2313;
const int   STEER_SOFT_MIN      = 1465; // ~88% physical lock
const int   STEER_SOFT_MAX      = 2290;
const int   STEER_CENTER        = 1877;
const int   STEER_SOFT_LEFT     = STEER_SOFT_MIN;
const int   STEER_SOFT_RIGHT    = STEER_SOFT_MAX;
const int   STEER_DEADBAND      = 30;

const int   BATT_ON_THRESH      = 2200;
const float BATT_DIVIDER_RATIO  = 3.0f;
const float SONAR_NOSE_OFFSET   = 4.5f;
const float AUTO_BRAKE_CM       = 22.0f;

// ==========================================
// RUNTIME STATE
// ==========================================
bool  invertSteerCmd    = false;
bool  steerDirTrueInc   = true;
int   steerTarget       = STEER_CENTER;
int   steerLastDir      = 0;
int   steerInBandCount  = 0;
unsigned long steerBrakeUntil   = 0;
unsigned long steerActiveUntil  = 0;
unsigned long lastSteerLoopMs   = 0;

int   driveSpeedPwm     = 95;
int   manualThrottle    = 0;    // -1=Rev, 0=Stop, +1=Fwd
int   manualSteerCmd    = 0;    // -1=Right, 0=Center, +1=Left

bool  autoLineMode      = false;
bool  autoBrakeEnabled  = true;
bool  fanEnabled        = false;
bool  obstacleBlocked   = false;
bool  telemetryStream   = true;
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
unsigned long lastPrintMs       = 0;

// ==========================================
// SENSOR & MOTOR HELPERS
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
  // Real hardware uses active KY-012 digitalWrite(HIGH); Wokwi buzzer is passive
  tone(BUZZER_PIN, 2400, ms);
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
  steerTarget = clamped;
  steerInBandCount = 0;
  // Extended window in Wokwi so you have time to drag the steering knob and watch it stop in deadband
  steerActiveUntil = millis() + 8000;
}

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
// MPU-6050 & ULTRASONIC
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

  tiltA = atan2(faz, fax) * 57.2958f;
  tiltB = atan2(fay, sqrt(fax * fax + faz * faz)) * 57.2958f;
  return true;
}

void zeroIMU() {
  float sumA = 0, sumB = 0;
  int cnt = 0;
  for (int i = 0; i < 15; i++) {
    float a, b;
    if (readVerticalTiltRaw(a, b)) { sumA += a; sumB += b; cnt++; }
    delay(5);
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

  unsigned long dur = pulseIn(ECHO_PIN, HIGH, 20000);
  if (dur == 0) return 999.0f;
  float rawCm = (dur * 0.0343f) / 2.0f;
  float bumperCm = rawCm - SONAR_NOSE_OFFSET;
  return (bumperCm < 0.0f) ? 0.0f : bumperCm;
}

void updateSensorsAndControl() {
  unsigned long now = millis();
  if (now - lastSensorMs < 120) return;
  lastSensorMs = now;

  curIrL = digitalRead(IR_LEFT_PIN);
  curIrC = digitalRead(IR_CENTER_PIN);
  curIrR = digitalRead(IR_RIGHT_PIN);

  curBumperDistCm = readBumperDistanceCm();

  float a, b;
  if (readVerticalTiltRaw(a, b)) {
    curPitch = a - baseTiltA;
    curRoll  = b - baseTiltB;
  }

  int battRaw = analogRead(BATT_ADC_PIN);
  int battMv  = analogReadMilliVolts(BATT_ADC_PIN);
  isUsbPower  = (battRaw <= BATT_ON_THRESH);
  curBattV    = (battMv / 1000.0f) * BATT_DIVIDER_RATIO;
  curBattPct  = isUsbPower ? 0 : constrain((int)(((curBattV - 6.4f) / 2.0f) * 100.0f), 0, 100);

  bool prevBlocked = obstacleBlocked;
  obstacleBlocked = (autoBrakeEnabled && curBumperDistCm < AUTO_BRAKE_CM);
  if (obstacleBlocked && !prevBlocked && (manualThrottle > 0 || autoLineMode)) {
    beep(150);
    Serial.println("[SAFETY] Auto-Brake triggered (< 22.0 cm)!");
  }

  if (autoLineMode) {
    if (obstacleBlocked || (curIrL && curIrC && curIrR)) {
      stopDrive();
    } else if (curIrL || curIrC || curIrR) {
      lastLineSeenMs = now;
      if (curIrL && !curIrC && !curIrR) {
        setSteerTarget(STEER_SOFT_LEFT);  lastLineTurnDir = 1;
      } else if (curIrL && curIrC && !curIrR) {
        setSteerTarget((STEER_CENTER + STEER_SOFT_LEFT) / 2); lastLineTurnDir = 1;
      } else if (!curIrL && curIrC && !curIrR) {
        setSteerTarget(STEER_CENTER);     lastLineTurnDir = 0;
      } else if (!curIrL && curIrC && curIrR) {
        setSteerTarget((STEER_CENTER + STEER_SOFT_RIGHT) / 2); lastLineTurnDir = -1;
      } else if (!curIrL && !curIrC && curIrR) {
        setSteerTarget(STEER_SOFT_RIGHT); lastLineTurnDir = -1;
      }
      setDrive(1, min(driveSpeedPwm, 95));
    } else {
      if (now - lastLineSeenMs < 1200 && lastLineTurnDir != 0) {
        setSteerTarget(lastLineTurnDir > 0 ? STEER_SOFT_LEFT : STEER_SOFT_RIGHT);
        setDrive(1, 80);
      } else {
        stopDrive();
      }
    }
  } else {
    // Deadman watchdog omitted in Wokwi so single Serial commands stay latched for testing
    if (manualThrottle > 0 && obstacleBlocked) {
      stopDrive();
    } else {
      setDrive(manualThrottle, driveSpeedPwm);
    }
  }

  bool lowBatt = (!isUsbPower && curBattV < 6.8f);
  digitalWrite(LED_RED, (obstacleBlocked || lowBatt || manualThrottle < 0) ? HIGH : LOW);
  digitalWrite(LED_YEL, (autoLineMode || manualSteerCmd != 0) ? HIGH : LOW);
  digitalWrite(LED_GRN, (!obstacleBlocked && !lowBatt) ? HIGH : LOW);
}

// ==========================================
// SERIAL HUD CONSOLE (SIMULATES WEB HUD)
// ==========================================
void printHelp() {
  Serial.println("\n=== RC FPV ROVER — WOKWI SERIAL HUD ===");
  Serial.println("Drive : w (FWD) | s (REV) | a (LEFT) | d (RIGHT) | c (CENTER) | x (STOP)");
  Serial.println("Modes : auto (Line Auto) | ab (Auto-Brake) | fan (G16) | flip (Steer Flip)");
  Serial.println("Tools : spd <60-180> | horn | zero (IMU) | tel (toggle live log) | help\n");
}

void handleSerialCommands() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toLowerCase();
  if (cmd.length() == 0) return;

  if (cmd == "w") {
    autoLineMode = false; manualThrottle = 1;
    Serial.println("[CMD] Forward");
  } else if (cmd == "s") {
    autoLineMode = false; manualThrottle = -1;
    Serial.println("[CMD] Reverse");
  } else if (cmd == "a") {
    autoLineMode = false; manualSteerCmd = 1;
    setSteerTarget(invertSteerCmd ? STEER_SOFT_RIGHT : STEER_SOFT_LEFT);
    Serial.printf("[CMD] Steer LEFT (Target POT: %d)\n", steerTarget);
  } else if (cmd == "d") {
    autoLineMode = false; manualSteerCmd = -1;
    setSteerTarget(invertSteerCmd ? STEER_SOFT_LEFT : STEER_SOFT_RIGHT);
    Serial.printf("[CMD] Steer RIGHT (Target POT: %d)\n", steerTarget);
  } else if (cmd == "c") {
    manualSteerCmd = 0; setSteerTarget(STEER_CENTER);
    Serial.printf("[CMD] Steer CENTER (Target POT: %d)\n", steerTarget);
  } else if (cmd == "x") {
    autoLineMode = false; manualThrottle = 0; manualSteerCmd = 0;
    stopDrive(); setSteerTarget(STEER_CENTER);
    Serial.println("[CMD] E-STOP & Center");
  } else if (cmd == "auto") {
    autoLineMode = !autoLineMode; manualThrottle = 0; lastLineSeenMs = millis();
    if (!autoLineMode) { stopDrive(); setSteerTarget(STEER_CENTER); }
    Serial.printf("[CFG] Line Auto: %s\n", autoLineMode ? "ON" : "OFF");
  } else if (cmd == "ab") {
    autoBrakeEnabled = !autoBrakeEnabled;
    Serial.printf("[CFG] Auto-Brake: %s\n", autoBrakeEnabled ? "ON" : "OFF");
  } else if (cmd == "fan") {
    fanEnabled = !fanEnabled;
    digitalWrite(FAN_PIN, fanEnabled ? HIGH : LOW);
    Serial.printf("[CFG] Cooling Fan (G16): %s\n", fanEnabled ? "ON" : "OFF");
  } else if (cmd == "flip") {
    invertSteerCmd = !invertSteerCmd; setSteerTarget(STEER_CENTER);
    Serial.printf("[CFG] Flip Steer: %s\n", invertSteerCmd ? "ON" : "OFF");
  } else if (cmd == "horn") {
    beep(180);
    Serial.println("[CMD] Horn!");
  } else if (cmd == "zero") {
    zeroIMU();
    Serial.println("[CMD] IMU Zeroed");
  } else if (cmd == "tel") {
    telemetryStream = !telemetryStream;
    Serial.printf("[CFG] Telemetry stream: %s\n", telemetryStream ? "ON" : "OFF");
  } else if (cmd.startsWith("spd ")) {
    driveSpeedPwm = constrain(cmd.substring(4).toInt(), 60, 180);
    Serial.printf("[CFG] Speed PWM: %d\n", driveSpeedPwm);
  } else if (cmd == "help") {
    printHelp();
  }
}

void printTelemetry() {
  if (!telemetryStream || millis() - lastPrintMs < 1000) return;
  lastPrintMs = millis();

  Serial.printf("BATT:%s(%.2fV %d%%) | DIST:%5.1fcm%s | IMU:%+5.1f/%+5.1f | POT:%4d->%4d | IR:[%d%d%d] | MODE:%s | FAN:%s\n",
    isUsbPower ? "USB" : "2S ", curBattV, curBattPct,
    curBumperDistCm, obstacleBlocked ? "[STOP]" : "      ",
    curPitch, curRoll, curPot, steerTarget,
    curIrL, curIrC, curIrR,
    autoLineMode ? "AUTO" : "MAN ",
    fanEnabled ? "ON " : "OFF");
}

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
  digitalWrite(FAN_PIN, LOW);

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  if (initMPU6050()) zeroIMU();

  beep(90);
  printHelp();
}

void loop() {
  handleSerialCommands();
  updateSteeringControl();
  updateSensorsAndControl();
  printTelemetry();
}