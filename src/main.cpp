#include <Arduino.h>

#include "max6675.h"
#include "Wire.h"
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <U8g2lib.h>
#include <DallasTemperature.h>

// ESP32 I2C pins
#define SDA_PIN 21
#define SCL_PIN 22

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
//                      OLED SCREEN (u8g2 library)
// =====================================================================

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset= */ U8X8_PIN_NONE);

// 'indicators_panel', 16x16px
const unsigned char epd_bitmap_indicators_panel[] PROGMEM = {
    0x00, 0x00, 0x3f, 0xfc, 0x40, 0x02, 0x40, 0x02, 0x59, 0x9a, 0x59, 0x9a, 0x40, 0x02, 0x40, 0x1a,
    0x40, 0x1a, 0x41, 0x9a, 0x41, 0x9a, 0x59, 0x9a, 0x59, 0x9a, 0x40, 0x02, 0x3f, 0xfc, 0x00, 0x00};
// 'pressure', 16x16px
const unsigned char epd_bitmap_pressure[] PROGMEM = {
    0x00, 0x00, 0x07, 0xe0, 0x18, 0x18, 0x21, 0x84, 0x20, 0x04, 0x48, 0x12, 0x40, 0x22, 0x40, 0x42,
    0x50, 0x8a, 0x41, 0x82, 0x41, 0x82, 0x20, 0x04, 0x20, 0x04, 0x18, 0x18, 0x07, 0xe0, 0x00, 0x00};
// 'thermometer', 16x16px
const unsigned char epd_bitmap_thermometer[] PROGMEM = {
    0x00, 0x00, 0x01, 0x80, 0x02, 0x40, 0x02, 0x70, 0x02, 0x40, 0x02, 0x40, 0x03, 0xf0, 0x03, 0xc0,
    0x03, 0xc0, 0x03, 0xc0, 0x05, 0xa0, 0x07, 0xe0, 0x07, 0xe0, 0x03, 0xc0, 0x01, 0x80, 0x00, 0x00};
// 'wifi', 16x16px
const unsigned char epd_bitmap_wifi[] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x07, 0xe0, 0x1f, 0xf8, 0x78, 0x1e, 0x63, 0xc6, 0x0f, 0xf0, 0x1c, 0x38,
    0x13, 0xc8, 0x07, 0xe0, 0x04, 0x20, 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00};
// ' border', 128x20px
const unsigned char epd_bitmap__border[] PROGMEM = {
    0x07, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xf0,
    0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04,
    0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08,
    0x07, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xf0};

// Array of all bitmaps for convenience. (Total bytes used to store images in PROGMEM = 432)
const unsigned char *bitmapIcons[4] = {
    epd_bitmap_indicators_panel,
    epd_bitmap_thermometer,
    epd_bitmap_pressure,
    epd_bitmap_wifi,
};

// Array of all items strings
const int NUM_ITEMS = 4;
char menuItems[NUM_ITEMS][20] = {
    {"All indicators"},
    {"Adjust temp"},
    {"Adjust pressure"},
    {"Wireless config"},
};

int screens[4] = {
    1, // Show all
    2, // Adjust temperature
    3, // Adjust pressure
    4, // Wifi addresses
};

// Buttons
#define BUTTON_UP 14
#define BUTTON_ENTER 26
#define BUTTON_DOWN 27
#define BUTTON_SET 18

// Potentiometer
const int potPin = 32;

const int minValueTemp = -10;
const int maxValueTemp = 20;

const int minValuePres = 0;
const int maxValuePres = 50;

int readPot();

void buttonLogic();

void mainMenu();

void menu1(float psi02);
void menu1_2(float temp02);
void menu1_3(float psi03);
void menu1_4(float temp03);

void menu2();
void menu2_2();
bool menu2_3();
bool menu2_4();

void menu3();
void menu3_2();
bool menu3_3();
bool menu3_4();

void menu4();
bool menu4_2();
bool menu4_3();
bool menu4_4();

// NOTE: Unused menus are boolean functions so they can return false

int buttonUpClicked = 0;    // only perform action when button is clicked, and wait until another press
int buttonEnterClicked = 0; // same as above
int buttonDownClicked = 0;  // same as above
int buttonSetClicked = 0;   // same as above

// Item selection counters
int itemSelected = 0; // Which item in the menu is selected
int itemSelPrevious;  // previous item - item before the selected one
int itemSelNext;      // nex item - item after the selected one

// Screen selection
int current_screen = 0; // 0 = menu, 1 = screenshot, 2 = qr
int next_screen = 0;

// ================================================================================================
//                                     NEEDLE INDICATORS
// ================================================================================================

