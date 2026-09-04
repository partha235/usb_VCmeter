#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_ADS1X15.h>

// OLED Config
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ADS1115 Config
Adafruit_ADS1115 ads;

// MOSFET control pin
#define mcon 5

// Calibration Constants
const float sensitivity = 0.04; // 40 mV/A for ACS758-050B
const float correctionFactor = 1.071; // Manual calibration factor
const float dividerRatio = 1.035;  // Voltage divider ratio
const float desiredRuntimeHours = 6.0;

// Global: Zero current output voltage of ACS758
float QOV = 0;

void setup() {
  Serial.begin(115200);
  Serial.print("starting");
  pinMode(mcon, OUTPUT);
  digitalWrite(mcon, LOW);

  // Initialize I2C
  Wire.begin();

  // Initialize OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found!");
    while (1);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Show title before ADS1115 init
  display.setCursor(0, 0);
  display.println("USB Power Monitor");
  display.setCursor(0, 16);
  display.println("Initializing...");
  display.display();

  // Initialize ADS1115
  if (!ads.begin()) {
    Serial.println("ADS1115 not found!");
    display.setCursor(0, 32);
    display.println("ADS1115 not found!");
    display.display();
    while (1);
  }
  ads.setGain(GAIN_TWOTHIRDS); // ±6.144V
 // ±4.096V range (1 bit = 125 µV)

  // Calibrate ACS758 zero-current voltage (QOV)
  long sum = 0;
  for (int i = 0; i < 100; i++) {
    sum += ads.readADC_SingleEnded(1); // A1 for ACS758
    delay(5);
  }
  QOV = (sum / 100.0) * 0.125 / 1000.0; // Convert to volts
  Serial.print("QOV (Zero current voltage): ");
  Serial.print(QOV, 4);
  Serial.println(" V");

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("USB Power Monitor");
  display.setCursor(0, 16);
  display.println("Ready.");
  display.display();
  delay(1500);
}


void loop() {
  digitalWrite(mcon, HIGH); // Turn ON output

  // Read voltage divider (A0)
  int16_t rawV = ads.readADC_SingleEnded(0);
  float sensorVoltage = rawV * 0.1875 / 1000.0; // V
 // mV to V
  float actualVoltage = sensorVoltage * dividerRatio;

  // Read current sensor (A1)
  int16_t rawI = ads.readADC_SingleEnded(1);
  float currentVoltage = rawI * 0.125 / 1000.0; // mV to V
  float delta = currentVoltage - QOV;
  float current = (delta / sensitivity) * correctionFactor;

  if (abs(current) < 0.03) current = 0.0; // Noise filtering

  // Overcurrent Protection
  if (current >= 5.0) {
    digitalWrite(mcon, LOW);
    Serial.println("⚠ High current alert! Output OFF.");
  }

  float power = actualVoltage * current;
  float estimated_mAh = abs(current) * 1000.0 * desiredRuntimeHours;
  delay(2); // small pause between OLED and ADS calls

  // --- OLED Display ---
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("USB Power Monitor");

  display.setCursor(0, 16);
  display.print("V: ");
  display.print(actualVoltage, 2);
  display.println(" V");

  display.setCursor(0, 26);
  display.print("I: ");
  display.print(abs(current) * 1000.0, 0);
  display.println(" mA");

  display.setCursor(0, 36);
  display.print("P: ");
  display.print(power, 2);
  display.println(" W");

  display.setCursor(0, 48);
  display.print("Est: ");
  display.print((int)estimated_mAh);
  display.println(" mAh");

  display.display();

  // --- Serial Monitor Output ---
  Serial.print("Voltage: ");
  Serial.print(actualVoltage, 2);
  Serial.print(" V\t");

  Serial.print("Current: ");
  Serial.print(current * 1000.0, 0);
  Serial.print(" mA\t");

  Serial.print("Power: ");
  Serial.print(power, 2);
  Serial.print(" W\t");

  Serial.print("Battery (");
  Serial.print(desiredRuntimeHours);
  Serial.print("h): ");
  Serial.print((int)estimated_mAh);
  Serial.println(" mAh");

  delay(1000);
}
