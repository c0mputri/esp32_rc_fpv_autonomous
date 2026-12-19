const int RED_LED = 15;
const int GREEN_LED = 4;
const int YELLOW_LED = 14;
const int BUZZER_PIN = 32;

void setup() {
  Serial.begin(115200);
  
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  Serial.println("Indicator System Test Started");
}

void loop() {
  // Turn on Red, beep buzzer
  digitalWrite(RED_LED, HIGH);
  digitalWrite(BUZZER_PIN, HIGH);
  delay(100);
  digitalWrite(BUZZER_PIN, LOW);
  delay(400);
  digitalWrite(RED_LED, LOW);
  
  // Turn on Yellow
  digitalWrite(YELLOW_LED, HIGH);
  delay(500);
  digitalWrite(YELLOW_LED, LOW);
  
  // Turn on Green
  digitalWrite(GREEN_LED, HIGH);
  delay(500);
  digitalWrite(GREEN_LED, LOW);
  
  delay(1000); // Wait a second before repeating the sequence
}