// 'oled_ticks_outside_labels', 128x64px
const unsigned char epd_bitmap_gauge_ford[] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x05, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x50, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x07, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x50, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x01, 0x70, 0x00, 0x00, 0x00, 0x00, 0x07, 0x70, 0x00, 0x00, 0x07, 0x70, 0x00,
    0x00, 0x01, 0x50, 0x00, 0x00, 0x04, 0x50, 0x00, 0x00, 0x07, 0x50, 0x00, 0x00, 0x07, 0x50, 0x00,
    0x00, 0x01, 0x50, 0x01, 0xc0, 0x01, 0x50, 0x00, 0x00, 0x07, 0x70, 0x21, 0xc2, 0x07, 0x70, 0x00,
    0x00, 0x00, 0x00, 0x21, 0xc2, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x21, 0xc2, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x1c, 0x01, 0xc0, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x0e, 0x01, 0xc0, 0x38, 0x00, 0x00,
    0x00, 0x00, 0x0e, 0x01, 0xc0, 0x38, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x70, 0x00, 0x00,
    0x00, 0x01, 0x03, 0x80, 0x00, 0xe0, 0x40, 0x00, 0x1d, 0xc0, 0xc3, 0x00, 0x00, 0x61, 0x81, 0xdc,
    0x05, 0x40, 0x40, 0x00, 0x00, 0x01, 0x01, 0x14, 0x1d, 0x40, 0x00, 0x00, 0x00, 0x00, 0x01, 0xd4,
    0x11, 0x40, 0x00, 0x00, 0x00, 0x00, 0x01, 0x54, 0x1d, 0xcc, 0x00, 0x00, 0x00, 0x00, 0x19, 0xdc,
    0x00, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x78, 0x00, 0x00, 0x0f, 0xe0, 0x00, 0x00, 0x03, 0xf8, 0x00,
    0x00, 0x01, 0xc0, 0x00, 0x00, 0x01, 0xc0, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x0e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x80, 0x00, 0x13, 0x9f, 0x80, 0x00, 0x00, 0x00, 0xfc, 0xee,
    0x32, 0xbf, 0x80, 0x00, 0x00, 0x00, 0xfe, 0x2a, 0x12, 0x9c, 0x00, 0x00, 0x00, 0x00, 0x1c, 0x4a,
    0x12, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4a, 0x3b, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4e,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x60, 0x00,
    0x00, 0x06, 0x00, 0x00, 0x00, 0x00, 0x30, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x18, 0x00, 0x00,
    0x00, 0x00, 0x1c, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x0e, 0x00, 0x00,
    0x00, 0x00, 0x70, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x00, 0x00, 0x03, 0x80, 0x00,
    0x00, 0x00, 0x40, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x77, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x00, 0x55, 0x00,
    0x00, 0x14, 0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x00, 0x55, 0x00,
    0x00, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x77, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

// 'oled_gauge_minus10_to_50_64x64', 64x64px
const unsigned char epd_bitmap_gauge_temp[] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x07, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x50, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x07, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x50, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x07, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x00, 0x00, 0x00,
    0x00, 0x27, 0x00, 0x01, 0xc0, 0x00, 0x77, 0x00, 0x00, 0x65, 0x01, 0x81, 0xc0, 0xc0, 0x15, 0x00,
    0x00, 0x25, 0x01, 0x81, 0xc0, 0xc0, 0x75, 0x00, 0x00, 0x25, 0x00, 0xc1, 0xc1, 0x80, 0x15, 0x00,
    0x00, 0x77, 0x00, 0x81, 0xc0, 0x80, 0x77, 0x00, 0x00, 0x00, 0x40, 0x01, 0xc0, 0x01, 0x00, 0x00,
    0x00, 0x00, 0xe0, 0x01, 0xc0, 0x03, 0x80, 0x00, 0x00, 0x01, 0xf0, 0x00, 0x00, 0x07, 0xc0, 0x00,
    0x00, 0x00, 0xf8, 0x00, 0x00, 0x0f, 0x80, 0x00, 0x00, 0x00, 0x7c, 0x00, 0x00, 0x1f, 0x00, 0x00,
    0x00, 0x00, 0x3e, 0x00, 0x00, 0x3e, 0x00, 0x00, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x1c, 0x00, 0x00,
    0x00, 0x00, 0x08, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00,
    0x00, 0x1e, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x1c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x57, 0x14, 0x7f, 0x80, 0x00, 0x00, 0x00, 0xff, 0x55,
    0x14, 0x7f, 0x80, 0x00, 0x00, 0x00, 0xff, 0x75, 0x14, 0x7f, 0x80, 0x00, 0x00, 0x00, 0xff, 0x15,
    0x1c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x17, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00,
    0x00, 0x1e, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00,
    0x00, 0x00, 0x08, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x1c, 0x00, 0x00,
    0x00, 0x00, 0x3e, 0x00, 0x00, 0x3e, 0x00, 0x00, 0x00, 0x00, 0x7c, 0x00, 0x00, 0x1f, 0x00, 0x00,
    0x00, 0x00, 0xf8, 0x00, 0x00, 0x0f, 0x80, 0x00, 0x00, 0x01, 0xf0, 0x00, 0x00, 0x07, 0xc0, 0x00,
    0x00, 0x00, 0xe0, 0x00, 0x00, 0x03, 0x80, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x01, 0x00, 0x00,
    0x00, 0x09, 0xc0, 0x00, 0x00, 0x00, 0x77, 0x00, 0x00, 0x19, 0x40, 0x00, 0x00, 0x00, 0x45, 0x00,
    0x01, 0xc9, 0x40, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x09, 0x40, 0x00, 0x00, 0x00, 0x15, 0x00,
    0x00, 0x1d, 0xc0, 0x00, 0x00, 0x00, 0x77, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

// 'gauge_set_temp', 64x64px
const unsigned char epd_bitmap_gauge_set_temp[] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x1c, 0x00, 0x00, 0x80, 0x00, 0x27, 0x00, 0x00, 0x14, 0x00, 0x00, 0x80, 0x00, 0x65, 0x00,
    0x00, 0x14, 0x00, 0x00, 0x80, 0x00, 0x25, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x00, 0x25, 0x00,
    0x00, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x77, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x40, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x00, 0x00, 0x03, 0x80, 0x00,
    0x00, 0x00, 0x70, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x0e, 0x00, 0x00,
    0x00, 0x00, 0x1c, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x18, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x0e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x18, 0x00, 0x00,
    0x00, 0x00, 0x1c, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x0e, 0x00, 0x00,
    0x00, 0x00, 0x70, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x00, 0x00, 0x03, 0x80, 0x00,
    0x00, 0x00, 0x40, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x09, 0xc0, 0x00, 0x00, 0x00, 0x77, 0x00, 0x00, 0x19, 0x40, 0x00, 0x00, 0x00, 0x15, 0x00,
    0x01, 0xc9, 0x40, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x09, 0x40, 0x00, 0x00, 0x00, 0x45, 0x00,
    0x00, 0x1d, 0xc0, 0x00, 0x00, 0x00, 0x77, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

