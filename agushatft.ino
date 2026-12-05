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
#include <initializer_list>

// --- НАСТРОЙКА ПИНОВ ---
#define TFT_CS    10
#define TFT_RST   7
#define TFT_DC    5
#define TFT_MOSI  6
#define TFT_SCLK  4

#define TOUCH_PIN 2
#define BUZZER_PIN 3

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);
U8G2_FOR_ADAFRUIT_GFX u8g2_gfx;

WebServer server(80);
Preferences prefs;

// --- ПЕРЕМЕННЫЕ СОСТОЯНИЯ ---
String savedSSID = "";
String savedPASS = "";
String cityLat = "53.40";
String cityLon = "58.97";
String cityName = "Magnitogorsk";

int currentMode = 0;       // 0 - Глаза/ИИ, 1 - Погода, 2 - Тамагочи, 3 - Скринсейвер
int currentEyeStyle = 0;   // 0..39 (40 видов глаз)
const int TOTAL_EYES = 40;

unsigned long lastInteraction = 0;
unsigned long lastEyeChange = 0;
unsigned long lastWeatherUpdate = 0;
unsigned long lastAiUpdate = 0;
unsigned long lastNetAiCall = 0;
unsigned long lastTamaTick = 0;
unsigned long lastBlink = 0;
unsigned long lastSaverFrame = 0;
bool isBlinking = false;

float currentTemp = 0.0;
int weatherCode = 0;
bool weatherLoaded = false;

String aiEmoji = "(^_^)";
String aiPhrase = "Привет! Коснись меня для новой шутки!";

const char* fallbackEmojis[] = { "(^_^)", "(*_*)", "(O_O)", "(;)", "B)", "(^_~)", "(<3_<3)" };
const char* fallbackPhrases[] = {
  "Батарейка на 100%, душа просит термопасты!",
  "Люди пьют кофе, а я пью чистые 3.3 Вольта!",
  "В Магнитогорске отличная погода для кода!",
  "Не трогай мой сенсор, я щекотки боюсь!",
  "Я не ленюсь, я в режиме энергосбережения.",
  "Мой процессор горячее, чем твой чай!",
  "Бип-буп! Пора размять спину и попить воды."
};
int fallbackIdx = 0;

int hunger = 80;
int happiness = 80;

bool lastTouchState = false;
unsigned long touchPressTime = 0;
unsigned long lastTapReleaseTime = 0;
int tapCount = 0;
bool longPressHandled = false;

int starX[25], starY[25], starSpeed[25];

// --- ЗВУКОВЫЕ ЭФФЕКТЫ ---
void setupBuzzer() {
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  ledcAttach(BUZZER_PIN, 2000, 8);
  ledcWriteTone(BUZZER_PIN, 0);
#else
  ledcSetup(0, 2000, 8);
  ledcAttachPin(BUZZER_PIN, 0);
  ledcWriteTone(0, 0);
#endif
}

void playTone(int freq, int duration) {
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  ledcWriteTone(BUZZER_PIN, freq);
  delay(duration);
  ledcWriteTone(BUZZER_PIN, 0);
#else
  ledcWriteTone(0, freq);
  delay(duration);
  ledcWriteTone(0, 0);
#endif
  delay(15);
}

void soundHappy() { playTone(523, 80); playTone(659, 80); playTone(784, 120); }
void soundClick() { playTone(900, 35); }
void soundMode()  { playTone(600, 50); playTone(950, 70); }
void soundFeed()  { playTone(400, 60); playTone(600, 60); playTone(800, 90); }
void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  delay(100);

  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 20);
  tft.println("Poisk Wi-Fi...");

  if (savedSSID != "") {
    tft.setCursor(10, 50);
    tft.println(savedSSID);
    WiFi.begin(savedSSID.c_str(), savedPASS.c_str());
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 15) {
      delay(500);
      tft.print(".");
      attempts++;
    }
    if (WiFi.status() == WL_CONNECTED) return;
  }

  tft.fillScreen(ST77XX_BLACK);
  tft.setCursor(10, 20);
  tft.println("Poisk otkrytyh");
  tft.setCursor(10, 45);
  tft.println("setey Wi-Fi...");

  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; ++i) {
    if (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) {
      String openSSID = WiFi.SSID(i);
      tft.fillScreen(ST77XX_BLACK);
      tft.setCursor(10, 20);
      tft.println("Vhod v otkrytuyu:");
      tft.setCursor(10, 50);
      tft.println(openSSID);

      WiFi.begin(openSSID.c_str());
      int attempts = 0;
      while (WiFi.status() != WL_CONNECTED && attempts < 15) {
        delay(500);
        attempts++;
      }
      if (WiFi.status() == WL_CONNECTED) return;
    }
  }

  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.softAP("DeskRobot_Setup", "");

  tft.fillScreen(ST77XX_BLUE);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 20);
  tft.println("Net Wi-Fi!");
  tft.setCursor(10, 60);
  tft.setTextSize(1);
  tft.println("Podklyuchis k Wi-Fi:");
  tft.setTextSize(2);
  tft.setCursor(10, 80);
  tft.println("DeskRobot_Setup");
  tft.setTextSize(1);
  tft.setCursor(10, 120);
  tft.println("Zaydi v brauzere na:");
  tft.setTextSize(2);
  tft.setCursor(10, 140);
  tft.println("192.168.4.1");
}

void fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(4000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  String url = String("https://") + "api." + "open-meteo.com" + "/v1/forecast?latitude=" + cityLat + "&longitude=" + cityLon + "&current_weather=true";
  if (http.begin(client, url)) {
    int httpCode = http.GET();
    if (httpCode == 200) {
      String payload = http.getString();
      JSONVar myObject = JSON.parse(payload);
      if (JSON.typeof(myObject) != "undefined") {
        currentTemp = double(myObject["current_weather"]["temperature"]);
        weatherCode = int(myObject["current_weather"]["weathercode"]);
        weatherLoaded = true;
      }
    }
    http.end();
  }
}
void syncEyesWithEmoji(String em) {
  if (em.indexOf("<3") >= 0 || em.indexOf("love") >= 0) currentEyeStyle = 31;
  else if (em.indexOf("^_^") >= 0 || em.indexOf(":D") >= 0) currentEyeStyle = 1;
  else if (em.indexOf(">_<") >= 0 || em.indexOf(":@") >= 0) currentEyeStyle = 3;
  else if (em.indexOf(";_;") >= 0 || em.indexOf("T_T") >= 0 || em.indexOf(":(") >= 0) currentEyeStyle = 4;
  else if (em.indexOf(";)") >= 0 || em.indexOf("^_~") >= 0) currentEyeStyle = 5;
  else if (em.indexOf("O_O") >= 0 || em.indexOf(":O") >= 0) currentEyeStyle = 11;
  else if (em.indexOf("-_-") >= 0) currentEyeStyle = 12;
  else if (em.indexOf("x_x") >= 0 || em.indexOf("X_X") >= 0) currentEyeStyle = 14;
  else if (em.indexOf("$_$") >= 0) currentEyeStyle = 15;
  else if (em.indexOf("*_*") >= 0) currentEyeStyle = 30;
  else if (em.indexOf("B)") >= 0 || em.indexOf("8)") >= 0) currentEyeStyle = 32;
  else if (em.indexOf("B-)") >= 0) currentEyeStyle = 35;
  else if (em.indexOf("o_-") >= 0) currentEyeStyle = 34;
  else if (em.indexOf("@_@") >= 0) currentEyeStyle = 37;
  else if (em.indexOf("u_u") >= 0 || em.indexOf("zZ") >= 0) currentEyeStyle = 36;
  else if (em.indexOf(":V") >= 0) currentEyeStyle = 39;
  else currentEyeStyle = random(0, TOTAL_EYES);
  lastEyeChange = millis();
}

void fetchAIPhrase() {
  bool updated = false;
  unsigned long now = millis();
  if (WiFi.status() == WL_CONNECTED && (lastNetAiCall == 0 || now - lastNetAiCall > 46000)) {
    lastNetAiCall = now;
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.useHTTP10(true);
    http.setTimeout(4500);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    String prompt = "Reply%20strictly%20as%20EMOJI%20%7C%20JOKE.%20"
                    "EMOJI%20must%20be%20one%20ASCII%20kaomoji%20from:%20(^_^)%20(*_*)%20(O_O)%20(<3_<3)%20(>_<)%20(-_-)%20(;_;)%20($_$)%20(@_@)%20(u_u)%20(B-)%20(o_-)%20(:V).%20"
                    "JOKE%20must%20be%20a%20short%20funny%20robot%20joke%20in%20Russian%20Cyrillic%20letters%20(strictly%20max%2075%20characters,%201%20sentence,%20no%20newlines).";
    String url = String("https://") + "text." + "pollinations.ai/" + prompt + "?seed=" + String(random(1, 999999));

    if (http.begin(client, url)) {
      int httpCode = http.GET();
      if (httpCode == 200) {
        String res = http.getString();
        res.trim();
        res.replace("\n", " ");
        res.replace("\r", "");
        res.replace("\"", "");

        int sep = res.indexOf('|');
        if (sep > 0 && sep < 18) {
          String em = res.substring(0, sep);
          String ph = res.substring(sep + 1);
          em.trim();
          ph.trim();
          if (em.length() > 0 && em.length() <= 14) aiEmoji = em;
          if (ph.length() > 2 && ph.length() <= 180) {
            aiPhrase = ph;
            updated = true;
          }
        } else {
          int openB = res.indexOf('(');
          int closeB = res.indexOf(')', openB + 1);
          if (openB >= 0 && closeB > openB && (closeB - openB) <= 10) {
            aiEmoji = res.substring(openB, closeB + 1);
            res.remove(openB, closeB - openB + 1);
            res.trim();
          } else {
            aiEmoji = String(fallbackEmojis[random(0, 7)]);
          }
          if (res.length() > 2 && res.length() <= 180) {
            aiPhrase = res;
            updated = true;
          }
        }
        if (updated) syncEyesWithEmoji(aiEmoji);
      }
      http.end();
    }
  }

  if (!updated) {
    aiEmoji = String(fallbackEmojis[fallbackIdx]);
    aiPhrase = String(fallbackPhrases[fallbackIdx]);
    fallbackIdx = (fallbackIdx + 1) % 7;
    syncEyesWithEmoji(aiEmoji);
  }
}

