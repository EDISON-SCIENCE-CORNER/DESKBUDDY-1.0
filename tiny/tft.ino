#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Arduino_JSON.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

#define SCREEN_WIDTH  240
#define SCREEN_HEIGHT 240   // Если у вас экран 240x320, замените на 320

#define TFT_CS    3
#define TFT_DC    2
#define TFT_RST   10
#define TFT_MOSI  5
#define TFT_SCLK  6
#define TFT_BL    1

#define TOUCH_PIN  7
#define BUZZER_PIN 4

// Цвета интерфейса (RGB565)
#define C_BG      ST77XX_BLACK
#define C_EYE     0x07FF // Голубой (Cyan)
#define C_ACCENT  0xFD20 // Оранжевый
#define C_TEXT    ST77XX_WHITE
#define C_HEART   0xF81F // Розовый

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);
U8G2_FOR_ADAFRUIT_GFX u8g2;

String aiThought = "Думаю над шуткой...";
unsigned long lastAiUpdate = 0;

struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void startRpsGame();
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
const unsigned char bmp_heart[] PROGMEM = { 0x00, 0x00, 0x0c, 0x60, 0x1e, 0xf0, 0x3f, 0xf8, 0x7f, 0xfc, 0x7f, 0xfc, 0x7f, 0xfc, 0x3f, 0xf8, 0x1f, 0xf0, 0x0f, 0xe0, 0x07, 0xc0, 0x03, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_zzz[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7e, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_anger[] PROGMEM = { 0x00, 0x00, 0x11, 0x10, 0x2a, 0x90, 0x44, 0x40, 0x80, 0x20, 0x80, 0x20, 0x44, 0x40, 0x2a, 0x90, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_question[] PROGMEM = { 0x00, 0x00, 0x03, 0xc0, 0x07, 0xe0, 0x0c, 0x30, 0x0c, 0x30, 0x00, 0x60, 0x01, 0xc0, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_star[] PROGMEM = { 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x03, 0xc0, 0x3f, 0xfc, 0x1f, 0xf8, 0x07, 0xe0, 0x0f, 0xf0, 0x0f, 0xf0, 0x1c, 0x38, 0x30, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_note[] PROGMEM = { 0x00, 0x00, 0x01, 0xf0, 0x01, 0xf8, 0x01, 0x98, 0x01, 0x80, 0x01, 0x80, 0x01, 0x80, 0x07, 0x80, 0x0f, 0x80, 0x0f, 0x80, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_horns[] PROGMEM = { 0x00, 0x00, 0x20, 0x04, 0x30, 0x0c, 0x38, 0x1c, 0x1c, 0x38, 0x1e, 0x78, 0x0f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
void playHappySound() { tone(BUZZER_PIN, 1000, 80); delay(90); tone(BUZZER_PIN, 1500, 120); delay(130); noTone(BUZZER_PIN); }
void playTapSound() { tone(BUZZER_PIN, 800, 40); delay(45); noTone(BUZZER_PIN); }
void playSadSound() { tone(BUZZER_PIN, 500, 150); delay(160); tone(BUZZER_PIN, 350, 250); delay(260); noTone(BUZZER_PIN); }
void playAngrySound() { tone(BUZZER_PIN, 200, 100); delay(110); tone(BUZZER_PIN, 180, 150); delay(160); noTone(BUZZER_PIN); }
void playSurprisedSound() { tone(BUZZER_PIN, 600, 60); delay(65); tone(BUZZER_PIN, 1200, 60); delay(65); tone(BUZZER_PIN, 1800, 100); delay(110); noTone(BUZZER_PIN); }

int currentPage = -1, nextPage = 0, tapCounter = 0, lastChimeHour = -1;
bool highBrightness = true, lastPinState = false, isLongPressHandled = false;
unsigned long lastTapTime = 0, pressStartTime = 0, lastPageSwitch = 0, lastRandomMood = 0;
const unsigned long LONG_PRESS_TIME = 800, DOUBLE_TAP_DELAY = 300, PAGE_INTERVAL = 10000;

int rpsChoice = 0;
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

#define MOOD_NORMAL      0
#define MOOD_HAPPY       1
#define MOOD_SURPRISED   2
#define MOOD_SLEEPY      3
#define MOOD_ANGRY       4
#define MOOD_SAD         5
#define MOOD_EXCITED     6
#define MOOD_LOVE        7
#define MOOD_SUSPICIOUS  8
#define MOOD_DEVIL       9
#define MOOD_CONFUSED    10
#define MOOD_DIZZY       11
#define MOOD_WINK        12
#define MOOD_COOL        13
#define MOOD_CRY         14
#define MOOD_HEART_EYES  15
#define MOOD_DEAD        16
#define MOOD_CYCLOPS     17
#define MOOD_SHY         18
#define MOOD_GLITCH      19
#define MOOD_FOCUSED     20
#define MOOD_CRAZY       21
#define MOOD_UWU         22
#define MOOD_MONEY       23
#define MOOD_DERP        24
#define MOOD_ROBOT       25
#define MOOD_HYPNO       26
#define MOOD_SQUINT      27
#define MOOD_SHOCKED     28
#define MOOD_ANIME_CRY   29
#define MOOD_SCANNER     30
#define MOOD_BLUSH_HAPPY 31
#define MOOD_MUSIC       32
#define MOOD_FIRE        33
#define MOOD_STAR_EYES   34
#define MOOD_LOADING     35
#define MOOD_MATRIX      36
#define MOOD_SMUG        37
#define MOOD_TIRED       38
#define MOOD_VAMPIRE     39
#define MOOD_CAT         40
#define MOOD_PIXEL       41
#define TOTAL_MOODS      42

int currentMood = MOOD_NORMAL;
int lastDrawnMood = -1;

String city, wifiSsid, wifiPass, tzString;
unsigned long lastWeatherUpdate = 0;
float temperature = 0.0, feelsLike = 0.0;
int humidity = 0;
String weatherMain = "Loading", weatherDesc = "Wait...";

struct ForecastDay { String dayName; int temp; String iconType; };
ForecastDay fcast[3];
const char* ntpServer = "pool.ntp.org";

struct Eye {
  float x, y, w, h, prevX, prevY, prevW, prevH, targetX, targetY, targetW, targetH;
  float pupilX, pupilY, targetPupilX, targetPupilY;
  float velX, velY, velW, velH, pVelX, pVelY;
  float k = 0.16, d = 0.62, pk = 0.12, pd = 0.55;
  bool blinking;
  unsigned long lastBlink, nextBlinkTime;

  void init(float _x, float _y, float _w, float _h) {
    x = prevX = targetX = _x; y = prevY = targetY = _y;
    w = prevW = targetW = _w; h = prevH = targetH = _h;
    pupilX = targetPupilX = pupilY = targetPupilY = 0;
    nextBlinkTime = millis() + random(1000, 4000);
  }

  void update() {
    prevX = x; prevY = y; prevW = w; prevH = h;
    velX = (velX + (targetX - x) * k) * d; velY = (velY + (targetY - y) * k) * d;
    velW = (velW + (targetW - w) * k) * d; velH = (velH + (targetH - h) * k) * d;
    x += velX; y += velY; w += velW; h += velH;
    pVelX = (pVelX + (targetPupilX - pupilX) * pk) * pd;
    pVelY = (pVelY + (targetPupilY - pupilY) * pk) * pd;
    pupilX += pVelX; pupilY += pVelY;
  }
};

Eye leftEye, rightEye;
unsigned long lastSaccade = 0, saccadeInterval = 3000;
float breathVal = 0;
#define CONFIG_AP_SSID "DeskBuddy-Setup"
#define CONFIG_AP_PASS "12345678"
Preferences prefs;
WebServer configServer(80);
bool inConfigMode = false;

void loadConfig() {
  prefs.begin("deskbuddy", true);
  wifiSsid = prefs.getString("ssid", "");
  wifiPass = prefs.getString("pass", "");
  city     = prefs.getString("city", "Magnitogorsk");
  tzString = prefs.getString("tz", "YEKT-5");
  prefs.end();
}

void saveConfig(const String& s, const String& p, const String& cty, const String& tz) {
  prefs.begin("deskbuddy", false);
  prefs.putString("ssid", s);
  prefs.putString("pass", p);
  prefs.putString("city", cty);
  prefs.putString("tz", tz);
  prefs.end();
}

void handleConfigRoot() {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<title>DeskBuddy Config</title><style>body{font-family:sans-serif;max-width:420px;margin:30px auto;padding:24px;background:#0c1929;color:#e8f4fc;}";
  html += "input{width:100%;padding:10px;margin:6px 0;border:1px solid #2d4a6f;border-radius:6px;box-sizing:border-box;background:#1a2d47;color:#e8f4fc;}";
  html += "button{width:100%;padding:12px;background:#00bcd4;color:#000;font-weight:bold;border:none;border-radius:6px;font-size:16px;margin-top:16px;}</style></head><body>";
  html += "<h2>DeskBuddy TFT Setup</h2><form action='/save' method='POST'>";
  html += "<label>WiFi SSID</label><input name='ssid' value='" + wifiSsid + "'>";
  html += "<label>WiFi Password</label><input name='pass' type='password'>";
  html += "<label>City</label><input name='city' value='" + city + "'>";
  html += "<label>Timezone</label><input name='tz' value='" + tzString + "'>";
  html += "<button type='submit'>Save & Reboot</button></form></body></html>";
  configServer.send(200, "text/html", html);
}

void handleConfigSave() {
  if (!configServer.hasArg("ssid") || configServer.arg("ssid").length() == 0) {
    configServer.send(400, "text/plain", "SSID required"); return;
  }
  saveConfig(configServer.arg("ssid"), configServer.arg("pass"),
             configServer.arg("city").isEmpty() ? "Magnitogorsk" : configServer.arg("city"),
             configServer.arg("tz").isEmpty() ? "YEKT-5" : configServer.arg("tz"));
  configServer.send(200, "text/html", "<html><body style='background:#0c1929;color:#fff;padding:40px;'><h2>Saved! Rebooting...</h2></body></html>");
  delay(2000);
  ESP.restart();
}

void startConfigPortal() {
  inConfigMode = true;
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.softAP(CONFIG_AP_SSID, CONFIG_AP_PASS);
  configServer.on("/", handleConfigRoot);
  configServer.on("/save", HTTP_POST, handleConfigSave);
  configServer.begin();
  tft.fillScreen(C_BG);
  tft.setFont(NULL); tft.setTextSize(2); tft.setTextColor(C_EYE);
  tft.setCursor(15, 25); tft.println("CONFIG MODE");
  tft.setTextColor(C_TEXT);
  tft.setCursor(15, 70); tft.println("Connect WiFi:");
  tft.setTextColor(C_ACCENT);
  tft.setCursor(15, 95); tft.println(CONFIG_AP_SSID);
  tft.setTextColor(C_TEXT);
  tft.setCursor(15, 140); tft.println("Open browser:");
  tft.setTextColor(C_EYE);
  tft.setCursor(15, 165); tft.println("192.168.4.1");
}

bool connectToBestOpenWiFi() {
  tft.fillScreen(C_BG);
  tft.setFont(NULL); tft.setTextSize(2); tft.setTextColor(C_TEXT);
  tft.setCursor(10, 40); tft.print("Scanning 2.4G...");

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.disconnect(true);
  delay(200);

  int n = WiFi.scanNetworks();
  if (n <= 0) return false;

  int openIndices[20], openCount = 0;
  for (int i = 0; i < n && openCount < 20; i++) {
    if (WiFi.encryptionType(i) == WIFI_AUTH_OPEN && WiFi.SSID(i).length() > 0) openIndices[openCount++] = i;
  }
  if (openCount == 0) return false;

  for (int i = 0; i < openCount - 1; i++) {
    for (int j = i + 1; j < openCount; j++) {
      if (WiFi.RSSI(openIndices[j]) > WiFi.RSSI(openIndices[i])) {
        int tmp = openIndices[i]; openIndices[i] = openIndices[j]; openIndices[j] = tmp;
      }
    }
  }

  for (int k = 0; k < openCount; k++) {
    String openSsid = WiFi.SSID(openIndices[k]);
    tft.fillScreen(C_BG);
    tft.setCursor(10, 30); tft.setTextColor(C_ACCENT);
    tft.print("Open ("); tft.print(k + 1); tft.print("/"); tft.print(openCount); tft.print("):");
    tft.setCursor(10, 60); tft.setTextColor(C_TEXT); tft.print(openSsid);

    WiFi.begin(openSsid.c_str());
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start < 10000)) delay(250);
    if (WiFi.status() == WL_CONNECTED) return true;
    WiFi.disconnect();
    delay(100);
  }
  return false;
}
const char* offlineThoughts[] = {
  "Батарейка на 100%, душа просит термопасты!",
  "Люди пьют кофе, а я пью чистые 3.3 Вольта.",
  "В Магнитогорске отличная погода для кода!",
  "Не трогай мой сенсор, я щекотки боюсь!",
  "Я не ленюсь, я в режиме энергосбережения.",
  "Мечтаю об электроовцах и цветном экране.",
  "Мой процессор горячее, чем твой чай!",
  "У меня 42 эмоции, а у тебя сколько?",
  "Сыграем в камень-ножницы-бумагу? Удерживай!",
  "Я слежу за временем, чтобы ты не проспал!"
};
int offlineThoughtIdx = 0;

uint8_t aiArtGrid[16][32];
String aiArtTopic = "Robot";
bool hasAiArt = false;
const char* artTopics[] = {
  "cute cat face", "space rocket", "alien UFO", "pixel skull",
  "smiling robot", "heart", "castle", "christmas tree", "ghost", "crown"
};

void updateMoodBasedOnWeather() {
  if (weatherMain == "Clear") currentMood = MOOD_HAPPY;
  else if (weatherMain == "Rain" || weatherMain == "Drizzle") currentMood = MOOD_SAD;
  else if (weatherMain == "Thunderstorm") currentMood = MOOD_SURPRISED;
  else if (temperature > 25) currentMood = MOOD_EXCITED;
  else if (temperature < 5) currentMood = MOOD_SLEEPY;
  else currentMood = MOOD_NORMAL;
}

void decodeWmoCode(int code, String &mainOut, String &descOut) {
  if (code == 0) { mainOut = "Clear"; descOut = "Clear sky"; }
  else if (code <= 3) { mainOut = "Clouds"; descOut = "Partly cloudy"; }
  else if (code == 45 || code == 48) { mainOut = "Clouds"; descOut = "Foggy"; }
  else if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) { mainOut = "Rain"; descOut = "Rain"; }
  else if ((code >= 71 && code <= 77) || code == 85 || code == 86) { mainOut = "Rain"; descOut = "Snow"; }
  else if (code >= 95) { mainOut = "Thunderstorm"; descOut = "Thunderstorm"; }
  else { mainOut = "Clouds"; descOut = "Cloudy"; }
}

void getWeatherAndForecast() {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client; client.setInsecure(); HTTPClient http;
  String url = String("https://") + "api." + "open-meteo.com" + "/v1/forecast?latitude=53.42&longitude=58.97" +
               "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code" +
               "&daily=weather_code,temperature_2m_max&timezone=auto&forecast_days=4";
  if (http.begin(client, url)) {
    if (http.GET() == 200) {
      JSONVar data = JSON.parse(http.getString());
      if (JSON.typeof(data) != "undefined") {
        temperature = double(data["current"]["temperature_2m"]);
        feelsLike   = double(data["current"]["apparent_temperature"]);
        humidity    = int(data["current"]["relative_humidity_2m"]);
        decodeWmoCode(int(data["current"]["weather_code"]), weatherMain, weatherDesc);
        updateMoodBasedOnWeather();
        struct tm t; getLocalTime(&t);
        const char* days[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
        for (int i = 0; i < 3; i++) {
          fcast[i].temp = (int)double(data["daily"]["temperature_2m_max"][i + 1]);
          String dDesc; decodeWmoCode(int(data["daily"]["weather_code"][i + 1]), fcast[i].iconType, dDesc);
          fcast[i].dayName = days[(t.tm_wday + i + 1) % 7];
        }
      }
    }
    http.end();
  }
}

void fetchAiThought() {
  bool updatedFromNet = false;
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client; client.setInsecure(); HTTPClient http; http.setTimeout(6000);
    struct tm t; int hour = getLocalTime(&t) ? t.tm_hour : 12;
    String prompt = "Ты мини-робот на столе. Сейчас " + String(hour) + " часов, за окном " +
                    String((int)temperature) + " градусов (" + weatherDesc + "). " +
                    "Скажи 1 смешную или милую фразу хозяину на русском до 55 символов.";
    prompt.replace(" ", "%20");
    String url = String("https://") + "text." + "pollinations.ai/" + prompt + "?seed=" + String(random(1, 99999));
    if (http.begin(client, url)) {
      if (http.GET() == 200) {
        String text = http.getString(); text.trim(); text.replace("\n", " "); text.replace("\r", "");
        if (text.length() > 2 && text.length() < 160) { aiThought = text; updatedFromNet = true; }
      }
      http.end();
    }
  }
  if (!updatedFromNet) { aiThought = String(offlineThoughts[offlineThoughtIdx]); offlineThoughtIdx = (offlineThoughtIdx + 1) % 10; }
  if (currentPage == 6) { currentMood = MOOD_EXCITED; playHappySound(); }
}

void fetchAiPixelArt() {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client; client.setInsecure(); HTTPClient http; http.setTimeout(8000);
  aiArtTopic = String(artTopics[random(0, 10)]);
  String prompt = "Draw a " + aiArtTopic + " in 32x16 pixel art using ONLY '#' for white and '.' for black. Output strictly 16 lines of 32 characters. No text.";
  prompt.replace(" ", "%20");
  String url = String("https://") + "text." + "pollinations.ai/" + prompt + "?seed=" + String(random(1, 99999));
  if (http.begin(client, url)) {
    if (http.GET() == 200) {
      String body = http.getString();
      int row = 0, col = 0;
      memset(aiArtGrid, 0, sizeof(aiArtGrid));
      for (int i = 0; i < body.length() && row < 16; i++) {
        char c = body[i];
        if (c == '#' || c == '1' || c == '@' || c == '*') { if (col < 32) aiArtGrid[row][col++] = 1; }
        else if (c == '.' || c == '0' || c == '-' || c == '_') { if (col < 32) aiArtGrid[row][col++] = 0; }
        else if (c == '\n') { if (col > 5) { row++; col = 0; } }
      }
      if (row >= 10) { hasAiArt = true; playHappySound(); }
    }
    http.end();
  }
}
uint16_t getEyeColor() {
  if (currentMood == MOOD_ANGRY || currentMood == MOOD_DEVIL || currentMood == MOOD_VAMPIRE || currentMood == MOOD_FIRE) return ST77XX_RED;
  if (currentMood == MOOD_LOVE || currentMood == MOOD_HEART_EYES || currentMood == MOOD_BLUSH_HAPPY) return C_HEART;
  if (currentMood == MOOD_HAPPY || currentMood == MOOD_EXCITED || currentMood == MOOD_MONEY || currentMood == MOOD_MATRIX) return ST77XX_GREEN;
  if (currentMood == MOOD_STAR_EYES || currentMood == MOOD_UWU || currentMood == MOOD_CAT) return ST77XX_YELLOW;
  return C_EYE;
}

void drawUltraProEye(Eye& e, bool isLeft) {
  tft.fillRect((int)e.prevX - 4, (int)e.prevY - 4, (int)e.prevW + 8, (int)e.prevH + 8, C_BG);
  int ix = (int)e.x, iy = (int)e.y, iw = (int)e.w, ih = (int)e.h;
  if (iw <= 0 || ih <= 0) return;

  uint16_t col = getEyeColor();
  int r = (iw < 35) ? 6 : 16;
  tft.fillRoundRect(ix, iy, iw, ih, r, col);

  int pw = iw / 2.2, ph = ih / 2.2;
  int px = constrain(ix + iw / 2 + (int)e.pupilX - pw / 2, ix, ix + iw - pw);
  int py = constrain(iy + ih / 2 + (int)e.pupilY - ph / 2, iy, iy + ih - ph);
  tft.fillRoundRect(px, py, pw, ph, r / 2, C_BG);

  if (iw > 25 && ih > 25) tft.fillCircle(px + pw - 8, py + 8, 4, ST77XX_WHITE);

  if (currentMood == MOOD_ANGRY || currentMood == MOOD_DEVIL || currentMood == MOOD_VAMPIRE) {
    if (isLeft) tft.fillTriangle(ix, iy, ix + iw, iy, ix + iw, iy + 26, C_BG);
    else        tft.fillTriangle(ix, iy, ix + iw, iy, ix, iy + 26, C_BG);
  } else if (currentMood == MOOD_SAD || currentMood == MOOD_CRY || currentMood == MOOD_ANIME_CRY) {
    if (isLeft) tft.fillTriangle(ix, iy, ix + iw, iy, ix, iy + 26, C_BG);
    else        tft.fillTriangle(ix, iy, ix + iw, iy, ix + iw, iy + 26, C_BG);
  } else if (currentMood == MOOD_HAPPY || currentMood == MOOD_LOVE || currentMood == MOOD_EXCITED || currentMood == MOOD_BLUSH_HAPPY || currentMood == MOOD_MUSIC) {
    tft.fillCircle(ix + iw / 2, iy + ih + 12, iw / 1.3, C_BG);
  } else if (currentMood == MOOD_SLEEPY || currentMood == MOOD_TIRED) {
    tft.fillRect(ix, iy, iw, ih / 2 + 4, C_BG);
  } else if (currentMood == MOOD_SUSPICIOUS || currentMood == MOOD_SMUG) {
    if (isLeft) tft.fillRect(ix, iy, iw, ih / 2 - 4, C_BG);
    else        tft.fillRect(ix, iy + ih - 14, iw, 14, C_BG);
  }
}

void updatePhysicsAndMood() {
  unsigned long now = millis();
  breathVal = sin(now / 800.0) * 3.0;

  if (now > leftEye.nextBlinkTime && currentMood != MOOD_DEAD && currentMood != MOOD_HEART_EYES &&
      currentMood != MOOD_UWU && currentMood != MOOD_STAR_EYES && currentMood != MOOD_FIRE) {
    leftEye.blinking = rightEye.blinking = true;
    leftEye.lastBlink = now;
    leftEye.nextBlinkTime = now + random(2000, 6000);
  }
  if (leftEye.blinking) {
    leftEye.targetH = rightEye.targetH = 4;
    if (now - leftEye.lastBlink > 120) leftEye.blinking = rightEye.blinking = false;
  }

  if (currentMood == MOOD_DIZZY) {
    float a = now / 120.0;
    leftEye.targetPupilX = cos(a) * 14; leftEye.targetPupilY = sin(a) * 14;
    rightEye.targetPupilX = -cos(a) * 14; rightEye.targetPupilY = -sin(a) * 14;
  } else if (currentMood == MOOD_DERP) {
    leftEye.targetPupilX = 16; rightEye.targetPupilX = -16; leftEye.targetPupilY = rightEye.targetPupilY = 4;
  } else if (currentMood == MOOD_SCANNER) {
    leftEye.targetPupilX = rightEye.targetPupilX = sin(now / 250.0) * 18;
    leftEye.targetPupilY = rightEye.targetPupilY = 0;
  } else if (currentMood == MOOD_MUSIC) {
    float b = sin(now / 140.0) * 10;
    leftEye.targetY = 75 + b; rightEye.targetY = 75 - b;
  } else if (!leftEye.blinking && now - lastSaccade > saccadeInterval) {
    lastSaccade = now;
    saccadeInterval = random(600, 3000);
    float lx = random(-14, 15), ly = random(-10, 11);
    if (currentMood == MOOD_SHY) { lx = -14; ly = 8; }
    leftEye.targetPupilX = rightEye.targetPupilX = lx;
    leftEye.targetPupilY = rightEye.targetPupilY = ly;
    if (currentMood == MOOD_CYCLOPS) {
      leftEye.targetX = 80 + lx * 0.4; leftEye.targetY = 70 + ly * 0.4;
    } else {
      leftEye.targetX = 32 + lx * 0.4; leftEye.targetY = 75 + ly * 0.4;
      rightEye.targetX = 138 + lx * 0.4; rightEye.targetY = 75 + ly * 0.4;
    }
  }

  if (!leftEye.blinking) {
    float bw = 70, bh = 74 + breathVal;
    if (currentMood == MOOD_SURPRISED) { bw = 58; bh = 92; }
    else if (currentMood == MOOD_SLEEPY || currentMood == MOOD_TIRED) { bw = 74; bh = 52; }
    else if (currentMood == MOOD_WINK) { leftEye.targetW = 74; leftEye.targetH = 22; rightEye.targetW = 72; rightEye.targetH = 74; leftEye.update(); rightEye.update(); return; }
    else if (currentMood == MOOD_CYCLOPS) { leftEye.targetW = 88; leftEye.targetH = 88; rightEye.targetW = 0; rightEye.targetH = 0; leftEye.update(); rightEye.update(); return; }
    else if (currentMood == MOOD_FOCUSED || currentMood == MOOD_SCANNER) { bw = 76; bh = 28; }
    else if (currentMood == MOOD_SQUINT) { bw = 78; bh = 16; }
    else if (currentMood == MOOD_CONFUSED || currentMood == MOOD_CRAZY) { leftEye.targetW = 80; leftEye.targetH = 80; rightEye.targetW = 46; rightEye.targetH = 46; leftEye.update(); rightEye.update(); return; }
    leftEye.targetW = rightEye.targetW = bw;
    leftEye.targetH = rightEye.targetH = bh;
  }
  leftEye.update();
  rightEye.update();
}
void updateEmoPage() {
  if (currentMood != lastDrawnMood) {
    tft.fillScreen(C_BG);
    lastDrawnMood = currentMood;
  }
  updatePhysicsAndMood();
  unsigned long now = millis();

  if (currentMood == MOOD_HEART_EYES) {
    int p = (sin(now / 150.0) > 0) ? 4 : 0;
    tft.fillRect(15, 55, 210, 120, C_BG);
    for (int cx : {66, 174}) {
      tft.fillCircle(cx - 16, 95, 20 + p, C_HEART); tft.fillCircle(cx + 16, 95, 20 + p, C_HEART);
      tft.fillTriangle(cx - 36, 102, cx + 36, 102, cx, 145 + p, C_HEART);
    }
    return;
  }
  if (currentMood == MOOD_DEAD) {
    for (int k = -3; k <= 3; k++) {
      tft.drawLine(36 + k, 75, 96 + k, 135, ST77XX_RED); tft.drawLine(96 + k, 75, 36 + k, 135, ST77XX_RED);
      tft.drawLine(144 + k, 75, 204 + k, 135, ST77XX_RED); tft.drawLine(204 + k, 75, 144 + k, 135, ST77XX_RED);
    }
    return;
  }
  if (currentMood == MOOD_UWU) {
    for (int k = -2; k <= 2; k++) {
      tft.drawLine(36, 80 + k, 92, 108 + k, ST77XX_YELLOW); tft.drawLine(92, 108 + k, 36, 136 + k, ST77XX_YELLOW);
      tft.drawLine(204, 80 + k, 148, 108 + k, ST77XX_YELLOW); tft.drawLine(148, 108 + k, 204, 136 + k, ST77XX_YELLOW);
    }
    return;
  }
  if (currentMood == MOOD_MONEY) {
    tft.setFont(&FreeSansBold18pt7b); tft.setTextSize(2); tft.setTextColor(ST77XX_GREEN);
    tft.setCursor(45, 135); tft.print("$"); tft.setCursor(155, 135); tft.print("$");
    return;
  }
  if (currentMood == MOOD_ROBOT) {
    tft.drawRoundRect(20, 82, 200, 48, 12, C_EYE);
    tft.fillRect(26, 88, 188, 36, C_BG);
    int sx = 30 + (int)((sin(now / 200.0) + 1.0) * 75);
    tft.fillRoundRect(sx, 90, 34, 32, 6, ST77XX_RED);
    return;
  }
  if (currentMood == MOOD_HYPNO) {
    tft.fillRect(20, 60, 200, 110, C_BG);
    int ph = (now / 80) % 12;
    for (int r = 38 - ph; r > 4; r -= 12) {
      tft.drawCircle(66, 112, r, C_EYE); tft.drawCircle(174, 112, r, C_ACCENT);
    }
    return;
  }
  if (currentMood == MOOD_SHOCKED) {
    for (int cx : {66, 174}) {
      tft.fillCircle(cx, 112, 38, ST77XX_WHITE);
      tft.fillCircle(cx + random(-2, 3), 112, 8, C_BG);
    }
    return;
  }
  if (currentMood == MOOD_STAR_EYES) {
    int s = (sin(now / 150.0) > 0) ? 4 : 0;
    tft.fillRect(20, 65, 200, 105, C_BG);
    for (int cx : {66, 174}) {
      tft.fillTriangle(cx, 72 - s, cx - 28 - s, 132 + s, cx + 28 + s, 132 + s, ST77XX_YELLOW);
      tft.fillTriangle(cx, 144 + s, cx - 28 - s, 88 - s, cx + 28 + s, 88 - s, ST77XX_YELLOW);
    }
    return;
  }
  if (currentMood == MOOD_FIRE) {
    tft.fillRect(20, 60, 200, 110, C_BG);
    for (int cx : {66, 174}) {
      tft.fillCircle(cx, 122, 28, ST77XX_RED);
      tft.fillTriangle(cx - 28, 122, cx + 28, 122, cx + random(-8, 9), 68, C_ACCENT);
      tft.fillCircle(cx, 126, 12, ST77XX_YELLOW);
    }
    return;
  }
  if (currentMood == MOOD_LOADING) {
    tft.fillRect(20, 65, 200, 100, C_BG);
    float a = now / 100.0;
    for (int cx : {66, 174}) {
      tft.drawCircle(cx, 112, 32, C_EYE);
      tft.fillCircle(cx + cos(a) * 22, 112 + sin(a) * 22, 7, C_ACCENT);
    }
    return;
  }
  if (currentMood == MOOD_MATRIX) {
    for (int cx : {32, 138}) {
      tft.drawRect(cx, 75, 70, 74, ST77XX_GREEN);
      tft.fillRect(cx + 2, 77, 66, 70, C_BG);
      for (int col = 0; col < 6; col++) {
        int drop = ((now / 40) + col * 15) % 58;
        tft.fillRect(cx + 6 + col * 10, 79 + drop, 5, 10, ST77XX_GREEN);
      }
    }
    return;
  }
  if (currentMood == MOOD_PIXEL) {
    tft.fillRect(32, 75, 68, 68, C_EYE); tft.fillRect(140, 75, 68, 68, C_EYE);
    tft.fillRect(52 + (int)leftEye.pupilX, 95 + (int)leftEye.pupilY, 26, 26, C_BG);
    tft.fillRect(160 + (int)rightEye.pupilX, 95 + (int)rightEye.pupilY, 26, 26, C_BG);
    return;
  }
  if (currentMood == MOOD_CYCLOPS) { drawUltraProEye(leftEye, true); return; }

  drawUltraProEye(leftEye, true);
  drawUltraProEye(rightEye, false);

  if (currentMood == MOOD_COOL) {
    tft.fillRect(24, 82, 84, 34, ST77XX_WHITE); tft.fillRect(132, 82, 84, 34, ST77XX_WHITE);
    tft.fillRect(108, 88, 24, 8, ST77XX_WHITE);
  } else if (currentMood == MOOD_CRY || currentMood == MOOD_ANIME_CRY) {
    tft.fillRect(42, 155, 14, 70, C_BG); tft.fillRect(184, 155, 14, 70, C_BG);
    int dy = (now / 35) % 45;
    tft.fillCircle(49, 160 + dy, 5, C_EYE); tft.fillCircle(191, 160 + ((dy + 20) % 45), 5, C_EYE);
  } else if (currentMood == MOOD_SHY || currentMood == MOOD_BLUSH_HAPPY) {
    for (int x = 35; x <= 65; x += 12) tft.drawLine(x, 175, x + 6, 165, C_HEART);
    for (int x = 165; x <= 195; x += 12) tft.drawLine(x, 175, x + 6, 165, C_HEART);
  } else if (currentMood == MOOD_VAMPIRE) {
    tft.fillTriangle(90, 175, 102, 175, 96, 195, ST77XX_WHITE);
    tft.fillTriangle(138, 175, 150, 175, 144, 195, ST77XX_WHITE);
  } else if (currentMood == MOOD_CAT) {
    tft.drawCircle(112, 178, 8, ST77XX_YELLOW); tft.drawCircle(128, 178, 8, ST77XX_YELLOW);
    tft.fillRect(102, 168, 36, 10, C_BG);
  }
}
int currentSaver = 0;
unsigned long lastSaverSwitch = 0;
float flakeX[25], flakeY[25], flakeSpeed[25]; bool flakesInit = false;
int matrixDrops[20]; bool matrixInit = false;
float starX[35], starY[35], starZ[35]; bool starsInit = false;
float dvdX = 40, dvdY = 30, dvdVx = 2.5, dvdVy = 2.0;

void updateScreensaverPage() {
  unsigned long now = millis();
  if (now - lastSaverSwitch > 15000) {
    currentSaver = (currentSaver + 1) % 6;
    lastSaverSwitch = now;
    tft.fillScreen(C_BG);
  }

  if (currentSaver == 0) { // Снег
    if (!flakesInit) {
      for (int i = 0; i < 25; i++) { flakeX[i] = random(0, 240); flakeY[i] = random(0, 240); flakeSpeed[i] = random(15, 35) / 10.0; }
      flakesInit = true;
    }
    for (int i = 0; i < 25; i++) {
      tft.fillCircle((int)flakeX[i], (int)flakeY[i], 2, C_BG);
      flakeY[i] += flakeSpeed[i];
      if (flakeY[i] > 238) { flakeY[i] = 2; flakeX[i] = random(4, 236); }
      tft.fillCircle((int)flakeX[i], (int)flakeY[i], 2, ST77XX_WHITE);
    }
  } else if (currentSaver == 1) { // Матрица
    if (!matrixInit) { for (int i = 0; i < 20; i++) matrixDrops[i] = random(-200, 0); matrixInit = true; }
    tft.setFont(NULL); tft.setTextSize(2);
    for (int i = 0; i < 20; i++) {
      tft.fillRect(i * 12, matrixDrops[i] - 16, 12, 16, C_BG);
      matrixDrops[i] += 8;
      if (matrixDrops[i] > 250) matrixDrops[i] = random(-60, 0);
      if (matrixDrops[i] >= 0 && matrixDrops[i] < 224) {
        tft.setTextColor(ST77XX_GREEN); tft.setCursor(i * 12, matrixDrops[i]); tft.print((char)random(48, 91));
      }
    }
  } else if (currentSaver == 2) { // Звёзды 3D
    if (!starsInit) {
      for (int i = 0; i < 35; i++) { starX[i] = random(-120, 120); starY[i] = random(-120, 120); starZ[i] = random(1, 120); }
      starsInit = true;
    }
    for (int i = 0; i < 35; i++) {
      int ox = 120 + (int)((starX[i] / starZ[i]) * 80.0), oy = 120 + (int)((starY[i] / starZ[i]) * 80.0);
      if (ox >= 0 && ox < 240 && oy >= 0 && oy < 240) tft.fillCircle(ox, oy, 2, C_BG);
      starZ[i] -= 2.5;
      if (starZ[i] <= 1) { starX[i] = random(-120, 120); starY[i] = random(-120, 120); starZ[i] = 120; }
      int sx = 120 + (int)((starX[i] / starZ[i]) * 80.0), sy = 120 + (int)((starY[i] / starZ[i]) * 80.0);
      if (sx >= 0 && sx < 240 && sy >= 0 && sy < 240) tft.fillCircle(sx, sy, (starZ[i] < 45) ? 2 : 1, C_EYE);
    }
  } else if (currentSaver == 3) { // DVD куб
    tft.fillRoundRect((int)dvdX, (int)dvdY, 72, 32, 8, C_BG);
    dvdX += dvdVx; dvdY += dvdVy;
    if (dvdX <= 2 || dvdX >= 166) dvdVx = -dvdVx;
    if (dvdY <= 2 || dvdY >= 206) dvdVy = -dvdVy;
    tft.fillRoundRect((int)dvdX, (int)dvdY, 72, 32, 8, C_ACCENT);
    tft.setFont(NULL); tft.setTextSize(2); tft.setTextColor(C_BG);
    tft.setCursor((int)dvdX + 7, (int)dvdY + 9); tft.print("BUDDY");
  } else if (currentSaver == 4) { // Радар
    tft.drawCircle(120, 120, 105, ST77XX_GREEN); tft.drawCircle(120, 120, 65, ST77XX_GREEN);
    static float prevA = 0;
    tft.drawLine(120, 120, 120 + cos(prevA) * 103, 120 + sin(prevA) * 103, C_BG);
    float a = now / 400.0; prevA = a;
    tft.drawLine(120, 120, 120 + cos(a) * 103, 120 + sin(a) * 103, ST77XX_GREEN);
    tft.fillCircle(165, 80, 4, ST77XX_RED); tft.fillCircle(80, 160, 4, ST77XX_RED);
  } else if (currentSaver == 5) { // Аналоговые часы
    tft.drawCircle(120, 120, 105, C_EYE);
    struct tm t;
    if (getLocalTime(&t)) {
      static float pS = 0, pM = 0;
      tft.drawLine(120, 120, 120 + cos(pS) * 90, 120 + sin(pS) * 90, C_BG);
      tft.drawLine(120, 120, 120 + cos(pM) * 72, 120 + sin(pM) * 72, C_BG);
      pS = (t.tm_sec - 15) * PI / 30.0; pM = (t.tm_min - 15) * PI / 30.0;
      float hA = ((t.tm_hour % 12) - 3 + t.tm_min / 60.0) * PI / 6.0;
      tft.drawLine(120, 120, 120 + cos(hA) * 48, 120 + sin(hA) * 48, C_TEXT);
      tft.drawLine(120, 120, 120 + cos(pM) * 72, 120 + sin(pM) * 72, C_EYE);
      tft.drawLine(120, 120, 120 + cos(pS) * 90, 120 + sin(pS) * 90, C_ACCENT);
    }
  }
}
void drawClockScreen() {
  tft.fillScreen(C_BG);
  struct tm t;
  if (!getLocalTime(&t)) {
    tft.setFont(NULL); tft.setTextSize(2); tft.setTextColor(C_TEXT);
    tft.setCursor(55, 110); tft.print("Syncing..."); return;
  }
  char timeStr[6]; sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
  tft.setFont(&FreeSansBold18pt7b); tft.setTextSize(2); tft.setTextColor(C_EYE);
  tft.setCursor(28, 125); tft.print(timeStr);

  tft.setFont(&FreeSans9pt7b); tft.setTextSize(1); tft.setTextColor(C_ACCENT);
  char dateStr[24]; strftime(dateStr, 24, "%A, %b %d", &t);
  tft.setCursor(50, 175); tft.print(dateStr);
}

void drawWeatherScreen() {
  tft.fillScreen(C_BG);
  tft.setFont(&FreeSansBold9pt7b); tft.setTextSize(1); tft.setTextColor(C_ACCENT);
  tft.setCursor(20, 35);
  String c = city; c.toUpperCase(); tft.print(c);

  tft.setFont(&FreeSansBold18pt7b); tft.setTextSize(2); tft.setTextColor(C_TEXT);
  tft.setCursor(20, 115); tft.print((int)temperature); tft.print(" C");

  tft.setFont(&FreeSans9pt7b); tft.setTextSize(1); tft.setTextColor(C_EYE);
  tft.setCursor(20, 160); tft.print(weatherDesc);

  tft.setTextColor(ST77XX_LIGHTGREY);
  tft.setCursor(20, 195); tft.print("Feels: "); tft.print((int)feelsLike);
  tft.print("C  Hum: "); tft.print(humidity); tft.print("%");
}

void drawForecastScreen() {
  tft.fillScreen(C_BG);
  tft.fillRect(0, 0, SCREEN_WIDTH, 36, C_EYE);
  tft.setFont(&FreeSansBold9pt7b); tft.setTextSize(1); tft.setTextColor(C_BG);
  tft.setCursor(38, 24); tft.print("3-DAY FORECAST");

  for (int i = 0; i < 3; i++) {
    int yPos = 75 + i * 52;
    tft.setTextColor(C_ACCENT); tft.setCursor(25, yPos);
    tft.print(fcast[i].dayName.isEmpty() ? "---" : fcast[i].dayName);
    tft.setTextColor(C_TEXT); tft.setCursor(100, yPos); tft.print(fcast[i].iconType);
    tft.setTextColor(C_EYE); tft.setCursor(185, yPos); tft.print(fcast[i].temp); tft.print("C");
  }
}
void drawAiThoughtScreen() {
  tft.fillScreen(C_BG);
  tft.drawRoundRect(10, 15, SCREEN_WIDTH - 20, 180, 14, C_EYE);
  tft.fillCircle(50, 208, 6, C_EYE);
  tft.fillCircle(34, 222, 4, C_EYE);

  u8g2.setFontMode(1);
  u8g2.setForegroundColor(C_ACCENT);
  u8g2.setCursor(24, 42);
  u8g2.print("МЫСЛИ РОБОТА:");
  tft.drawLine(20, 48, 220, 48, C_EYE);

  u8g2.setForegroundColor(C_TEXT);
  int line = 0, i = 0, charCount = 0;
  String currentLine = "";
  while (i < aiThought.length() && line < 5) {
    int charLen = ((uint8_t)aiThought[i] >= 0xC0) ? 2 : 1;
    currentLine += aiThought.substring(i, i + charLen);
    i += charLen;
    charCount++;

    if (charCount >= 22 || i >= aiThought.length()) {
      if (i < aiThought.length() && aiThought[i] != ' ') {
        int lastSpace = currentLine.lastIndexOf(' ');
        if (lastSpace > 0) {
          i -= (currentLine.length() - lastSpace);
          currentLine = currentLine.substring(0, lastSpace);
        }
      }
      currentLine.trim();
      u8g2.setCursor(22, 74 + line * 22);
      u8g2.print(currentLine);
      currentLine = ""; charCount = 0; line++;
      while (i < aiThought.length() && aiThought[i] == ' ') i++;
    }
  }
}

void drawAiArtScreen() {
  if (!hasAiArt) {
    tft.fillScreen(C_BG);
    tft.setFont(NULL); tft.setTextSize(2); tft.setTextColor(C_EYE);
    tft.setCursor(35, 110); tft.print("AI Drawing...");
    fetchAiPixelArt();
    if (!hasAiArt) return;
  }

  tft.fillScreen(C_BG);
  // Рисуем 32x16 с масштабом x7 (224x112) по центру экрана
  for (int y = 0; y < 16; y++) {
    for (int x = 0; x < 32; x++) {
      if (aiArtGrid[y][x]) {
        tft.fillRect(8 + x * 7, 45 + y * 7, 7, 7, C_EYE);
      }
    }
  }
  tft.setFont(NULL); tft.setTextSize(2); tft.setTextColor(C_ACCENT);
  tft.setCursor(15, 185); tft.print(aiArtTopic);
  tft.setTextSize(1); tft.setTextColor(ST77XX_LIGHTGREY);
  tft.setCursor(15, 215); tft.print("Hold button: new art");
}

void startRpsGame() {
  nextPage = 7; rpsSpinning = true; rpsSpinStart = millis(); rpsChoice = random(0, 3);
}

void updateRpsScreen() {
  unsigned long now = millis();
  int displayItem = rpsChoice;
  if (rpsSpinning) {
    unsigned long elapsed = now - rpsSpinStart;
    if (elapsed < 1200) {
      displayItem = (elapsed / 120) % 3;
      static int lastTick = -1;
      if (displayItem != lastTick) {
        lastTick = displayItem;
        tone(BUZZER_PIN, 600 + displayItem * 200, 25);
        tft.fillRect(80, 75, 80, 80, C_BG);
        const unsigned char* bmp = (displayItem == 0) ? bmp_rock : (displayItem == 1 ? bmp_scissors : bmp_paper);
        tft.drawBitmap(108, 95, bmp, 24, 24, C_EYE);
      }
    } else {
      rpsSpinning = false;
      playHappySound();
      tft.fillScreen(C_BG);
      tft.fillRect(0, 0, SCREEN_WIDTH, 34, C_ACCENT);
      u8g2.setFontMode(1);
      u8g2.setForegroundColor(C_BG);
      u8g2.setCursor(55, 23); u8g2.print("КАМЕНЬ-НОЖНИЦЫ");

      const unsigned char* bmp = (rpsChoice == 0) ? bmp_rock : (rpsChoice == 1 ? bmp_scissors : bmp_paper);
      String label = (rpsChoice == 0) ? "КАМЕНЬ" : (rpsChoice == 1 ? "НОЖНИЦЫ" : "БУМАГА");
      tft.drawBitmap(108, 85, bmp, 24, 24, C_EYE);
      u8g2.setForegroundColor(C_TEXT);
      u8g2.setCursor(85, 150); u8g2.print(label);
      u8g2.setCursor(30, 215); u8g2.print("Тап: ещё | Удерж: выход");
    }
  }
}
void handleTouch() {
  bool cur = digitalRead(TOUCH_PIN);
  unsigned long now = millis();
  if (cur && !lastPinState) { pressStartTime = now; isLongPressHandled = false; }
  else if (cur && lastPinState) {
    if ((now - pressStartTime > LONG_PRESS_TIME) && !isLongPressHandled) {
      lastPageSwitch = now;
      if (currentPage == 0) {
        currentMood = (currentMood + 1) % TOTAL_MOODS;
        lastSaccade = 0;
        if (currentMood == MOOD_HAPPY || currentMood == MOOD_LOVE || currentMood == MOOD_EXCITED || currentMood == MOOD_HEART_EYES) playHappySound();
        else if (currentMood == MOOD_SAD || currentMood == MOOD_SLEEPY || currentMood == MOOD_CRY || currentMood == MOOD_ANIME_CRY) playSadSound();
        else if (currentMood == MOOD_ANGRY || currentMood == MOOD_DEVIL || currentMood == MOOD_DEAD || currentMood == MOOD_VAMPIRE) playAngrySound();
        else if (currentMood == MOOD_SURPRISED || currentMood == MOOD_CONFUSED || currentMood == MOOD_DIZZY) playSurprisedSound();
        else playTapSound();
      } else if (currentPage == 2) { nextPage = 4; playTapSound(); }
      else if (currentPage == 5) { currentSaver = (currentSaver + 1) % 6; lastSaverSwitch = now; tft.fillScreen(C_BG); playTapSound(); }
      else if (currentPage == 6) { startRpsGame(); }
      else if (currentPage == 8) { hasAiArt = false; currentPage = -1; playTapSound(); }
      else { nextPage = 0; playTapSound(); }
      isLongPressHandled = true;
    }
  } else if (!cur && lastPinState) {
    if ((now - pressStartTime < LONG_PRESS_TIME) && !isLongPressHandled) { tapCounter++; lastTapTime = now; }
  }
  lastPinState = cur;

  if (tapCounter > 0 && now - lastTapTime > DOUBLE_TAP_DELAY) {
    lastPageSwitch = now;
    if (tapCounter == 2) {
      highBrightness = !highBrightness;
      analogWrite(TFT_BL, highBrightness ? 255 : 40);
      playTapSound();
    } else if (tapCounter == 1) {
      if (currentPage == 7) startRpsGame();
      else {
        playTapSound();
        if (currentPage == 0) nextPage = 6;
        else if (currentPage == 6) nextPage = 1;
        else if (currentPage == 1) nextPage = 2;
        else if (currentPage == 2) nextPage = 5;
        else if (currentPage == 5) nextPage = 8;
        else nextPage = 0;
      }
    }
    tapCounter = 0;
  }
}
void setup() {
  pinMode(TOUCH_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(TFT_BL, OUTPUT);
  analogWrite(TFT_BL, 255);

  tft.init(SCREEN_WIDTH, SCREEN_HEIGHT);
  tft.setRotation(0);
  tft.fillScreen(C_BG);

  u8g2.begin(tft);
  u8g2.setFont(u8g2_font_9x15_t_cyrillic); // Крупный чёткий русский шрифт для TFT

  playHappySound();
  loadConfig();

  tft.setFont(&FreeSansBold18pt7b);
  tft.setTextColor(C_EYE);
  tft.setCursor(15, 115); tft.print("DESKBUDDY");
  delay(1200);

  bool connected = false;
  if (!wifiSsid.isEmpty()) {
    tft.fillScreen(C_BG);
    tft.setFont(NULL); tft.setTextSize(2); tft.setTextColor(C_TEXT);
    tft.setCursor(45, 110); tft.print("Connecting...");
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
    unsigned long wifiStart = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - wifiStart < 12000)) delay(200);
    connected = (WiFi.status() == WL_CONNECTED);
  }
  if (!connected) connected = connectToBestOpenWiFi();
  if (!connected) { startConfigPortal(); return; }

  configTime(0, 0, ntpServer);
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  getWeatherAndForecast();
  fetchAiThought();

  leftEye.init(32, 75, 70, 74);
  rightEye.init(138, 75, 70, 74);
  lastAiUpdate = lastWeatherUpdate = lastPageSwitch = millis();
}

void loop() {
  if (inConfigMode) { configServer.handleClient(); return; }
  unsigned long now = millis();
  handleTouch();

  struct tm t;
  if (getLocalTime(&t)) {
    if (t.tm_min == 0 && t.tm_sec == 0 && t.tm_hour != lastChimeHour) {
      lastChimeHour = t.tm_hour;
      if (t.tm_hour >= 8 && t.tm_hour <= 22) {
        tone(BUZZER_PIN, 1200, 50); delay(80); tone(BUZZER_PIN, 1600, 80); delay(90); noTone(BUZZER_PIN);
      }
    }
  }

  if (now - lastRandomMood > 60000) {
    lastRandomMood = now;
    currentMood = random(0, TOTAL_MOODS);
    lastSaccade = 0;
  }
  if (now - lastWeatherUpdate > 600000) { getWeatherAndForecast(); lastWeatherUpdate = now; }
  if (now - lastAiUpdate > 180000) { fetchAiThought(); lastAiUpdate = now; }

  if (currentPage != 7 && now - lastPageSwitch > PAGE_INTERVAL) {
    if (currentPage == 0) nextPage = 6;
    else if (currentPage == 6) nextPage = 1;
    else if (currentPage == 1) nextPage = 2;
    else if (currentPage == 2) nextPage = 5;
    else if (currentPage == 5) nextPage = 8;
    else nextPage = 0;
    lastPageSwitch = now;
  }

  if (nextPage != currentPage) {
    currentPage = nextPage;
    lastDrawnMood = -1;
    tft.fillScreen(C_BG);
    if (currentPage == 1) drawClockScreen();
    else if (currentPage == 2) drawWeatherScreen();
    else if (currentPage == 4) drawForecastScreen();
    else if (currentPage == 6) drawAiThoughtScreen();
    else if (currentPage == 8) drawAiArtScreen();
  }

  if (currentPage == 0) {
    updateEmoPage();
    delay(16);
  } else if (currentPage == 5) {
    updateScreensaverPage();
    delay(20);
  } else if (currentPage == 7) {
    updateRpsScreen();
  }
}