// 'gauge_set_pressure', 64x64px
const unsigned char epd_bitmap_gauge_set_pressure[] PROGMEM = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xee, 0x00, 0x00, 0x3b, 0x80, 0x00,
    0x00, 0x00, 0x2a, 0x00, 0x00, 0x0a, 0x80, 0x00, 0x00, 0x00, 0xea, 0x00, 0x00, 0x3a, 0x80, 0x00,
    0x00, 0x00, 0x8a, 0x00, 0x00, 0x0a, 0x80, 0x00, 0x00, 0x00, 0xee, 0x00, 0x00, 0x3b, 0x80, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x03, 0x00, 0x80, 0x60, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x70, 0x00, 0x00,
    0x00, 0x00, 0x03, 0x80, 0x00, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x03, 0x80, 0x00, 0xe0, 0x00, 0x00,
    0x00, 0x00, 0x01, 0xc0, 0x01, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x01, 0xc0, 0x00, 0x00,
    0x00, 0x00, 0x00, 0xc0, 0x01, 0x80, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x60, 0x00,
    0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x80, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x27, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x57, 0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55,
    0x25, 0x3e, 0x00, 0x00, 0x00, 0x00, 0x3e, 0x75, 0x25, 0x3f, 0x80, 0x00, 0x00, 0x00, 0xfe, 0x15,
    0x77, 0x0f, 0x80, 0x00, 0x00, 0x00, 0xf8, 0x17, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x18, 0x00, 0x00,
    0x00, 0x00, 0x1c, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x0e, 0x00, 0x00,
    0x00, 0x00, 0x70, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x00, 0x00, 0x03, 0x80, 0x00,
    0x00, 0x00, 0x40, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x77, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x00, 0x45, 0x00,
    0x00, 0x14, 0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x00, 0x15, 0x00,
    0x00, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x77, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

// 'oled_needle_center', 8x8px
const unsigned char epd_bitmap_needle_center[] PROGMEM = {
    0x3c, 0x7e, 0xff, 0xff, 0xff, 0xff, 0x7e, 0x3c};

// 'oled_needle_center_outline_8x8', 8x8px
const unsigned char epd_bitmap_needle_center_ford[] PROGMEM = {
    0x18, 0x66, 0x42, 0x81, 0x81, 0x42, 0x66, 0x18};

// Array of all bitmaps for convenience. (Total bytes used to store images in PROGMEM = 2080)
const int epd_bitmap_allArray_LEN = 7;
const unsigned char *epd_bitmap_allArray[7] = {
    epd_bitmap_indicators_panel,
    epd_bitmap_gauge_ford,
    epd_bitmap_needle_center,
    epd_bitmap_needle_center_ford,
    epd_bitmap_gauge_temp,
    epd_bitmap_gauge_set_temp,
    epd_bitmap_gauge_set_pressure,
};

// Needle
int needle_angle_deg = 45;
int needle_start_x;
int needle_start_y;
int needle_end_x;
int needle_end_y;
int needle_center_x = 32;
int needle_center_y = 32;
int needle_radius_big = 15;
int needle_radius_small = 5;
int needle_offset_x;
int needle_offset_y;
// ================================================================================================

// =====================================================================
//                        TEMPERATURE SENSORS
// =====================================================================

// DS18B20 sensors (active implementation)
OneWire ourWire(4);
DallasTemperature thermocouples(&ourWire);

// Temperature thresholds
float temp02_threshold = 4.00;
float temp03_threshold = 6.00;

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

// Pressure thresholds
float psi02_threshold = 35.00;
float psi03_threshold = 20.00;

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
  Serial.begin(115200);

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

  // -------------------------------------------------------------
  // Read thermocouples
  // -------------------------------------------------------------
  thermocouples.setWaitForConversion(false); // makes it async
  thermocouples.requestTemperatures();
  thermocouples.setWaitForConversion(true);

  float temp02 = thermocouples.getTempCByIndex(0);
  float temp03 = thermocouples.getTempCByIndex(1);

  if (temp02 == DEVICE_DISCONNECTED_C)
  {
    temp02 = NAN;
  }

  // delay(250);

  if (temp03 == DEVICE_DISCONNECTED_C)
  {
    temp03 = NAN;
  }

  // -------------------------------------------------------------
  // Read pressures
  // -------------------------------------------------------------
  float vSensor1 = readSensorVolts(TRANSDUCER1);
  float vSensor2 = readSensorVolts(TRANSDUCER2);

  float psi02 = (vSensor1 - V_MIN) * P_MAX / (V_MAX - V_MIN);
  float psi03 = (vSensor2 - V_MIN) * P_MAX / (V_MAX - V_MIN);

  // =====================================================================
  // Pressure sensor
  // =====================================================================

  if (vSensor1 < 0.3 || vSensor1 > 4.7)
  {
    psi02 = NAN;
    digitalWrite(emergencyLight, LOW);
  }
  else
  {
    digitalWrite(emergencyLight, HIGH);
  }

  if (vSensor2 < 0.3 || vSensor2 > 4.7)
  {
    psi03 = NAN;
    digitalWrite(emergencyLight, LOW);
  }
  else
  {
    digitalWrite(emergencyLight, HIGH);
  }

  psi02 = constrain(psi02, 0.0, P_MAX);
  psi03 = constrain(psi03, 0.0, P_MAX);
  // ====================================
  // Control relays based on temperature
  // ====================================
  if (automatic)
  {
    // Relay for TIC 02-01
    if (temp02 >= temp02_threshold + 1)
    {
      digitalWrite(relayTIC0201, LOW);
      TIC0201 = false;
    }
    else if (temp02 <= temp02_threshold)
    {
      digitalWrite(relayTIC0201, HIGH);
      TIC0201 = true;
    }

    // Relay for PIC 02-01
    if (psi02 >= psi02_threshold)
    {
      digitalWrite(relayPIC0201, HIGH);
      PIC0201 = true;
    }
    else if (psi02 <= psi02_threshold - 3)
    {
      digitalWrite(relayPIC0201, LOW);
      PIC0201 = false;
    }

    // Relay for PIC 03-01
    if (psi03 >= psi03_threshold)
    {
      digitalWrite(relayPIC0301, HIGH);
      PIC0301 = true;
    }
    else if (psi03 <= psi03_threshold - 3)
    {
      digitalWrite(relayPIC0301, LOW);
      PIC0301 = false;
    }
  }
  // ====================================

  // Run main control loop every INTERVAL ms
  if (millis() - lastRun >= INTERVAL)
  {
    lastRun = millis();

    // =====================================================================
    // Pressure sensor
    // =====================================================================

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

  // ====================================
  //           DISPLAY VALUES
  // ====================================

  // Handle button pressing and item selection logic
  buttonLogic();

  // u8g2.clearBuffer(); // clear the internal memory
  // NOTE: Unused menus are boolean functions that return false
  u8g2.firstPage();
  do
  {
    if (current_screen == 0)
    {
      mainMenu();
    }
    else if (current_screen == 1)
    {
      menu1(psi02);
    }
    else if (current_screen == 10)
    {
      menu1_2(temp02);
    }
    else if (current_screen == 100)
    {
      menu1_3(psi03);
    }
    else if (current_screen == 1000)
    {
      menu1_4(temp03);
    }
    else if (current_screen == 2)
    {
      menu2();
    }
    else if (current_screen == 20)
    {
      menu2_2();
    }
    else if (current_screen == 200 && !menu2_3())
    {
      current_screen = 0;
    }
    else if (current_screen == 3)
    {
      menu3();
    }
    else if (current_screen == 30)
    {
      menu3_2();
    }
    else if (current_screen == 300 && !menu3_3())
    {
      current_screen = 0;
    }
    else if (current_screen == 4)
    {
      menu4();
    }
    else if ((current_screen == 40) && !menu4_2())
    {
      current_screen = 0;
      Serial.println(menu4_2());
    }
  } while (u8g2.nextPage());
}

