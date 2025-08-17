/*
  DoorDot: Single-IR Visitor Counter
  Board: Arduino Uno R3 (ATmega328P)
  Sensor: 3-pin reflective IR module (HIGH idle, LOW on detect)
  Display: 0.96" SSD1306 I2C OLED (128x64) at address 0x3C

  Features:
    - Counts entries on FALLING edge (IR OUT: HIGH -> LOW)
    - Interrupt on D2 with 200 ms software lockout (one person = one count)
    - OLED shows splash then live visitorCount (large digits)
    - Serial 'r' or 'R' resets the count (no extra hardware needed)

  Libraries required (Install via Library Manager):
    - Adafruit GFX Library
    - Adafruit SSD1306
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ----- Display setup -----
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1           // Reset not used on I2C SSD1306
#define OLED_ADDR     0x3C         // If your module uses 0x3D, change this!

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ----- Pins & timing -----
const uint8_t IR_PIN = 2;          // Interrupt-capable pin on Uno
const unsigned long LOCKOUT_MS = 200; // Debounce/lockout per person

// ----- Counters & timing shared with ISR -----
volatile unsigned long visitorCount = 0;   // Total entries
volatile unsigned long lastTriggerMs = 0;  // Last accepted FALLING edge time

// ----- ISR: triggered on FALLING edge of IR OUT -----
// Notes:
//  - We keep ISR fast: check lockout, increment, stamp time.
//  - Using millis() in ISR is acceptable for this simple case on AVR.
//  - No display or Serial calls in ISR!
void IR_FallingISR() {
  unsigned long now = millis();
  if (now - lastTriggerMs >= LOCKOUT_MS) {
    visitorCount++;
    lastTriggerMs = now;
  }
}

// Utility: safely copy 32-bit volatile under brief interrupt mask
unsigned long atomicReadCount() {
  noInterrupts();
  unsigned long c = visitorCount;
  interrupts();
  return c;
}

// Draw splash screen at startup
void showSplash() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(8, 10);
  display.println(F("DoorDot"));

  display.setTextSize(1);
  display.setCursor(8, 34);
  display.println(F("Single-IR Visitor Counter"));

  display.setCursor(8, 50);
  display.println(F("ready"));

  display.display();
  delay(900);
}

// Draw the main screen with large count
void drawCountScreen(unsigned long count) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Title
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("Entries"));

  // Big number centered-ish
  // Compute width roughly: 24px height with textsize=3, each char ~6*3=18 px wide
  // We'll place at x so that up to 6 digits look centered.
  display.setTextSize(3);
  int16_t x = 0, y = 0;
  uint8_t maxDigits = 6;
  // Simple centering by string length:
  char buf[12];
  ultoa(count, buf, 10);
  uint8_t digits = strlen(buf);
  int16_t textWidth = digits * 18;
  x = (SCREEN_WIDTH - textWidth) / 2;
  if (x < 0) x = 0;
  display.setCursor(x, 18);
  display.print(buf);

  // Footer hint
  display.setTextSize(1);
  display.setCursor(0, 54);
  display.print(F("Serial 'r' to reset  |  Addr "));
  display.print(F("0x3C"));

  display.display();
}

// Quick visual ack for reset
void drawResetAck() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(24, 18);
  display.println(F("Reset"));
  display.setTextSize(1);
  display.setCursor(14, 44);
  display.println(F("Count cleared"));
  display.display();
  delay(350);
}

void setup() {
  // Serial for optional reset command & debugging
  Serial.begin(9600);
  while (!Serial) { /* wait for Leonardo etc.; Uno continues */ }

  // IR input: module is push-pull; INPUT_PULLUP is fine and improves noise immunity
  pinMode(IR_PIN, INPUT_PULLUP);

  // Display init
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    // If your display doesn't show, try changing OLED_ADDR to 0x3D at top.
    for (;;); // Halt if display init fails
  }
  showSplash();

  // Interrupt on FALLING edge (HIGH -> LOW when person detected)
  attachInterrupt(digitalPinToInterrupt(IR_PIN), IR_FallingISR, FALLING);

  // Initial screen
  drawCountScreen(0);
  Serial.println(F("DoorDot ready. Send 'r' to reset count."));
}

void loop() {
  // Handle Serial commands: 'r' or 'R' resets the count
  if (Serial.available() > 0) {
    char c = Serial.read();
    if (c == 'r' || c == 'R') {
      noInterrupts();
      visitorCount = 0;
      lastTriggerMs = millis(); // avoid immediate retrigger
      interrupts();
      drawResetAck();
    }
  }

  // Refresh display at ~10 Hz (fast enough to feel live)
  static unsigned long lastUI = 0;
  unsigned long now = millis();
  if (now - lastUI >= 100) {
    drawCountScreen(atomicReadCount());
    lastUI = now;
  }
}