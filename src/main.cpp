#include <Arduino.h>

#include "max6675.h"
#include "Wire.h"
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DallasTemperature.h>

// Wireless Libraries
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>

// =====================================================================
//                       WIFI & WEB SERVER SETUP
// =====================================================================

// Create a web server on port 80
WebServer server(80);

// Station (STA) credentials
// const char *ssid = "NETLIFE-PUENTE";
// const char *password = "LosElenes1996";
const char *ssid = "chuck";
const char *password = "cpuente2026";

// Web server route handlers
void handleRoot();
void addCorsHeaders();
void handleControlPanel();
void handleCSS();
void handleNormalize();
void handleJS();
void handleSensors();
void handleControls();
void handleControlsCSS();
void handleMode();

// WiFi initialization / connection handling
void initializeWifi();
void handleWifi();
bool wifiConnected = false;

// =====================================================================
//                            OLED SCREEN
// =====================================================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SCREEN_I2C_ADDRESS 0x3C
#define OLED_RESET_PIN -1

Adafruit_SSD1306 screen(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET_PIN);

// =====================================================================
//                        TEMPERATURE SENSORS
// =====================================================================

// K-Type thermocouples (currently unused, kept for reference)
// int thermoDO = 19;
// int thermo02CS = 4;
// int thermo03CS = 5;
// int thermoCLK = 18;
// MAX6675 thermocouple02(thermoCLK, thermo02CS, thermoDO);
// MAX6675 thermocouple03(thermoCLK, thermo03CS, thermoDO);

// DS18B20 sensors (active implementation)
OneWire ourWire(4);
DallasTemperature thermocouples(&ourWire);

// =====================================================================
//                          PRESSURE SENSORS
// =====================================================================

const int TRANSDUCER1 = 34;            // ADC1, input-only
const int TRANSDUCER2 = 35;            // ADC1, input-only
const float DIVIDER_RATIO = 1.0 / 2.0; // R2/(R1+R2) = 0.5
const float V_MIN = 0.5;               // sensor V at 0 PSI
const float V_MAX = 4.5;               // sensor V at 150 PSI
const float P_MAX = 150.0;             // PSI
const int NUM_SAMPLES = 20;            // averaging for noise

// Transducer helper
float readSensorVolts(int pin);

// =====================================================================
//                       RELAYS, BUTTONS & LEDS
// =====================================================================

// Relays
int relayTIC0201 = 13;
bool TIC0201 = false; // current relay state, used to print icon on screen

int relayPIC0201 = 25;
bool PIC0201 = false; // current relay state, used to print icon on screen

int relayPIC0301 = 12;
bool PIC0301 = false; // current relay state, used to print icon on screen

int relayLIC0201 = 23;
int emergencyLight = 33;

// Pushbuttons
int pushButton = 14;

// Built-in LED
int boardLed = 2;

// =====================================================================
//                            ICONS (BITMAPS)
// =====================================================================

const unsigned char onIcon[] PROGMEM = {
    0x0c, 0x00, 0x0c, 0x00, 0x2d, 0x00, 0x6d, 0x80, 0x40, 0x80, 0x40, 0x80, 0x40, 0x80, 0x61, 0x80,
    0x3f, 0x00, 0x1e, 0x00};

// =====================================================================
//                         SCREEN PRINT FUNCTIONS
// =====================================================================

void printTitles();
void printTIC0201(float temp);
void printTIT0301(float temp);
void printPIC0201(float pressure);
void printPIC0301(float pressure);

// =====================================================================
//                        TIMING & MODE CONTROL
// =====================================================================

void initializeControl();

// Count seconds since program started
const unsigned long INTERVAL = 1000; // ms
unsigned long lastRun = 0;

// Automatic or manual mode
bool automatic = true;

// =====================================================================
//                                SETUP
// =====================================================================

