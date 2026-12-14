
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_INA219.h>
#include <math.h>

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET
);

// INA219
Adafruit_INA219 ina219;

// MOSFET
#define mcon 3

// Settings
const float OVERCURRENT_LIMIT = 2.5;

bool outputTripped = false;

uint8_t oledAddress = 0;
bool inaFound = false;

// ---------------- I2C SCANNER ----------------

void scanI2C() {

  Serial.println("\nScanning I2C bus...");

  for (uint8_t address = 1; address < 127; address++) {

    Wire.beginTransmission(address);
    uint8_t error = Wire.endTransmission();

    if (error == 0) {

      Serial.print("I2C device found at 0x");
      if (address < 16) Serial.print("0");

      Serial.println(address, HEX);

      if (address == 0x3C || address == 0x3D) {
        oledAddress = address;
      }

      if (address == 0x40) {
        inaFound = true;
      }
    }
  }

  Serial.println("I2C scan complete.\n");
}

// ---------------- SETUP ----------------

void setup() {

  Serial.begin(115200);
  delay(500);

  Serial.println("USB Power Monitor Starting...");

  pinMode(mcon, OUTPUT);
  digitalWrite(mcon, LOW);

  Wire.begin();

  scanI2C();

  // OLED initialization
  if (oledAddress == 0) {

    Serial.println("OLED not detected!");

    while (1);
  }

  Serial.print("Initializing OLED at 0x");
  Serial.println(oledAddress, HEX);

  if (!display.begin(SSD1306_SWITCHCAPVCC, oledAddress)) {

    Serial.println("OLED initialization failed!");

    while (1);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println("bps explore");

  display.setCursor(0, 16);
  display.println("USB Power Monitor");

  display.setCursor(0, 34);
  display.println("Initializing...");

  display.display();

  // INA219 initialization
  if (!inaFound || !ina219.begin()) {

    Serial.println("INA219 not found!");

    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("INA219 not found!");
    display.display();

    while (1);
  }

  ina219.setCalibration_32V_2A();

  Serial.println("INA219 Ready!");

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("bps - USB Monitor");
  display.setCursor(0, 16);
  display.println("Ready.");
  display.display();

  delay(1500);

  digitalWrite(mcon, HIGH);
}

// ---------------- MAIN LOOP ----------------

void loop() {

  float busVoltage = ina219.getBusVoltage_V();
  float shuntVoltage = ina219.getShuntVoltage_mV();
  float current_mA = ina219.getCurrent_mA();

  float current = fabs(current_mA) / 1000.0;
  float power = busVoltage * current;

  // One-hour projected consumption
  float estimated_mAh = current * 1000.0;

  // Overcurrent protection
  if (!outputTripped && current >= OVERCURRENT_LIMIT) {

    outputTripped = true;
    digitalWrite(mcon, LOW);

    Serial.println("WARNING: HIGH CURRENT!");
    Serial.println("MOSFET OUTPUT OFF");
  }

  if (outputTripped) {
    digitalWrite(mcon, LOW);
  } else {
    digitalWrite(mcon, HIGH);
  }

  // OLED DISPLAY

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  if (outputTripped) {

    display.setTextSize(1);
    display.setCursor(15, 2);
    display.println("!! WARNING !!");

    display.drawLine(0, 14, 127, 14, SSD1306_WHITE);

    display.setCursor(15, 21);
    display.println("HIGH CURRENT!");

    display.setCursor(5, 36);
    display.print("Limit: ");
    display.print(OVERCURRENT_LIMIT, 2);
    display.println(" A");

    display.setCursor(5, 46);
    display.print("Actual: ");
    display.print(current, 2);
    display.println(" A");

    display.setCursor(5, 56);
    display.println("OUTPUT: TRIPPED");

  } else {

    display.setTextSize(1);

    display.setCursor(0, 0);
    display.println("bps - USB Monitor");

    display.setCursor(0, 12);
    display.print("V: ");
    display.print(busVoltage, 2);
    display.println(" V");

    display.setCursor(0, 23);
    display.print("I: ");
    display.print(current * 1000.0, 0);
    display.println(" mA");

    display.setCursor(0, 34);
    display.print("P: ");
    display.print(power, 2);
    display.println(" W");

    display.setCursor(0, 45);
    display.print("1hr: ");
    display.print((int)estimated_mAh);
    display.println(" mAh");
  }

  display.display();

  // SERIAL MONITOR

  Serial.print("V: ");
  Serial.print(busVoltage, 2);

  Serial.print(" V | I: ");
  Serial.print(current_mA, 2);

  Serial.print(" mA | P: ");
  Serial.print(power, 2);

  Serial.print(" W | 1hr: ");
  Serial.print(estimated_mAh, 0);

  Serial.print(" mAh | MOSFET: ");
  Serial.println(outputTripped ? "OFF" : "ON");

  delay(1000);
}
