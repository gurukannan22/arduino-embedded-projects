// Arduino UNO — Reverse sensor with HC-SR04 + MH-FMD buzzer + LED
// Trig: D9, Echo: D10, Buzzer: D8, LED: D7

// ====== CONFIG ======
const byte PIN_TRIG   = 9;
const byte PIN_ECHO   = 10;
const byte PIN_BUZZER = 8;
const byte PIN_LED    = 7;

const unsigned int THRESHOLD_CM = 30;  // trigger distance
const bool PASSIVE_BUZZER = false;     // true = passive (needs tone), false = active (on/off)

const unsigned int SAMPLES = 5;        // average a few readings for stability
const unsigned long ECHO_TIMEOUT_US = 30000UL; // ~5m max, well above what we need

// ====== HELPERS ======
unsigned int readDistanceCm() {
  // Send a clean 10 µs pulse on TRIG
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  // Measure the echo pulse width (µs). If no echo, returns 0 after timeout.
  unsigned long duration = pulseIn(PIN_ECHO, HIGH, ECHO_TIMEOUT_US);

  if (duration == 0) return 0; // timeout / out of range

  // Convert time-of-flight to distance:
  // speed of sound ≈ 343 m/s => 29.1 µs per cm for round trip, so cm ≈ duration / 58
  unsigned int cm = (unsigned int)(duration / 58UL);
  return cm;
}

unsigned int readDistanceAveragedCm(byte n) {
  unsigned long acc = 0;
  byte valid = 0;
  for (byte i = 0; i < n; i++) {
    unsigned int d = readDistanceCm();
    if (d > 0) { acc += d; valid++; }
    delay(30);
  }
  if (valid == 0) return 0;
  return (unsigned int)(acc / valid);
}

void buzzerOn() {
  if (PASSIVE_BUZZER) {
    // 2.5 kHz is a good, audible tone for many passive buzzers
    tone(PIN_BUZZER, 2500);
  } else {
    digitalWrite(PIN_BUZZER, HIGH);
  }
}

void buzzerOff() {
  if (PASSIVE_BUZZER) {
    noTone(PIN_BUZZER);
  } else {
    digitalWrite(PIN_BUZZER, LOW);
  }
}

// ====== ARDUINO LIFECYCLE ======
void setup() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, PASSIVE_BUZZER ? OUTPUT : OUTPUT); // same either way

  digitalWrite(PIN_TRIG, LOW);
  digitalWrite(PIN_LED, LOW);
  buzzerOff();

  Serial.begin(9600);
  delay(100);
  Serial.println(F("Reverse sensor ready"));
}

void loop() {
  unsigned int distance = readDistanceAveragedCm(SAMPLES);
  Serial.print(F("Distance: "));
  if (distance == 0) {
    Serial.println(F("Out of range / no echo"));
  } else {
    Serial.print(distance);
    Serial.println(F(" cm"));
  }

  if (distance > 0 && distance < THRESHOLD_CM) {
    digitalWrite(PIN_LED, HIGH);
    buzzerOn();
  } else {
    digitalWrite(PIN_LED, LOW);
    buzzerOff();
  }

  delay(60);
}