void setup()
{
  Serial.begin(9600);

  initializeControl();

  //                          WiFi Configuration
  // ===============================================================
  initializeWifi();
  delay(1000);

  //                          Webpage Configuration
  // ===============================================================

  // Start LittleFS
  // ---------------------------------------------------------------
  if (!LittleFS.begin(true))
  {
    Serial.println("LittleFS failed!");
  }

  // Tell the server what to do when someone visits "/"
  server.on("/", handleRoot);
  server.on("/index.html", handleRoot);

  // Tell the server what to do when someone visits "/styles.css" and "/normalize.css"
  server.on("/styles.css", handleCSS);
  server.on("/normalize.css", handleNormalize);

  // Tell the server what to do when someone visits "/script.js"
  server.on("/script.js", handleJS);

  // Tell the server what to do when someone visits "/seltzer-sensors"
  server.on("/seltzer-sensors", handleSensors);

  // Tell the server what to do when someone visits "/controls"
  server.on("/controls", handleControls);
  server.on("/controls.html", handleControls);

  // Tell the server what to do when someone visits "/styles-controls.css"
  server.on("/styles-controls.css", handleControlsCSS);

  // Start the web server
  server.begin();

  Serial.println("Web server started!");
}

// =====================================================================
//                                LOOP
// =====================================================================

void loop()
{
  server.handleClient();

  handleWifi();

  // Board LED reflects WiFi connection status
  if (WiFi.status() == WL_CONNECTED)
  {
    digitalWrite(boardLed, HIGH);
  }
  else
  {
    digitalWrite(boardLed, LOW);
  }

  // Run main control loop every INTERVAL ms
  if (millis() - lastRun >= INTERVAL)
  {
    lastRun = millis();

    // -------------------------------------------------------------
    // Read thermocouples
    // -------------------------------------------------------------
    thermocouples.requestTemperatures();
    float temp02 = thermocouples.getTempCByIndex(0);

    if (temp02 == DEVICE_DISCONNECTED_C)
    {
      temp02 = NAN;
    }

    // delay(250);
    float temp03 = thermocouples.getTempCByIndex(1);

    if (temp03 == DEVICE_DISCONNECTED_C)
    {
      temp03 = NAN;
    }

    // Print temperatures in Serial Monitor
    // ---------------- PRINT ----------------------------------------------
    // Serial.print("TIC 02-01 = ");
    // Serial.print(temp02);
    // Serial.println("C");
    // Serial.print("TIC 03-01 = ");
    // Serial.print(temp03);
    // Serial.println("C");
    // ---------------------------------------------------------------------

    // =====================================================================
    // Pressure sensor
    // =====================================================================
    float vSensor1 = readSensorVolts(TRANSDUCER1);
    float vSensor2 = readSensorVolts(TRANSDUCER2);

    float psi02 = (vSensor1 - V_MIN) * P_MAX / (V_MAX - V_MIN);
    psi02 = constrain(psi02, 0.0, P_MAX);
    if (vSensor1 < 0.3 || vSensor1 > 4.7)
    {
      psi02 = NAN;
      digitalWrite(emergencyLight, LOW);
    }
    else
    {
      digitalWrite(emergencyLight, HIGH);
    }

    float psi03 = (vSensor2 - V_MIN) * P_MAX / (V_MAX - V_MIN);
    psi03 = constrain(psi03, 0.0, P_MAX);
    if (vSensor2 < 0.3 || vSensor2 > 4.7)
    {
      psi03 = NAN;
      digitalWrite(emergencyLight, LOW);
    }
    else
    {
      digitalWrite(emergencyLight, HIGH);
    }

    // Basic fault detection
    // ---------------- PRINT -----------------------------------------------
    if (vSensor1 < 0.3)
    {
      Serial.println("FAULT1: signal too low (wiring/sensor disconnected?)");
    }
    else if (vSensor1 > 4.7)
    {
      Serial.println("FAULT1: signal too high (short to 5V?)");
    }
    else
    {
      Serial.printf("V1: %.3f V  |  Pressure1: %.1f PSI\n", vSensor1, psi02);
    }
    // ----------------------------------------------------------------------
    // ---------------- PRINT -----------------------------------------------
    if (vSensor2 < 0.3)
    {
      Serial.println("FAULT2: signal too low (wiring/sensor disconnected?)");
    }
    else if (vSensor2 > 4.7)
    {
      Serial.println("FAULT2: signal too high (short to 5V?)");
    }
    else
    {
      Serial.printf("V2: %.3f V  |  Pressure2: %.1f PSI\n", vSensor2, psi03);
    }
    // ----------------------------------------------------------------------
    // =====================================================================

    // ====================================
    // Control relays based on temperature
    // ====================================
    if (automatic)
    {
      // Relay for TIC 02-01
      if (temp02 >= 5)
      {
        digitalWrite(relayTIC0201, LOW);
        TIC0201 = false;
      }
      else if (temp02 <= 4)
      {
        digitalWrite(relayTIC0201, HIGH);
        TIC0201 = true;
      }

      // Relay for PIC 02-01
      if (psi02 >= 35)
      {
        digitalWrite(relayPIC0201, HIGH);
        PIC0201 = true;
      }
      else if (psi02 <= 32)
      {
        digitalWrite(relayPIC0201, LOW);
        PIC0201 = false;
      }

      // Relay for PIC 03-01
      if (psi03 >= 25)
      {
        digitalWrite(relayPIC0301, HIGH);
        PIC0301 = true;
      }
      else if (psi03 <= 22)
      {
        digitalWrite(relayPIC0301, LOW);
        PIC0301 = false;
      }
    }
    // ====================================

    // ====================================
    //           DISPLAY VALUES
    // ====================================

    // Clear display
    // ---------------------
    screen.clearDisplay();
    // ---------------------

    // Print titles and lines
    printTitles();

    // Print temperature of thermocouple 02
    printTIC0201(temp02);
    if (TIC0201)
    {
      screen.drawBitmap(40, 27, onIcon, 10, 10, WHITE);
    }

    // Print pressure of transducer 1
    printPIC0201(psi02);
    if (PIC0201)
    {
      screen.drawBitmap(115, 27, onIcon, 10, 10, WHITE);
    }

    // Print temperature of thermocouple 03
    printTIT0301(temp03);

    // Print pressure of transducer 2
    printPIC0301(psi03);
    if (PIC0301)
    {
      screen.drawBitmap(115, 54, onIcon, 10, 10, WHITE);
    }

    screen.display();

    // Show data from TIC 02-01
    Serial.print("TIC 02-01: ");
    Serial.print(temp02);
    Serial.print(" ºC");
    // Show data from TIT 03-01
    Serial.print(" TIT 03-01: ");
    Serial.print(temp03);
    Serial.print(" ºC");
    // Show data from PIC 02-01
    Serial.print(" PIC 02-01: ");
    Serial.print(psi02);
    Serial.print(" psi");
    // Show data from PIC 03-01
    Serial.print(" PIC 03-01: ");
    Serial.print(psi03);
    Serial.println(" psi");
    Serial.println();
    // ====================================

    // if (digitalRead(pushButton) == LOW)
    // {
    //   digitalWrite(relayPin, HIGH);
    // }
    // delay(750);
  }
}

