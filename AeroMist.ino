/*
  AeroMist ESP32 Firmware V4.2 - automatic threshold control

  Sensors:
    DHT11 DATA -> GPIO4
    Sharp GP2Y1010AU0F LED transistor -> GPIO25
    Sharp sensor Vo -> GPIO34 through 1k/1k divider

  Relay:
    Relay 2 IN2 -> GPIO27 (active-low assumption)

  AUTOMATIC CONTROL WITH HYSTERESIS:
    Turn Relay 2 ON if:
      temperature > 30.0 C OR dust raw ADC average > 300.

    Turn Relay 2 OFF only when BOTH are true:
      temperature <= 28.0 C AND dust raw ADC average <= 290.

    The displayed TH bands are:
      Temperature: 28-30 C
      Dust: 290-300 raw ADC counts

  IMPORTANT:
    "Dust" is the Sharp sensor raw ADC average, NOT calibrated PM2.5 ug/m3.
    No voltage values, pump state, or JSON are printed.

  Serial: 115200 baud.
  Manual commands: PUMP_ON, PUMP_OFF, AUTO

  Safety:
    - Relay 2 is forced OFF at boot.
    - Verify motor startup/stall current, relay contact rating, and 5V
      supply capacity before connecting/running the motor.
    - ESP32 VIN/USB 5V is not automatically suitable for a motor.
    - Never connect 5V directly to GPIO34.
    - Requires Adafruit DHT sensor library + Adafruit Unified Sensor.
*/

#include <Arduino.h>
#include <DHT.h>
#include <math.h>

constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t DHT_TYPE = DHT11;
constexpr uint8_t PM_LED_PIN = 25;
constexpr uint8_t PM_ADC_PIN = 34;
constexpr uint8_t RELAY2_PIN = 27;

constexpr uint32_t PM_PERIOD_US = 10000;
constexpr uint16_t PM_SAMPLE_DELAY_US = 280;
constexpr uint16_t PM_LED_PULSE_US = 300;
constexpr uint32_t DHT_INTERVAL_MS = 2500;
constexpr uint32_t REPORT_INTERVAL_MS = 2000;

// Hysteresis bands requested:
constexpr float TEMP_ON_C = 30.0f;
constexpr float TEMP_OFF_C = 28.0f;
constexpr float PM_RAW_ON = 300.0f;
constexpr float PM_RAW_OFF = 290.0f;

// Assumes active-low relay input, as in the earlier relay test.
constexpr uint8_t RELAY_ON_LEVEL = LOW;
constexpr uint8_t RELAY_OFF_LEVEL = HIGH;

DHT dht(DHT_PIN, DHT_TYPE);

uint32_t nextPmPulseUs = 0;
uint32_t lastDhtReadMs = 0;
uint32_t lastReportMs = 0;
uint32_t pmAdcSum = 0;
uint16_t pmSampleCount = 0;

float temperatureC = NAN;
float humidityPct = NAN;
float pmRawAverage = NAN;

bool dhtValid = false;
bool pumpOn = false;
bool automaticMode = true;
String serialCommand;

void setPump(bool on) {
  pumpOn = on;
  digitalWrite(RELAY2_PIN, on ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
}

void updateAutomaticControl() {
  if (!automaticMode || !dhtValid || isnan(pmRawAverage)) return;

  if (!pumpOn && (temperatureC > TEMP_ON_C || pmRawAverage > PM_RAW_ON)) {
    setPump(true);
  } else if (pumpOn &&
             temperatureC <= TEMP_OFF_C &&
             pmRawAverage <= PM_RAW_OFF) {
    setPump(false);
  }
}

void handleSerialCommands() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();

    if (c == '\n' || c == '\r') {
      serialCommand.trim();
      serialCommand.toUpperCase();

      if (serialCommand == "PUMP_ON") {
        automaticMode = false;
        setPump(true);
      } else if (serialCommand == "PUMP_OFF") {
        automaticMode = false;
        setPump(false);
      } else if (serialCommand == "AUTO") {
        automaticMode = true;
      }

      serialCommand = "";
    } else if (serialCommand.length() < 40) {
      serialCommand += c;
    }
  }
}

void sampleSharpSensor() {
  digitalWrite(PM_LED_PIN, HIGH);
  delayMicroseconds(PM_SAMPLE_DELAY_US);

  int raw = analogRead(PM_ADC_PIN);
  pmAdcSum += (uint32_t)raw;
  pmSampleCount++;

  delayMicroseconds(PM_LED_PULSE_US - PM_SAMPLE_DELAY_US);
  digitalWrite(PM_LED_PIN, LOW);
}

void serviceSharpSensor() {
  uint32_t nowUs = micros();

  if ((int32_t)(nowUs - nextPmPulseUs) >= 0) {
    sampleSharpSensor();
    nextPmPulseUs += PM_PERIOD_US;

    if ((int32_t)(micros() - nextPmPulseUs) > (int32_t)PM_PERIOD_US) {
      nextPmPulseUs = micros() + PM_PERIOD_US;
    }
  }
}

void readDhtIfDue() {
  uint32_t nowMs = millis();
  if (nowMs - lastDhtReadMs < DHT_INTERVAL_MS) return;

  lastDhtReadMs = nowMs;
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  dhtValid = (!isnan(h) && !isnan(t));
  if (dhtValid) {
    humidityPct = h;
    temperatureC = t;
  }
}

void calculateDustAverage() {
  if (pmSampleCount > 0) {
    pmRawAverage = (float)pmAdcSum / (float)pmSampleCount;
  } else {
    pmRawAverage = NAN;
  }
}

void printReadings() {
  if (dhtValid) {
    Serial.print("Temp: ");
    Serial.print(temperatureC, 1);
    Serial.println(" C");

    Serial.print("Humidity: ");
    Serial.print(humidityPct, 1);
    Serial.println(" %");
  } else {
    Serial.println("Temp: sensor error");
    Serial.println("Humidity: sensor error");
  }

  Serial.print("Dust: ");
  if (!isnan(pmRawAverage)) {
    Serial.println(pmRawAverage, 1);
  } else {
    Serial.println("sensor error");
  }

  Serial.print("TH: Temp 28-30 C OR Dust 290-300 (raw ADC)");
  Serial.println();
  Serial.println();
}

void setup() {
  pinMode(RELAY2_PIN, OUTPUT);
  digitalWrite(RELAY2_PIN, RELAY_OFF_LEVEL);
  pumpOn = false;

  pinMode(PM_LED_PIN, OUTPUT);
  digitalWrite(PM_LED_PIN, LOW);

  pinMode(PM_ADC_PIN, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(PM_ADC_PIN, ADC_11db);

  Serial.begin(115200);
  delay(500);
  dht.begin();

  uint32_t now = micros();
  nextPmPulseUs = now + PM_PERIOD_US;
  lastDhtReadMs = millis() - DHT_INTERVAL_MS;
  lastReportMs = millis();

  Serial.println("AeroMist V4.2 started - automatic mode");
  Serial.println("Output: Temp, Humidity, Dust, TH");
}

void loop() {
  handleSerialCommands();
  serviceSharpSensor();
  readDhtIfDue();
  serviceSharpSensor();

  uint32_t nowMs = millis();
  if (nowMs - lastReportMs >= REPORT_INTERVAL_MS) {
    lastReportMs = nowMs;

    calculateDustAverage();
    updateAutomaticControl();
    printReadings();

    pmAdcSum = 0;
    pmSampleCount = 0;
  }
}
