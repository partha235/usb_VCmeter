#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_ADS1X15.h>

// =====================================================
// OLED
// =====================================================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// =====================================================
// ADS1115
// =====================================================
Adafruit_ADS1115 ads;

// =====================================================
// MOSFET / DRIVER CONTROL
// =====================================================
#define MCON 5

// =====================================================
// CALIBRATION
// =====================================================

// ACS758-050B
// 40 mV/A = 0.040 V/A
const float sensitivity = 0.040;

// Current calibration correction
const float correctionFactor = 1.071;

// Your measured voltage calibration
const float voltageCalibration = 1.035;

// Desired runtime
const float desiredRuntimeHours = 6.0;

// ADS1115 GAIN_TWOTHIRDS
// ±6.144 V range
// 0.1875 mV per bit
const float ADS_LSB = 0.0001875;

// =====================================================
// ACS758 ZERO CURRENT VOLTAGE
// =====================================================
float QOV = 0;


// =====================================================
// SETUP
// =====================================================
void setup() {

  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("================================");
  Serial.println("   USB POWER MONITOR");
  Serial.println("================================");

  // MOSFET/driver control
  pinMode(MCON, OUTPUT);
  digitalWrite(MCON, LOW);

  // I2C
  Wire.begin();

  // ---------------------------------------------------
  // OLED
  // ---------------------------------------------------
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {

    Serial.println("OLED not found!");

    while (1);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println("USB Power Monitor");

  display.setCursor(0, 16);
  display.println("Initializing...");

  display.display();

  // ---------------------------------------------------
  // ADS1115
  // ---------------------------------------------------
  if (!ads.begin()) {

    Serial.println("ADS1115 not found!");

    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("ADS1115 ERROR");
    display.display();

    while (1);
  }

  // ±6.144 V
  ads.setGain(GAIN_TWOTHIRDS);

  Serial.println("ADS1115 detected");
  Serial.println("Gain: GAIN_TWOTHIRDS");
  Serial.println("LSB: 0.1875 mV");

  // ---------------------------------------------------
  // ACS758 ZERO CURRENT CALIBRATION
  // ---------------------------------------------------

  Serial.println();
  Serial.println("Calibrating ACS758...");
  Serial.println("MAKE SURE NO LOAD CURRENT IS FLOWING.");

  delay(2000);

  long sum = 0;

  const int samples = 200;

  for (int i = 0; i < samples; i++) {

    int16_t rawI = ads.readADC_SingleEnded(1);

    sum += rawI;

    delay(5);
  }

  float averageRaw = sum / (float)samples;

  QOV = averageRaw * ADS_LSB;

  Serial.print("Average ADC: ");
  Serial.println(averageRaw);

  Serial.print("QOV = ");
  Serial.print(QOV, 4);
  Serial.println(" V");

  // ---------------------------------------------------
  // READY
  // ---------------------------------------------------

  display.clearDisplay();

  display.setCursor(0, 0);
  display.println("USB Power Monitor");

  display.setCursor(0, 16);
  display.println("ADS1115 READY");

  display.setCursor(0, 28);
  display.print("QOV: ");
  display.print(QOV, 3);
  display.println("V");

  display.display();

  delay(2000);
}


// =====================================================
// LOOP
// =====================================================
void loop() {

  // ===================================================
  // TURN OUTPUT ON
  // ===================================================

  digitalWrite(MCON, HIGH);

  delay(10);

  // ===================================================
  // VOLTAGE MEASUREMENT
  // A0 = DIRECT 5.2 V INPUT
  // ===================================================

  int16_t rawV = ads.readADC_SingleEnded(0);

  float measuredVoltage = rawV * ADS_LSB;

  // Apply your measured calibration
  float actualVoltage = measuredVoltage * voltageCalibration;


  // ===================================================
  // CURRENT MEASUREMENT
  // A1 = ACS758
  // ===================================================

  int16_t rawI = ads.readADC_SingleEnded(1);

  float currentVoltage = rawI * ADS_LSB;

  // Difference from zero-current voltage
  float deltaVoltage = currentVoltage - QOV;

  // Convert voltage difference to current
  float current = deltaVoltage / sensitivity;

  // Calibration correction
  current = current * correctionFactor;


  // ===================================================
  // SMALL CURRENT NOISE FILTER
  // ===================================================

  if (fabs(current) < 0.03) {

    current = 0.0;
  }


  // ===================================================
  // POWER
  // ===================================================

  float power = actualVoltage * current;


  // ===================================================
  // ESTIMATED BATTERY CAPACITY
  // ===================================================

  float estimated_mAh =
      fabs(current) * 1000.0 * desiredRuntimeHours;


  // ===================================================
  // OVERCURRENT PROTECTION
  // ===================================================

  if (fabs(current) >= 5.0) {

    digitalWrite(MCON, LOW);

    Serial.println();
    Serial.println("!!! OVERCURRENT !!!");
    Serial.println("Output switched OFF.");

    power = 0;
  }


  // ===================================================
  // OLED
  // ===================================================

  display.clearDisplay();

  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("USB Power Monitor");

  // Voltage
  display.setCursor(0, 16);
  display.print("V: ");
  display.print(actualVoltage, 2);
  display.println(" V");

  // Current
  display.setCursor(0, 27);
  display.print("I: ");
  display.print(current * 1000.0, 0);
  display.println(" mA");

  // Power
  display.setCursor(0, 38);
  display.print("P: ");
  display.print(power, 2);
  display.println(" W");

  // Battery
  display.setCursor(0, 50);
  display.print("6h: ");
  display.print((int)estimated_mAh);
  display.println(" mAh");

  display.display();


  // ===================================================
  // SERIAL DEBUG
  // ===================================================

  Serial.print("RAW V: ");
  Serial.print(rawV);

  Serial.print("\tADC V: ");
  Serial.print(measuredVoltage, 3);

  Serial.print("\tVoltage: ");
  Serial.print(actualVoltage, 2);
  Serial.print(" V");

  Serial.print("\tRAW I: ");
  Serial.print(rawI);

  Serial.print("\tACS V: ");
  Serial.print(currentVoltage, 3);

  Serial.print("\tCurrent: ");
  Serial.print(current * 1000.0, 0);
  Serial.print(" mA");

  Serial.print("\tPower: ");
  Serial.print(power, 2);
  Serial.print(" W");

  Serial.print("\t6h: ");
  Serial.print((int)estimated_mAh);
  Serial.println(" mAh");


  delay(1000);
}