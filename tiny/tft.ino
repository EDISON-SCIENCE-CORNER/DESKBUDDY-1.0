#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Arduino_JSON.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

#define SCREEN_WIDTH  240
#define SCREEN_HEIGHT 240   // Если экран 240x320, замените на 320

#define TFT_CS    3
#define TFT_DC    2
#define TFT_RST   10
#define TFT_MOSI  5   // SDA на дисплее
#define TFT_SCLK  6   // SCL на дисплее
#define TFT_BL    1   // Подсветка (BLK)

#define TOUCH_PIN  7
#define BUZZER_PIN 4

#define C_BG      ST77XX_BLACK
#define C_EYE     0x07FF
#define C_ACCENT  0xFD20
#define C_TEXT    ST77XX_WHITE
#define C_HEART   0xF81F

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);

String aiThought = "Думаю над шуткой...";
unsigned long lastAiUpdate = 0;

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
struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void startRpsGame();

String utf8rus(String source) {
  int i = 0, k = source.length();
  String target;
  unsigned char n;
  char m[2] = { '0', '\0' };
  while (i < k) {
    n = source[i++];
    if (n >= 0xC0) {
      switch (n) {
        case 0xD0:
          n = source[i++];
          if (n == 0x81) { n = 0xA8; break; }
          if (n >= 0x90 && n <= 0xBF) n = n + 0x30;
          break;
        case 0xD1:
          n = source[i++];
          if (n == 0x91) { n = 0xB8; break; }
          if (n >= 0x80 && n <= 0x8F) n = n + 0x70;
          break;
      }
    }
    m[0] = n;
    target += String(m);
  }
  return target;
}

void playHappySound() { tone(BUZZER_PIN, 1000, 80); delay(90); tone(BUZZER_PIN, 1500, 120); delay(130); noTone(BUZZER_PIN); }
void playTapSound() { tone(BUZZER_PIN, 800, 40); delay(45); noTone(BUZZER_PIN); }
void playSadSound() { tone(BUZZER_PIN, 500, 150); delay(160); tone(BUZZER_PIN, 350, 250); delay(260); noTone(BUZZER_PIN); }
void playAngrySound() { tone(BUZZER_PIN, 200, 100); delay(110); tone(BUZZER_PIN, 180, 150); delay(160); noTone(BUZZER_PIN); }
void playSurprisedSound() { tone(BUZZER_PIN, 600, 60); delay(65); tone(BUZZER_PIN, 1200, 60); delay(65); tone(BUZZER_PIN, 1800, 100); delay(110); noTone(BUZZER_PIN); }

int currentPage = -1, nextPage = 0, tapCounter = 0;
bool highBrightness = true, lastPinState = false, isLongPressHandled = false;
unsigned long lastTapTime = 0, pressStartTime = 0, lastPageSwitch = 0, lastRandomMood = 0;
const unsigned long LONG_PRESS_TIME = 800, DOUBLE_TAP_DELAY = 300, PAGE_INTERVAL = 10000;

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
int rpsChoice = 0;
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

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
  float pupilX, pupilY, targetPupilX, targetPupilY, velX, velY, velW, velH, pVelX, pVelY;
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
  html += "<title>DeskBuddy Setup</title><style>body{font-family:sans-serif;max-width:400px;margin:20px auto;padding:20px;background:#0c1929;color:#fff;}";
  html += "input{width:100%;padding:10px;margin:6px 0;border-radius:6px;border:1px solid #2d4a6f;background:#1a2d47;color:#fff;}";
  html += "button{width:100%;padding:12px;background:#00bcd4;color:#000;font-weight:bold;border:none;border-radius:6px;margin-top:15px;}</style></head><body>";
  html += "<h2>DeskBuddy Color Setup</h2><form action='/save' method='POST'>";
  html += "<label>WiFi Name (SSID)</label><input name='ssid' value='" + wifiSsid + "'>";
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
  configServer.send(200, "text/html", "<html><body style='background:#0c1929;color:#fff;padding:30px;'><h2>Saved! Rebooting...</h2></body></html>");
  delay(1500);
  ESP.restart();
}