void fetchAIEmojiOnly() {
  unsigned long now = millis();
  if (WiFi.status() == WL_CONNECTED && (lastNetAiCall == 0 || now - lastNetAiCall > 46000)) {
    lastNetAiCall = now;
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.useHTTP10(true);
    http.setTimeout(3500);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    String prompt = "Output%20ONLY%20one%20creative%20ASCII%20kaomoji%20face%20like%20(*_*)%20or%20(<3_<3)%20or%20(>_<)%20or%20(O_O)%20or%20(@_@)%20or%20(:V).%20No%20words.";
    String url = String("https://") + "text." + "pollinations.ai/" + prompt + "?seed=" + String(random(1, 999999));

    if (http.begin(client, url)) {
      if (http.GET() == 200) {
        String res = http.getString();
        res.trim();
        if (res.length() >= 2 && res.length() <= 14) {
          aiEmoji = res;
          syncEyesWithEmoji(aiEmoji);
          http.end();
          return;
        }
      }
      http.end();
    }
  }
  aiEmoji = String(fallbackEmojis[fallbackIdx]);
  fallbackIdx = (fallbackIdx + 1) % 7;
  syncEyesWithEmoji(aiEmoji);
}
void drawEyesByStyle(int style, bool blink) {
  int lx = 72, rx = 168, cy = 72;

  if (blink) {
    tft.fillRect(42, cy - 3, 60, 6, ST77XX_CYAN);
    tft.fillRect(138, cy - 3, 60, 6, ST77XX_CYAN);
    return;
  }

  switch (style) {
    case 0:
      tft.fillRoundRect(44, 40, 56, 64, 16, ST77XX_CYAN);
      tft.fillRoundRect(140, 40, 56, 64, 16, ST77XX_CYAN);
      tft.fillCircle(60, 56, 7, ST77XX_WHITE);
      tft.fillCircle(156, 56, 7, ST77XX_WHITE);
      break;
    case 1:
      for (int i = 0; i < 6; i++) {
        tft.drawLine(45, 82 - i, 72, 50 - i, ST77XX_GREEN);
        tft.drawLine(72, 50 - i, 99, 82 - i, ST77XX_GREEN);
        tft.drawLine(141, 82 - i, 168, 50 - i, ST77XX_GREEN);
        tft.drawLine(168, 50 - i, 195, 82 - i, ST77XX_GREEN);
      }
      break;
    case 2:
      tft.fillCircle(60, 62, 14, ST77XX_RED);
      tft.fillCircle(84, 62, 14, ST77XX_RED);
      tft.fillTriangle(46, 67, 98, 67, 72, 99, ST77XX_RED);
      tft.fillCircle(156, 62, 14, ST77XX_RED);
      tft.fillCircle(180, 62, 14, ST77XX_RED);
      tft.fillTriangle(142, 67, 194, 67, 168, 99, ST77XX_RED);
      break;
    case 3:
      tft.fillRoundRect(44, 46, 56, 54, 12, ST77XX_RED);
      tft.fillRoundRect(140, 46, 56, 54, 12, ST77XX_RED);
      tft.fillTriangle(40, 39, 105, 39, 105, 66, ST77XX_BLACK);
      tft.fillTriangle(135, 39, 200, 39, 135, 66, ST77XX_BLACK);
      break;
    case 4:
      tft.fillRoundRect(44, 46, 56, 54, 14, ST77XX_BLUE);
      tft.fillRoundRect(140, 46, 56, 54, 14, ST77XX_BLUE);
      tft.fillTriangle(40, 39, 105, 39, 40, 69, ST77XX_BLACK);
      tft.fillTriangle(135, 39, 200, 39, 200, 69, ST77XX_BLACK);
      break;
    case 5:
      tft.fillRoundRect(44, 40, 56, 64, 16, ST77XX_CYAN);
      tft.fillCircle(60, 56, 7, ST77XX_WHITE);
      for (int i = 0; i < 6; i++) {
        tft.drawLine(141, 80 - i, 168, 52 - i, ST77XX_CYAN);
        tft.drawLine(168, 52 - i, 195, 80 - i, ST77XX_CYAN);
      }
      break;
    case 6:
      for (int i = 0; i < 6; i++) {
        tft.drawLine(45, 80 - i, 72, 52 - i, ST77XX_CYAN);
        tft.drawLine(72, 52 - i, 99, 80 - i, ST77XX_CYAN);
      }
      tft.fillRoundRect(140, 40, 56, 64, 16, ST77XX_CYAN);
      tft.fillCircle(156, 56, 7, ST77XX_WHITE);
      break;
    case 7:
      tft.fillRoundRect(44, 42, 56, 60, 16, ST77XX_CYAN);
      tft.fillRoundRect(140, 42, 56, 60, 16, ST77XX_CYAN);
      tft.fillCircle(56, 72, 12, ST77XX_BLACK);
      tft.fillCircle(152, 72, 12, ST77XX_BLACK);
      break;
    case 8:
      tft.fillRoundRect(44, 42, 56, 60, 16, ST77XX_CYAN);
      tft.fillRoundRect(140, 42, 56, 60, 16, ST77XX_CYAN);
      tft.fillCircle(88, 72, 12, ST77XX_BLACK);
      tft.fillCircle(184, 72, 12, ST77XX_BLACK);
      break;
    case 9:
      tft.fillRoundRect(44, 42, 56, 60, 16, ST77XX_CYAN);
      tft.fillRoundRect(140, 42, 56, 60, 16, ST77XX_CYAN);
      tft.fillCircle(72, 54, 12, ST77XX_BLACK);
      tft.fillCircle(168, 54, 12, ST77XX_BLACK);
      break;
    case 10:
      tft.fillRoundRect(44, 42, 56, 60, 16, ST77XX_YELLOW);
      tft.fillRoundRect(140, 42, 56, 60, 16, ST77XX_YELLOW);
      tft.fillCircle(88, 76, 12, ST77XX_BLACK);
      tft.fillCircle(152, 76, 12, ST77XX_BLACK);
      break;
    case 11:
      tft.fillCircle(lx, cy, 30, ST77XX_WHITE);
      tft.fillCircle(rx, cy, 30, ST77XX_WHITE);
      tft.fillCircle(lx, cy, 12, ST77XX_BLACK);
      tft.fillCircle(rx, cy, 12, ST77XX_BLACK);
      break;
    case 12:
      tft.fillRoundRect(42, 66, 60, 14, 5, ST77XX_ORANGE);
      tft.fillRoundRect(138, 66, 60, 14, 5, ST77XX_ORANGE);
      break;
    case 13:
      tft.fillCircle(lx, cy, 26, ST77XX_CYAN);
      tft.fillCircle(lx, cy, 10, ST77XX_BLACK);
      tft.fillRoundRect(138, 66, 60, 14, 5, ST77XX_CYAN);
      break;
    case 14:
      for (int i = -3; i <= 3; i++) {
        tft.drawLine(50 + i, 50, 94 + i, 94, ST77XX_RED);
        tft.drawLine(94 + i, 50, 50 + i, 94, ST77XX_RED);
        tft.drawLine(146 + i, 50, 190 + i, 94, ST77XX_RED);
        tft.drawLine(190 + i, 50, 146 + i, 94, ST77XX_RED);
      }
      break;
    case 15:
      tft.setTextColor(ST77XX_GREEN);
      tft.setTextSize(6);
      tft.setCursor(55, 49); tft.print("$");
      tft.setCursor(151, 49); tft.print("$");
      break;
    case 16:
      tft.fillTriangle(lx, 40, 52, 90, 92, 90, ST77XX_YELLOW);
      tft.fillTriangle(lx, 102, 52, 54, 92, 54, ST77XX_YELLOW);
      tft.fillTriangle(rx, 40, 148, 90, 188, 90, ST77XX_YELLOW);
      tft.fillTriangle(rx, 102, 148, 54, 188, 54, ST77XX_YELLOW);
      break;
    case 17:
      tft.fillRoundRect(44, 48, 56, 48, 10, ST77XX_CYAN);
      tft.fillCircle(rx, cy, 26, ST77XX_DARKGREY);
      tft.fillCircle(rx, cy, 14, ST77XX_RED);
      tft.fillCircle(rx, cy, 5, ST77XX_YELLOW);
      break;
    case 18:
      tft.fillRect(36, 50, 72, 42, ST77XX_BLUE);
      tft.fillRect(132, 50, 72, 42, ST77XX_BLUE);
      tft.fillRect(108, 58, 24, 8, ST77XX_WHITE);
      tft.drawRect(36, 50, 72, 42, ST77XX_WHITE);
      tft.drawRect(132, 50, 72, 42, ST77XX_WHITE);
      tft.drawLine(45, 59, 65, 79, ST77XX_CYAN);
      tft.drawLine(141, 59, 161, 79, ST77XX_CYAN);
      break;
    case 19:
      for (int r = 28; r > 4; r -= 8) {
        tft.drawCircle(lx, cy, r, ST77XX_MAGENTA);
        tft.drawCircle(rx, cy, r, ST77XX_MAGENTA);
      }
      break;
    case 20:
      tft.fillCircle(lx, cy, 28, ST77XX_CYAN);
      tft.fillCircle(rx, cy, 28, ST77XX_CYAN);
      tft.fillRect(40, 39, 65, 34, ST77XX_BLACK);
      tft.fillRect(135, 39, 65, 34, ST77XX_BLACK);
      tft.drawLine(44, 73, 100, 73, ST77XX_WHITE);
      tft.drawLine(140, 73, 196, 73, ST77XX_WHITE);
      break;
    case 21:
      tft.fillRoundRect(46, 42, 52, 60, 22, ST77XX_YELLOW);
      tft.fillRoundRect(142, 42, 52, 60, 22, ST77XX_YELLOW);
      tft.fillRoundRect(68, 48, 8, 48, 4, ST77XX_BLACK);
      tft.fillRoundRect(164, 48, 8, 48, 4, ST77XX_BLACK);
      break;
    case 22:
      tft.fillCircle(lx, cy, 28, ST77XX_MAGENTA);
      tft.fillCircle(rx, cy, 28, ST77XX_MAGENTA);
      tft.fillCircle(lx, cy, 15, ST77XX_BLACK);
      tft.fillCircle(rx, cy, 15, ST77XX_BLACK);
      tft.fillCircle(62, 60, 7, ST77XX_WHITE);
      tft.fillCircle(80, 80, 4, ST77XX_WHITE);
      tft.fillCircle(158, 60, 7, ST77XX_WHITE);
      tft.fillCircle(176, 80, 4, ST77XX_WHITE);
      break;
    case 23:
      tft.fillTriangle(48, 44, 96, 44, lx, cy, ST77XX_CYAN);
      tft.fillTriangle(48, 100, 96, 100, lx, cy, ST77XX_CYAN);
      tft.fillTriangle(144, 44, 192, 44, rx, cy, ST77XX_CYAN);
      tft.fillTriangle(144, 100, 192, 100, rx, cy, ST77XX_CYAN);
      break;
    case 24:
      tft.fillRoundRect(32, 58, 176, 28, 12, ST77XX_RED);
      tft.fillRect(45, 66, 40, 6, ST77XX_YELLOW);
      break;
    case 25:
      tft.fillRect(48, 48, 48, 48, ST77XX_GREEN);
      tft.fillRect(144, 48, 48, 48, ST77XX_GREEN);
      tft.fillRect(64, 64, 16, 16, ST77XX_BLACK);
      tft.fillRect(160, 64, 16, 16, ST77XX_BLACK);
      break;
    case 26:
      tft.fillRoundRect(46, 46, 52, 52, 18, ST77XX_CYAN);
      tft.fillRoundRect(142, 46, 52, 52, 18, ST77XX_CYAN);
      tft.fillCircle(82, 80, 10, ST77XX_BLACK);
      tft.fillCircle(158, 80, 10, ST77XX_BLACK);
      tft.fillRoundRect(34, 98, 26, 10, 5, ST77XX_MAGENTA);
      tft.fillRoundRect(180, 98, 26, 10, 5, ST77XX_MAGENTA);
      break;
    case 27:
      tft.fillCircle(lx, 66, 28, ST77XX_GREEN);
      tft.fillCircle(rx, 66, 28, ST77XX_GREEN);
      tft.fillCircle(lx, 74, 20, ST77XX_BLACK);
      tft.fillCircle(rx, 74, 20, ST77XX_BLACK);
      tft.fillRect(40, 66, 65, 35, ST77XX_BLACK);
      tft.fillRect(135, 66, 65, 35, ST77XX_BLACK);
      break;
    case 28:
      tft.fillCircle(lx, cy, 30, ST77XX_YELLOW);
      tft.fillCircle(lx, cy, 10, ST77XX_BLACK);
      tft.fillCircle(rx, cy, 16, ST77XX_YELLOW);
      tft.fillCircle(rx, cy, 6, ST77XX_BLACK);
      break;
    case 29:
      tft.drawCircle(lx, cy, 28, ST77XX_GREEN);
      tft.drawLine(lx - 34, cy, lx + 34, cy, ST77XX_GREEN);
      tft.drawLine(lx, cy - 34, lx, cy + 34, ST77XX_GREEN);
      tft.fillCircle(lx, cy, 6, ST77XX_RED);
      tft.drawCircle(rx, cy, 28, ST77XX_GREEN);
      tft.drawLine(rx - 34, cy, rx + 34, cy, ST77XX_GREEN);
      tft.drawLine(rx, cy - 34, rx, cy + 34, ST77XX_GREEN);
      tft.fillCircle(rx, cy, 6, ST77XX_RED);
      break;
    case 30:
      tft.fillCircle(lx, cy + 8, 22, ST77XX_RED);
      tft.fillTriangle(lx - 22, cy + 8, lx + 22, cy + 8, lx, 34, ST77XX_RED);
      tft.fillCircle(lx, cy + 10, 11, ST77XX_YELLOW);
      tft.fillCircle(rx, cy + 8, 22, ST77XX_RED);
      tft.fillTriangle(rx - 22, cy + 8, rx + 22, cy + 8, rx, 34, ST77XX_RED);
      tft.fillCircle(rx, cy + 10, 11, ST77XX_YELLOW);
      break;
    case 31:
      tft.fillCircle(60, 62, 15, ST77XX_MAGENTA);
      tft.fillCircle(84, 62, 15, ST77XX_MAGENTA);
      tft.fillTriangle(45, 67, 99, 67, 72, 101, ST77XX_MAGENTA);
      tft.fillCircle(56, 58, 4, ST77XX_WHITE);
      tft.fillCircle(156, 62, 15, ST77XX_MAGENTA);
      tft.fillCircle(180, 62, 15, ST77XX_MAGENTA);
      tft.fillTriangle(141, 67, 195, 67, 168, 101, ST77XX_MAGENTA);
      tft.fillCircle(152, 58, 4, ST77XX_WHITE);
      break;
    case 32:
      tft.drawRoundRect(30, 44, 180, 56, 14, ST77XX_DARKGREY);
      tft.fillTriangle(32, 48, 40, 26, 56, 44, ST77XX_DARKGREY);
      tft.fillTriangle(208, 48, 200, 26, 184, 44, ST77XX_DARKGREY);
      tft.fillTriangle(48, 68, 102, 78, 52, 84, ST77XX_WHITE);
      tft.fillTriangle(192, 68, 138, 78, 188, 84, ST77XX_WHITE);
      break;
    case 33:
      tft.fillTriangle(38, 46, 104, 76, 72, 104, ST77XX_GREEN);
      tft.fillTriangle(38, 46, 78, 42, 104, 76, ST77XX_GREEN);
      tft.fillTriangle(202, 46, 136, 76, 168, 104, ST77XX_GREEN);
      tft.fillTriangle(202, 46, 162, 42, 136, 76, ST77XX_GREEN);
      tft.fillCircle(64, 64, 4, ST77XX_BLACK);
      tft.fillCircle(176, 64, 4, ST77XX_BLACK);
      break;
    case 34:
      tft.fillRoundRect(44, 42, 56, 60, 16, ST77XX_CYAN);
      tft.fillCircle(60, 56, 7, ST77XX_WHITE);
      tft.drawLine(115, 36, 215, 96, ST77XX_DARKGREY);
      tft.drawLine(115, 37, 215, 97, ST77XX_DARKGREY);
      tft.fillRoundRect(138, 46, 60, 48, 14, ST77XX_DARKGREY);
      tft.drawRoundRect(138, 46, 60, 48, 14, ST77XX_WHITE);
      break;
    case 35:
      tft.drawRect(36, 44, 72, 56, ST77XX_WHITE);
      tft.drawRect(37, 45, 70, 54, ST77XX_WHITE);
      tft.drawRect(132, 44, 72, 56, ST77XX_WHITE);
      tft.drawRect(133, 45, 70, 54, ST77XX_WHITE);
      tft.fillRect(108, 66, 24, 6, ST77XX_WHITE);
      tft.fillCircle(lx, cy, 10, ST77XX_CYAN);
      tft.fillCircle(rx, cy, 10, ST77XX_CYAN);
      break;
    case 36:
      for (int cx : {72, 168}) {
        tft.fillCircle(cx, 62, 24, ST77XX_WHITE);
        tft.fillRect(cx - 24, 62, 48, 30, ST77XX_WHITE);
        tft.fillTriangle(cx - 24, 92, cx - 8, 92, cx - 16, 82, ST77XX_BLACK);
        tft.fillTriangle(cx + 8, 92, cx + 24, 92, cx + 16, 82, ST77XX_BLACK);
        tft.fillCircle(cx - 8, 60, 5, ST77XX_BLACK);
        tft.fillCircle(cx + 8, 60, 5, ST77XX_BLACK);
      }
      break;
    case 37:
      for (int cx : {72, 168}) {
        tft.fillCircle(cx, 92, 6, ST77XX_CYAN);
        tft.drawCircle(cx, 92, 16, ST77XX_CYAN);
        tft.drawCircle(cx, 92, 26, ST77XX_CYAN);
        tft.fillRect(cx - 32, 94, 64, 30, ST77XX_BLACK);
      }
      break;
    case 38:
      for (int bx : {40, 136}) {
        tft.drawRect(bx, 52, 58, 38, ST77XX_WHITE);
        tft.fillRect(bx + 58, 62, 6, 18, ST77XX_WHITE);
        tft.fillRect(bx + 6, 58, 12, 26, ST77XX_RED);
      }
      break;
    case 39:
      for (int cx : {72, 168}) {
        tft.fillCircle(cx, cy, 28, ST77XX_YELLOW);
        tft.fillTriangle(cx, cy, cx + 32, cy - 18, cx + 32, cy + 18, ST77XX_BLACK);
        tft.fillCircle(cx - 4, cy - 14, 4, ST77XX_BLACK);
      }
      break;
  }
}
void drawWrappedCyrillicText(String text, int startX, int startY, int maxWidth, int maxLines, int lineHeight) {
  u8g2_gfx.setFontMode(1);
  u8g2_gfx.setForegroundColor(ST77XX_WHITE);

  int line = 0;
  size_t i = 0;
  String currentLine = "";

  while (i < text.length() && line < maxLines) {
    uint8_t c = (uint8_t)text[i];
    int charLen = 1;
    if (c >= 0xF0) charLen = 4;
    else if (c >= 0xE0) charLen = 3;
    else if (c >= 0xC0) charLen = 2;

    String nextChar = text.substring(i, i + charLen);
    String testLine = currentLine + nextChar;

    if (u8g2_gfx.getUTF8Width(testLine.c_str()) > maxWidth) {
      int lastSpace = currentLine.lastIndexOf(' ');
      if (lastSpace > 0) {
        String printPart = currentLine.substring(0, lastSpace);
        u8g2_gfx.setCursor(startX, startY + line * lineHeight);
        u8g2_gfx.print(printPart);
        currentLine = currentLine.substring(lastSpace + 1) + nextChar;
      } else {
        u8g2_gfx.setCursor(startX, startY + line * lineHeight);
        u8g2_gfx.print(currentLine);
        currentLine = nextChar;
      }
      line++;
    } else {
      currentLine = testLine;
    }
    i += charLen;
  }

  if (currentLine.length() > 0 && line < maxLines) {
    currentLine.trim();
    u8g2_gfx.setCursor(startX, startY + line * lineHeight);
    u8g2_gfx.print(currentLine);
  }
}

