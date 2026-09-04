#include <SoftI2C.h> // Software I2C for ADS1115

// SoftI2C pins for ADS1115
#define SDA_PIN 11
#define SCL_PIN 10
SoftI2C SoftWire = SoftI2C(SDA_PIN, SCL_PIN);

// ADS1115 settings
#define ADS1115_ADDRESS 0x48
#define ADS1115_REG_CONVERT 0x00
#define ADS1115_REG_CONFIG 0x01
#define ADS1115_PGA_4_096V 0x0200
#define ADS1115_MODE_SINGLE 0x0100
#define ADS1115_DR_128SPS 0x0000
#define mcon 4

// Calibration constants
const float sensitivity = 0.04; // 40 mV/A for ACS758-050B
const float correctionFactor = 1.071;
const float dividerRatio = 1.18;
const float desiredRuntimeHours = 6.0;
const int numSamples = 10;
float QOV = 0;

bool scanSoftI2C() {
  Serial.begin(115200);
  while (!Serial);
  Serial.println(F("Scanning SoftI2C (D11/SDA, D10/SCL) for ADS1115 (0x48)..."));
  bool found = false;
  for (uint8_t address = 1; address < 127; address++) {
    SoftWire.beginTransmission(address);
    if (SoftWire.endTransmission() == 0) {
      Serial.print(F("Found device at 0x"));
      if (address < 16) Serial.print(F("0"));
      Serial.println(address, HEX);
      if (address == 0x48) found = true;
    }
    delayMicroseconds(1000);
  }
  if (!found) Serial.println(F("ADS1115 not found at 0x48! Check wiring."));
  return found;
}

void writeRegister(uint8_t reg, uint16_t value) {
  SoftWire.beginTransmission(ADS1115_ADDRESS);
  SoftWire.write(reg);
  SoftWire.write(value >> 8);
  SoftWire.write(value & 0xFF);
  SoftWire.endTransmission();
}

uint16_t readRegister(uint8_t reg) {
  SoftWire.beginTransmission(ADS1115_ADDRESS);
  SoftWire.write(reg);
  SoftWire.endTransmission();
  SoftWire.requestFrom(ADS1115_ADDRESS, 2);
  uint8_t high = SoftWire.read();
  uint8_t low = SoftWire.read();
  return (high << 8) | low;
}

int16_t readADC_SingleEnded(uint8_t channel) {
  uint16_t config = 0xC000 | ADS1115_PGA_4_096V | ADS1115_MODE_SINGLE | ADS1115_DR_128SPS;
  if (channel == 0) config |= 0x4000; // A0 (voltage divider)
  else if (channel == 1) config |= 0x5000; // A1 (current sensor)
  writeRegister(ADS1115_REG_CONFIG, config);
  delay(8); // Max conversion time at 128SPS
  return readRegister(ADS1115_REG_CONVERT);
}

float readADCAverage(uint8_t channel) {
  uint32_t sum = 0;
  for (int i = 0; i < numSamples; i++) {
    sum += readADC_SingleEnded(channel);
    delayMicroseconds(50);
  }
  return sum / (float)numSamples;
}

void setup() {
  pinMode(mcon, OUTPUT);
  digitalWrite(mcon, LOW);

  SoftWire.begin();
  if (!scanSoftI2C()) {
    Serial.println(F("Halting: ADS1115 required."));
    while (1);
  }

  float sum = 0;
  for (int i = 0; i < 100; i++) {
    sum += readADCAverage(1); // A1 for ACS758
    delay(2);
  }
  QOV = (sum / 100.0) * (3.3 / 32767.0); // 3.3V VDD
  Serial.print(F("QOV (Zero current voltage): "));
  Serial.print(QOV, 4);
  Serial.println(F(" V"));

  ADCSRA &= ~(1 << ADEN); // Disable Nano ADC
}

void loop() {
  static bool outputOn = false;
  if (!outputOn) {
    digitalWrite(mcon, HIGH);
    outputOn = true;
  }

  // Read voltage (A0: voltage divider)
  float rawV = readADCAverage(0);
  // float sensorVoltage = rawV * (3.3 / 32767.0); // 3.3V VDD
  // float actualVoltage = sensorVoltage * dividerRatio;

  // Read current (A1: ACS758)
  float rawI = readADCAverage(1);
  // float currentVoltage = rawI * (3.3 / 32767.0);
  // float delta = currentVoltage - QOV;
  // float current = (delta / sensitivity) * correctionFactor;

  // if (abs(current) < 0.03) current = 0.0; // Noise filtering

  // if (current >= 5.0) {
  //   digitalWrite(mcon, LOW);
  //   outputOn = false;
  //   Serial.println(F("⚠ High current alert! Output OFF."));
  // }

  // float power = actualVoltage * current;
  // int estimated_mAh = abs(current) * 1000 * desiredRuntimeHours;

  Serial.print(F("rawV: "));
  Serial.print(rawV, 2);
  Serial.print(F(" V\trawI: "));
  // Serial.print(current * 1000, 0);
  Serial.println(rawI, 2);
  // Serial.print(F(" mA\tPower: "));
  // Serial.print(power, 2);
  // Serial.print(F(" W\tBattery ("));
  // Serial.print(desiredRuntimeHours);
  // Serial.print(F("h): "));
  // Serial.print(estimated_mAh);
  // Serial.println(F(" mAh"));

  delay(1000);
} 