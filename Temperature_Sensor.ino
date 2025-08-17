/*
  DHT11 + SSD1306 OLED (128x64) on Arduino Uno R3
  - Reads temperature (°C and °F) and humidity every ~2 seconds
  - Displays on OLED and prints to Serial
  - Handles sensor read failures and OLED init failures gracefully

  Wiring (Uno):
    DHT11 3-pin module:
      VCC -> 5V
      GND -> GND
      OUT -> D2
      *If your module lacks a pull-up: add 10k between OUT and VCC.

    OLED (SSD1306 I2C 128x64):
      VCC -> 3.3V or 5V (check your module; many accept both)
      GND -> GND
      SDA -> A4 (SDA)
      SCL -> A5 (SCL)
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>

// --- DHT settings ---
#define DHTPIN   2        // Data pin from DHT11 goes to D2
#define DHTTYPE  DHT11    // DHT11 sensor
DHT dht(DHTPIN, DHTTYPE);

// --- OLED settings ---
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64

// Change to 0x3D if your display scans/shows up at that address
#define SCREEN_ADDRESS 0x3C

// -1 for no reset pin (most small I2C OLEDs don't expose a reset pin)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Track if the display initialised successfully
bool displayOK = false;

void showStartingScreen() {
  if (!displayOK) return;
  display.clearDisplay();
  display.setTextSize(2);     // Readable on 0.96"
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("Starting"));
  display.println(F("..."));
  display.display();
}

void showErrorOnOLED(const __FlashStringHelper *line1, const __FlashStringHelper *line2) {
  if (!displayOK) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(line1);
  display.println(line2);
  display.display();
}

void setup() {
  Serial.begin(9600);
  // For boards with native USB, wait for Serial. On Uno it's optional:
  // while (!Serial) {}

  dht.begin();

  // Try to initialise the OLED
  if (display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    displayOK = true;
    display.cp437(true);  // enable extended characters (degree symbol)
    showStartingScreen();
  } else {
    displayOK = false;
    Serial.println(F("SSD1306 init failed. Check wiring/address (0x3C vs 0x3D)."));
  }
  delay(1000); // Brief pause for the splash/Starting screen
}

void loop() {
  // DHT11 should not be polled faster than ~1 Hz; we use ~2 s.
  float h = dht.readHumidity();
  float tC = dht.readTemperature();        // Celsius
  // float tF = dht.readTemperature(true); // Alternatively, ask library for Fahrenheit
  float tF = tC * 9.0 / 5.0 + 32.0;        // Compute Fahrenheit ourselves

  if (isnan(h) || isnan(tC)) {
    Serial.println(F("DHT read error. Check wiring, power, and timing."));
    showErrorOnOLED(F("DHT read error"), F("Check wiring/power"));
    delay(2000);
    return;
  }

  // --- Serial output (useful for debugging) ---
  Serial.print(F("Temp: "));
  Serial.print(tC, 1);
  Serial.print(F(" °C ("));
  Serial.print(tF, 1);
  Serial.print(F(" °F)  Hum: "));
  Serial.print(h, 0);
  Serial.println(F(" %"));

  // --- OLED output ---
  if (displayOK) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    // Line 1: “Temp: 24.3°C (75.7°F)”
    display.setTextSize(1);       // 1: crisp text; 2 also works if you want larger
    display.setCursor(0, 8);

    display.print(F("Temp: "));
    display.print(tC, 1);
    display.write(248);           // degree symbol (°) using CP437
    display.print(F("C ("));
    display.print(tF, 1);
    display.write(248);
    display.print(F("F)"));

    // Line 2: “Hum: 60%”
    display.setCursor(0, 28);
    display.print(F("Hum: "));
    display.print(h, 0);
    display.print(F("%"));

    display.display();
  }

  delay(2000); // ~2 seconds between reads
}