// =====================================================================
//                        HARDWARE INITIALIZATION
// =====================================================================

void initializeControl()
{
  // Initialize screen
  Wire.begin(21, 22, 100000); // bus 0: SDA=21, SCL=22

  if (!screen.begin(SSD1306_SWITCHCAPVCC, SCREEN_I2C_ADDRESS))
  {
    Serial.println("screen init failed");
    while (true)
    {
    }
  }

  // Pressure sensors
  analogSetPinAttenuation(TRANSDUCER1, ADC_11db); // full 0–3.3V range
  analogSetPinAttenuation(TRANSDUCER2, ADC_11db); // full 0–3.3V range

  // Relays
  pinMode(relayTIC0201, OUTPUT);
  pinMode(relayPIC0201, OUTPUT);
  pinMode(relayPIC0301, OUTPUT);
  pinMode(relayLIC0201, OUTPUT);
  pinMode(emergencyLight, OUTPUT);

  // Emergency Light Relay
  // If ESP32 loses power, relay disconnects
  digitalWrite(emergencyLight, HIGH);

  // Pushbuttons
  pinMode(pushButton, INPUT_PULLUP);

  // Built-in LED
  pinMode(boardLed, OUTPUT);

  // Initialize thermocouples
  // Serial.println("MAX6675 test");
  // wait for MAX chip to stabilize

  // Initialize DS18B20 sensors
  thermocouples.begin();
  Serial.print("DS18B20 sensors found: ");
  int deviceCount = thermocouples.getDeviceCount();
  Serial.println(deviceCount);

  Serial.print("Found ");
  Serial.print(deviceCount);
  Serial.println(" DS18B20 sensors.");

  // Print each detected sensor's ROM address
  DeviceAddress address;

  for (int i = 0; i < deviceCount; i++)
  {
    if (thermocouples.getAddress(address, i))
    {
      Serial.print("Sensor ");
      Serial.print(i);
      Serial.print(" address: ");

      for (uint8_t j = 0; j < 8; j++)
      {
        if (address[j] < 16)
        {
          Serial.print("0");
        }

        Serial.print(address[j], HEX);

        if (j < 7)
        {
          Serial.print(" ");
        }
      }

      Serial.println();
    }
  }

  delay(500);
}