void drawFaceScreen(bool blink) {
  tft.fillScreen(ST77XX_BLACK);

  tft.setTextColor(ST77XX_DARKGREY);
  tft.setTextSize(1);
  tft.setCursor(195, 8);
  tft.print(currentEyeStyle + 1);
  tft.print("/40");

  drawEyesByStyle(currentEyeStyle, blink);

  uint16_t mouthColor = (hunger < 30 || happiness < 30) ? ST77XX_RED : ST77XX_CYAN;
  if (happiness >= 50 && hunger >= 40) {
    tft.drawCircle(120, 114, 18, mouthColor);
    tft.fillRect(92, 92, 56, 24, ST77XX_BLACK);
  } else {
    tft.drawCircle(120, 134, 16, mouthColor);
    tft.fillRect(92, 134, 56, 20, ST77XX_BLACK);
  }

  tft.setTextColor(ST77XX_YELLOW);
  tft.setTextSize(2);
  int emojiX = max(10, (240 - (int)aiEmoji.length() * 12) / 2);
  tft.setCursor(emojiX, 144);
  tft.print(aiEmoji);

  tft.drawRoundRect(10, 166, 220, 66, 10, ST77XX_DARKGREY);
  drawWrappedCyrillicText(aiPhrase, 18, 182, 204, 4, 14);
}

