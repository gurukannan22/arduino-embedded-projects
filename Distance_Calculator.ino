#include <Adafruit_BusIO_Register.h>
#include <Adafruit_I2CDevice.h>
#include <Adafruit_I2CRegister.h>
#include <Adafruit_SPIDevice.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define OLED_WIDTH 128 // OLED display width, in pixels
#define OLED_HEIGHT 64 // OLED display height, in pixels

#define TRIG_PIN   3 // Arduino Nano pin connected to TRIG of ultrasonic sensor
#define ECHO_PIN   2 // Arduino Nano pin connected to ECHO of ultrasonic sensor

// Declare SSD1306 display object connected to I2C
Adafruit_SSD1306 oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

float duration_us, distance_cm, distance_m;

void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Initialize OLED display with address 0x3C for 128x64
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    while (true);
  }

  delay(2000); // wait for initializing
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(WHITE);
  oled.setCursor(0, 10);
  oled.println("Welcome to Ednue Tech");
  delay(1000);
  oled.println("Distance Calculator Using UltraSonic Sensor");
  oled.display();
  delay(1000);
}

void loop() {
  // Trigger ultrasonic sensor
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Measure the pulse duration from ECHO pin
  duration_us = pulseIn(ECHO_PIN, HIGH);

  // Calculate distances
  distance_cm = 0.017 * duration_us;     // in cm
  distance_m  = distance_cm / 100.0;     // in meters

  // Print to Serial Monitor
  Serial.print("Distance: ");
  Serial.print(distance_cm, 1);
  Serial.print(" cm | ");
  Serial.print(distance_m, 2);
  Serial.println(" m");

  // Display on OLED
  oled.clearDisplay();

  oled.setTextSize(2);
  oled.setCursor(0, 0);
  oled.print(distance_cm, 1);
  oled.println(" cm");

  oled.setTextSize(2);
  oled.setCursor(0, 30);
  oled.print(distance_m, 2);
  oled.println(" m");

  oled.display();

  delay(500);
}