void startConfigPortal() {
  inConfigMode = true;
  WiFi.mode(WIFI_AP);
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

void decodeWmoCode(int code, String &mainOut, String &descOut) {
  if (code == 0) { mainOut = "Clear"; descOut = "Clear sky"; }
  else if (code <= 3) { mainOut = "Clouds"; descOut = "Partly cloudy"; }
  else if (code == 45 || code == 48) { mainOut = "Clouds"; descOut = "Foggy"; }
  else if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) { mainOut = "Rain"; descOut = "Rain"; }
  else if ((code >= 71 && code <= 77) || code == 85 || code == 86) { mainOut = "Rain"; descOut = "Snow"; }
  else if (code >= 95) { mainOut = "Thunderstorm"; descOut = "Thunderstorm"; }
  else { mainOut = "Clouds"; descOut = "Cloudy"; }
}

void updateMoodBasedOnWeather() {
  if (weatherMain == "Clear") currentMood = MOOD_HAPPY;
  else if (weatherMain == "Rain") currentMood = MOOD_SAD;
  else if (weatherMain == "Thunderstorm") currentMood = MOOD_SURPRISED;
  else if (temperature > 25) currentMood = MOOD_EXCITED;
  else if (temperature < 5) currentMood = MOOD_SLEEPY;
  else currentMood = MOOD_NORMAL;
}

void getWeatherAndForecast() {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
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

        struct tm t;
        getLocalTime(&t);
        const char* days[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
        for (int i = 0; i < 3; i++) {
          fcast[i].temp = (int)double(data["daily"]["temperature_2m_max"][i + 1]);
          String dDesc;
          decodeWmoCode(int(data["daily"]["weather_code"][i + 1]), fcast[i].iconType, dDesc);
          fcast[i].dayName = days[(t.tm_wday + i + 1) % 7];
        }
      }
    }
    http.end();
  }
}

void fetchAiThought() {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = String("https://") + "text." + "pollinations.ai/" +
               "%D0%9D%D0%B0%D0%BF%D0%B8%D1%88%D0%B8%201%20%D0%BA%D0%BE%D1%80%D0%BE%D1%82%D0%BA%D1%83%D1%8E%20%D1%88%D1%83%D1%82%D0%BA%D1%83%20%D1%80%D0%BE%D0%B1%D0%BE%D1%82%D0%B0%20%D0%BD%D0%B0%20%D1%80%D1%83%D1%81%D1%81%D0%BA%D0%BE%D0%BC%20%D0%B4%D0%BE%2060%20%D1%81%D0%B8%D0%BC%D0%B2%D0%BE%D0%BB%D0%BE%D0%B2?seed=" + String(random(1, 99999));
  if (http.begin(client, url)) {
    if (http.GET() == 200) {
      String text = http.getString();
      text.trim(); text.replace("\n", " "); text.replace("\r", "");
      if (text.length() > 0 && text.length() < 170) {
        aiThought = text;
        currentMood = MOOD_EXCITED;
        playHappySound();
      }
    }
    http.end();
  }
}
void drawUltraProEye(Eye& e, bool isLeft) {
  tft.fillRect((int)e.prevX - 4, (int)e.prevY - 4, (int)e.prevW + 8, (int)e.prevH + 8, C_BG);

  int ix = (int)e.x, iy = (int)e.y, iw = (int)e.w, ih = (int)e.h;
  uint16_t eyeCol = C_EYE;
  if (currentMood == MOOD_ANGRY || currentMood == MOOD_DEVIL) eyeCol = ST77XX_RED;
  else if (currentMood == MOOD_LOVE) eyeCol = C_HEART;
  else if (currentMood == MOOD_HAPPY || currentMood == MOOD_EXCITED) eyeCol = ST77XX_GREEN;

  int r = (iw < 35) ? 6 : 16;
  tft.fillRoundRect(ix, iy, iw, ih, r, eyeCol);

  int pw = iw / 2.2, ph = ih / 2.2;
  int px = constrain(ix + iw / 2 + (int)e.pupilX - pw / 2, ix, ix + iw - pw);
  int py = constrain(iy + ih / 2 + (int)e.pupilY - ph / 2, iy, iy + ih - ph);
  tft.fillRoundRect(px, py, pw, ph, r / 2, C_BG);

  if (iw > 25 && ih > 25) tft.fillCircle(px + pw - 8, py + 8, 4, ST77XX_WHITE);

  if (currentMood == MOOD_ANGRY || currentMood == MOOD_DEVIL) {
    if (isLeft) tft.fillTriangle(ix, iy, ix + iw, iy, ix + iw, iy + 26, C_BG);
    else        tft.fillTriangle(ix, iy, ix + iw, iy, ix, iy + 26, C_BG);
  } else if (currentMood == MOOD_SAD) {
    if (isLeft) tft.fillTriangle(ix, iy, ix + iw, iy, ix, iy + 26, C_BG);
    else        tft.fillTriangle(ix, iy, ix + iw, iy, ix + iw, iy + 26, C_BG);
  } else if (currentMood == MOOD_HAPPY || currentMood == MOOD_LOVE || currentMood == MOOD_EXCITED) {
    tft.fillCircle(ix + iw / 2, iy + ih + 12, iw / 1.3, C_BG);
  } else if (currentMood == MOOD_SLEEPY) {
    tft.fillRect(ix, iy, iw, ih / 2 + 4, C_BG);
  }
}