void drawWeatherScreen() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setTextSize(2);
  tft.setCursor(20, 20);
  tft.println(cityName);

  tft.drawLine(20, 48, 220, 48, ST77XX_DARKGREY);

  if (!weatherLoaded) {
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(20, 100);
    tft.println("Zagruzka...");
    return;
  }

  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(5);
  tft.setCursor(30, 80);
  tft.print(currentTemp, 1);
  tft.setTextSize(3);
  tft.print(" C");

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(20, 160);
  if (weatherCode == 0) tft.println("Yasno / Solnce");
  else if (weatherCode <= 3) tft.println("Oblachno");
  else if (weatherCode <= 67) tft.println("Dozhd");
  else if (weatherCode <= 77 || weatherCode == 85 || weatherCode == 86) tft.println("Sneg");
  else tft.println("Pasmurno");

  tft.setTextColor(ST77XX_DARKGREY);
  tft.setTextSize(1);
  tft.setCursor(20, 220);
  tft.print("Web IP: ");
  tft.print(WiFi.localIP());
}

void drawTamagotchiScreen() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_MAGENTA);
  tft.setTextSize(2);
  tft.setCursor(45, 15);
  tft.println("TAMAGOTCHI");

  uint16_t petColor = (hunger < 30) ? ST77XX_RED : ST77XX_GREEN;
  tft.fillRoundRect(85, 50, 70, 60, 12, petColor);
  tft.fillTriangle(85, 55, 95, 35, 108, 50, petColor);
  tft.fillTriangle(155, 55, 145, 35, 132, 50, petColor);
  tft.fillCircle(105, 75, 5, ST77XX_BLACK);
  tft.fillCircle(135, 75, 5, ST77XX_BLACK);

  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);

  tft.setCursor(20, 130);
  tft.print("EDA (Hunger): "); tft.print(hunger); tft.print("%");
  tft.drawRect(20, 142, 200, 12, ST77XX_WHITE);
  tft.fillRect(22, 144, map(hunger, 0, 100, 0, 196), 8, ST77XX_ORANGE);

  tft.setCursor(20, 165);
  tft.print("RADOST (Happy): "); tft.print(happiness); tft.print("%");
  tft.drawRect(20, 177, 200, 12, ST77XX_WHITE);
  tft.fillRect(22, 179, map(happiness, 0, 100, 0, 196), 8, ST77XX_GREEN);

  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(25, 210);
  tft.print("Uderzhanie = Pokormit | 2x = Ekran");
}

