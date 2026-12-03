// ==================================================
<<<<<<< HEAD
// EDISON SCIENCE CORNER - ESCLABS (CLEAN & FIXED)
=======
// EDISON SCIENCE CORNER  - ESCLABS (FIXED)
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229
// ==================================================

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Arduino_JSON.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

String aiThought = "Думаю над шуткой...";
unsigned long lastAiUpdate = 0;

// --- ИКОНКИ ДЛЯ ИГРЫ "КАМЕНЬ-НОЖНИЦЫ-БУМАГА" (24x24) ---
const unsigned char bmp_rock[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7e, 0x00, 0x03, 0xff, 0xc0, 0x07, 0xff, 0xe0, 0x0f,
  0xff, 0xf0, 0x1f, 0xff, 0xf8, 0x3f, 0xff, 0xfc, 0x3f, 0xff, 0xfc, 0x7f, 0xff, 0xfe, 0x7f, 0xff,
  0xfe, 0x7f, 0xff, 0xfe, 0x7f, 0xff, 0xfe, 0x7f, 0xff, 0xfe, 0x3f, 0xff, 0xfc, 0x3f, 0xff, 0xfc,
  0x1f, 0xff, 0xf8, 0x0f, 0xff, 0xf0, 0x07, 0xff, 0xe0, 0x01, 0xff, 0x80, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

const unsigned char bmp_scissors[] PROGMEM = {
  0x00, 0x00, 0x00, 0x18, 0x00, 0x18, 0x3c, 0x00, 0x3c, 0x3c, 0x00, 0x3c, 0x1e, 0x00, 0x78, 0x0f,
  0x00, 0xf0, 0x07, 0x81, 0xe0, 0x03, 0xc3, 0xc0, 0x01, 0xe7, 0x80, 0x00, 0xff, 0x00, 0x00, 0x7e,
  0x00, 0x00, 0x7e, 0x00, 0x00, 0xff, 0x00, 0x01, 0xe7, 0x80, 0x03, 0xc3, 0xc0, 0x07, 0x81, 0xe0,
  0x0f, 0x00, 0xf0, 0x1f, 0x81, 0xf8, 0x3f, 0xc3, 0xfc, 0x39, 0xc3, 0x9c, 0x39, 0xc3, 0x9c, 0x1f,
  0x81, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

const unsigned char bmp_paper[] PROGMEM = {
  0x00, 0x00, 0x00, 0x07, 0xff, 0xc0, 0x07, 0xff, 0xe0, 0x07, 0xff, 0xf0, 0x07, 0xff, 0xf8, 0x07,
  0x00, 0x38, 0x07, 0x00, 0x38, 0x07, 0xff, 0xb8, 0x07, 0x00, 0x38, 0x07, 0x00, 0x38, 0x07, 0xff,
  0xb8, 0x07, 0x00, 0x38, 0x07, 0x00, 0x38, 0x07, 0xff, 0xb8, 0x07, 0x00, 0x38, 0x07, 0x00, 0x38,
  0x07, 0x00, 0x38, 0x07, 0x00, 0x38, 0x07, 0xff, 0xf8, 0x07, 0xff, 0xf8, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
int rpsChoice = 0;          // 0 = Камень, 1 = Ножницы, 2 = Бумага
bool rpsSpinning = false;   // Идёт ли сейчас анимация броска
unsigned long rpsSpinStart = 0;

// Прототип функции игры
void startRpsGame();

// Перекодировка UTF-8 -> Windows-1251 для корректного вывода русских букв
String utf8rus(String source) {
  int i, k;
  String target;
  unsigned char n;
  char m[2] = { '0', '\0' };
  k = source.length();
  i = 0;

  while (i < k) {
    n = source[i];
    i++;
    if (n >= 0xC0) {
      switch (n) {
        case 0xD0: {
          n = source[i]; i++;
          if (n == 0x81) { n = 0xA8; break; }
          if (n >= 0x90 && n <= 0xBF) n = n + 0x30;
          break;
        }
        case 0xD1: {
          n = source[i]; i++;
          if (n == 0x91) { n = 0xB8; break; }
          if (n >= 0x80 && n <= 0x8F) n = n + 0x70;
          break;
        }
      }
    }
    m[0] = n;
    target = target + String(m);
  }
  return target;
}

// ==================================================
// 1. ASSETS & CONFIG
// ==================================================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SDA_PIN 8
#define SCL_PIN 9
#define TOUCH_PIN 7
#define BUZZER_PIN 4

void playHappySound() {
  tone(BUZZER_PIN, 1000, 80); delay(90);
  tone(BUZZER_PIN, 1500, 120); delay(130);
  noTone(BUZZER_PIN);
}

void playTapSound() {
  tone(BUZZER_PIN, 800, 40);
  delay(45);
  noTone(BUZZER_PIN);
}

void playSadSound() {
  tone(BUZZER_PIN, 500, 150); delay(160);
  tone(BUZZER_PIN, 350, 250); delay(260);
  noTone(BUZZER_PIN);
}

void playAngrySound() {
  tone(BUZZER_PIN, 200, 100); delay(110);
  tone(BUZZER_PIN, 180, 150); delay(160);
  noTone(BUZZER_PIN);
}

void playSurprisedSound() {
  tone(BUZZER_PIN, 600, 60); delay(65);
  tone(BUZZER_PIN, 1200, 60); delay(65);
  tone(BUZZER_PIN, 1800, 100); delay(110);
  noTone(BUZZER_PIN);
}

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
// --- WEATHER ICONS ---
const unsigned char bmp_clear[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x03, 0xc0, 0x80, 0x00, 0x0f, 0xf0, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0xff, 0xff, 0x00, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x00, 0xff, 0xff, 0x00, 0x3e, 0xff, 0xff, 0x7c, 0x3e, 0xff, 0xff, 0x7c, 0x3e, 0xff, 0xff, 0x7c, 0x00, 0xff, 0xff, 0x00, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x00, 0xff, 0xff, 0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x01, 0x0f, 0xf0, 0x80, 0x00, 0x03, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_clouds[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00, 0x1f, 0xfc, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x3f, 0xff, 0x00, 0x00, 0x7f, 0xff, 0x80, 0x00, 0xff, 0xff, 0xc0, 0x00, 0xff, 0xff, 0xe0, 0x01, 0xff, 0xff, 0xf0, 0x03, 0xff, 0xff, 0xf8, 0x07, 0xff, 0xff, 0xfc, 0x07, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xfe, 0x0f, 0xff, 0xff, 0xfe, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xfe, 0x07, 0xff, 0xff, 0xfc, 0x03, 0xff, 0xff, 0xf8, 0x00, 0xff, 0xff, 0xe0, 0x00, 0x3f, 0xff, 0x80, 0x00, 0x0f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_rain[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00, 0x1f, 0xfc, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x7f, 0xff, 0x80, 0x00, 0xff, 0xff, 0xc0, 0x01, 0xff, 0xff, 0xf0, 0x03, 0xff, 0xff, 0xf8, 0x07, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xfe, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xfe, 0x07, 0xff, 0xff, 0xfc, 0x03, 0xff, 0xff, 0xf8, 0x00, 0xff, 0xff, 0xe0, 0x00, 0x3f, 0xff, 0x80, 0x00, 0x0f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x0c, 0x00, 0x00, 0x60, 0x0c, 0x00, 0x00, 0xe0, 0x1c, 0x00, 0x00, 0xc0, 0x18, 0x00, 0x03, 0x80, 0x70, 0x00, 0x03, 0x80, 0x70, 0x00, 0x03, 0x00, 0x60, 0x00, 0x02, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char mini_sun[] PROGMEM = { 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x10, 0x08, 0x04, 0x20, 0x03, 0xc0, 0x27, 0xe4, 0x07, 0xe0, 0x07, 0xe0, 0x27, 0xe4, 0x03, 0xc0, 0x04, 0x20, 0x10, 0x08, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00 };
const unsigned char mini_cloud[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x07, 0xe0, 0x0f, 0xf0, 0x1f, 0xf8, 0x1f, 0xf8, 0x3f, 0xfc, 0x3f, 0xfc, 0x7f, 0xfe, 0x3f, 0xfe, 0x1f, 0xfc, 0x0f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char mini_rain[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x07, 0xe0, 0x0f, 0xf0, 0x1f, 0xf8, 0x1f, 0xf8, 0x3f, 0xfc, 0x3f, 0xfc, 0x7f, 0xfe, 0x3f, 0xfe, 0x1f, 0xfc, 0x00, 0x00, 0x44, 0x44, 0x22, 0x22, 0x11, 0x11 };
const unsigned char bmp_tiny_drop[] PROGMEM = { 0x10, 0x38, 0x7c, 0xfe, 0xfe, 0x7c, 0x38, 0x00 };

// --- EMOTION PARTICLES (16x16) ---
const unsigned char bmp_heart[] PROGMEM = { 0x00, 0x00, 0x0c, 0x60, 0x1e, 0xf0, 0x3f, 0xf8, 0x7f, 0xfc, 0x7f, 0xfc, 0x7f, 0xfc, 0x3f, 0xf8, 0x1f, 0xf0, 0x0f, 0xe0, 0x07, 0xc0, 0x03, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_zzz[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7e, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_anger[] PROGMEM = { 0x00, 0x00, 0x11, 0x10, 0x2a, 0x90, 0x44, 0x40, 0x80, 0x20, 0x80, 0x20, 0x44, 0x40, 0x2a, 0x90, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_question[] PROGMEM = {
  0x00, 0x00, 0x03, 0xc0, 0x07, 0xe0, 0x0c, 0x30, 0x0c, 0x30, 0x00, 0x60, 0x01, 0xc0, 0x01, 0x80,
  0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
const unsigned char bmp_star[] PROGMEM = {
  0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x03, 0xc0, 0x3f, 0xfc, 0x1f, 0xf8, 0x07, 0xe0, 0x0f, 0xf0,
  0x0f, 0xf0, 0x1c, 0x38, 0x30, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
const unsigned char bmp_note[] PROGMEM = {
  0x00, 0x00, 0x01, 0xf0, 0x01, 0xf8, 0x01, 0x98, 0x01, 0x80, 0x01, 0x80, 0x01, 0x80, 0x07, 0x80,
  0x0f, 0x80, 0x0f, 0x80, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
const unsigned char bmp_horns[] PROGMEM = {
  0x00, 0x00, 0x20, 0x04, 0x30, 0x0c, 0x38, 0x1c, 0x1c, 0x38, 0x1e, 0x78, 0x0f, 0xf0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// --- GLOBALS ---
int currentPage = 0;
bool highBrightness = true;
int tapCounter = 0;
unsigned long lastTapTime = 0;
bool lastPinState = false;
unsigned long pressStartTime = 0;
bool isLongPressHandled = false;
const unsigned long LONG_PRESS_TIME = 800;
const unsigned long DOUBLE_TAP_DELAY = 300;
unsigned long lastPageSwitch = 0;
const unsigned long PAGE_INTERVAL = 8000;

// MOODS
#define MOOD_NORMAL 0
#define MOOD_HAPPY 1
#define MOOD_SURPRISED 2
#define MOOD_SLEEPY 3
#define MOOD_ANGRY 4
#define MOOD_SAD 5
#define MOOD_EXCITED 6
#define MOOD_LOVE 7
#define MOOD_SUSPICIOUS 8
#define MOOD_DEVIL 9
#define MOOD_CONFUSED 10

int currentMood = MOOD_NORMAL;
int lastChimeHour = -1;
unsigned long lastRandomMood = 0;

String city;
String countryCode;
String apiKey;
String wifiSsid;
String wifiPass;
unsigned long lastWeatherUpdate = 0;
float temperature = 0.0;
float feelsLike = 0.0;
int humidity = 0;
Use code with caution.
String weatherMain = "Loading";
String weatherDesc = "Wait...";
struct ForecastDay {
String dayName;
int temp;
String iconType;
};
ForecastDay fcast[3];
const char* ntpServer = "pool.ntp.org";
String tzString;
// ==================================================
// 2. ULTRA PRO PHYSICS ENGINE
// ==================================================
struct Eye {
<<<<<<< HEAD
  float x, y;
  float w, h;
  float targetX, targetY, targetW, targetH;

  float pupilX, pupilY;
  float targetPupilX, targetPupilY;

  float velX, velY, velW, velH;
  float pVelX, pVelY;
  float k = 0.12;
  float d = 0.60;
  float pk = 0.08;
  float pd = 0.50;

  bool blinking;
  unsigned long lastBlink;
  unsigned long nextBlinkTime;

  void init(float _x, float _y, float _w, float _h) {
    x = targetX = _x;
    y = targetY = _y;
    w = targetW = _w;
    h = targetH = _h;
    pupilX = targetPupilX = 0;
    pupilY = targetPupilY = 0;
    nextBlinkTime = millis() + random(1000, 4000);
  }

  void update() {
    float ax = (targetX - x) * k;
    float ay = (targetY - y) * k;
    float aw = (targetW - w) * k;
    float ah = (targetH - h) * k;

    velX = (velX + ax) * d;
    velY = (velY + ay) * d;
    velW = (velW + aw) * d;
    velH = (velH + ah) * d;

    x += velX;
    y += velY;
    w += velW;
    h += velH;

    float pax = (targetPupilX - pupilX) * pk;
    float pay = (targetPupilY - pupilY) * pk;
    pVelX = (pVelX + pax) * pd;
    pVelY = (pVelY + pay) * pd;
    pupilX += pVelX;
    pupilY += pVelY;
  }
=======
float x, y;
float w, h;
float targetX, targetY, targetW, targetH;
float pupilX, pupilY;
float targetPupilX, targetPupilY;
float velX, velY, velW, velH;
float pVelX, pVelY;
float k = 0.12;
float d = 0.60;
float pk = 0.08;
float pd = 0.50;
bool blinking;
unsigned long lastBlink;
unsigned long nextBlinkTime;
void init(float _x, float _y, float _w, float _h) {
x = targetX = _x;
y = targetY = _y;
w = targetW = _w;
h = targetH = _h;
pupilX = targetPupilX = 0;
pupilY = targetPupilY = 0;
nextBlinkTime = millis() + random(1000, 4000);
}
void update() {
float ax = (targetX - x) * k;
float ay = (targetY - y) * k;
float aw = (targetW - w) * k;
float ah = (targetH - h) * k;
velX = (velX + ax) * d;
velY = (velY + ay) * d;
velW = (velW + aw) * d;
velH = (velH + ah) * d;
x += velX;
y += velY;
w += velW;
h += velH;
float pax = (targetPupilX - pupilX) * pk;
float pay = (targetPupilY - pupilY) * pk;
pVelX = (pVelX + pax) * pd;
pVelY = (pVelY + pay) * pd;
pupilX += pVelX;
pupilY += pVelY;
}
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229
};
Eye leftEye, rightEye;
unsigned long lastSaccade = 0;
unsigned long saccadeInterval = 3000;
float breathVal = 0;
// ==================================================
// 2b. CONFIG PORTAL (WiFi + API Key via local web)
// ==================================================
#define CONFIG_AP_SSID   "DeskBuddy-Setup"
#define CONFIG_AP_PASS   "12345678"
#define CONFIG_HOLD_MS   3000
Preferences prefs;
WebServer configServer(80);
bool inConfigMode = false;
void loadConfig() {
<<<<<<< HEAD
  prefs.begin("deskbuddy", true);
  wifiSsid    = prefs.getString("ssid", "");
  wifiPass    = prefs.getString("pass", "");
  apiKey      = prefs.getString("apikey", "");
  city        = prefs.getString("city", "");
  countryCode = prefs.getString("country", "");
  tzString    = prefs.getString("tz", "");
  prefs.end();

  if (apiKey.isEmpty())      apiKey      = "45fcf5807a5920e2006c2b8a077d423f";
  if (city.isEmpty())        city        = "Magnitogorsk";
  if (countryCode.isEmpty()) countryCode = "RU";
  if (tzString.isEmpty())    tzString    = "YEKT-5";
}

void saveConfig(const String& s, const String& p, const String& ak,
                const String& cty, const String& ctry, const String& tz) {
  prefs.begin("deskbuddy", false);
  prefs.putString("ssid", s);
  prefs.putString("pass", p);
  prefs.putString("apikey", ak);
  prefs.putString("city", cty);
  prefs.putString("country", ctry);
  prefs.putString("tz", tz);
  prefs.end();
}
void handleConfigRoot() {
  prefs.begin("deskbuddy", true);
  String sSsid = prefs.getString("ssid", "");
  String sApik = prefs.getString("apikey", "");
  String sCity = prefs.getString("city", "Magnitogorsk");
  String sCtry = prefs.getString("country", "RU");
  String sTz   = prefs.getString("tz", "YEKT-5");
  prefs.end();

  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<title>DeskBuddy Config</title><style>";
  html += "body{font-family:sans-serif;max-width:420px;margin:30px auto;padding:24px;background:#0c1929;color:#e8f4fc;}";
  html += "h1{color:#5ba3f5;margin-bottom:8px;}";
  html += "input{width:100%;padding:10px;margin:6px 0;border:1px solid #2d4a6f;border-radius:6px;box-sizing:border-box;background:#1a2d47;color:#e8f4fc;}";
  html += "button{width:100%;padding:12px;background:#3498db;color:#fff;border:none;border-radius:6px;font-size:16px;cursor:pointer;margin-top:16px;}";
  html += "label{display:block;margin-top:14px;color:#8ab4e8;font-size:14px;}";
  html += ".section{margin-top:20px;padding-top:16px;border-top:1px solid #1e3a5f;}";
  html += "</style></head><body><h1>DeskBuddy Setup</h1><form action='/save' method='POST'>";
  html += "<label>WiFi SSID</label><input name='ssid' value='" + sSsid + "'>";
  html += "<label>WiFi Password</label><input name='pass' type='password'>";
  html += "<div class='section'><label>API Key</label><input name='apikey' value='" + sApik + "'>";
  html += "<label>City</label><input name='city' value='" + sCity + "'>";
  html += "<label>Country Code</label><input name='country' value='" + sCtry + "'></div>";
  html += "<div class='section'><label>Timezone</label><input name='tz' value='" + sTz + "'></div>";
  html += "<button type='submit'>Save & Reboot</button></form></body></html>";

  configServer.send(200, "text/html", html);
}
=======
prefs.begin("deskbuddy", true);
wifiSsid    = prefs.getString("ssid", "");
wifiPass    = prefs.getString("pass", "");
apiKey      = prefs.getString("apikey", "");
city        = prefs.getString("city", "");
countryCode = prefs.getString("country", "");
tzString    = prefs.getString("tz", "");
prefs.end();
if (apiKey.isEmpty())      apiKey      = "45fcf5807a5920e2006c2b8a077d423f";
if (city.isEmpty())        city        = "Magnitogorsk";
if (countryCode.isEmpty()) countryCode = "RU";
if (tzString.isEmpty())    tzString    = "YEKT-5";
}
void saveConfig(const String& s, const String& p, const String& ak,
const String& cty, const String& ctry, const String& tz) {
prefs.begin("deskbuddy", false);
prefs.putString("ssid", s);
prefs.putString("pass", p);
prefs.putString("apikey", ak);
prefs.putString("city", cty);
prefs.putString("country", ctry);
prefs.putString("tz", tz);
prefs.end();
}
void handleConfigRoot() {
prefs.begin("deskbuddy", true);
String sSsid = prefs.getString("ssid", "");
String sApik = prefs.getString("apikey", "");
String sCity = prefs.getString("city", "Magnitogorsk");
String sCtry = prefs.getString("country", "RU");
String sTz   = prefs.getString("tz", "YEKT-5");
prefs.end();
String html = R"rawliteral(

DeskBuddy Config

body{font-family:sans-serif;max-width:420px;margin:30px auto;padding:24px;background:#0c1929;color:#e8f4fc;}
h1{color:#5ba3f5;margin-bottom:8px;}
input{width:100%;padding:10px;margin:6px 0;border:1px solid #2d4a6f;border-radius:6px;box-sizing:border-box;background:#1a2d47;color:#e8f4fc;}
input:focus{outline:none;border-color:#5ba3f5;}
button{width:100%;padding:12px;background:#3498db;color:#fff;border:none;border-radius:6px;font-size:16px;cursor:pointer;margin-top:16px;}
button:hover{background:#2980b9;}
label{display:block;margin-top:14px;color:#8ab4e8;font-size:14px;}
.section{margin-top:20px;padding-top:16px;border-top:1px solid #1e3a5f;}
.section-title{color:#5ba3f5;font-size:13px;margin-bottom:8px;}
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229

DeskBuddy Setup
WiFi SSID
<input name="ssid" placeholder="Your WiFi name" value=")rawliteral";
html += sSsid;
html += R"rawliteral(">
WiFi Password
Weather (OpenWeatherMap)
API Key
<input name="apikey" placeholder="API key" value=")rawliteral";
html += sApik;
html += R"rawliteral(">
City
<input name="city" placeholder="e.g. London" value=")rawliteral";
html += sCity;
html += R"rawliteral(">
Country Code
<input name="country" placeholder="e.g. IN, US, GB" value=")rawliteral";
html += sCtry;
html += R"rawliteral(">

Time
Timezone
<input name="tz" placeholder="e.g. IST-5:30, EST5EDT" value=")rawliteral";
html += sTz;
html += R"rawliteral(">

Save & Reboot
)rawliteral";
configServer.send(200, "text/html", html);
}
void handleConfigSave() {
<<<<<<< HEAD
  if (!configServer.hasArg("ssid") || configServer.arg("ssid").length() == 0) {
    configServer.send(400, "text/plain", "SSID required");
    return;
  }
  String s   = configServer.arg("ssid");
  String p   = configServer.arg("pass");
  String ak  = configServer.arg("apikey");
  String cty = configServer.arg("city");
  String ctr = configServer.arg("country");
  String tz  = configServer.arg("tz");
  prefs.begin("deskbuddy", true);
  if (ak.isEmpty())  ak  = prefs.getString("apikey", "45fcf5807a5920e2006c2b8a077d423f");
  if (cty.isEmpty()) cty = prefs.getString("city", "Magnitogorsk");
  if (ctr.isEmpty()) ctr = prefs.getString("country", "RU");
  if (tz.isEmpty())  tz  = prefs.getString("tz", "YEKT-5");
  prefs.end();
  saveConfig(s, p, ak, cty, ctr, tz);
  configServer.send(200, "text/html",
    "<html><body style='font-family:sans-serif;background:#0c1929;color:#e8f4fc;padding:40px;'>"
    "<h2 style='color:#5ba3f5'>Saved!</h2><p>Rebooting in 2 seconds...</p></body></html>");
  delay(2000);
  ESP.restart();
=======
if (!configServer.hasArg("ssid") || configServer.arg("ssid").length() == 0) {
configServer.send(400, "text/plain", "SSID required");
return;
}
String s   = configServer.arg("ssid");
String p   = configServer.arg("pass");
String ak  = configServer.arg("apikey");
String cty = configServer.arg("city");
String ctr = configServer.arg("country");
String tz  = configServer.arg("tz");
prefs.begin("deskbuddy", true);
if (ak.isEmpty())  ak  = prefs.getString("apikey", "45fcf5807a5920e2006c2b8a077d423f");
if (cty.isEmpty()) cty = prefs.getString("city", "Magnitogorsk");
if (ctr.isEmpty()) ctr = prefs.getString("country", "RU");
if (tz.isEmpty())  tz  = prefs.getString("tz", "YEKT-5");
prefs.end();
saveConfig(s, p, ak, cty, ctr, tz);
configServer.send(200, "text/html",
""
"Saved!Rebooting in 2 seconds...");
delay(2000);
ESP.restart();
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229
}
void startConfigPortal() {
inConfigMode = true;
WiFi.mode(WIFI_AP);
WiFi.softAP(CONFIG_AP_SSID, CONFIG_AP_PASS);
configServer.on("/", handleConfigRoot);
configServer.on("/save", HTTP_POST, handleConfigSave);
configServer.begin();
display.clearDisplay();
display.setFont(NULL);
display.setCursor(0, 0);
display.print("Config mode\n\nConnect to:\n");
display.print(CONFIG_AP_SSID);
display.print("\n\nThen open:\n192.168.4.1");
display.display();
}
// ==================================================
// 3. LOGIC & NETWORK
// ==================================================
const unsigned char* getBigIcon(String w) {
if (w == "Clear") return bmp_clear;
if (w == "Clouds") return bmp_clouds;
if (w == "Rain" || w == "Drizzle") return bmp_rain;
return bmp_clouds;
}
const unsigned char* getMiniIcon(String w) {
if (w == "Clear") return mini_sun;
if (w == "Rain" || w == "Drizzle" || w == "Thunderstorm") return mini_rain;
return mini_cloud;
}
void updateMoodBasedOnWeather() {
int m = MOOD_NORMAL;
if (weatherMain == "Clear") m = MOOD_HAPPY;
else if (weatherMain == "Rain" || weatherMain == "Drizzle") m = MOOD_SAD;
else if (weatherMain == "Thunderstorm") m = MOOD_SURPRISED;
else if (weatherMain == "Clouds") m = MOOD_NORMAL;
else if (temperature > 25) m = MOOD_EXCITED;
else if (temperature < 5) m = MOOD_SLEEPY;
currentMood = m;
}
void handleTouch() {
<<<<<<< HEAD
  bool currentPinState = digitalRead(TOUCH_PIN);
  unsigned long now = millis();
  if (currentPinState && !lastPinState) {
    pressStartTime = now;
    isLongPressHandled = false;
  } else if (currentPinState && lastPinState) {
    if ((now - pressStartTime > LONG_PRESS_TIME) && !isLongPressHandled) {
      lastPageSwitch = now;
      if (currentPage == 0) {
        currentMood++;
        if (currentMood > MOOD_CONFUSED) currentMood = 0;
        lastSaccade = 0;

        if (currentMood == MOOD_HAPPY || currentMood == MOOD_LOVE || currentMood == MOOD_EXCITED) {
          playHappySound();
        } else if (currentMood == MOOD_SAD || currentMood == MOOD_SLEEPY) {
          playSadSound();
        } else if (currentMood == MOOD_ANGRY || currentMood == MOOD_DEVIL) {
          playAngrySound();
        } else if (currentMood == MOOD_SURPRISED || currentMood == MOOD_CONFUSED) {
          playSurprisedSound();
        } else {
          playTapSound();
        }
      } else if (currentPage == 1) {
        currentPage = 3;
        playTapSound();
      } else if (currentPage == 2) {
        currentPage = 4;
        playTapSound();
      } else if (currentPage == 5 || currentPage == 6) {
        startRpsGame();
      } else if (currentPage == 7) {
        currentPage = 0;
        playTapSound();
      }
      isLongPressHandled = true;
    }
  } else if (!currentPinState && lastPinState) {
    if ((now - pressStartTime < LONG_PRESS_TIME) && !isLongPressHandled) {
      tapCounter++;
      lastTapTime = now;
    }
  }
  lastPinState = currentPinState;
  if (tapCounter > 0) {
    if (now - lastTapTime > DOUBLE_TAP_DELAY) {
      lastPageSwitch = now;
      if (tapCounter == 2) {
        highBrightness = !highBrightness;
        display.ssd1306_command(0x81); display.ssd1306_command(highBrightness ? 255 : 1);
        display.display();
        
        tone(BUZZER_PIN, 1200, 40); delay(60);
        tone(BUZZER_PIN, 1200, 40); delay(45);
        noTone(BUZZER_PIN);
      } else if (tapCounter == 1) {
        if (currentPage == 7) {
          startRpsGame();
        } else {
          playTapSound();
          if (currentPage == 3) currentPage = 1;
          else if (currentPage == 4) currentPage = 2;
          else if (currentPage == 0) currentPage = 6;
          else if (currentPage == 6) currentPage = 1;
          else if (currentPage == 1) currentPage = 2;
          else if (currentPage == 2) currentPage = 5;
          else currentPage = 0;
        }
      }
      tapCounter = 0;
    }
  }
}

void getWeatherAndForecast() {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  String host = "http://openweathermap.org";
  String url = host + "weather?q=" + city + "," + countryCode + "&appid=" + apiKey + "&units=metric";
  http.begin(url);
  if (http.GET() == 200) {
    String payload = http.getString();
    JSONVar myObject = JSON.parse(payload);
    if (JSON.typeof(myObject) != "undefined") {
      temperature = double(myObject["main"]["temp"]);
      feelsLike = double(myObject["main"]["feels_like"]);
      humidity = int(myObject["main"]["humidity"]);
      weatherMain = (const char*)myObject["weather"][0]["main"];
      weatherDesc = (const char*)myObject["weather"][0]["description"];
      weatherDesc[0] = toupper(weatherDesc[0]);
      updateMoodBasedOnWeather();
    }
  }
  http.end();

  url = host + "forecast?q=" + city + "," + countryCode + "&appid=" + apiKey + "&units=metric";
  http.begin(url);
  if (http.GET() == 200) {
    String payload = http.getString();
    JSONVar fo = JSON.parse(payload);
    if (JSON.typeof(fo) != "undefined") {
      struct tm t;
      getLocalTime(&t);
      int today = t.tm_wday;
      const char* days[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
      int indices[3] = { 7, 15, 23 };
      for (int i = 0; i < 3; i++) {
        int idx = indices[i];
        fcast[i].temp = (int)double(fo["list"][idx]["main"]["temp"]);
        fcast[i].iconType = (const char*)fo["list"][idx]["weather"][0]["main"];
        int nextDayIndex = (today + i + 1) % 7;
        fcast[i].dayName = days[nextDayIndex];
      }
    }
  }
  http.end();
=======
bool currentPinState = digitalRead(TOUCH_PIN);
unsigned long now = millis();
if (currentPinState && !lastPinState) {
pressStartTime = now;
isLongPressHandled = false;
} else if (currentPinState && lastPinState) {
if ((now - pressStartTime > LONG_PRESS_TIME) && !isLongPressHandled) {
lastPageSwitch = now;
if (currentPage == 0) {
currentMood++;
if (currentMood > MOOD_CONFUSED) currentMood = 0;
lastSaccade = 0;
if (currentMood == MOOD_HAPPY || currentMood == MOOD_LOVE || currentMood == MOOD_EXCITED) {
playHappySound();
} else if (currentMood == MOOD_SAD || currentMood == MOOD_SLEEPY) {
playSadSound();
} else if (currentMood == MOOD_ANGRY || currentMood == MOOD_DEVIL) {
playAngrySound();
} else if (currentMood == MOOD_SURPRISED || currentMood == MOOD_CONFUSED) {
playSurprisedSound();
} else {
playTapSound();
}
} else if (currentPage == 1) {
currentPage = 3;
playTapSound();
} else if (currentPage == 2) {
currentPage = 4;
playTapSound();
} else if (currentPage == 5 || currentPage == 6) {
startRpsGame();
} else if (currentPage == 7) {
currentPage = 0;
playTapSound();
}
isLongPressHandled = true;
}
} else if (!currentPinState && lastPinState) {
if ((now - pressStartTime < LONG_PRESS_TIME) && !isLongPressHandled) {
tapCounter++;
lastTapTime = now;
}
}
lastPinState = currentPinState;
if (tapCounter > 0) {
if (now - lastTapTime > DOUBLE_TAP_DELAY) {
lastPageSwitch = now;
if (tapCounter == 2) {
highBrightness = !highBrightness;
display.ssd1306_command(0x81); display.ssd1306_command(highBrightness ? 255 : 1);
display.display();
tone(BUZZER_PIN, 1200, 40); delay(60);
tone(BUZZER_PIN, 1200, 40); delay(45);
noTone(BUZZER_PIN);
} else if (tapCounter == 1) {
if (currentPage == 7) {
startRpsGame();
} else {
playTapSound();
if (currentPage == 3) currentPage = 1;
else if (currentPage == 4) currentPage = 2;
else if (currentPage == 0) currentPage = 6;
else if (currentPage == 6) currentPage = 1;
else if (currentPage == 1) currentPage = 2;
else if (currentPage == 2) currentPage = 5;
else currentPage = 0;
}
}
tapCounter = 0;
}
}
}
void getWeatherAndForecast() {
if (WiFi.status() != WL_CONNECTED) return;
HTTPClient http;
String url = "openweathermap.org" + city + "," + countryCode + "&appid=" + apiKey + "&units=metric";
http.begin(url);
if (http.GET() == 200) {
String payload = http.getString();
JSONVar myObject = JSON.parse(payload);
if (JSON.typeof(myObject) != "undefined") {
temperature = double(myObject["main"]["temp"]);
feelsLike = double(myObject["main"]["feels_like"]);
humidity = int(myObject["main"]["humidity"]);
weatherMain = (const char*)myObject["weather"][0]["main"];
weatherDesc = (const char*)myObject["weather"][0]["description"];
weatherDesc[0] = toupper(weatherDesc[0]);
updateMoodBasedOnWeather();
}
}
http.end();
url = "openweathermap.org" + city + "," + countryCode + "&appid=" + apiKey + "&units=metric";
http.begin(url);
if (http.GET() == 200) {
String payload = http.getString();
JSONVar fo = JSON.parse(payload);
if (JSON.typeof(fo) != "undefined") {
struct tm t;
getLocalTime(&t);
int today = t.tm_wday;
const char* days[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
int indices[3] = { 7, 15, 23 };
for (int i = 0; i < 3; i++) {
int idx = indices[i];
fcast[i].temp = (int)double(fo["list"][idx]["main"]["temp"]);
fcast[i].iconType = (const char*)fo["list"][idx]["weather"][0]["main"];
int nextDayIndex = (today + i + 1) % 7;
fcast[i].dayName = days[nextDayIndex];
}
}
}
http.end();
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229
}
// ==================================================
// 4. DRAWING & ANIMATION
// ==================================================
void drawEyelidMask(float x, float y, float w, float h, int mood, bool isLeft) {
<<<<<<< HEAD
  int ix = (int)x;
  int iy = (int)y;
  int iw = (int)w;
  int ih = (int)h;
  display.setTextColor(SSD1306_BLACK);

  if (mood == MOOD_ANGRY) {
    if (isLeft)
      for (int i = 0; i < 16; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
    else
      for (int i = 0; i < 16; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
  }
  else if (mood == MOOD_SAD) {
    if (isLeft)
      for (int i = 0; i < 16; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
    else
      for (int i = 0; i < 16; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
  }
  else if (mood == MOOD_HAPPY || mood == MOOD_LOVE || mood == MOOD_EXCITED) {
    display.fillRect(ix, iy + ih - 12, iw, 14, SSD1306_BLACK);
    display.fillCircle(ix + iw / 2, iy + ih + 6, iw / 1.3, SSD1306_BLACK);
  }
  else if (mood == MOOD_SLEEPY) {
    display.fillRect(ix, iy, iw, ih / 2 + 2, SSD1306_BLACK);
  }
  else if (mood == MOOD_SUSPICIOUS) {
    if (isLeft) display.fillRect(ix, iy, iw, ih / 2 - 2, SSD1306_BLACK);
    else display.fillRect(ix, iy + ih - 8, iw, 8, SSD1306_BLACK);
  }
  else if (mood == MOOD_DEVIL) {
    if (isLeft)
      for (int i = 0; i < 14; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
    else
      for (int i = 0; i < 14; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
    display.fillRect(ix, iy + ih - 8, iw, 10, SSD1306_BLACK);
  }
}

void drawUltraProEye(Eye& e, bool isLeft) {
  int ix = (int)e.x;
  int iy = (int)e.y;
  int iw = (int)e.w;
  int ih = (int)e.h;

  int r = 8;
  if (iw < 20) r = 3;
  display.fillRoundRect(ix, iy, iw, ih, r, SSD1306_WHITE);

  int cx = ix + iw / 2;
  int cy = iy + ih / 2;

  int pw = iw / 2.2;
  int ph = ih / 2.2;

  int px = cx + (int)e.pupilX - (pw / 2);
  int py = cy + (int)e.pupilY - (ph / 2);

  if (px < ix) px = ix;
  if (px + pw > ix + iw) px = ix + iw - pw;
  if (py < iy) py = iy;
  if (py + ph > iy + ih) py = iy + ih - ph;

  display.fillRoundRect(px, py, pw, ph, r / 2, SSD1306_BLACK);

  if (iw > 15 && ih > 15) {
    display.fillCircle(px + pw - 4, py + 4, 2, SSD1306_WHITE);
  }

  drawEyelidMask(e.x, e.y, e.w, e.h, currentMood, isLeft);
=======
int ix = (int)x;
int iy = (int)y;
int iw = (int)w;
int ih = (int)h;
display.setTextColor(SSD1306_BLACK);
if (mood == MOOD_ANGRY) {
if (isLeft)
for (int i = 0; i < 16; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
else
for (int i = 0; i < 16; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
}
else if (mood == MOOD_SAD) {
if (isLeft)
for (int i = 0; i < 16; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
else
for (int i = 0; i < 16; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
}
else if (mood == MOOD_HAPPY || mood == MOOD_LOVE || mood == MOOD_EXCITED) {
display.fillRect(ix, iy + ih - 12, iw, 14, SSD1306_BLACK);
display.fillCircle(ix + iw / 2, iy + ih + 6, iw / 1.3, SSD1306_BLACK);
}
else if (mood == MOOD_SLEEPY) {
display.fillRect(ix, iy, iw, ih / 2 + 2, SSD1306_BLACK);
}
else if (mood == MOOD_SUSPICIOUS) {
if (isLeft) display.fillRect(ix, iy, iw, ih / 2 - 2, SSD1306_BLACK);
else display.fillRect(ix, iy + ih - 8, iw, 8, SSD1306_BLACK);
}
else if (mood == MOOD_DEVIL) {
if (isLeft)
for (int i = 0; i < 14; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
else
for (int i = 0; i < 14; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
display.fillRect(ix, iy + ih - 8, iw, 10, SSD1306_BLACK);
}
}
void drawUltraProEye(Eye& e, bool isLeft) {
int ix = (int)e.x;
int iy = (int)e.y;
int iw = (int)e.w;
int ih = (int)e.h;
int r = 8;
if (iw < 20) r = 3;
display.fillRoundRect(ix, iy, iw, ih, r, SSD1306_WHITE);
int cx = ix + iw / 2;
int cy = iy + ih / 2;
int pw = iw / 2.2;
int ph = ih / 2.2;
int px = cx + (int)e.pupilX - (pw / 2);
int py = cy + (int)e.pupilY - (ph / 2);
if (px < ix) px = ix;
if (px + pw > ix + iw) px = ix + iw - pw;
if (py < iy) py = iy;
if (py + ph > iy + ih) py = iy + ih - ph;
display.fillRoundRect(px, py, pw, ph, r / 2, SSD1306_BLACK);
if (iw > 15 && ih > 15) {
display.fillCircle(px + pw - 4, py + 4, 2, SSD1306_WHITE);
}
drawEyelidMask(e.x, e.y, e.w, e.h, currentMood, isLeft);
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229
}
void updatePhysicsAndMood() {
<<<<<<< HEAD
  unsigned long now = millis();
  breathVal = sin(now / 800.0) * 1.5;

  if (now > leftEye.nextBlinkTime) {
    leftEye.blinking = true;
    leftEye.lastBlink = now;
    rightEye.blinking = true;
    leftEye.nextBlinkTime = now + random(2000, 6000);
  }
  if (leftEye.blinking) {
    leftEye.targetH = 2;
    rightEye.targetH = 2;
    if (now - leftEye.lastBlink > 120) {
      leftEye.blinking = false;
      rightEye.blinking = false;
    }
  }

  if (!leftEye.blinking && now - lastSaccade > saccadeInterval) {
    lastSaccade = now;
    saccadeInterval = random(500, 3000);

    int dir = random(0, 10);
    float lx = 0, ly = 0;

    if (dir < 4) { lx = 0; ly = 0; }
    else if (dir == 4) { lx = -6; ly = -4; }
    else if (dir == 5) { lx = 6; ly = -4; }
    else if (dir == 6) { lx = -6; ly = 4; }
    else if (dir == 7) { lx = 6; ly = 4; }
    else if (dir == 8) { lx = 8; ly = 0; }
    else if (dir == 9) { lx = -8; ly = 0; }

    leftEye.targetPupilX = lx;
    leftEye.targetPupilY = ly;
    rightEye.targetPupilX = lx;
    rightEye.targetPupilY = ly;

    leftEye.targetX = 18 + (lx * 0.3);
    leftEye.targetY = 14 + (ly * 0.3);
    rightEye.targetX = 74 + (lx * 0.3);
    rightEye.targetY = 14 + (ly * 0.3);
  }

  if (!leftEye.blinking) {
    float baseW = 36;
    float baseH = 36 + breathVal;

    switch (currentMood) {
      case MOOD_NORMAL:
        leftEye.targetW = baseW; leftEye.targetH = baseH;
        rightEye.targetW = baseW; rightEye.targetH = baseH;
        break;
      case MOOD_HAPPY:
      case MOOD_LOVE:
      case MOOD_EXCITED:
        leftEye.targetW = 40; leftEye.targetH = 32;
        rightEye.targetW = 40; rightEye.targetH = 32;
        break;
      case MOOD_SURPRISED:
        leftEye.targetW = 30; leftEye.targetH = 45;
        rightEye.targetW = 30; rightEye.targetH = 45;
        leftEye.targetPupilX += random(-1, 2);
        break;
      case MOOD_SLEEPY:
        leftEye.targetW = 38; leftEye.targetH = 30;
        rightEye.targetW = 38; rightEye.targetH = 30;
        break;
      case MOOD_ANGRY:
        leftEye.targetW = 34; leftEye.targetH = 32;
        rightEye.targetW = 34; rightEye.targetH = 32;
        break;
      case MOOD_SAD:
        leftEye.targetW = 34; leftEye.targetH = 40;
        rightEye.targetW = 34; rightEye.targetH = 40;
        break;
      case MOOD_SUSPICIOUS:
        leftEye.targetW = 36; leftEye.targetH = 20;
        rightEye.targetW = 36; rightEye.targetH = 42;
        break;
      case MOOD_DEVIL:
        leftEye.targetW = 36; leftEye.targetH = 34;
        rightEye.targetW = 36; rightEye.targetH = 34;
        break;
      case MOOD_CONFUSED:
        leftEye.targetW = 42; leftEye.targetH = 42;
        rightEye.targetW = 24; rightEye.targetH = 24;
        break;
    }
  }

  leftEye.update();
  rightEye.update();
}
void drawEmoPage() {
  updatePhysicsAndMood();

  if (currentMood == MOOD_LOVE) {
    display.drawBitmap(56, 0, bmp_heart, 16, 16, SSD1306_WHITE);
  } else if (currentMood == MOOD_SLEEPY) {
    display.drawBitmap(110, 0, bmp_zzz, 16, 16, SSD1306_WHITE);
  } else if (currentMood == MOOD_ANGRY) {
    display.drawBitmap(56, 0, bmp_anger, 16, 16, SSD1306_WHITE);
  } else if (currentMood == MOOD_CONFUSED) {
    display.drawBitmap(56, 0, bmp_question, 16, 16, SSD1306_WHITE);
  } else if (currentMood == MOOD_EXCITED) {
    display.drawBitmap(56, 0, bmp_star, 16, 16, SSD1306_WHITE);
  } else if (currentMood == MOOD_HAPPY) {
    display.drawBitmap(110, 0, bmp_note, 16, 16, SSD1306_WHITE);
  } else if (currentMood == MOOD_DEVIL) {
    display.drawBitmap(56, 0, bmp_horns, 16, 16, SSD1306_WHITE);
  }

  drawUltraProEye(leftEye, true);
  drawUltraProEye(rightEye, false);
=======
unsigned long now = millis();
breathVal = sin(now / 800.0) * 1.5;
if (now > leftEye.nextBlinkTime) {
leftEye.blinking = true;
leftEye.lastBlink = now;
rightEye.blinking = true;
leftEye.nextBlinkTime = now + random(2000, 6000);
}
if (leftEye.blinking) {
leftEye.targetH = 2;
rightEye.targetH = 2;
if (now - leftEye.lastBlink > 120) {
leftEye.blinking = false;
rightEye.blinking = false;
}
}
if (!leftEye.blinking && now - lastSaccade > saccadeInterval) {
lastSaccade = now;
saccadeInterval = random(500, 3000);
int dir = random(0, 10);
float lx = 0, ly = 0;
if (dir < 4) { lx = 0; ly = 0; }
else if (dir == 4) { lx = -6; ly = -4; }
else if (dir == 5) { lx = 6; ly = -4; }
else if (dir == 6) { lx = -6; ly = 4; }
else if (dir == 7) { lx = 6; ly = 4; }
else if (dir == 8) { lx = 8; ly = 0; }
else if (dir == 9) { lx = -8; ly = 0; }
leftEye.targetPupilX = lx;
leftEye.targetPupilY = ly;
rightEye.targetPupilX = lx;
rightEye.targetPupilY = ly;
leftEye.targetX = 18 + (lx * 0.3);
leftEye.targetY = 14 + (ly * 0.3);
rightEye.targetX = 74 + (lx * 0.3);
rightEye.targetY = 14 + (ly * 0.3);
}
if (!leftEye.blinking) {
float baseW = 36;
float baseH = 36 + breathVal;
switch (currentMood) {
case MOOD_NORMAL:
leftEye.targetW = baseW; leftEye.targetH = baseH;
rightEye.targetW = baseW; rightEye.targetH = baseH;
break;
case MOOD_HAPPY:
case MOOD_LOVE:
case MOOD_EXCITED:
leftEye.targetW = 40; leftEye.targetH = 32;
rightEye.targetW = 40; rightEye.targetH = 32;
break;
case MOOD_SURPRISED:
leftEye.targetW = 30; leftEye.targetH = 45;
rightEye.targetW = 30; rightEye.targetH = 45;
leftEye.targetPupilX += random(-1, 2);
break;
case MOOD_SLEEPY:
leftEye.targetW = 38; leftEye.targetH = 30;
rightEye.targetW = 38; rightEye.targetH = 30;
break;
case MOOD_ANGRY:
leftEye.targetW = 34; leftEye.targetH = 32;
rightEye.targetW = 34; rightEye.targetH = 32;
break;
case MOOD_SAD:
leftEye.targetW = 34; leftEye.targetH = 40;
rightEye.targetW = 34; rightEye.targetH = 40;
break;
case MOOD_SUSPICIOUS:
leftEye.targetW = 36; leftEye.targetH = 20;
rightEye.targetW = 36; rightEye.targetH = 42;
break;
case MOOD_DEVIL:
leftEye.targetW = 36; leftEye.targetH = 34;
rightEye.targetW = 36; rightEye.targetH = 34;
break;
case MOOD_CONFUSED:
leftEye.targetW = 42; leftEye.targetH = 42;
rightEye.targetW = 24; rightEye.targetH = 24;
break;
}
}
leftEye.update();
rightEye.update();
}
void drawEmoPage() {
updatePhysicsAndMood();
if (currentMood == MOOD_LOVE) {
display.drawBitmap(56, 0, bmp_heart, 16, 16, SSD1306_WHITE);
} else if (currentMood == MOOD_SLEEPY) {
display.drawBitmap(110, 0, bmp_zzz, 16, 16, SSD1306_WHITE);
} else if (currentMood == MOOD_ANGRY) {
display.drawBitmap(56, 0, bmp_anger, 16, 16, SSD1306_WHITE);
} else if (currentMood == MOOD_CONFUSED) {
display.drawBitmap(56, 0, bmp_question, 16, 16, SSD1306_WHITE);
} else if (currentMood == MOOD_EXCITED) {
display.drawBitmap(56, 0, bmp_star, 16, 16, SSD1306_WHITE);
} else if (currentMood == MOOD_HAPPY) {
display.drawBitmap(110, 0, bmp_note, 16, 16, SSD1306_WHITE);
} else if (currentMood == MOOD_DEVIL) {
display.drawBitmap(56, 0, bmp_horns, 16, 16, SSD1306_WHITE);
}
drawUltraProEye(leftEye, true);
drawUltraProEye(rightEye, false);
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229
}
// --- STANDARD PAGES ---
void drawForecastPage() {
display.fillRect(0, 0, 128, 16, SSD1306_WHITE);
display.setFont(NULL);
display.setTextColor(SSD1306_BLACK);
display.setCursor(20, 4);
display.print("3-DAY FORECAST");
display.setTextColor(SSD1306_WHITE);
display.drawLine(42, 16, 42, 64, SSD1306_WHITE);
display.drawLine(85, 16, 85, 64, SSD1306_WHITE);
for (int i = 0; i < 3; i++) {
int xStart = i * 43;
int centerX = xStart + 21;
display.setFont(NULL);
String d = fcast[i].dayName;
if (d == "") d = "Wait";
display.setCursor(centerX - (d.length() * 3), 20);
display.print(d);
display.drawBitmap(centerX - 8, 28, getMiniIcon(fcast[i].iconType), 16, 16, SSD1306_WHITE);
display.setFont(&FreeSansBold9pt7b);
int16_t x1, y1;
uint16_t w, h;
display.getTextBounds(String(fcast[i].temp).c_str(), 0, 0, &x1, &y1, &w, &h);
display.setCursor(centerX - (w / 2) - 2, 60);
display.print(fcast[i].temp);
display.fillCircle(centerX + (w / 2) + 1, 52, 2, SSD1306_WHITE);
}
}

void drawClock() {
struct tm t;
if (!getLocalTime(&t)) {
display.setFont(NULL);
display.setCursor(30, 30);
display.print("Syncing...");
return;
}
String ampm = (t.tm_hour >= 12) ? "PM" : "AM";
int h12 = t.tm_hour % 12;
if (h12 == 0) h12 = 12;
display.setTextColor(SSD1306_WHITE);
display.setFont(NULL);
display.setTextSize(1);
display.setCursor(114, 0);
display.print(ampm);
display.setFont(&FreeSansBold18pt7b);
char timeStr[6];
sprintf(timeStr, "%02d:%02d", h12, t.tm_min);
int16_t x1, y1;
uint16_t w, h;
display.getTextBounds(timeStr, 0, 0, &x1, &y1, &w, &h);
display.setCursor((SCREEN_WIDTH - w) / 2, 42);
display.print(timeStr);
display.setFont(&FreeSans9pt7b);
char dateStr[20];
strftime(dateStr, 20, "%a, %b %d", &t);
display.getTextBounds(dateStr, 0, 0, &x1, &y1, &w, &h);
display.setCursor((SCREEN_WIDTH - w) / 2, 62);
display.print(dateStr);
}

#define NUM_FLAKES 25
float flakeX[NUM_FLAKES];
float flakeY[NUM_FLAKES];
float flakeSpeed[NUM_FLAKES];
bool flakesInit = false;
void drawScreensaverPage() {
<<<<<<< HEAD
  if (!flakesInit) {
    for (int i = 0; i < NUM_FLAKES; i++) {
      flakeX[i] = random(0, 128);
      flakeY[i] = random(0, 64);
      flakeSpeed[i] = random(5, 18) / 10.0;
    }
    flakesInit = true;
  }

  for (int i = 0; i < NUM_FLAKES; i++) {
    flakeY[i] += flakeSpeed[i];
    flakeX[i] += sin(flakeY[i] / 10.0) * 0.3;
    
    if (flakeY[i] > 64) {
      flakeY[i] = 0;
      flakeX[i] = random(0, 128);
    }
    
    if (flakeSpeed[i] > 1.3) {
      display.fillCircle((int)flakeX[i], (int)flakeY[i], 1, SSD1306_WHITE);
    } else {
      display.drawPixel((int)flakeX[i], (int)flakeY[i], SSD1306_WHITE);
    }
  }

  struct tm t;
  if (getLocalTime(&t)) {
    char timeStr[6];
    sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
    
    display.fillRoundRect(34, 20, 60, 24, 4, SSD1306_BLACK);
    display.drawRoundRect(34, 20, 60, 24, 4, SSD1306_WHITE);
    
    display.setFont(&FreeSansBold9pt7b);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(41, 38);
    display.print(timeStr);
  }
=======
if (!flakesInit) {
for (int i = 0; i < NUM_FLAKES; i++) {
flakeX[i] = random(0, 128);
flakeY[i] = random(0, 64);
flakeSpeed[i] = random(5, 18) / 10.0;
}
flakesInit = true;
}
for (int i = 0; i < NUM_FLAKES; i++) {
flakeY[i] += flakeSpeed[i];
flakeX[i] += sin(flakeY[i] / 10.0) * 0.3;
if (flakeY[i] > 64) {
flakeY[i] = 0;
flakeX[i] = random(0, 128);
}
if (flakeSpeed[i] > 1.3) {
display.fillCircle((int)flakeX[i], (int)flakeY[i], 1, SSD1306_WHITE);
} else {
display.drawPixel((int)flakeX[i], (int)flakeY[i], SSD1306_WHITE);
}
}
struct tm t;
if (getLocalTime(&t)) {
char timeStr[6];
sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
display.fillRoundRect(34, 20, 60, 24, 4, SSD1306_BLACK);
display.drawRoundRect(34, 20, 60, 24, 4, SSD1306_WHITE);
display.setFont(&FreeSansBold9pt7b);
display.setTextColor(SSD1306_WHITE);
display.setCursor(41, 38);
display.print(timeStr);
}
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229
}
void drawWeatherCard() {
if (WiFi.status() != WL_CONNECTED) {
display.setFont(NULL);
display.setCursor(0, 0);
display.print("No WiFi");
return;
}
display.drawBitmap(96, 0, getBigIcon(weatherMain), 32, 32, SSD1306_WHITE);
display.setFont(&FreeSansBold9pt7b);
String c = city;
c.toUpperCase();
display.setCursor(0, 14);
if (c.length() > 9) c = c.substring(0, 8) + ".";
display.print(c);
display.setFont(&FreeSansBold18pt7b);
int tempInt = (int)temperature;
display.setCursor(0, 48);
display.print(tempInt);
int16_t x1, y1;
uint16_t w, h;
display.getTextBounds(String(tempInt).c_str(), 0, 48, &x1, &y1, &w, &h);
display.fillCircle(x1 + w + 5, 26, 4, SSD1306_WHITE);
display.setFont(NULL);
display.drawBitmap(88, 32, bmp_tiny_drop, 8, 8, SSD1306_WHITE);
display.setCursor(100, 32);
display.print(humidity);
display.print("%");
display.setCursor(88, 45);
display.print("~");
display.print((int)feelsLike);
display.drawLine(0, 52, 128, 52, SSD1306_WHITE);
display.setCursor(0, 55);
display.print(weatherDesc);
}
void drawWorldClock() {
time_t now;
time(&now);
time_t indiaEpoch = now + (5 * 3600) + (30 * 60);
time_t sydneyEpoch = now + (11 * 3600);
struct tm* indiatm = gmtime(&indiaEpoch);
int i_h = indiatm->tm_hour;
int i_m = indiatm->tm_min;
struct tm* sydneytm = gmtime(&sydneyEpoch);
int s_h = sydneytm->tm_hour;
int s_m = sydneytm->tm_min;
display.fillRect(0, 0, 128, 16, SSD1306_WHITE);
display.setFont(NULL);
display.setTextColor(SSD1306_BLACK);
display.setCursor(32, 4);
display.print("WORLD CLOCK");
display.setTextColor(SSD1306_WHITE);
display.drawLine(64, 18, 64, 54, SSD1306_WHITE);
display.setFont(NULL);
display.setCursor(16, 22);
display.print("INDIA");
display.setFont(&FreeSansBold9pt7b);
char iStr[10];
sprintf(iStr, "%02d:%02d", i_h, i_m);
display.setCursor(5, 46);
display.print(iStr);
display.setFont(NULL);
display.setCursor(78, 22);
display.print("SYDNEY");
display.setFont(&FreeSansBold9pt7b);
char sStr[10];
sprintf(sStr, "%02d:%02d", s_h, s_m);
display.setCursor(69, 46);
display.print(sStr);
display.setFont(NULL);
display.setCursor(35, 56);
display.print("Tap to Exit");
}
// ==================================================
// 5. BOOT & MAIN
// ==================================================
void playBootAnimation() {
<<<<<<< HEAD
  display.setTextColor(SSD1306_WHITE);
  int cx = 64;
  int cy = 32;
  for (int r = 0; r < 80; r += 4) {
    display.clearDisplay();
    display.fillCircle(cx, cy, r, SSD1306_WHITE);
    display.display();
    delay(10);
  }
  for (int r = 0; r < 80; r += 4) {
    display.clearDisplay();
    display.fillCircle(cx, cy, 80, SSD1306_WHITE);
    display.fillCircle(cx, cy, r, SSD1306_BLACK);
    display.display();
    delay(10);
  }

  display.setFont(&FreeSansBold9pt7b);
  String bootText = "DESKBUDDY";

  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(bootText, 0, 0, &x1, &y1, &w, &h);

  display.clearDisplay();
  display.setCursor((SCREEN_WIDTH - w) / 2, 36);
  display.print(bootText);
  display.display();
  delay(1500);
=======
display.setTextColor(SSD1306_WHITE);
int cx = 64;
int cy = 32;
for (int r = 0; r < 80; r += 4) {
display.clearDisplay();
display.fillCircle(cx, cy, r, SSD1306_WHITE);
display.display();
delay(10);
}
for (int r = 0; r < 80; r += 4) {
display.clearDisplay();
display.fillCircle(cx, cy, 80, SSD1306_WHITE);
display.fillCircle(cx, cy, r, SSD1306_BLACK);
display.display();
delay(10);
}
display.setFont(&FreeSansBold9pt7b);
String bootText = "DESKBUDDY";
int16_t x1, y1;
uint16_t w, h;
display.getTextBounds(bootText, 0, 0, &x1, &y1, &w, &h);
display.clearDisplay();
display.setCursor((SCREEN_WIDTH - w) / 2, 36);
display.print(bootText);
display.display();
delay(1500);
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229
}
void fetchAiThought() {
<<<<<<< HEAD
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  String url = String("https://") + "text." + "pollinations.ai/";
  url += "%D0%9D%D0%B0%D0%BF%D0%B8%D1%88%D0%B8%201%20%D0%BA%D0%BE%D1%80%D0%BE%D1%82%D0%BA%D1%83%D1%8E%20%D1%88%D1%83%D1%82%D0%BA%D1%83%20%D1%80%D0%BE%D0%B1%D0%BE%D1%82%D0%B0%20%D0%BD%D0%B0%20%D1%80%D1%83%D1%81%D1%81%D0%BA%D0%BE%D0%BC%20%D0%B4%D0%BE%2060%20%D1%81%D0%B8%D0%BC%D0%B2%D0%BE%D0%BB%D0%BE%D0%B2?seed=" + String(random(1, 99999));

  if (http.begin(client, url)) {
    int httpCode = http.GET();
    if (httpCode == 200) {
      String text = http.getString();
      text.trim();
      text.replace("\n", " ");
      text.replace("\(\r\)", "");
      if (text.length() > 0 && text.length() < 170) {
        aiThought = text;
        currentMood = MOOD_EXCITED;
        playHappySound();
      }
    }
    http.end();
  }
=======
if (WiFi.status() != WL_CONNECTED) return;
WiFiClientSecure client;
client.setInsecure();
HTTPClient http;
String url = String("https://") + "text." + "pollinations.ai/";
url += "%D0%9D%D0%B0%D0%BF%D0%B8%D1%88%D0%B8%201%20%D0%BA%D0%BE%D1%80%D0%BE%D1%82%D0%BA%D1%83%D1%8E%20%D1%88%D1%83%D1%82%D0%BA%D1%83%20%D1%80%D0%BE%D0%B1%D0%BE%D1%82%D0%B0%20%D0%BD%D0%B0%20%D1%80%D1%83%D1%81%D1%81%D0%BA%D0%BE%D0%BC%20%D0%B4%D0%BE%2060%20%D1%81%D0%B8%D0%BC%D0%B2%D0%BE%D0%BB%D0%BE%D0%B2?seed=" + String(random(1, 99999));
if (http.begin(client, url)) {
int httpCode = http.GET();
if (httpCode == 200) {
String text = http.getString();
text.trim();
text.replace("\n", " ");
text.replace("\r", "");
if (text.length() > 0 && text.length() < 170) {
aiThought = text;
currentMood = MOOD_EXCITED;
playHappySound();
}
}
http.end();
}
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229
}
void startRpsGame() {
currentPage = 7;
rpsSpinning = true;
rpsSpinStart = millis();
rpsChoice = random(0, 3);
}
void drawRpsPage() {
<<<<<<< HEAD
  display.cp437(true);
  unsigned long now = millis();

  display.fillRect(0, 0, 128, 14, SSD1306_WHITE);
  display.setFont(NULL);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(16, 3);
  display.print(utf8rus("КАМЕНЬ-НОЖНИЦЫ"));
  display.setTextColor(SSD1306_WHITE);

  int displayItem = rpsChoice;

  if (rpsSpinning) {
    unsigned long elapsed = now - rpsSpinStart;
    if (elapsed < 1200) {
      displayItem = (elapsed / 120) % 3;
      static int lastTick = -1;
      if (displayItem != lastTick) {
        lastTick = displayItem;
        tone(BUZZER_PIN, 600 + (displayItem * 200), 25);
      }
    } else {
      rpsSpinning = false;
      playHappySound();
    }
  }

  const unsigned char* bmp = bmp_rock;
  String label = "КАМЕНЬ";
  if (displayItem == 1) { bmp = bmp_scissors; label = "НОЖНИЦЫ"; }
  else if (displayItem == 2) { bmp = bmp_paper; label = "БУМАГА"; }

  display.drawBitmap(52, 18, bmp, 24, 24, SSD1306_WHITE);

  display.setCursor(40, 46);
  display.print(utf8rus(rpsSpinning ? "Думаю..." : label));

  display.setCursor(4, 56);
  display.print(utf8rus("Тап: ещё | Удерж: выход"));
=======
display.cp437(true);
unsigned long now = millis();
display.fillRect(0, 0, 128, 14, SSD1306_WHITE);
display.setFont(NULL);
display.setTextColor(SSD1306_BLACK);
display.setCursor(16, 3);
display.print(utf8rus("КАМЕНЬ-НОЖНИЦЫ"));
display.setTextColor(SSD1306_WHITE);
int displayItem = rpsChoice;
if (rpsSpinning) {
unsigned long elapsed = now - rpsSpinStart;
if (elapsed < 1200) {
displayItem = (elapsed / 120) % 3;
static int lastTick = -1;
if (displayItem != lastTick) {
lastTick = displayItem;
tone(BUZZER_PIN, 600 + (displayItem * 200), 25);
}
} else {
rpsSpinning = false;
playHappySound();
}
}
const unsigned char* bmp = bmp_rock;
String label = "КАМЕНЬ";
if (displayItem == 1) { bmp = bmp_scissors; label = "НОЖНИЦЫ"; }
else if (displayItem == 2) { bmp = bmp_paper; label = "БУМАГА"; }
display.drawBitmap(52, 18, bmp, 24, 24, SSD1306_WHITE);
display.setCursor(40, 46);
display.print(utf8rus(rpsSpinning ? "Думаю..." : label));
display.setCursor(4, 56);
display.print(utf8rus("Тап: ещё | Удерж: выход"));
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229
}
void drawAiThoughtPage() {
<<<<<<< HEAD
  display.cp437(true);

  display.drawRoundRect(2, 2, 124, 52, 8, SSD1306_WHITE);
  display.fillCircle(24, 57, 3, SSD1306_WHITE);
  display.fillCircle(16, 61, 2, SSD1306_WHITE);

  display.setFont(NULL);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 6);
  display.print(utf8rus("МЫСЛИ РОБОТА:"));
  display.drawLine(8, 15, 118, 15, SSD1306_WHITE);

  // Аккуратный перенос по словам (до 18 символов на строку, макс. 3 строки)
  String rusText = utf8rus(aiThought);
  int line = 0;
  int startIdx = 0;
  int maxChars = 18;

  while (startIdx < rusText.length() && line < 3) {
    int endIdx = startIdx + maxChars;
    if (endIdx >= rusText.length()) {
      endIdx = rusText.length();
    } else {
      int spaceIdx = rusText.lastIndexOf(' ', endIdx);
      if (spaceIdx > startIdx) {
        endIdx = spaceIdx;
      }
    }
    String sub = rusText.substring(startIdx, endIdx);
    sub.trim();
    display.setCursor(8, 19 + line * 10);
    display.print(sub);
    startIdx = endIdx;
    while (startIdx < rusText.length() && rusText[startIdx] == ' ') startIdx++;
    line++;
  }
=======
display.cp437(true);
display.drawRoundRect(2, 2, 124, 52, 8, SSD1306_WHITE);
display.fillCircle(24, 57, 3, SSD1306_WHITE);
display.fillCircle(16, 61, 2, SSD1306_WHITE);
display.setFont(NULL);
display.setTextColor(SSD1306_WHITE);
display.setCursor(10, 6);
display.print(utf8rus("МЫСЛИ РОБОТА:"));
display.drawLine(8, 15, 118, 15, SSD1306_WHITE);
display.setCursor(8, 20);
display.print(utf8rus(aiThought));
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229
}
void setup() {
<<<<<<< HEAD
  Wire.begin(SDA_PIN, SCL_PIN);
  pinMode(TOUCH_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  playHappySound();
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.setTextColor(SSD1306_WHITE);

  loadConfig();

  if (wifiSsid.isEmpty()) {
    startConfigPortal();
    return;
  }

  leftEye.init(18, 14, 36, 36);
  rightEye.init(74, 14, 36, 36);

  playBootAnimation();

  display.clearDisplay();
  display.setFont(NULL);
  display.setCursor(40, 30);
  display.print("connecting");
  display.display();

  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - wifiStart < 15000)) {
    delay(200);
  }

  if (WiFi.status() != WL_CONNECTED) {
    startConfigPortal();
    return;
  }

  configTime(0, 0, ntpServer);
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  getWeatherAndForecast();
  fetchAiThought();
  lastAiUpdate = millis();
  lastWeatherUpdate = millis();
  lastPageSwitch = millis();
}

void loop() {
  if (inConfigMode) {
    configServer.handleClient();
    return;
  }
  unsigned long now = millis();
  handleTouch();
  
  // 1. ОЗВУЧКА КАЖДОГО ЧАСА (только днём с 08:00 до 22:00)
  struct tm t;
  if (getLocalTime(&t)) {
    if (t.tm_min == 0 && t.tm_sec == 0 && t.tm_hour != lastChimeHour) {
      lastChimeHour = t.tm_hour;
      if (t.tm_hour >= 8 && t.tm_hour <= 22) {
        tone(BUZZER_PIN, 1200, 50); delay(80);
        tone(BUZZER_PIN, 1600, 80); delay(90);
        noTone(BUZZER_PIN);
      }
    }
  }

  // 2. СЛУЧАЙНАЯ СМЕНА ЭМОЦИЙ В ПОКОЕ (каждые 90 секунд)
  if (now - lastRandomMood > 90000) {
    lastRandomMood = now;
    currentMood = random(0, 11);
    lastSaccade = 0;
    
    if (currentPage == 0) {
      if (currentMood == MOOD_HAPPY || currentMood == MOOD_LOVE || currentMood == MOOD_EXCITED) playHappySound();
      else if (currentMood == MOOD_CONFUSED || currentMood == MOOD_SURPRISED) playSurprisedSound();
      else playTapSound();
    }
  }

  // 3. ОБНОВЛЕНИЕ ПОГОДЫ (каждые 10 минут)
  if (now - lastWeatherUpdate > 600000) {
    getWeatherAndForecast();
    lastWeatherUpdate = now;
  }

  // 4. ОБНОВЛЕНИЕ МЫСЛИ ИИ (каждые 15 минут)
  if (now - lastAiUpdate > 900000) {
    fetchAiThought();
    lastAiUpdate = now;
  }

  // 5. АВТОМАТИЧЕСКАЯ СМЕНА СТРАНИЦ
  if ((currentPage <= 2 || currentPage == 5 || currentPage == 6) && now - lastPageSwitch > PAGE_INTERVAL) {
    if (currentPage == 0) currentPage = 6;
    else if (currentPage == 6) currentPage = 1;
    else if (currentPage == 1) currentPage = 2;
    else if (currentPage == 2) currentPage = 5;
    else currentPage = 0;

    lastPageSwitch = now;
    lastSaccade = 0;
  }

  display.clearDisplay();
  switch (currentPage) {
    case 0: drawEmoPage(); break;
    case 1: drawClock(); break;
    case 2: drawWeatherCard(); break;
    case 3: drawWorldClock(); break;
    case 4: drawForecastPage(); break;
    case 5: drawScreensaverPage(); break;
    case 6: drawAiThoughtPage(); break;
    case 7: drawRpsPage(); break;
  }
  display.display();
=======
Wire.begin(SDA_PIN, SCL_PIN);
pinMode(TOUCH_PIN, INPUT);
pinMode(BUZZER_PIN, OUTPUT);
playHappySound();
display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
display.setTextColor(SSD1306_WHITE);
loadConfig();
if (wifiSsid.isEmpty()) {
startConfigPortal();
return;
}
leftEye.init(18, 14, 36, 36);
rightEye.init(74, 14, 36, 36);
playBootAnimation();
display.clearDisplay();
display.setFont(NULL);
display.setCursor(40, 30);
display.print("connecting");
display.display();
WiFi.mode(WIFI_STA);
WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
unsigned long wifiStart = millis();
while (WiFi.status() != WL_CONNECTED && (millis() - wifiStart < 15000)) {
delay(200);
}
if (WiFi.status() != WL_CONNECTED) {
startConfigPortal();
return;
}
configTime(0, 0, ntpServer);
setenv("TZ", tzString.c_str(), 1);
tzset();
getWeatherAndForecast();
fetchAiThought();
lastAiUpdate = millis();
lastWeatherUpdate = millis();
lastPageSwitch = millis();
}
void loop() {
if (inConfigMode) {
configServer.handleClient();
return;
>>>>>>> 1abfc608a5fda965d0ab0d415f65fddfd774b229
}
unsigned long now = millis();
handleTouch();
// 1. ОЗВУЧКА КАЖДОГО ЧАСА (только днём с 08:00 до 22:00)
struct tm t;
if (getLocalTime(&t)) {
if (t.tm_min == 0 && t.tm_sec == 0 && t.tm_hour != lastChimeHour) {
lastChimeHour = t.tm_hour;
if (t.tm_hour >= 8 && t.tm_hour <= 22) {
tone(BUZZER_PIN, 1200, 50); delay(80);
tone(BUZZER_PIN, 1600, 80); delay(90);
noTone(BUZZER_PIN);
}
}
}
// 2. СЛУЧАЙНАЯ СМЕНА ЭМОЦИЙ В ПОКОЕ (каждые 90 секунд)
if (now - lastRandomMood > 90000) {
lastRandomMood = now;
currentMood = random(0, 11);
lastSaccade = 0;
if (currentPage == 0) {
if (currentMood == MOOD_HAPPY || currentMood == MOOD_LOVE || currentMood == MOOD_EXCITED) playHappySound();
else if (currentMood == MOOD_CONFUSED || currentMood == MOOD_SURPRISED) playSurprisedSound();
else playTapSound();
}
}
// 3. ОБНОВЛЕНИЕ ПОГОДЫ (каждые 10 минут)
if (now - lastWeatherUpdate > 600000) {
getWeatherAndForecast();
lastWeatherUpdate = now;
}
// 4. ОБНОВЛЕНИЕ МЫСЛИ ИИ (каждые 15 минут)
if (now - lastAiUpdate > 900000) {
fetchAiThought();
lastAiUpdate = now;
}
// 5. АВТОМАТИЧЕСКАЯ СМЕНА СТРАНИЦ
if ((currentPage <= 2 || currentPage == 5 || currentPage == 6) && now - lastPageSwitch > PAGE_INTERVAL) {
if (currentPage == 0) currentPage = 6;
else if (currentPage == 6) currentPage = 1;
else if (currentPage == 1) currentPage = 2;
else if (currentPage == 2) currentPage = 5;
else currentPage = 0;
lastPageSwitch = now;
lastSaccade = 0;
}
display.clearDisplay();
switch (currentPage) {
case 0: drawEmoPage(); break;
case 1: drawClock(); break;
case 2: drawWeatherCard(); break;
case 3: drawWorldClock(); break;
case 4: drawForecastPage(); break;
case 5: drawScreensaverPage(); break;
case 6: drawAiThoughtPage(); break;
case 7: drawRpsPage(); break;
}
display.display();
}

---