void updateEmoPage() {
  unsigned long now = millis();
  breathVal = sin(now / 800.0) * 3.0;

  if (now > leftEye.nextBlinkTime) {
    leftEye.blinking = rightEye.blinking = true;
    leftEye.lastBlink = now;
    leftEye.nextBlinkTime = now + random(2000, 6000);
  }
  if (leftEye.blinking) {
    leftEye.targetH = rightEye.targetH = 4;
    if (now - leftEye.lastBlink > 120) leftEye.blinking = rightEye.blinking = false;
  }

  if (!leftEye.blinking && now - lastSaccade > saccadeInterval) {
    lastSaccade = now;
    saccadeInterval = random(600, 3000);
    float lx = random(-14, 15), ly = random(-10, 11);
    leftEye.targetPupilX = rightEye.targetPupilX = lx;
    leftEye.targetPupilY = rightEye.targetPupilY = ly;
    leftEye.targetX = 32 + lx * 0.4;
    rightEye.targetX = 138 + lx * 0.4;
    leftEye.targetY = rightEye.targetY = 75 + ly * 0.4;
  }

  if (!leftEye.blinking) {
    float bw = 70, bh = 74 + breathVal;
    if (currentMood == MOOD_SURPRISED) { bw = 58; bh = 92; }
    else if (currentMood == MOOD_SLEEPY) { bw = 74; bh = 56; }
    leftEye.targetW = rightEye.targetW = bw;
    leftEye.targetH = rightEye.targetH = bh;
  }

  leftEye.update();
  rightEye.update();
  drawUltraProEye(leftEye, true);
  drawUltraProEye(rightEye, false);
}

void drawClockScreen() {
  tft.fillScreen(C_BG);
  struct tm t;
  if (!getLocalTime(&t)) {
    tft.setFont(NULL); tft.setTextSize(2); tft.setTextColor(C_TEXT);
    tft.setCursor(55, 110); tft.print("Syncing..."); return;
  }
  char timeStr[6];
  sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
  tft.setFont(&FreeSansBold18pt7b); tft.setTextSize(2); tft.setTextColor(C_EYE);
  tft.setCursor(28, 125); tft.print(timeStr);

  tft.setFont(&FreeSans9pt7b); tft.setTextSize(1); tft.setTextColor(C_ACCENT);
  char dateStr[24];
  strftime(dateStr, 24, "%A, %b %d", &t);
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

  tft.setFont(NULL); tft.setTextSize(2); tft.setTextColor(C_ACCENT);
  tft.setCursor(24, 28); tft.print(utf8rus("МЫСЛИ РОБОТА:"));

  tft.setTextColor(C_TEXT);
  String rusText = utf8rus(aiThought);
  int line = 0, startIdx = 0, maxChars = 16;
  while (startIdx < rusText.length() && line < 5) {
    int endIdx = startIdx + maxChars;
    if (endIdx >= rusText.length()) endIdx = rusText.length();
    else {
      int spaceIdx = rusText.lastIndexOf(' ', endIdx);
      if (spaceIdx > startIdx) endIdx = spaceIdx;
    }
    String sub = rusText.substring(startIdx, endIdx);
    sub.trim();
    tft.setCursor(24, 62 + line * 24); tft.print(sub);
    startIdx = endIdx;
    while (startIdx < rusText.length() && rusText[startIdx] == ' ') startIdx++;
    line++;
  }
}