void updateScreensaver() {
  tft.fillScreen(ST77XX_BLACK);
  for (int i = 0; i < 25; i++) {
    starY[i] += starSpeed[i];
    if (starY[i] > 240) {
      starY[i] = 0;
      starX[i] = random(0, 240);
    }
    uint16_t col = (starSpeed[i] > 4) ? ST77XX_WHITE : ST77XX_DARKGREY;
    tft.fillCircle(starX[i], starY[i], starSpeed[i] / 2, col);
  }
  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(2);
  tft.setCursor(75, 110);
  if (weatherLoaded) {
    tft.print(currentTemp, 1);
    tft.print(" C");
  } else {
    tft.print("Z-z-z...");
  }
}

void redrawCurrentScreen() {
  if (currentMode == 0) drawFaceScreen(false);
  else if (currentMode == 1) drawWeatherScreen();
  else if (currentMode == 2) drawTamagotchiScreen();
}
String htmlEscape(const String& s) {
  String out = "";
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&') out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else if (c == '"') out += "&quot;";
    else if (c == '\'') out += "&#39;";
    else out += c;
  }
  return out;
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<style>body{font-family:sans-serif;background:#121212;color:#fff;padding:20px;text-align:center;}";
  html += "input,button{width:90%;max-width:300px;padding:12px;margin:8px 0;border-radius:8px;border:none;font-size:16px;}";
  html += "button{background:#00e676;color:#000;font-weight:bold;cursor:pointer;}";
  html += ".card{background:#1e1e1e;padding:15px;border-radius:12px;margin:15px auto;max-width:340px;}</style></head><body>";
  html += "<h2>🤖 Настольный Робот</h2>";

  html += "<div class='card'><h3>Управление</h3>";
  html += "<p>Эмодзи ИИ: <b>" + htmlEscape(aiEmoji) + "</b> | Глаза: #" + String(currentEyeStyle + 1) + "/40</p>";
  html += "<a href='/action?do=eye'><button style='background:#ab47bc;color:#fff;'>👀 Следующие глаза</button></a>";
  html += "<a href='/action?do=joke'><button style='background:#29b6f6;'>✨ Новый эмодзи + шутка ИИ</button></a>";
  html += "<a href='/action?do=emoji'><button style='background:#26a69a;color:#fff;'>🎲 Сгенерировать эмодзи ИИ</button></a>";
  html += "<a href='/action?do=feed'><button>🍎 Покормить (" + String(hunger) + "%)</button></a>";
  html += "<a href='/action?do=mode'><button style='background:#ffa726;'>🔄 Сменить экран</button></a></div>";

  html += "<div class='card'><h3>Настройки сети и погоды</h3>";
  html += "<form action='/save' method='POST'>";
  html += "<input type='text' name='ssid' placeholder='Имя Wi-Fi (SSID)' value='" + htmlEscape(savedSSID) + "'><br>";
  html += "<input type='password' name='pass' placeholder='Пароль Wi-Fi (оставьте пустым, если не меняется)' value=''><br>";
  html += "<input type='text' name='city' placeholder='Город (латиницей)' value='" + htmlEscape(cityName) + "'><br>";
  html += "<input type='text' name='lat' placeholder='Широта (напр. 53.40)' value='" + htmlEscape(cityLat) + "'><br>";
  html += "<input type='text' name='lon' placeholder='Долгота (напр. 58.97)' value='" + htmlEscape(cityLon) + "'><br>";
  html += "<button type='submit'>💾 Сохранить и перезагрузить</button>";
  html += "</form></div></body></html>";

  server.send(200, "text/html", html);
}