// =====================================================================
//                        HARDWARE INITIALIZATION
// =====================================================================

void initializeControl()
{
  // Initialize SDA and SCL pins
  Wire.begin(SDA_PIN, SCL_PIN); // SDA, SCL

  // Potentiometer
  // analogReadResolution(12); // 0–4095

  // Display
  u8g2.begin();
  u8g2.enableUTF8Print(); // Necesario para u8g2.print() con UTF-8
  u8g2.setColorIndex(1);

  // Buttons
  pinMode(BUTTON_UP, INPUT_PULLUP);
  pinMode(BUTTON_ENTER, INPUT_PULLUP);
  pinMode(BUTTON_DOWN, INPUT_PULLUP);
  pinMode(BUTTON_SET, INPUT_PULLUP);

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
  u8g2.setFont(u8g2_font_5x8_tf);

  u8g2.setCursor(0, 8);
  u8g2.print(WiFi.localIP());
  u8g2.print("   STA");

  u8g2.setCursor(0, 16);
  u8g2.print(WiFi.softAPIP());
  u8g2.print("  AP");

  // Divider lines for the 4 data quadrants
  u8g2.drawVLine(60, 15, 49);

  u8g2.drawHLine(0, 15, 128);
  u8g2.drawHLine(0, 25, 128);
  u8g2.drawHLine(0, 41, 128);
  u8g2.drawHLine(0, 51, 128);

  // Quadrant labels
  u8g2.setCursor(0, 24);
  u8g2.print("TIC 02-01");

  u8g2.setCursor(63, 24);
  u8g2.print("PIC 02-01");

  u8g2.setCursor(0, 50);
  u8g2.print("TIT 03-01");

  u8g2.setCursor(63, 50);
  u8g2.print("PIC 03-01");
}

void printTIC0201(float temp)
{
  u8g2.setCursor(0, 36);
  u8g2.print(temp);
  u8g2.print(" C");
}

void printPIC0201(float pressure)
{
  u8g2.setCursor(63, 36);
  u8g2.print(pressure);
  u8g2.print(" psi");
}

void printTIT0301(float temp)
{
  u8g2.setCursor(0, 62);
  u8g2.print(temp);
  u8g2.print(" C");
}

