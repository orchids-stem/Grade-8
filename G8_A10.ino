
#include "AdafruitIO_WiFi.h"

// ---------- Adafruit IO credentials ----------
#define IO_USERNAME "your_io_username"
#define IO_KEY "your_io_key"

// ---------- WiFi credentials ----------
#define WIFI_SSID "your_wifi_ssid"
#define WIFI_PASS "your_wifi_password"

// ---------- Pins ----------
#define RELAY_PIN 15
#define SENSOR_PIN 35

// ---------- Relay type ----------
#define PUMP_ON HIGH
#define PUMP_OFF LOW

// ---------- Sensor calibration ----------
#define DRY_RAW 4095
#define WET_RAW 1000
#define DRY_LIMIT 25

const unsigned long INTERVAL = 5000;
unsigned long lastRead = 0;

bool pumpOn = false;
bool autoModeOn = true;
bool manualCommand = false;

int rawValue = 0;
int lastMoisture = 100;

// ---------- Adafruit IO setup ----------
AdafruitIO_WiFi io(IO_USERNAME, IO_KEY, WIFI_SSID, WIFI_PASS);

AdafruitIO_Feed *soilMoisture = io.feed("soil_moisture");
AdafruitIO_Feed *pumpStatus = io.feed("Pump_Status");
AdafruitIO_Feed *autoMode = io.feed("Auto_Mode");
AdafruitIO_Feed *relayControl = io.feed("Relay_Control");

// ---------- Read soil moisture ----------
int readMoisture() {
  rawValue = analogRead(SENSOR_PIN);

  int percent = map(rawValue, DRY_RAW, WET_RAW, 0, 100);

  return constrain(percent, 0, 100);
}

// ---------- Control water pump ----------
void setPump(bool on) {
  if (on == pumpOn) return;

  pumpOn = on;

  digitalWrite(RELAY_PIN, on ? PUMP_ON : PUMP_OFF);

  pumpStatus->save(on ? 1 : 0);

  Serial.println(on ? "Pump ON" : "Pump OFF");
}

// ---------- AUTO/MANUAL mode ----------
void handleAutoMode(AdafruitIO_Data *data) {

  autoModeOn = (data->toInt() == 1);

  Serial.println(autoModeOn ? "Mode: AUTO" : "Mode: MANUAL");

  if (autoModeOn) {
    setPump(lastMoisture < DRY_LIMIT);
  } else {
    setPump(manualCommand);
  }
}

// ---------- Manual pump control ----------
void handleRelayControl(AdafruitIO_Data *data) {

  manualCommand = (data->toInt() == 1);

  Serial.print("Manual toggle: ");
  Serial.println(manualCommand ? "ON" : "OFF");

  if (!autoModeOn) {
    setPump(manualCommand);
  } else {
    Serial.println("Ignored: switch Auto_Mode OFF to control manually");
  }
}

// ---------- Setup ----------
void setup() {

  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, PUMP_OFF);

  Serial.print("Connecting to Adafruit IO");

  io.connect();

  autoMode->onMessage(handleAutoMode);
  relayControl->onMessage(handleRelayControl);

  while (io.status() < AIO_CONNECTED) {
    Serial.print(".");
    delay(500);
  }

  Serial.println();
  Serial.println("Connected to Adafruit IO!");

  pumpStatus->save(0);

  autoMode->get();
  relayControl->get();
}

// ---------- Main loop ----------
void loop() {

  io.run();

  if (millis() - lastRead >= INTERVAL) {

    lastRead = millis();

    lastMoisture = readMoisture();

    Serial.print("Raw: ");
    Serial.print(rawValue);

    Serial.print(" Moisture: ");
    Serial.print(lastMoisture);

    Serial.println("%");

    soilMoisture->save(lastMoisture);

    if (autoModeOn) {
      setPump(lastMoisture < DRY_LIMIT);
    }
  }
}
