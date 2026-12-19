const int SPEED_SENSOR_PIN = 35;
volatile unsigned int pulseCount = 0;
unsigned long lastTime = 0;

// This interrupt function runs instantly in the background every time the sensor sees a hole
void IRAM_ATTR countPulse() {
  pulseCount++;
}

void setup() {
  Serial.begin(115200);
  
  // GPIO 34-39 do not have internal pull-ups, but the HC-020K usually has one on the board
  pinMode(SPEED_SENSOR_PIN, INPUT); 
  
  // Trigger the interrupt every time the signal goes from LOW to HIGH (a slot passes)
  attachInterrupt(digitalPinToInterrupt(SPEED_SENSOR_PIN), countPulse, RISING);
  
  Serial.println("HC-020K Odometer Test Started");
}

void loop() {
  // Update the serial monitor once every second
  if (millis() - lastTime >= 1000) {
    Serial.print("Encoder Pulses (last 1 second): ");
    Serial.println(pulseCount);
    
    // Reset the counter for the next second
    pulseCount = 0;
    lastTime = millis();
  }
}