void printPIC0301(float pressure)
{
  u8g2.setCursor(63, 62);
  u8g2.print(pressure);
  u8g2.print(" psi");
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

void buttonLogic()
{
  // Button logic
  if (digitalRead(BUTTON_UP) == LOW && buttonUpClicked == 0) // UP button is pressed
  {
    itemSelected -= 1;
    buttonUpClicked = 1;
  }
  if (itemSelected < 0)
  {
    itemSelected = NUM_ITEMS - 1;
  }

  if (digitalRead(BUTTON_DOWN) == LOW && buttonDownClicked == 0) // DOWN button is pressed
  {
    itemSelected += 1;
    buttonDownClicked = 1;
  }
  if (itemSelected >= NUM_ITEMS)
  {
    itemSelected = 0;
  }

  if ((digitalRead(BUTTON_ENTER) == LOW) && (buttonEnterClicked == 0))
  {                         // select button clicked, jump between screens
    buttonEnterClicked = 1; // set button to clicked to only perform the action once
    if (current_screen == 0)
    {
      current_screen = screens[itemSelected];
      Serial.println(current_screen);
    }
    else if (current_screen == screens[itemSelected])
    {
      next_screen = current_screen * 10;
      current_screen *= 10;
      Serial.println(current_screen);
    }
    else if (current_screen == next_screen)
    {
      next_screen = current_screen * 100;
      current_screen *= 10;
      Serial.println(current_screen);
    }
    else if (current_screen * 10 == next_screen)
    {
      next_screen = 0;
      current_screen *= 10;
      Serial.println(current_screen);
    }
    else if (current_screen > next_screen)
    {
      current_screen = 0;
      Serial.println(current_screen);
    } // qr codes screen --> menu items screen
  }

  if ((digitalRead(BUTTON_UP) == HIGH) && (buttonUpClicked == 1))
  { // unclick
    buttonUpClicked = 0;
  }
  if ((digitalRead(BUTTON_DOWN) == HIGH) && (buttonDownClicked == 1))
  { // unclick
    buttonDownClicked = 0;
  }
  if ((digitalRead(BUTTON_ENTER) == HIGH) && (buttonEnterClicked == 1))
  { // unclick
    buttonEnterClicked = 0;
  }

  // Item selection logic
  itemSelPrevious = itemSelected - 1;
  itemSelNext = itemSelected + 1;
  if (itemSelPrevious < 0)
  {
    itemSelPrevious = NUM_ITEMS - 1;
  }
  if (itemSelNext >= NUM_ITEMS)
  {
    itemSelNext = 0;
  }
}

void mainMenu()
{
  // Selector
  u8g2.drawBitmap(1, 25, 128 / 8, 20, epd_bitmap__border);

  // Previous item
  u8g2.drawBitmap(5, 4, 16 / 8, 16, bitmapIcons[itemSelPrevious]);
  u8g2.setFont(u8g_font_7x14);
  u8g2.drawStr(23, 17, menuItems[itemSelPrevious]);

  // Selected item
  u8g2.drawBitmap(5, 26, 16 / 8, 16, bitmapIcons[itemSelected]);
  u8g2.setFont(u8g_font_7x14B);
  u8g2.drawStr(23, 39, menuItems[itemSelected]);

  // Next item
  u8g2.drawBitmap(5, 49, 16 / 8, 16, bitmapIcons[itemSelNext]);
  u8g2.setFont(u8g_font_7x14);
  u8g2.drawStr(23, 62, menuItems[itemSelNext]);
}

void menu1(float psi02)
{
  // Needle
  needle_angle_deg = map(psi02, 0, 80, 45, 270 + 45);

  needle_start_x = needle_radius_big * -sin(radians(needle_angle_deg)) + needle_center_x;
  needle_start_y = needle_radius_big * cos(radians(needle_angle_deg)) + needle_center_y;

  needle_end_x = needle_radius_small * -sin(radians(needle_angle_deg + 180)) + needle_center_x;
  needle_end_y = needle_radius_small * cos(radians(needle_angle_deg + 180)) + needle_center_y;

  if ((needle_angle_deg > 45 && needle_angle_deg < 135) || (needle_angle_deg > 225 && needle_angle_deg < 315))
  {
    needle_offset_x = 0;
    needle_offset_y = 1;
  }
  else
  {
    needle_offset_x = 1;
    needle_offset_y = 0;
  }
  // Gauge
  u8g2.drawBitmap(0, 0, 64 / 8, 64, epd_bitmap_gauge_ford);
  u8g2.drawBitmap(29, 28, 8 / 8, 8, epd_bitmap_needle_center_ford);

  // Display units and threshold in gauge
  u8g2.setFont(u8g_font_5x8);
  u8g2.setCursor(28, 25);
  u8g2.print(int(psi02_threshold));
  u8g2.setCursor(26, 48);
  u8g2.print("psi");

  // Needle
  u8g2.drawLine(needle_start_x, needle_start_y, needle_end_x, needle_end_y);
  u8g2.drawLine(needle_start_x + needle_offset_x, needle_start_y + needle_offset_y, needle_end_x + needle_offset_x, needle_end_y + needle_offset_y);

  // Digital value
  u8g2.setFont(u8g2_font_fub11_tf);
  u8g2.setCursor(65, 20);
  u8g2.print("Tank 02");

  u8g2.setFont(u8g2_font_fur14_tr);
  u8g2.setCursor(70, 40);
  u8g2.print(psi02);

  u8g2.setFont(u8g2_font_fur11_tf);
  u8g2.setCursor(85, 55);
  u8g2.print("psi");
}

void menu1_2(float temp02)
{
  // Needle
  needle_angle_deg = map(temp02, -10, 50, 45, 270 + 45);

  needle_start_x = needle_radius_big * -sin(radians(needle_angle_deg)) + needle_center_x;
  needle_start_y = needle_radius_big * cos(radians(needle_angle_deg)) + needle_center_y;

  needle_end_x = needle_radius_small * -sin(radians(needle_angle_deg + 180)) + needle_center_x;
  needle_end_y = needle_radius_small * cos(radians(needle_angle_deg + 180)) + needle_center_y;

  if ((needle_angle_deg > 45 && needle_angle_deg < 135) || (needle_angle_deg > 225 && needle_angle_deg < 315))
  {
    needle_offset_x = 0;
    needle_offset_y = 1;
  }
  else
  {
    needle_offset_x = 1;
    needle_offset_y = 0;
  }
  // Gauge
  u8g2.drawBitmap(0, 0, 64 / 8, 64, epd_bitmap_gauge_temp);
  u8g2.drawBitmap(29, 28, 8 / 8, 8, epd_bitmap_needle_center_ford);

  // Display units and threshold in gauge
  u8g2.setFont(u8g_font_5x8);
  u8g2.setCursor(28, 25);
  u8g2.print(int(temp02_threshold));
  u8g2.setCursor(26, 48);
  u8g2.print("\xB0"
             "C");

  // Needle
  u8g2.drawLine(needle_start_x, needle_start_y, needle_end_x, needle_end_y);
  u8g2.drawLine(needle_start_x + needle_offset_x, needle_start_y + needle_offset_y, needle_end_x + needle_offset_x, needle_end_y + needle_offset_y);

  // Digital value
  u8g2.setFont(u8g2_font_fub11_tf);
  u8g2.setCursor(65, 20);
  u8g2.print("Tank 02");

  u8g2.setFont(u8g2_font_fur14_tr);
  u8g2.setCursor(70, 40);
  u8g2.print(temp02);

  u8g2.setFont(u8g2_font_fur11_tf);
  u8g2.setCursor(85, 55);
  u8g2.print("\xB0"
             "C");
}

void menu1_3(float psi03)
{
  // Needle
  needle_angle_deg = map(psi03, 0, 80, 45, 270 + 45);

  needle_start_x = needle_radius_big * -sin(radians(needle_angle_deg)) + needle_center_x;
  needle_start_y = needle_radius_big * cos(radians(needle_angle_deg)) + needle_center_y;

  needle_end_x = needle_radius_small * -sin(radians(needle_angle_deg + 180)) + needle_center_x;
  needle_end_y = needle_radius_small * cos(radians(needle_angle_deg + 180)) + needle_center_y;

  if ((needle_angle_deg > 45 && needle_angle_deg < 135) || (needle_angle_deg > 225 && needle_angle_deg < 315))
  {
    needle_offset_x = 0;
    needle_offset_y = 1;
  }
  else
  {
    needle_offset_x = 1;
    needle_offset_y = 0;
  }
  // Gauge
  u8g2.drawBitmap(0, 0, 64 / 8, 64, epd_bitmap_gauge_ford);
  u8g2.drawBitmap(29, 28, 8 / 8, 8, epd_bitmap_needle_center_ford);

  // Display units and threshold in gauge
  u8g2.setFont(u8g_font_5x8);
  u8g2.setCursor(28, 25);
  u8g2.print(int(psi03_threshold));
  u8g2.setCursor(26, 48);
  u8g2.print("psi");

  // Needle
  u8g2.drawLine(needle_start_x, needle_start_y, needle_end_x, needle_end_y);
  u8g2.drawLine(needle_start_x + needle_offset_x, needle_start_y + needle_offset_y, needle_end_x + needle_offset_x, needle_end_y + needle_offset_y);

  // Digital value
  u8g2.setFont(u8g2_font_fub11_tf);
  u8g2.setCursor(65, 20);
  u8g2.print("Tank 03");

  u8g2.setFont(u8g2_font_fur14_tr);
  u8g2.setCursor(70, 40);
  u8g2.print(psi03);

  u8g2.setFont(u8g2_font_fur11_tf);
  u8g2.setCursor(85, 55);
  u8g2.print("psi");
}

void menu1_4(float temp03)
{
  // Needle
  needle_angle_deg = map(temp03, -10, 50, 45, 270 + 45);

  needle_start_x = needle_radius_big * -sin(radians(needle_angle_deg)) + needle_center_x;
  needle_start_y = needle_radius_big * cos(radians(needle_angle_deg)) + needle_center_y;

  needle_end_x = needle_radius_small * -sin(radians(needle_angle_deg + 180)) + needle_center_x;
  needle_end_y = needle_radius_small * cos(radians(needle_angle_deg + 180)) + needle_center_y;

  if ((needle_angle_deg > 45 && needle_angle_deg < 135) || (needle_angle_deg > 225 && needle_angle_deg < 315))
  {
    needle_offset_x = 0;
    needle_offset_y = 1;
  }
  else
  {
    needle_offset_x = 1;
    needle_offset_y = 0;
  }
  // Gauge
  u8g2.drawBitmap(0, 0, 64 / 8, 64, epd_bitmap_gauge_temp);
  u8g2.drawBitmap(29, 28, 8 / 8, 8, epd_bitmap_needle_center_ford);

  // Display units and threshold in gauge
  u8g2.setFont(u8g_font_5x8);
  u8g2.setCursor(28, 25);
  u8g2.print(int(temp03_threshold));
  u8g2.setCursor(26, 48);
  u8g2.print("\xB0"
             "C");

  // Needle
  u8g2.drawLine(needle_start_x, needle_start_y, needle_end_x, needle_end_y);
  u8g2.drawLine(needle_start_x + needle_offset_x, needle_start_y + needle_offset_y, needle_end_x + needle_offset_x, needle_end_y + needle_offset_y);

  // Digital value
  u8g2.setFont(u8g2_font_fub11_tf);
  u8g2.setCursor(65, 20);
  u8g2.print("Tank 03");

  u8g2.setFont(u8g2_font_fur14_tr);
  u8g2.setCursor(70, 40);
  u8g2.print(temp03);

  u8g2.setFont(u8g2_font_fur11_tf);
  u8g2.setCursor(85, 55);
  u8g2.print("\xB0"
             "C");
}

void menu2()
{
  // Read potentiometer value
  int potTempValue = readPot();
  int mappedValue = map(
      potTempValue,
      0, 4095,
      minValueTemp, maxValueTemp);

  // Logic to set potentiometer value as threshold
  if (digitalRead(BUTTON_SET) == LOW && (buttonSetClicked == 0))
  {
    buttonSetClicked = 1;

    temp02_threshold = mappedValue;

    Serial.print("Temperature 02 set to: ");
    Serial.println(temp02_threshold);
  }

  // Display if the selected value is set or not
  if (temp02_threshold == mappedValue)
  {
    u8g2.setFont(u8g_font_6x10);
    u8g2.setCursor(70, 55);
    u8g2.print("SET    ");
  }
  else
  {
    u8g2.setFont(u8g_font_6x10);
    u8g2.setCursor(70, 55);
    u8g2.print("PRESS SET");
  }

  // Unclick button
  if ((digitalRead(BUTTON_SET) == HIGH) && (buttonSetClicked == 1))
  { // unclick
    buttonSetClicked = 0;
  }

  // =======================================================================================================================
  // GAUGE AND NEEDLE
  // =======================================================================================================================
  // Needle
  needle_angle_deg = map(mappedValue, -10, 20, 45, 270 + 45);

  needle_start_x = needle_radius_big * -sin(radians(needle_angle_deg)) + needle_center_x;
  needle_start_y = needle_radius_big * cos(radians(needle_angle_deg)) + needle_center_y;

  needle_end_x = needle_radius_small * -sin(radians(needle_angle_deg + 180)) + needle_center_x;
  needle_end_y = needle_radius_small * cos(radians(needle_angle_deg + 180)) + needle_center_y;

  if ((needle_angle_deg > 45 && needle_angle_deg < 135) || (needle_angle_deg > 225 && needle_angle_deg < 315))
  {
    needle_offset_x = 0;
    needle_offset_y = 1;
  }
  else
  {
    needle_offset_x = 1;
    needle_offset_y = 0;
  }
  // Gauge
  u8g2.drawBitmap(0, 0, 64 / 8, 64, epd_bitmap_gauge_set_temp);
  u8g2.drawBitmap(29, 28, 8 / 8, 8, epd_bitmap_needle_center_ford);

  // Needle
  u8g2.drawLine(needle_start_x, needle_start_y, needle_end_x, needle_end_y);
  u8g2.drawLine(needle_start_x + needle_offset_x, needle_start_y + needle_offset_y, needle_end_x + needle_offset_x, needle_end_y + needle_offset_y);

  // Digital value
  u8g2.setFont(u8g2_font_fub11_tf);
  u8g2.setCursor(65, 20);
  u8g2.print("Tank 02");

  u8g2.setFont(u8g2_font_fur14_tr);
  u8g2.setCursor(70, 40);
  u8g2.print(mappedValue);

  u8g2.setFont(u8g2_font_fur11_tf);
  // u8g2.setCursor(85, 55);
  u8g2.print("\xB0"
             "C");
  // =======================================================================================================================
}

void menu2_2()
{
  // Read potentiometer value
  int potTempValue = readPot();
  int mappedValue = map(
      potTempValue,
      0, 4095,
      minValueTemp, maxValueTemp);

  // Logic to set potentiometer value as threshold
  if (digitalRead(BUTTON_SET) == LOW && (buttonSetClicked == 0))
  {
    buttonSetClicked = 1;

    temp03_threshold = mappedValue;

    Serial.print("Temperature 03 set to: ");
    Serial.println(temp03_threshold);
  }

  // Display if the selected value is set or not
  if (temp03_threshold == mappedValue)
  {
    u8g2.setFont(u8g_font_6x10);
    u8g2.setCursor(70, 55);
    u8g2.print("SET    ");
  }
  else
  {
    u8g2.setFont(u8g_font_6x10);
    u8g2.setCursor(70, 55);
    u8g2.print("PRESS SET");
  }

  // Unclick button
  if ((digitalRead(BUTTON_SET) == HIGH) && (buttonSetClicked == 1))
  { // unclick
    buttonSetClicked = 0;
  }

  // =======================================================================================================================
  // GAUGE AND NEEDLE
  // =======================================================================================================================
  // Needle
  needle_angle_deg = map(mappedValue, -10, 20, 45, 270 + 45);

  needle_start_x = needle_radius_big * -sin(radians(needle_angle_deg)) + needle_center_x;
  needle_start_y = needle_radius_big * cos(radians(needle_angle_deg)) + needle_center_y;

  needle_end_x = needle_radius_small * -sin(radians(needle_angle_deg + 180)) + needle_center_x;
  needle_end_y = needle_radius_small * cos(radians(needle_angle_deg + 180)) + needle_center_y;

  if ((needle_angle_deg > 45 && needle_angle_deg < 135) || (needle_angle_deg > 225 && needle_angle_deg < 315))
  {
    needle_offset_x = 0;
    needle_offset_y = 1;
  }
  else
  {
    needle_offset_x = 1;
    needle_offset_y = 0;
  }
  // Gauge
  u8g2.drawBitmap(0, 0, 64 / 8, 64, epd_bitmap_gauge_set_temp);
  u8g2.drawBitmap(29, 28, 8 / 8, 8, epd_bitmap_needle_center_ford);

  // Needle
  u8g2.drawLine(needle_start_x, needle_start_y, needle_end_x, needle_end_y);
  u8g2.drawLine(needle_start_x + needle_offset_x, needle_start_y + needle_offset_y, needle_end_x + needle_offset_x, needle_end_y + needle_offset_y);

  // Digital value
  u8g2.setFont(u8g2_font_fub11_tf);
  u8g2.setCursor(65, 20);
  u8g2.print("Tank 03");

  u8g2.setFont(u8g2_font_fur14_tr);
  u8g2.setCursor(70, 40);
  u8g2.print(mappedValue);

  u8g2.setFont(u8g2_font_fur11_tf);
  // u8g2.setCursor(85, 55);
  u8g2.print("\xB0"
             "C");
  // =======================================================================================================================
}

bool menu2_3()
{
  return false;
}

bool menu2_4()
{
  return false;
}

void menu3()
{
  // Read potentiometer value
  int potTempValue = readPot();
  int mappedValue = map(
      potTempValue,
      0, 4095,
      minValuePres, maxValuePres);

  // Logic to set potentiometer value as threshold
  if (digitalRead(BUTTON_SET) == LOW && (buttonSetClicked == 0))
  {
    buttonSetClicked = 1;

    psi02_threshold = mappedValue;

    Serial.print("Pressure 02 set to: ");
    Serial.println(psi02_threshold);
  }

  // Display if the selected value is set or not
  if (psi02_threshold == mappedValue)
  {
    u8g2.setFont(u8g_font_6x10);
    u8g2.setCursor(70, 55);
    u8g2.print("SET    ");
  }
  else
  {
    u8g2.setFont(u8g_font_6x10);
    u8g2.setCursor(70, 55);
    u8g2.print("PRESS SET");
  }

  // Unclick button
  if ((digitalRead(BUTTON_SET) == HIGH) && (buttonSetClicked == 1))
  { // unclick
    buttonSetClicked = 0;
  }

  // =======================================================================================================================
  // GAUGE AND NEEDLE
  // =======================================================================================================================
  // Needle
  needle_angle_deg = map(mappedValue, 0, 50, 45, 270 + 45);

  needle_start_x = needle_radius_big * -sin(radians(needle_angle_deg)) + needle_center_x;
  needle_start_y = needle_radius_big * cos(radians(needle_angle_deg)) + needle_center_y;

  needle_end_x = needle_radius_small * -sin(radians(needle_angle_deg + 180)) + needle_center_x;
  needle_end_y = needle_radius_small * cos(radians(needle_angle_deg + 180)) + needle_center_y;

  if ((needle_angle_deg > 45 && needle_angle_deg < 135) || (needle_angle_deg > 225 && needle_angle_deg < 315))
  {
    needle_offset_x = 0;
    needle_offset_y = 1;
  }
  else
  {
    needle_offset_x = 1;
    needle_offset_y = 0;
  }
  // Gauge
  u8g2.drawBitmap(0, 0, 64 / 8, 64, epd_bitmap_gauge_set_pressure);
  u8g2.drawBitmap(29, 28, 8 / 8, 8, epd_bitmap_needle_center_ford);

  // Needle
  u8g2.drawLine(needle_start_x, needle_start_y, needle_end_x, needle_end_y);
  u8g2.drawLine(needle_start_x + needle_offset_x, needle_start_y + needle_offset_y, needle_end_x + needle_offset_x, needle_end_y + needle_offset_y);

  // Digital value
  u8g2.setFont(u8g2_font_fub11_tf);
  u8g2.setCursor(65, 20);
  u8g2.print("Tank 02");

  u8g2.setFont(u8g2_font_fur14_tr);
  u8g2.setCursor(70, 40);
  u8g2.print(mappedValue);

  u8g2.setFont(u8g2_font_fur11_tf);
  // u8g2.setCursor(85, 55);
  u8g2.print("psi");
  // =======================================================================================================================
  { // unclick
    buttonSetClicked = 0;
  }
}

void menu3_2()
{
  // Read potentiometer value
  int potTempValue = readPot();
  int mappedValue = map(
      potTempValue,
      0, 4095,
      minValuePres, maxValuePres);

  // Logic to set potentiometer value as threshold
  if (digitalRead(BUTTON_SET) == LOW && (buttonSetClicked == 0))
  {
    buttonSetClicked = 1;

    psi03_threshold = mappedValue;

    Serial.print("Pressure 03 set to: ");
    Serial.println(psi03_threshold);
  }

  // Display if the selected value is set or not
  if (psi03_threshold == mappedValue)
  {
    u8g2.setFont(u8g_font_6x10);
    u8g2.setCursor(70, 55);
    u8g2.print("SET    ");
  }
  else
  {
    u8g2.setFont(u8g_font_6x10);
    u8g2.setCursor(70, 55);
    u8g2.print("PRESS SET");
  }

  // Unclick button
  if ((digitalRead(BUTTON_SET) == HIGH) && (buttonSetClicked == 1))
  { // unclick
    buttonSetClicked = 0;
  }

  // =======================================================================================================================
  // GAUGE AND NEEDLE
  // =======================================================================================================================
  // Needle
  needle_angle_deg = map(mappedValue, 0, 50, 45, 270 + 45);

  needle_start_x = needle_radius_big * -sin(radians(needle_angle_deg)) + needle_center_x;
  needle_start_y = needle_radius_big * cos(radians(needle_angle_deg)) + needle_center_y;

  needle_end_x = needle_radius_small * -sin(radians(needle_angle_deg + 180)) + needle_center_x;
  needle_end_y = needle_radius_small * cos(radians(needle_angle_deg + 180)) + needle_center_y;

  if ((needle_angle_deg > 45 && needle_angle_deg < 135) || (needle_angle_deg > 225 && needle_angle_deg < 315))
  {
    needle_offset_x = 0;
    needle_offset_y = 1;
  }
  else
  {
    needle_offset_x = 1;
    needle_offset_y = 0;
  }
  // Gauge
  u8g2.drawBitmap(0, 0, 64 / 8, 64, epd_bitmap_gauge_set_pressure);
  u8g2.drawBitmap(29, 28, 8 / 8, 8, epd_bitmap_needle_center_ford);

  // Needle
  u8g2.drawLine(needle_start_x, needle_start_y, needle_end_x, needle_end_y);
  u8g2.drawLine(needle_start_x + needle_offset_x, needle_start_y + needle_offset_y, needle_end_x + needle_offset_x, needle_end_y + needle_offset_y);

  // Digital value
  u8g2.setFont(u8g2_font_fub11_tf);
  u8g2.setCursor(65, 20);
  u8g2.print("Tank 03");

  u8g2.setFont(u8g2_font_fur14_tr);
  u8g2.setCursor(70, 40);
  u8g2.print(mappedValue);

  u8g2.setFont(u8g2_font_fur11_tf);
  // u8g2.setCursor(85, 55);
  u8g2.print("psi");
  // =======================================================================================================================
  { // unclick
    buttonSetClicked = 0;
  }
  { // unclick
    buttonSetClicked = 0;
  }
}

bool menu3_3()
{
  return false;
}

bool menu3_4()
{
  return false;
}

void menu4()
{
  // Network info (STA and AP IP addresses)
  u8g2.setFont(u8g2_font_7x14_tf);

  u8g2.setCursor(0, 11);
  u8g2.print("STA: ");
  u8g2.print(WiFi.localIP());

  u8g2.setCursor(0, 33);
  u8g2.print("AP: ");
  u8g2.print(WiFi.softAPIP());
}

bool menu4_2()
{
  return false;
}

bool menu4_3()
{
  return false;
}

bool menu4_4()
{
  return false;
}

int readPot()
{
  int potValue = analogRead(potPin);
  return potValue;
}