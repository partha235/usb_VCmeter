#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_ADS1X15.h>

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET   -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ADS1115
Adafruit_ADS1115 ads;

// MOSFET
#define mcon 5

// Calibration
const float sensitivity      = 0.040;   // 40 mV/A
const float correctionFactor = 0.42;    // start with 1.00, we will fine-tune
const float dividerRatio     = 1.035;
const float desiredRuntimeHours = 6.0;

// Correct LSB for GAIN_TWOTHIRDS
const float ADS_LSB_mV = 0.1875;

float QOV = 0.0;

void setup() {
  Serial.begin(115200);
  Serial.println("USB Power Monitor starting...");

  pinMode(mcon, OUTPUT);
  digitalWrite(mcon, LOW);

  Wire.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found!");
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

  if (!ads.begin()) {
    Serial.println("ADS1115 not found!");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("ADS1115 not found!");
    while (1);
  }
  ads.setGain(GAIN_TWOTHIRDS);   // ±6.144 V → 0.1875 mV/bit

  // Calibrate QOV with CORRECT LSB
  long sum = 0;
  for (int i = 0; i < 100; i++) {
    sum += ads.readADC_SingleEnded(1);
    delay(5);
  }
  QOV = (sum / 100.0) * ADS_LSB_mV / 1000.0;   // now correct
  Serial.print("QOV (real zero-current): ");
  Serial.print(QOV, 4);
  Serial.println(" V");   // should now be ~2.50 – 2.60 V

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("bps - USB Monitor");
  display.setCursor(0, 16);
  display.println("Ready.");
  display.display();
  delay(1500);
}

void loop() {
  
  digitalWrite(mcon, HIGH);

  // Voltage (A0)
  int16_t rawV = ads.readADC_SingleEnded(0);
  float sensorVoltage = rawV * ADS_LSB_mV / 1000.0;
  float actualVoltage = sensorVoltage * dividerRatio;

  // Current (A1)
  int16_t rawI = ads.readADC_SingleEnded(1);
  float currentVoltage = rawI * ADS_LSB_mV / 1000.0;
  float delta = currentVoltage - QOV;
  float current = (delta / sensitivity) * correctionFactor;

  current = -current;   // flip direction

  if (abs(current) < 0.020) current = 0.0;   // slightly tighter noise floor

  if (current >= 5.0) {
    digitalWrite(mcon, LOW);
    Serial.println("⚠ High current! Output OFF");
  }

  float power = actualVoltage * current;
  float estimated_mAh = abs(current) * 1000.0 * desiredRuntimeHours;

  // OLED
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("bps - USB Monitor");
  display.setCursor(0, 16);
  display.print("V: "); display.print(actualVoltage, 2); display.println(" V");
  display.setCursor(0, 26);
  display.print("I: "); display.print(abs(current)*1000.0, 0); display.println(" mA");
  display.setCursor(0, 36);
  display.print("P: "); display.print(power, 2); display.println(" W");
  display.setCursor(0, 48);
  display.print("Est: "); display.print((int)estimated_mAh); display.println(" mAh");
  // display.setCursor(0, 58);
  // display.println("bps explore");
  display.display();

  // Serial
  Serial.print("V: "); Serial.print(actualVoltage, 2);
  Serial.print(" V  |  I: "); Serial.print(current * 1000.0, 0);
  Serial.print(" mA  |  P: "); Serial.print(power, 2);
  Serial.print(" W  |  Est: "); Serial.print((int)estimated_mAh);
  Serial.println(" mAh");

  delay(1000);
}