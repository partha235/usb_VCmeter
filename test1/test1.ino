#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_ADS1X15.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_ADS1115 ads;

void setup() {
  Wire.begin();
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  if (!ads.begin()) {
    display.setCursor(0, 0);
    display.println("ADS1115 not found!");
    display.display();
    while (1);
  }
  ads.setGain(GAIN_ONE);
}

void loop() {
  int16_t rawA0 = ads.readADC_SingleEnded(0);
  int16_t rawA2 = ads.readADC_SingleEnded(2);
  float voltA0 = rawA0 * 0.125 / 1000.0;
  float voltA2 = rawA2 * 0.125 / 1000.0;

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("ADS1115 Readings:");
  display.print("A0: "); display.print(rawA0); display.print(" | ");
  display.print(voltA0, 3); display.println("V");

  display.print("A2: "); display.print(rawA2); display.print(" | ");
  display.print(voltA2, 3); display.println("V");

  display.display();
  delay(1000);
}