void startRpsGame() {
  nextPage = 7;
  rpsSpinning = true;
  rpsSpinStart = millis();
  rpsChoice = random(0, 3);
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
        tft.fillRect(60, 60, 120, 120, C_BG);
        const unsigned char* bmp = (displayItem == 0) ? bmp_rock : (displayItem == 1 ? bmp_scissors : bmp_paper);
        tft.drawBitmap(108, 90, bmp, 24, 24, C_EYE);
      }
    } else {
      rpsSpinning = false;
      playHappySound();
      tft.fillScreen(C_BG);
      tft.fillRect(0, 0, SCREEN_WIDTH, 34, C_ACCENT);
      tft.setFont(NULL); tft.setTextSize(2); tft.setTextColor(C_BG);
      tft.setCursor(25, 10); tft.print(utf8rus("КАМЕНЬ-НОЖНИЦЫ"));

      const unsigned char* bmp = (rpsChoice == 0) ? bmp_rock : (rpsChoice == 1 ? bmp_scissors : bmp_paper);
      String label = (rpsChoice == 0) ? "КАМЕНЬ" : (rpsChoice == 1 ? "НОЖНИЦЫ" : "БУМАГА");
      tft.drawBitmap(108, 85, bmp, 24, 24, C_EYE);
      tft.setTextColor(C_TEXT);
      tft.setCursor(70, 140); tft.print(utf8rus(label));
      tft.setTextSize(1); tft.setTextColor(ST77XX_LIGHTGREY);
      tft.setCursor(45, 210); tft.print(utf8rus("Тап: ещё | Удерж: выход"));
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
        currentMood = (currentMood + 1) % 11;
        lastSaccade = 0;
        playHappySound();
      } else if (currentPage == 2) nextPage = 4;
      else if (currentPage == 6) startRpsGame();
      else nextPage = 0;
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
  tft.cp437(true);
  tft.fillScreen(C_BG);

  playHappySound();
  loadConfig();

  if (wifiSsid.isEmpty()) {
    startConfigPortal();
    return;
  }

  tft.setFont(&FreeSansBold18pt7b);
  tft.setTextColor(C_EYE);
  tft.setCursor(15, 115);
  tft.print("DESKBUDDY");
  tft.setFont(NULL); tft.setTextSize(2); tft.setTextColor(C_TEXT);
  tft.setCursor(55, 150); tft.print("Connecting...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - wifiStart < 15000)) delay(200);

  if (WiFi.status() != WL_CONNECTED) {
    startConfigPortal();
    return;
  }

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

  if (now - lastRandomMood > 90000) {
    lastRandomMood = now;
    currentMood = random(0, 11);
  }
  if (now - lastWeatherUpdate > 600000) { getWeatherAndForecast(); lastWeatherUpdate = now; }
  if (now - lastAiUpdate > 900000) { fetchAiThought(); lastAiUpdate = now; }

  if (currentPage != 7 && now - lastPageSwitch > PAGE_INTERVAL) {
    if (currentPage == 0) nextPage = 6;
    else if (currentPage == 6) nextPage = 1;
    else if (currentPage == 1) nextPage = 2;
    else nextPage = 0;
    lastPageSwitch = now;
  }

  if (nextPage != currentPage) {
    currentPage = nextPage;
    tft.fillScreen(C_BG);
    if (currentPage == 1) drawClockScreen();
    else if (currentPage == 2) drawWeatherScreen();
    else if (currentPage == 4) drawForecastScreen();
    else if (currentPage == 6) drawAiThoughtScreen();
  }

  if (currentPage == 0) {
    updateEmoPage();
    delay(16);
  } else if (currentPage == 7) {
    updateRpsScreen();
  }
}
