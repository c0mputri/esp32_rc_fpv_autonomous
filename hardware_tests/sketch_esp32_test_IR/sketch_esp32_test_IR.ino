const int LEFT_IR_PIN = 21;
const int CENTER_IR_PIN = 22;
const int RIGHT_IR_PIN = 25;

void setup() {
  Serial.begin(115200);
  
  pinMode(LEFT_IR_PIN, INPUT);
  pinMode(CENTER_IR_PIN, INPUT);
  pinMode(RIGHT_IR_PIN, INPUT);
  
  Serial.println("3-Channel IR Line Tracking Sensor Test Started");
}

void loop() {
  int leftVal = digitalRead(LEFT_IR_PIN);
  int centerVal = digitalRead(CENTER_IR_PIN);
  int rightVal = digitalRead(RIGHT_IR_PIN);
  
  Serial.print("Left: ");
  Serial.print(leftVal);
  Serial.print("   |   Center: ");
  Serial.print(centerVal);
  Serial.print("   |   Right: ");
  Serial.println(rightVal);
  
  // A value of 0 typically means a bright/white surface (reflection).
  // A value of 1 typically means a dark/black line (no reflection).
  
  delay(250);
}