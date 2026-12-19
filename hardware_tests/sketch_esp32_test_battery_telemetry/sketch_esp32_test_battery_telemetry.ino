const int BATTERY_PIN = 36;

// Adjust these to match your exact resistor values if you used 22k instead of 20k
const float R1 = 20000.0; // 20k ohm (between battery switch and ESP32)
const float R2 = 10000.0; // 10k ohm (between ESP32 and Ground)

void setup() {
  Serial.begin(115200);
  pinMode(BATTERY_PIN, INPUT);
  Serial.println("Battery Telemetry Test Started");
}

void loop() {
  // Read the 12-bit analog value (0 to 4095)
  int adc_value = analogRead(BATTERY_PIN);
  
  // Convert the raw ADC reading to the voltage actually hitting the pin
  float pin_voltage = (adc_value / 4095.0) * 3.3;
  
  // Reverse the voltage divider math to calculate the true battery voltage
  float battery_voltage = pin_voltage * ((R1 + R2) / R2);
  
  Serial.print("Raw ADC: ");
  Serial.print(adc_value);
  Serial.print("   |   Pin Voltage: ");
  Serial.print(pin_voltage);
  Serial.print("V   |   True Battery Voltage: ");
  Serial.print(battery_voltage);
  Serial.println("V");
  
  delay(1000);
}