void initializeWifi()
{
  // Wifi setup
  Serial.println("Starting Wi-Fi...");

  // --------- Access point ------------------
  WiFi.mode(WIFI_AP_STA);
  IPAddress apIP(192, 168, 10, 1);
  IPAddress gateway(192, 168, 10, 1);
  IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(apIP, gateway, subnet);
  WiFi.softAP("ESP32-Control", "gasificadora");
  // -----------------------------------------

  // -------- Station --------
  WiFi.begin(ssid, password);
  // -------------------------

  pinMode(boardLed, OUTPUT);
}

void handleWifi()
{
  static unsigned long lastWifiAttempt = 0;

  if (WiFi.status() == WL_CONNECTED)
  {
    if (!wifiConnected)
    {
      wifiConnected = true;
      digitalWrite(boardLed, HIGH);

      Serial.println("Wi-Fi connected!");
      Serial.print("ESP32 IP Address: ");
      Serial.println(WiFi.localIP());
    }
    return;
  }
}

// =====================================================================
//                       OLED SCREEN PRINT FUNCTIONS
// =====================================================================

void printTitles()
{
  // Network info (STA and AP IP addresses)
  screen.setCursor(0, 0);
  screen.print(WiFi.localIP());
  screen.print("   STA");
  screen.setCursor(0, 8);
  screen.print(WiFi.softAPIP());
  screen.print("  AP");

  // Divider lines for the 4 data quadrants
  screen.drawLine(60, 15, 60, 64, WHITE);
  // screen.drawLine(0, 15, 128, 15, WHITE);
  screen.drawLine(0, 15, 128, 15, WHITE);
  screen.drawLine(0, 25, 128, 25, WHITE);
  screen.drawLine(0, 41, 128, 41, WHITE);
  screen.drawLine(0, 51, 128, 51, WHITE);

  screen.setTextSize(1);
  screen.setTextColor(WHITE);

  // Quadrant labels
  screen.setCursor(0, 17);
  screen.print("TIC 02-01 ");

  screen.setCursor(63, 17);
  screen.print("PIC 02-01 ");

  screen.setCursor(0, 43);
  screen.print("TIT 03-01");

  screen.setCursor(63, 43);
  screen.print("PIC 03-01");
}

void printTIC0201(float temp)
{
  screen.setCursor(0, 28);
  screen.print(temp);
  // screen.setCursor(30, 28);
  // screen.drawBitmap(40, 27, onIcon, 10, 10, WHITE);
  screen.print("C");
}

void printPIC0201(float pressure)
{
  screen.setCursor(63, 28);
  screen.print(pressure);
  // screen.setCursor(97, 28);
  // screen.drawBitmap(115, 27, onIcon, 10, 10, WHITE);
  screen.print("psi");
}

void printTIT0301(float temp)
{
  screen.setCursor(0, 54);
  screen.print(temp);
  // screen.setCursor(30, 54);
  // screen.drawBitmap(40, 53, onIcon, 10, 10, WHITE);
  screen.print("C");
}

void printPIC0301(float pressure)
{
  screen.setCursor(63, 54);
  screen.print(pressure);
  // screen.setCursor(97, 54);
  // screen.drawBitmap(115, 53, onIcon, 10, 10, WHITE);
  screen.print("psi");
}

// =====================================================================
//                        PRESSURE SENSOR HELPER
// =====================================================================

