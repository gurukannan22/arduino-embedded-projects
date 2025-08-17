// BlueLink OLED Terminal — Arduino Uno R3 SMD + ZS-040 (HC-05/HC-06) + SSD1306 I2C
// Behavior: Receive text over Bluetooth (9600 bps), display on OLED (I2C 0x3C),
// and echo a confirmation back over Bluetooth. Handles messages up to 64 chars.

// ----- Libraries -----
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SoftwareSerial.h>

// ----- Display configuration -----
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1           // No reset pin used on typical I2C OLEDs
#define OLED_ADDR 0x3C          // Assumed address per project spec

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ----- Bluetooth (SoftwareSerial) pins -----
// Per spec: RX=D2, TX=D3 at 9600 baud. Note: SoftwareSerial args are (RX, TX).
const uint8_t BT_RX_PIN = 2;    // Uno D2  (connects to HC-05 TXD)
const uint8_t BT_TX_PIN = 3;    // Uno D3  (connects to HC-05 RXD)
SoftwareSerial bt(BT_RX_PIN, BT_TX_PIN);

// ----- Serial settings -----
const unsigned long BAUD = 9600;       // Both USB Serial (debug) and Bluetooth

// ----- Message buffer -----
const uint8_t MAX_MSG = 64;            // Maximum message length we accept
char msgBuf[MAX_MSG + 1];              // +1 for terminating null
uint8_t msgLen = 0;                    // Current length
bool msgReady = false;                 // Becomes true when we see newline

// ----- UI helpers -----
void showBanner() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("BlueLink OLED Terminal"));
  display.println(F("----------------------"));
  display.println(F("Send text via BT..."));
  display.display();
}

void showMessage(const char* text) {
  // Strategy: clear screen each message and use built-in wrapping
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("BlueLink OLED Terminal"));
  display.println(F("----------------------"));
  display.setTextWrap(true);   // Let Adafruit_GFX wrap text at screen edge
  display.print(F("> "));
  display.println(text);
  display.display();
}

// Non-blocking reader: accumulate chars until newline or length cap.
// Ignores carriage returns. Silently truncates beyond MAX_MSG (until newline).
void pollBluetooth() {
  while (bt.available() > 0) {
    char c = bt.read();

    if (c == '\r') {
      // ignore CR
      continue;
    } else if (c == '\n') {
      // End of message
      msgBuf[msgLen] = '\0';
      if (msgLen > 0) {
        msgReady = true;
      }
      msgLen = 0; // reset for next message
    } else {
      // Regular character
      if (msgLen < MAX_MSG) {
        msgBuf[msgLen++] = c;
      } else {
        // Overflow: keep reading but discard until newline
        // (could blink LED to indicate overflow if desired)
      }
    }
  }
}

void setup() {
  // Start USB serial for optional debugging (kept free by using SoftwareSerial for BT)
  Serial.begin(BAUD);

  // Start Bluetooth SoftwareSerial
  bt.begin(BAUD);

  // Initialize I2C + OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    // Display init failed: print error over Serial and BT, then blink onboard LED
    Serial.println(F("SSD1306 init failed. Check wiring and I2C address (0x3C)."));
    bt.println(F("ERR: OLED init failed"));
    pinMode(LED_BUILTIN, OUTPUT);
    // Blink forever to signal error
    while (true) {
      digitalWrite(LED_BUILTIN, HIGH);
      delay(200);
      digitalWrite(LED_BUILTIN, LOW);
      delay(200);
    }
  }

  showBanner();

  Serial.println(F("BlueLink OLED Terminal ready."));
  Serial.println(F("Pair to HC-05/HC-06 at 9600 baud. Send a line to display."));
  bt.println(F("BlueLink OLED ready. Send text (end with newline)."));
}

void loop() {
  // Continuously poll for incoming Bluetooth data without blocking
  pollBluetooth();

  // When a complete line is ready, show it and send an ACK
  if (msgReady) {
    showMessage(msgBuf);

    // Echo confirmation back to the sender
    bt.print(F("ACK: "));
    bt.println(msgBuf);

    // Optional: also print to USB Serial for debugging
    Serial.print(F("RX: "));
    Serial.println(msgBuf);

    msgReady = false;
  }

  // Do other non-blocking tasks here if needed
}
