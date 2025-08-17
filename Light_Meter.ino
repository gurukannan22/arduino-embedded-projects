/*
  LuxBuddy — LDR + OLED Light Meter (fixed analog polarity)
  ---------------------------------------------------------
  Symptom: Display showed "Bright" when lights were OFF, and "Dim" when ON.
  Fix: Invert the analog reading so higher numbers = brighter light.

  Wiring (Arduino Uno)
  LDR module:  VCC->5V, GND->GND, AO->A0, DO->D2
  OLED I2C:    VCC->5V, GND->GND, SCL->A5, SDA->A4

  Libraries:
  - Adafruit SSD1306
  - Adafruit GFX
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------- Display config ----------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define I2C_ADDRESS 0x3C     // Try 0x3D if your display is blank
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ---------- Pins ----------
const int LDR_AO = A0;       // Analog Out from LDR module
const int LDR_DO = 2;        // Digital Out (threshold) from LDR module

// ---------- Tunables ----------
const byte LDR_SAMPLES = 10; // Average N samples for smoother reading
const uint16_t UPDATE_MS = 100;

// ---------- Helpers ----------
int readLDRAvg(byte samples = LDR_SAMPLES) {
  long sum = 0;
  for (byte i = 0; i < samples; i++) {
    sum += analogRead(LDR_AO);   // Raw AO: 0..1023 (module-dependent polarity)
    delay(2);
  }
  return (int)(sum / samples);
}

const char* labelFor(int v) {
  // v is interpreted as "brightness" (higher = brighter)
  if (v > 800) return "Bright";
  if (v > 400) return "Indoor";
  if (v > 150) return "Dim";
  return "Dark";
}

// Simple sun/moon icons
void drawSun(int cx, int cy) {
  display.drawCircle(cx, cy, 7, SSD1306_WHITE);
  display.drawLine(cx, cy - 11, cx, cy - 7, SSD1306_WHITE);
  display.drawLine(cx, cy + 11, cx, cy + 7, SSD1306_WHITE);
  display.drawLine(cx - 11, cy, cx - 7, cy, SSD1306_WHITE);
  display.drawLine(cx + 11, cy, cx + 7, cy, SSD1306_WHITE);
  display.drawLine(cx - 8, cy - 8, cx - 5, cy - 5, SSD1306_WHITE);
  display.drawLine(cx + 8, cy - 8, cx + 5, cy - 5, SSD1306_WHITE);
  display.drawLine(cx - 8, cy + 8, cx - 5, cy + 5, SSD1306_WHITE);
  display.drawLine(cx + 8, cy + 8, cx + 5, cy + 5, SSD1306_WHITE);
}

void drawMoon(int cx, int cy) {
  display.fillCircle(cx, cy, 8, SSD1306_WHITE);
  display.fillCircle(cx + 3, cy - 2, 8, SSD1306_BLACK);
}

// ---------- Arduino ----------
void setup() {
  pinMode(LDR_DO, INPUT);      // Comparator output
  Serial.begin(115200);

  if (!display.begin(SSD1306_SWITCHCAPVCC, I2C_ADDRESS)) {
    for(;;){}                  // Halt if OLED not found
  }

  // Splash
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("LuxBuddy Light Meter"));
  display.setCursor(0, 10);
  display.println(F("Fixed analog polarity"));
  display.display();
  delay(900);
}

void loop() {
  // 1) Read raw AO (module-dependent): many boards give HIGHER in DARK.
  const int rawAO = readLDRAvg();         // 0..1023 (unknown polarity)

  // 2) Invert so that HIGHER = BRIGHTER for the UI/labels.
  const int bright = 1023 - rawAO;        // 0..1023 (0=dark, 1023=bright)

  // 3) Map to percent and bar using the corrected "bright" value.
  const int percent = map(bright, 0, 1023, 0, 100);
  const int bar     = map(bright, 0, 1023, 0, 120);

  // 4) DO logic: per your request, treat HIGH as "night".
  //    If the icon is wrong, flip to (digitalRead(LDR_DO) == LOW).
  const bool isNight = (digitalRead(LDR_DO) == HIGH);

  // ----- Serial debug -----
  Serial.println(F("---- LDR ----"));
  Serial.print(F("AO raw: "));   Serial.print(rawAO);
  Serial.print(F("  bright(inv): ")); Serial.print(bright);
  Serial.print(F("  %: ")); Serial.print(percent); Serial.print(F("%  "));
  Serial.print(F("DO: ")); Serial.println(isNight ? F("NIGHT(HIGH)") : F("DAY(LOW)"));

  // ----- OLED -----
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Line 1: Percent
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("Light: "));
  display.print(percent);
  display.println(F("%"));

  // Line 2: Raw + Inverted for clarity
  display.setCursor(0, 10);
  display.print(F("AO: "));
  display.print(rawAO);
  display.print(F("  Inv: "));
  display.println(bright);

  // Big label (Bright/Indoor/Dim/Dark) from corrected value
  display.setTextSize(2);
  display.setCursor(0, 24);
  display.print(labelFor(bright));

  // Icon top-right
  const int icx = 112, icy = 12;
  if (isNight) drawMoon(icx, icy);
  else         drawSun(icx, icy);

  // Bottom bar
  const int x = 4, y = 44, h = 14, w = 120;
  display.drawRect(x - 1, y - 1, w + 2, h + 2, SSD1306_WHITE);
  display.fillRect(x, y, bar, h, SSD1306_WHITE);

  // Footer: DO status text
  display.setTextSize(1);
  display.setCursor(0, 60);
  display.print(F("DO: "));
  display.print(isNight ? F("NIGHT (HIGH)") : F("DAY (LOW)"));

  display.display();
  delay(UPDATE_MS);
}