void handleSave() {
  if (server.hasArg("ssid")) {
    prefs.putString("ssid", server.arg("ssid"));
    String newPass = server.arg("pass");
    if (newPass.length() > 0) prefs.putString("pass", newPass);
    prefs.putString("city", server.arg("city"));
    prefs.putString("lat", server.arg("lat"));
    prefs.putString("lon", server.arg("lon"));
  }
  server.send(200, "text/html", "<html><body style='background:#121212;color:#fff;text-align:center;padding:50px;'><h2>Сохранено! Перезагрузка...</h2></body></html>");
  delay(1500);
  ESP.restart();
}

void handleAction() {
  String act = server.arg("do");
  lastInteraction = millis();
  if (act == "eye") {
    currentMode = 0;
    currentEyeStyle = (currentEyeStyle + 1) % TOTAL_EYES;
    lastEyeChange = millis();
    soundClick();
  } else if (act == "feed") {
    hunger = min(100, hunger + 25);
    happiness = min(100, happiness + 10);
    prefs.putInt("hunger", hunger);
    prefs.putInt("happy", happiness);
    soundFeed();
  } else if (act == "joke") {
    fetchAIPhrase();
    currentMode = 0;
    soundHappy();
  } else if (act == "emoji") {
    fetchAIEmojiOnly();
    currentMode = 0;
    soundClick();
  } else if (act == "mode") {
    currentMode = (currentMode + 1) % 3;
    soundMode();
  }
  redrawCurrentScreen();
  server.sendHeader("Location", "/");
  server.send(303);
}
void setup() {
  pinMode(TOUCH_PIN, INPUT);
  setupBuzzer();

  tft.init(240, 240, SPI_MODE2);
  tft.setRotation(2);
  tft.fillScreen(ST77XX_BLACK);

  u8g2_gfx.begin(tft);
  u8g2_gfx.setFont(u8g2_font_6x12_t_cyrillic);

  prefs.begin("robot", false);
  savedSSID = prefs.getString("ssid", "");
  savedPASS = prefs.getString("pass", "");
  cityName  = prefs.getString("city", "Magnitogorsk");
  cityLat   = prefs.getString("lat", "53.40");
  cityLon   = prefs.getString("lon", "58.97");
  hunger    = prefs.getInt("hunger", 80);
  happiness = prefs.getInt("happy", 80);

  for (int i = 0; i < 25; i++) {
    starX[i] = random(0, 240);
    starY[i] = random(0, 240);
    starSpeed[i] = random(2, 7);
  }

  soundHappy();
  connectWiFi();

  server.on("/", handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/action", handleAction);
  server.begin();

  if (WiFi.status() == WL_CONNECTED) {
    tft.fillScreen(ST77XX_BLACK);
    tft.setCursor(20, 100);
    tft.setTextSize(2);
    tft.println("Zagruzka II...");
    fetchWeather();
    fetchAIPhrase();
  }

  unsigned long now = millis();
  lastWeatherUpdate = now;
  lastAiUpdate = now;
  lastInteraction = now;
  lastEyeChange = now;
  redrawCurrentScreen();
}

void loop() {
  server.handleClient();
  unsigned long now = millis();

  bool touchState = digitalRead(TOUCH_PIN);
  if (touchState && !lastTouchState) {
    touchPressTime = now;
    longPressHandled = false;
  }

  if (touchState && !longPressHandled && (now - touchPressTime > 800)) {
    longPressHandled = true;
    tapCount = 0;
    lastInteraction = now;

    if (currentMode == 3) {
      currentMode = 0;
      redrawCurrentScreen();
    } else if (currentMode == 2) {
      hunger = min(100, hunger + 25);
      happiness = min(100, happiness + 10);
      prefs.putInt("hunger", hunger);
      prefs.putInt("happy", happiness);
      soundFeed();
      redrawCurrentScreen();
    } else {
      soundHappy();
      aiEmoji = "(o_O)";
      aiPhrase = "Думаю над шуткой...";
      drawFaceScreen(false);
      fetchAIPhrase();
      currentMode = 0;
      redrawCurrentScreen();
    }
  }

  if (!touchState && lastTouchState) {
    if (!longPressHandled && (now - touchPressTime > 40)) {
      lastInteraction = now;
      tapCount++;
      lastTapReleaseTime = now;
    }
  }
  lastTouchState = touchState;

  if (tapCount > 0 && !touchState && (now - lastTapReleaseTime > 260)) {
    if (currentMode == 3) {
      currentMode = 0;
      lastEyeChange = now;
      soundClick();
      redrawCurrentScreen();
    } else if (tapCount == 1) {
      currentMode = 0;
      currentEyeStyle = (currentEyeStyle + 1) % TOTAL_EYES;
      lastEyeChange = now;
      happiness = min(100, happiness + 1);
      soundClick();
      redrawCurrentScreen();
    } else if (tapCount >= 2) {
      currentMode = (currentMode + 1) % 3;
      lastEyeChange = now;
      soundMode();
      redrawCurrentScreen();
    }
    tapCount = 0;
  }

  if (currentMode == 0 && (now - lastEyeChange >= 10000)) {
    lastEyeChange = now;
    currentEyeStyle = (currentEyeStyle + 1) % TOTAL_EYES;
    isBlinking = false;
    drawFaceScreen(false);
  }

  if (currentMode == 0 && !isBlinking && (now - lastBlink > 4500)) {
    lastBlink = now;
    isBlinking = true;
    drawFaceScreen(true);
  }
  if (isBlinking && (now - lastBlink > 110)) {
    isBlinking = false;
    if (currentMode == 0) drawFaceScreen(false);
  }

  if (currentMode != 3 && (now - lastInteraction > 60000)) {
    currentMode = 3;
  }

  if (currentMode == 3 && (now - lastSaverFrame > 50)) {
    lastSaverFrame = now;
    updateScreensaver();
  }

  if (now - lastTamaTick > 180000) {
    lastTamaTick = now;
    hunger = max(0, hunger - 3);
    happiness = max(0, happiness - 2);
    prefs.putInt("hunger", hunger);
    prefs.putInt("happy", happiness);
    if (currentMode == 2) redrawCurrentScreen();
  }

  if (now - lastWeatherUpdate > 1800000) {
    lastWeatherUpdate = now;
    fetchWeather();
    if (currentMode == 1) redrawCurrentScreen();
  }

  if (now - lastAiUpdate > 900000) {
    lastAiUpdate = now;
    fetchAIPhrase();
    if (currentMode == 0) redrawCurrentScreen();
  }
}

