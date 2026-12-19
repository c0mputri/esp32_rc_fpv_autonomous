// --- Channel A: Main Drive Motor (RC-280RA) ---
const int PWMA_PIN = 18;
const int AIN1_PIN = 19;
const int AIN2_PIN = 23;

// --- Channel B: Steering Motor ---
const int PWMB_PIN = 5;
const int BIN1_PIN = 16;
const int BIN2_PIN = 17;

// --- Feedback Sensor ---
const int POT_PIN  = 34;

void setup() {
  Serial.begin(115200);

  pinMode(PWMA_PIN, OUTPUT);
  pinMode(AIN1_PIN, OUTPUT);
  pinMode(AIN2_PIN, OUTPUT);

  pinMode(PWMB_PIN, OUTPUT);
  pinMode(BIN1_PIN, OUTPUT);
  pinMode(BIN2_PIN, OUTPUT);

  pinMode(POT_PIN, INPUT);

  Serial.println("=========================================");
  Serial.println("   ESP32 MOTOR DIAGNOSTIC TEST STARTING  ");
  Serial.println("=========================================");
}

void stopMotors() {
  digitalWrite(AIN1_PIN, LOW);
  digitalWrite(AIN2_PIN, LOW);
  analogWrite(PWMA_PIN, 0);

  digitalWrite(BIN1_PIN, LOW);
  digitalWrite(BIN2_PIN, LOW);
  analogWrite(PWMB_PIN, 0);
}

void loop() {
  int potVal = analogRead(POT_PIN);
  Serial.print("\n[SENSOR] Steering Potentiometer Position: ");
  Serial.println(potVal);

  // --- TEST 1: Main Drive Forward ---
  Serial.println("[DRIVE] Main Motor: FORWARD (1.5 seconds)");
  digitalWrite(AIN1_PIN, HIGH);
  digitalWrite(AIN2_PIN, LOW);
  analogWrite(PWMA_PIN, 180); // ~70% power
  delay(1500);

  stopMotors();
  delay(1000);

  // --- TEST 2: Main Drive Reverse ---
  Serial.println("[DRIVE] Main Motor: REVERSE (1.5 seconds)");
  digitalWrite(AIN1_PIN, LOW);
  digitalWrite(AIN2_PIN, HIGH);
  analogWrite(PWMA_PIN, 180);
  delay(1500);

  stopMotors();
  delay(1000);

  // --- TEST 3: Steering Left ---
  Serial.println("[STEER] Turning LEFT (300 ms pulse)");
  digitalWrite(BIN1_PIN, HIGH);
  digitalWrite(BIN2_PIN, LOW);
  analogWrite(PWMB_PIN, 160); // Lower duty cycle to protect steering coils
  delay(300);

  stopMotors();
  delay(500);
  potVal = analogRead(POT_PIN);
  Serial.print("[SENSOR] Position after LEFT pulse: ");
  Serial.println(potVal);
  delay(1000);

  // --- TEST 4: Steering Right ---
  Serial.println("[STEER] Turning RIGHT (300 ms pulse)");
  digitalWrite(BIN1_PIN, LOW);
  digitalWrite(BIN2_PIN, HIGH);
  analogWrite(PWMB_PIN, 160);
  delay(300);

  stopMotors();
  delay(500);
  potVal = analogRead(POT_PIN);
  Serial.print("[SENSOR] Position after RIGHT pulse: ");
  Serial.println(potVal);

  Serial.println("\n--- Cycle Complete. Pausing 3 Seconds ---");
  delay(3000);
}