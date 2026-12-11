
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// =================================
// PROMETHEON - ESP32 TEST FIRMWARE
// =================================

// HC-SR04
#define TRIG_PIN 26
#define ECHO_PIN 27

// DS18B20
#define TEMP_PIN 4

// Status LEDs
#define RED_LED 18
#define YELLOW_LED 19
#define GREEN_LED 23

// OLED
#define OLED_SDA 21
#define OLED_SCL 22
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

// Distance thresholds
#define DANGER_DISTANCE 30.0
#define WARNING_DISTANCE 100.0

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

OneWire oneWire(TEMP_PIN);
DallasTemperature temperatureSensor(&oneWire);

float distanceCm = -1;
float temperatureC = DEVICE_DISCONNECTED_C;

bool oledReady = false;
bool temperatureReady = false;

// =================================
// SAFE GPIO INITIALIZATION
// =================================

void initializeGPIO() {

  digitalWrite(TRIG_PIN, LOW);
  pinMode(TRIG_PIN, OUTPUT);

  pinMode(ECHO_PIN, INPUT);

  digitalWrite(RED_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(GREEN_LED, LOW);

  pinMode(RED_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
}

// =================================
// DISTANCE MEASUREMENT
// =================================

float readDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration =
    pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  float distance = duration * 0.0343 / 2.0;

  if (distance < 2 || distance > 400) {
    return -1;
  }

  return distance;
}

// =================================
// TEMPERATURE MEASUREMENT
// =================================

float readTemperature() {

  temperatureSensor.requestTemperatures();

  float value =
    temperatureSensor.getTempCByIndex(0);

  if (value == DEVICE_DISCONNECTED_C) {
    return DEVICE_DISCONNECTED_C;
  }

  if (value < -55 || value > 125) {
    return DEVICE_DISCONNECTED_C;
  }

  return value;
}

// =================================
// STATUS LED CONTROL
// =================================

void turnOffLEDs() {

  digitalWrite(RED_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(GREEN_LED, LOW);
}

void updateLEDs(float distance) {

  turnOffLEDs();

  if (distance < 0) {
    digitalWrite(RED_LED, HIGH);
  }

  else if (distance < DANGER_DISTANCE) {
    digitalWrite(RED_LED, HIGH);
  }

  else if (distance < WARNING_DISTANCE) {
    digitalWrite(YELLOW_LED, HIGH);
  }

  else {
    digitalWrite(GREEN_LED, HIGH);
  }
}

// =================================
// OLED DISPLAY
// =================================

void updateDisplay() {

  if (!oledReady) {
    return;
  }

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("PROMETHEON");
  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);

  display.setCursor(0, 17);
  display.print("Distance: ");

  if (distanceCm < 0) {
    display.println("NO ECHO");
  } else {
    display.print(distanceCm, 1);
    display.println(" cm");
  }

  display.setCursor(0, 31);
  display.print("Temperature: ");

  if (temperatureC == DEVICE_DISCONNECTED_C) {
    display.println("ERROR");
  } else {
    display.print(temperatureC, 1);
    display.println(" C");
  }

  display.setCursor(0, 47);

  if (distanceCm < 0) {
    display.println("STATUS: SENSOR ERROR");
  }

  else if (distanceCm < DANGER_DISTANCE) {
    display.println("STATUS: DANGER");
  }

  else if (distanceCm < WARNING_DISTANCE) {
    display.println("STATUS: WARNING");
  }

  else {
    display.println("STATUS: NORMAL");
  }

  display.display();
}

// =================================
// SERIAL DIAGNOSTICS
// =================================

void printDiagnostics() {

  Serial.println("\n==========================");
  Serial.println(" PROMETHEON DIAGNOSTICS");
  Serial.println("==========================");

  Serial.print("Distance: ");

  if (distanceCm < 0) {
    Serial.println("Sensor error");
  } else {
    Serial.print(distanceCm);
    Serial.println(" cm");
  }

  Serial.print("Temperature: ");

  if (temperatureC == DEVICE_DISCONNECTED_C) {
    Serial.println("Sensor disconnected");
  } else {
    Serial.print(temperatureC);
    Serial.println(" C");
  }

  Serial.println("==========================");
}

// =================================
// SETUP
// =================================

void setup() {

  Serial.begin(115200);

  initializeGPIO();

  Wire.begin(OLED_SDA, OLED_SCL);

  oledReady =
    display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  temperatureSensor.begin();

  temperatureReady =
    temperatureSensor.getDeviceCount() > 0;

  if (oledReady) {

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 15);
    display.println("PROMETHEON");
    display.println("System starting...");
    display.display();
  }

  Serial.println("\nPROMETHEON STARTED");

  Serial.print("OLED: ");
  Serial.println(oledReady ? "READY" : "NOT DETECTED");

  Serial.print("DS18B20: ");
  Serial.println(temperatureReady ? "READY" : "NOT DETECTED");

  delay(1500);
}

// =================================
// MAIN LOOP
// =================================

void loop() {

  distanceCm = readDistance();

  temperatureC = readTemperature();

  updateLEDs(distanceCm);

  updateDisplay();

  printDiagnostics();

  delay(500);
}
