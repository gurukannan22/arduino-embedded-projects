// Reversed behavior: LED brightness increases with more light,
// and decreases as it gets darker.

const int ldrPin = A0;   // AO from the LDR sensor module
const int ledPin = 9;    // PWM-capable pin for the LED

void setup() {
  pinMode(ledPin, OUTPUT);   // LED output
}

void loop() {
  // Read light level: 0 = dark, 1023 = bright
  int lightLevel = analogRead(ldrPin);

  // Direct mapping: brighter room -> higher PWM -> brighter LED
  int ledBrightness = map(lightLevel, 0, 1023, 0, 255);

  analogWrite(ledPin, ledBrightness);

  delay(10); // small delay to keep things stable
}