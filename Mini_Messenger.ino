#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ------------ Configuration ------------
#define OLED_ADDR        0x3C     // Your SSD1306 I2C address
#define DEBOUNCE_MS      30       // 25–50 ms is typical
#define RUN_I2C_SCANNER  false    // Set true to scan I2C addresses via Serial

// Button pins (active-LOW with INPUT_PULLUP)
const uint8_t BTN_A = 2;
const uint8_t BTN_B = 3;
const uint8_t BTN_C = 4;

// OLED: 128x64, using default I2C (Wire), no separate reset pin
Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool displayOK = false;

struct Button {
  uint8_t pin;
  bool stableState;               // last debounced (stable) reading
  bool lastReading;               // last raw reading
  unsigned long lastChangeTime;   // last time the raw reading toggled
};

Button bA{BTN_A, HIGH, HIGH, 0};
Button bB{BTN_B, HIGH, HIGH, 0};
Button bC{BTN_C, HIGH, HIGH, 0};

void showMessage(const char* title, const char* line1, const char* line2 = nullptr) {
  if (!displayOK) {
    // Fallback: print to Serial if OLED isn't available
    Serial.print("[DISPLAY] ");
    Serial.print(title);
    if (line1) { Serial.print(" | "); Serial.print(line1); }
    if (line2) { Serial.print(" | "); Serial.print(line2); }
    Serial.println();
    return;
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Simple title + body layout
  display.setCursor(0, 0);
  display.println(title);
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setCursor(0, 16);
  if (line1) display.println(line1);
  if (line2) {
    display.setCursor(0, 26);
    display.println(line2);
  }

  display.display();
}

void setButtonsInputPullup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  pinMode(BTN_C, INPUT_PULLUP);
}

// Optional: I2C scanner (Serial monitor @ 115200)
void runI2CScanner() {
  Serial.begin(115200);
  while (!Serial) { /* wait for native USB boards; Uno will continue anyway */ }
  Serial.println(F("\nI2C Scanner: scanning 0x03..0x77"));
  uint8_t found = 0;

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    uint8_t error = Wire.endTransmission();
    if (error == 0) {
      Serial.print(F("  - Found device at 0x"));
      if (addr < 16) Serial.print('0');
      Serial.println(addr, HEX);
      found++;
    }
  }

  if (found == 0) Serial.println(F("No I2C devices found."));
  else            Serial.println(F("Scan complete."));
  // Hold here so you can read results
  while (true) { delay(1000); }
}

// Debounce helper: returns true only when a *stable* press (HIGH->LOW) occurs
bool checkButtonPressed(Button& b, unsigned long now) {
  bool reading = digitalRead(b.pin); // HIGH (idle) -> LOW (pressed)
  if (reading != b.lastReading) {
    b.lastChangeTime = now;          // reading just changed; start debounce timer
    b.lastReading = reading;
  }
  if ((now - b.lastChangeTime) > DEBOUNCE_MS) {
    if (reading != b.stableState) {
      b.stableState = reading;       // accepted new stable state
      if (b.stableState == LOW) {
        return true;                 // stable falling edge = button pressed
      }
    }
  }
  return false;
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  setButtonsInputPullup();
  Wire.begin();

  if (RUN_I2C_SCANNER) {
    runI2CScanner(); // never returns
  }

  Serial.begin(115200);

  // Try to init the display
  if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    displayOK = true;
    display.setRotation(0); // 0,1,2,3 to rotate if needed
    showMessage("Button-O-LED", "Press A/B/C to show", "different messages");
  } else {
    displayOK = false;
    Serial.println(F("ERROR: SSD1306 init failed. Check wiring, address (0x3C?), power."));
    // Blink LED to indicate display error
    for (int i = 0; i < 6; i++) {
      digitalWrite(LED_BUILTIN, (i % 2) ? HIGH : LOW);
      delay(150);
    }
    digitalWrite(LED_BUILTIN, LOW);
  }
}

void loop() {
  unsigned long now = millis();

  if (checkButtonPressed(bA, now)) {
    showMessage("Button A", "Hello from Button A!", "Have a great build!");
  }
  if (checkButtonPressed(bB, now)) {
    showMessage("Button B", "You pressed Button B!", "OLED says hi.");
  }
  if (checkButtonPressed(bC, now)) {
    showMessage("Button C", "C says:", "Have a nice day!");
  }

  // (Optional) do other non-blocking tasks here...
}