float readSensorVolts(int pin)
{
  uint32_t sum = 0;
  for (int i = 0; i < NUM_SAMPLES; i++)
  {
    sum += analogReadMilliVolts(pin); // factory-calibrated read
    delay(2);
  }
  float vAdc = (sum / (float)NUM_SAMPLES) / 1000.0; // volts at GPIO pin
  return vAdc / DIVIDER_RATIO;                      // volts at sensor output
}

// =====================================================================
//                        WEB SERVER ROUTE HANDLERS
// =====================================================================

void handleRoot()
{
  Serial.println("Someone requested the homepage.");

  File file = LittleFS.open("/index.html", "r");

  if (!file)
  {
    Serial.println("Could not open index.html");
    server.send(500, "text/plain", "Could not open index.html");
    return;
  }
  server.streamFile(file, "text/html");
  file.close();
}

void handleCSS()
{
  Serial.println("Someone requested the styles document.");

  File file = LittleFS.open("/styles.css", "r");

  if (!file)
  {
    Serial.println("Could not open styles.css");
    server.send(500, "text/plain", "Could not open index.html");
    return;
  }
  server.streamFile(file, "text/css");
  file.close();
}

void handleNormalize()
{
  Serial.println("Someone requested the normalize styles document.");

  File file = LittleFS.open("/normalize.css", "r");

  if (!file)
  {
    Serial.println("Could not open normalize.css");
    server.send(500, "text/plain", "Could not open normalize.css");
    return;
  }
  server.streamFile(file, "text/css");
  file.close();
}

void handleJS()
{
  Serial.println("Someone requested script.js");

  File file = LittleFS.open("/script.js", "r");

  if (!file)
  {
    Serial.println("Could not open script.js");
    server.send(500, "text/plain", "Could not open script.js");
    return;
  }

  server.streamFile(file, "application/javascript");
  file.close();
}

void addCorsHeaders()
{
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Private-Network", "true");
}

void handleSensors()
{
  Serial.println("Someone requested Seltzer Data!");

  // Read thermocouples
  thermocouples.requestTemperatures();
  float temp02 = thermocouples.getTempCByIndex(0);
  // delay(250);
  float temp03 = thermocouples.getTempCByIndex(1);

  // Read pressure transducers
  float vSensor1 = readSensorVolts(TRANSDUCER1);
  float vSensor2 = readSensorVolts(TRANSDUCER2);

  float psi02 = (vSensor1 - V_MIN) * P_MAX / (V_MAX - V_MIN);
  psi02 = constrain(psi02, 0.0, P_MAX);

  float psi03 = (vSensor2 - V_MIN) * P_MAX / (V_MAX - V_MIN);
  psi03 = constrain(psi03, 0.0, P_MAX);

  // Send values in .json format
  String json = "{";
  json += "\"TIC_02_01\":";

  if (temp02 == DEVICE_DISCONNECTED_C)
  {
    json += "null";
  }
  else
  {
    json += temp02;
  }

  json += ",";
  json += "\"TIT_03_01\":";

  if (temp03 == DEVICE_DISCONNECTED_C)
  {
    json += "null";
  }
  else
  {
    json += temp03;
  }

  json += ",";
  json += "\"PIC_02_01\":";
  json += psi02;
  json += ",";
  json += "\"PIC_03_01\":";
  json += psi03;
  json += "}";

  addCorsHeaders();

  // server.send(200, "text/plain", String(temperature));
  server.send(200, "application/json", json);
}

void handleControls()
{
  Serial.println("Someone requested the controls page.");

  File file = LittleFS.open("/controls.html", "r");

  if (!file)
  {
    Serial.println("Could not open cotrols.html");
    server.send(500, "text/plain", "Could not open index.html");
    return;
  }
  server.streamFile(file, "text/html");
  file.close();
}

void handleControlsCSS()
{
  Serial.println("Someone requested the styles-controls document.");

  File file = LittleFS.open("/styles-controls.css", "r");

  if (!file)
  {
    Serial.println("Could not open style-controls.css");
    server.send(500, "text/plain", "Could not open index.html");
    return;
  }
  server.streamFile(file, "text/css");
  file.close();
}