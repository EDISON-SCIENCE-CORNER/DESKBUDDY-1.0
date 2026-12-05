// =========================================================================
// ЧАСТЬ 1/12: БИБЛИОТЕКИ, ПИНЫ ESP32-C3 SUPER MINI, ПЕРЕМЕННЫЕ И ЗВУК
// =========================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Arduino_JSON.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <U8g2_for_Adafruit_GFX.h>
#include <initializer_list>

// Пины подключения ST7789 240x240, сенсора TTP223 и бузера к ESP32-C3 Super Mini
#define TFT_CS     10
#define TFT_RST    7
#define TFT_DC     5
#define TFT_MOSI   6
#define TFT_SCLK   4
#define TOUCH_PIN  2
#define BUZZER_PIN 3

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);
U8G2_FOR_ADAFRUIT_GFX u8g2_gfx;
WebServer server(80);
Preferences prefs;

String savedSSID = "", savedPASS = "";
String cityLat = "53.40", cityLon = "58.97", cityName = "Magnitogorsk";

struct ForecastDay { String dayName; int tempMax; int code; };
ForecastDay forecast3[3];
float currentTemp = 0.0;
int weatherCode = 0;
bool weatherLoaded = false;

const char* presetCities[] = { "Magnitogorsk", "Moscow", "Yekaterinburg", "Sochi" };
const char* presetLats[]   = { "53.40", "55.75", "56.84", "43.60" };
const char* presetLons[]   = { "58.97", "37.62", "60.61", "39.73" };
int presetCityIdx = 0;

int currentMode = 0, currentEyeStyle = 0, currentEmojiType = 0;
const int TOTAL_EYES = 40;
String aiEmoji = "(^_^)", aiPhrase = "Привет! Коснись меня для новой шутки!";
bool autoAiGen = true;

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

int hunger = 80, happiness = 80, energy = 85;
unsigned long lastInteraction = 0, lastAutoAiTick = 0, lastWeatherUpdate = 0;
unsigned long lastNetAiCall = 0, lastTamaTick = 0, lastBlink = 0, lastSaverFrame = 0;
bool isBlinking = false, lastTouchState = false, longPressHandled = false;
unsigned long touchPressTime = 0, lastTapReleaseTime = 0;
int tapCount = 0;
int starX[25], starY[25], starSpeed[25];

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
  ledcWriteTone(BUZZER_PIN, freq); delay(duration); ledcWriteTone(BUZZER_PIN, 0);
#else
  ledcWriteTone(0, freq); delay(duration); ledcWriteTone(0, 0);
#endif
  delay(15);
}

void soundClick()  { playTone(900, 35); }
void soundFeed()   { playTone(440, 60); playTone(587, 60); playTone(784, 70); playTone(1047, 120); }
void soundPet()    { playTone(659, 65); playTone(831, 65); playTone(988, 85); playTone(831, 55); playTone(988, 130); }
void soundCharge() { int n[] = { 330, 440, 554, 659, 880, 1175 }; for (int i = 0; i < 6; i++) playTone(n[i], 50); }

void playScreenMelody(int mode) {
  if (mode == 0)      { playTone(523, 55); playTone(659, 55); playTone(784, 90); }
  else if (mode == 1) { playTone(784, 50); playTone(1047, 50); playTone(880, 50); playTone(1175, 90); }
  else if (mode == 2) { playTone(988, 55); playTone(1319, 65); playTone(1568, 110); }
  else if (mode == 3) { playTone(587, 50); playTone(740, 50); playTone(880, 55); playTone(1175, 100); }
  else if (mode == 4) { playTone(659, 65); playTone(587, 65); playTone(523, 65); playTone(659, 110); }
  else if (mode == 5) { playTone(440, 50); playTone(554, 50); playTone(659, 50); playTone(880, 60); playTone(659, 50); playTone(880, 110); }
  else if (mode == 6) { playTone(659, 90); playTone(523, 90); playTone(392, 90); playTone(262, 160); }
}
// =========================================================================
// ЧАСТЬ 2/12: WI-FI, ПОКАЗ IP НА ЭКРАНЕ И ПОИСК КООРДИНАТ ГОРОДА
// =========================================================================
void showConnectedIP() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_GREEN);
  tft.setTextSize(2);
  tft.setCursor(10, 50);
  tft.println("Wi-Fi Podklyuchen!");
  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(10, 90);
  tft.println(WiFi.localIP());
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(10, 125);
  tft.println("agusha.local");
  delay(2200);
}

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
    if (WiFi.status() == WL_CONNECTED) { showConnectedIP(); return; }
  }

  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; ++i) {
    if (WiFi.encryptionType(i) == WIFI_AUTH_OPEN && WiFi.SSID(i).length() > 0) {
      String openSSID = WiFi.SSID(i);
      tft.fillScreen(ST77XX_BLACK);
      tft.setCursor(10, 20); tft.println("Otkrytyi Wi-Fi:");
      tft.setCursor(10, 50); tft.println(openSSID);
      WiFi.begin(openSSID.c_str());
      int attempts = 0;
      while (WiFi.status() != WL_CONNECTED && attempts < 15) { delay(500); attempts++; }
      if (WiFi.status() == WL_CONNECTED) { showConnectedIP(); return; }
    }
  }

  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.softAP("DeskRobot_Setup", "");

  tft.fillScreen(ST77XX_BLUE);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 20); tft.println("Net Wi-Fi!");
  tft.setTextSize(1);
  tft.setCursor(10, 60); tft.println("Podklyuchis k Wi-Fi:");
  tft.setTextSize(2);
  tft.setCursor(10, 80); tft.println("DeskRobot_Setup");
  tft.setTextSize(1);
  tft.setCursor(10, 120); tft.println("Otkroy v brauzere:");
  tft.setTextSize(2);
  tft.setCursor(10, 140); tft.println("192.168.4.1");
}

void resolveCityCoords(const String& cityQuery) {
  if (WiFi.status() != WL_CONNECTED || cityQuery.length() == 0) return;
  WiFiClientSecure client; client.setInsecure(); HTTPClient http;
  http.setTimeout(4000); http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  String encoded = cityQuery;
  encoded.replace(" ", "%20");
  String url = String("https://") + "geocoding-api." + "open-meteo.com" + "/v1/search?name=" + encoded + "&count=1&language=en&format=json";

  if (http.begin(client, url)) {
    if (http.GET() == 200) {
      JSONVar res = JSON.parse(http.getString());
      if (JSON.typeof(res) != "undefined" && res.hasOwnProperty("results") && res["results"].length() > 0) {
        cityLat = String(double(res["results"][0]["latitude"]), 2);
        cityLon = String(double(res["results"][0]["longitude"]), 2);
        prefs.putString("lat", cityLat);
        prefs.putString("lon", cityLon);
      }
    }
    http.end();
  }
}
// =========================================================================
// ЧАСТЬ 3/12: ПОГОДА НА 3 ДНЯ И ГЕНЕРАЦИЯ ШУТОК / КАОМОДЗИ ОТ ИИ
// =========================================================================
void fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client; client.setInsecure(); HTTPClient http;
  http.setTimeout(4500); http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  String url = String("https://") + "api." + "open-meteo.com" + "/v1/forecast?latitude=" + cityLat + "&longitude=" + cityLon +
               "&current_weather=true&daily=weather_code,temperature_2m_max&timezone=auto&forecast_days=4";

  if (http.begin(client, url)) {
    if (http.GET() == 200) {
      JSONVar myObject = JSON.parse(http.getString());
      if (JSON.typeof(myObject) != "undefined") {
        currentTemp = double(myObject["current_weather"]["temperature"]);
        weatherCode = int(myObject["current_weather"]["weathercode"]);
        for (int i = 0; i < 3; i++) {
          String dateStr = (const char*)myObject["daily"]["time"][i + 1];
          forecast3[i].dayName = dateStr.substring(8, 10) + "." + dateStr.substring(5, 7);
          forecast3[i].tempMax = (int)round(double(myObject["daily"]["temperature_2m_max"][i + 1]));
          forecast3[i].code    = int(myObject["daily"]["weather_code"][i + 1]);
        }
        weatherLoaded = true;
      }
    }
    http.end();
  }
}

void cyclePresetCity() {
  presetCityIdx = (presetCityIdx + 1) % 4;
  cityName = presetCities[presetCityIdx];
  cityLat  = presetLats[presetCityIdx];
  cityLon  = presetLons[presetCityIdx];
  prefs.putInt("cityIdx", presetCityIdx);
  prefs.putString("city", cityName);
  prefs.putString("lat", cityLat);
  prefs.putString("lon", cityLon);
  weatherLoaded = false;
  fetchWeather();
}

void syncEyesWithEmoji(String em) {
  if (em.indexOf("<3") >= 0) { currentEyeStyle = 31; currentEmojiType = 1; }
  else if (em.indexOf("^_^") >= 0 || em.indexOf(":D") >= 0) { currentEyeStyle = 1; currentEmojiType = 0; }
  else if (em.indexOf(">_<") >= 0) { currentEyeStyle = 3; currentEmojiType = 4; }
  else if (em.indexOf(";_;") >= 0 || em.indexOf("T_T") >= 0) { currentEyeStyle = 4; currentEmojiType = 3; }
  else if (em.indexOf(";)") >= 0 || em.indexOf("^_~") >= 0) { currentEyeStyle = 5; currentEmojiType = 0; }
  else if (em.indexOf("O_O") >= 0) { currentEyeStyle = 11; currentEmojiType = 3; }
  else if (em.indexOf("-_-") >= 0) { currentEyeStyle = 12; currentEmojiType = 5; }
  else if (em.indexOf("$_$") >= 0) { currentEyeStyle = 15; currentEmojiType = 2; }
  else if (em.indexOf("*_*") >= 0) { currentEyeStyle = 30; currentEmojiType = 2; }
  else if (em.indexOf("B)") >= 0) { currentEyeStyle = 32; currentEmojiType = 5; }
  else if (em.indexOf("@_@") >= 0) { currentEyeStyle = 37; currentEmojiType = 3; }
  else if (em.indexOf(":V") >= 0) { currentEyeStyle = 39; currentEmojiType = 2; }
  else { currentEyeStyle = random(0, TOTAL_EYES); currentEmojiType = random(0, 6); }
}

void fetchAIPhrase() {
  bool updated = false;
  unsigned long now = millis();

  if (WiFi.status() == WL_CONNECTED && (lastNetAiCall == 0 || now - lastNetAiCall > 46000)) {
    lastNetAiCall = now;
    WiFiClientSecure client; client.setInsecure(); HTTPClient http;
    http.useHTTP10(true); http.setTimeout(4500); http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    String prompt = "Reply%20strictly%20as%20EMOJI%20%7C%20JOKE.%20EMOJI%20is%20one%20ASCII%20kaomoji%20like%20(^_^)%20or%20(*_*)%20or%20(O_O).%20JOKE%20is%20a%20short%20funny%20robot%20joke%20in%20Russian%20Cyrillic%20max%2070%20chars.";
    String url = String("https://") + "text." + "pollinations.ai/" + prompt + "?model=openai&seed=" + String(random(1, 999999));

    if (http.begin(client, url)) {
      if (http.GET() == 200) {
        String res = http.getString();
        res.trim(); res.replace("\n", " "); res.replace("\r", ""); res.replace("\"", "");
        int sep = res.indexOf('|');
        if (sep > 0 && sep < 18) {
          String em = res.substring(0, sep); em.trim();
          String ph = res.substring(sep + 1); ph.trim();
          bool hasCyr = (ph.indexOf((char)0xD0) >= 0 || ph.indexOf((char)0xD1) >= 0);
          if (em.length() > 0 && em.length() <= 14) aiEmoji = em;
          if (hasCyr && ph.length() > 4 && ph.length() <= 180) {
            aiPhrase = ph;
            updated = true;
            syncEyesWithEmoji(aiEmoji);
          }
        }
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
    WiFiClientSecure client; client.setInsecure(); HTTPClient http;
    http.useHTTP10(true); http.setTimeout(3500); http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    String url = String("https://") + "text." + "pollinations.ai/" + "Output%20ONLY%20one%20ASCII%20kaomoji%20face%20like%20(*_*)%20or%20(<3_<3).%20No%20words.?model=openai&seed=" + String(random(1, 999999));
    if (http.begin(client, url)) {
      if (http.GET() == 200) {
        String res = http.getString(); res.trim();
        if (res.length() >= 2 && res.length() <= 14) {
          aiEmoji = res; syncEyesWithEmoji(aiEmoji); http.end(); return;
        }
      }
      http.end();
    }
  }
  aiEmoji = String(fallbackEmojis[fallbackIdx]);
  fallbackIdx = (fallbackIdx + 1) % 7;
  syncEyesWithEmoji(aiEmoji);
}
// =========================================================================
// ЧАСТЬ 4/12: ОТРИСОВКА ЦВЕТНЫХ ГЛАЗ (СТИЛИ 0–19 ИЗ 40)
// =========================================================================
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
      tft.fillCircle(60, 62, 14, ST77XX_RED); tft.fillCircle(84, 62, 14, ST77XX_RED);
      tft.fillTriangle(46, 67, 98, 67, 72, 99, ST77XX_RED);
      tft.fillCircle(156, 62, 14, ST77XX_RED); tft.fillCircle(180, 62, 14, ST77XX_RED);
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
      tft.fillCircle(lx, cy, 30, ST77XX_WHITE); tft.fillCircle(rx, cy, 30, ST77XX_WHITE);
      tft.fillCircle(lx, cy, 12, ST77XX_BLACK); tft.fillCircle(rx, cy, 12, ST77XX_BLACK);
      break;
    case 12:
      tft.fillRoundRect(42, 66, 60, 14, 5, ST77XX_ORANGE);
      tft.fillRoundRect(138, 66, 60, 14, 5, ST77XX_ORANGE);
      break;
    case 13:
      tft.fillCircle(lx, cy, 26, ST77XX_CYAN); tft.fillCircle(lx, cy, 10, ST77XX_BLACK);
      tft.fillRoundRect(138, 66, 60, 14, 5, ST77XX_CYAN);
      break;
    case 14:
      for (int i = -3; i <= 3; i++) {
        tft.drawLine(50 + i, 50, 94 + i, 94, ST77XX_RED); tft.drawLine(94 + i, 50, 50 + i, 94, ST77XX_RED);
        tft.drawLine(146 + i, 50, 190 + i, 94, ST77XX_RED); tft.drawLine(190 + i, 50, 146 + i, 94, ST77XX_RED);
      }
      break;
    case 15:
      tft.setTextColor(ST77XX_GREEN); tft.setTextSize(6);
      tft.setCursor(55, 49); tft.print("$"); tft.setCursor(151, 49); tft.print("$");
      break;
    case 16:
      tft.fillTriangle(lx, 40, 52, 90, 92, 90, ST77XX_YELLOW); tft.fillTriangle(lx, 102, 52, 54, 92, 54, ST77XX_YELLOW);
      tft.fillTriangle(rx, 40, 148, 90, 188, 90, ST77XX_YELLOW); tft.fillTriangle(rx, 102, 148, 54, 188, 54, ST77XX_YELLOW);
      break;
    case 17:
      tft.fillRoundRect(44, 48, 56, 48, 10, ST77XX_CYAN);
      tft.fillCircle(rx, cy, 26, ST77XX_DARKGREY); tft.fillCircle(rx, cy, 14, ST77XX_RED); tft.fillCircle(rx, cy, 5, ST77XX_YELLOW);
      break;
    case 18:
      tft.fillRect(36, 50, 72, 42, ST77XX_BLUE); tft.fillRect(132, 50, 72, 42, ST77XX_BLUE);
      tft.fillRect(108, 58, 24, 8, ST77XX_WHITE);
      tft.drawRect(36, 50, 72, 42, ST77XX_WHITE); tft.drawRect(132, 50, 72, 42, ST77XX_WHITE);
      tft.drawLine(45, 59, 65, 79, ST77XX_CYAN); tft.drawLine(141, 59, 161, 79, ST77XX_CYAN);
      break;
    case 19:
      for (int r = 28; r > 4; r -= 8) {
        tft.drawCircle(lx, cy, r, ST77XX_MAGENTA);
        tft.drawCircle(rx, cy, r, ST77XX_MAGENTA);
      }
      break;
// =========================================================================
// ЧАСТЬ 5/12: ОТРИСОВКА ЦВЕТНЫХ ГЛАЗ (СТИЛИ 20–39 ИЗ 40)
// =========================================================================
    case 20:
      tft.fillCircle(lx, cy, 28, ST77XX_CYAN); tft.fillCircle(rx, cy, 28, ST77XX_CYAN);
      tft.fillRect(40, 39, 65, 34, ST77XX_BLACK); tft.fillRect(135, 39, 65, 34, ST77XX_BLACK);
      tft.drawLine(44, 73, 100, 73, ST77XX_WHITE); tft.drawLine(140, 73, 196, 73, ST77XX_WHITE);
      break;
    case 21:
      tft.fillRoundRect(46, 42, 52, 60, 22, ST77XX_YELLOW); tft.fillRoundRect(142, 42, 52, 60, 22, ST77XX_YELLOW);
      tft.fillRoundRect(68, 48, 8, 48, 4, ST77XX_BLACK); tft.fillRoundRect(164, 48, 8, 48, 4, ST77XX_BLACK);
      break;
    case 22:
      tft.fillCircle(lx, cy, 28, ST77XX_MAGENTA); tft.fillCircle(rx, cy, 28, ST77XX_MAGENTA);
      tft.fillCircle(lx, cy, 15, ST77XX_BLACK); tft.fillCircle(rx, cy, 15, ST77XX_BLACK);
      tft.fillCircle(62, 60, 7, ST77XX_WHITE); tft.fillCircle(80, 80, 4, ST77XX_WHITE);
      tft.fillCircle(158, 60, 7, ST77XX_WHITE); tft.fillCircle(176, 80, 4, ST77XX_WHITE);
      break;
    case 23:
      tft.fillTriangle(48, 44, 96, 44, lx, cy, ST77XX_CYAN); tft.fillTriangle(48, 100, 96, 100, lx, cy, ST77XX_CYAN);
      tft.fillTriangle(144, 44, 192, 44, rx, cy, ST77XX_CYAN); tft.fillTriangle(144, 100, 192, 100, rx, cy, ST77XX_CYAN);
      break;
    case 24:
      tft.fillRoundRect(32, 58, 176, 28, 12, ST77XX_RED);
      tft.fillRect(45, 66, 40, 6, ST77XX_YELLOW);
      break;
    case 25:
      tft.fillRect(48, 48, 48, 48, ST77XX_GREEN); tft.fillRect(144, 48, 48, 48, ST77XX_GREEN);
      tft.fillRect(64, 64, 16, 16, ST77XX_BLACK); tft.fillRect(160, 64, 16, 16, ST77XX_BLACK);
      break;
    case 26:
      tft.fillRoundRect(46, 46, 52, 52, 18, ST77XX_CYAN); tft.fillRoundRect(142, 46, 52, 52, 18, ST77XX_CYAN);
      tft.fillCircle(82, 80, 10, ST77XX_BLACK); tft.fillCircle(158, 80, 10, ST77XX_BLACK);
      tft.fillRoundRect(34, 98, 26, 10, 5, ST77XX_MAGENTA); tft.fillRoundRect(180, 98, 26, 10, 5, ST77XX_MAGENTA);
      break;
    case 27:
      tft.fillCircle(lx, 66, 28, ST77XX_GREEN); tft.fillCircle(rx, 66, 28, ST77XX_GREEN);
      tft.fillCircle(lx, 74, 20, ST77XX_BLACK); tft.fillCircle(rx, 74, 20, ST77XX_BLACK);
      tft.fillRect(40, 66, 65, 35, ST77XX_BLACK); tft.fillRect(135, 66, 65, 35, ST77XX_BLACK);
      break;
    case 28:
      tft.fillCircle(lx, cy, 30, ST77XX_YELLOW); tft.fillCircle(lx, cy, 10, ST77XX_BLACK);
      tft.fillCircle(rx, cy, 16, ST77XX_YELLOW); tft.fillCircle(rx, cy, 6, ST77XX_BLACK);
      break;
    case 29:
      tft.drawCircle(lx, cy, 28, ST77XX_GREEN); tft.drawLine(lx - 34, cy, lx + 34, cy, ST77XX_GREEN);
      tft.drawLine(lx, cy - 34, lx, cy + 34, ST77XX_GREEN); tft.fillCircle(lx, cy, 6, ST77XX_RED);
      tft.drawCircle(rx, cy, 28, ST77XX_GREEN); tft.drawLine(rx - 34, cy, rx + 34, cy, ST77XX_GREEN);
      tft.drawLine(rx, cy - 34, rx, cy + 34, ST77XX_GREEN); tft.fillCircle(rx, cy, 6, ST77XX_RED);
      break;
    case 30:
      tft.fillCircle(lx, cy + 8, 22, ST77XX_RED); tft.fillTriangle(lx - 22, cy + 8, lx + 22, cy + 8, lx, 34, ST77XX_RED);
      tft.fillCircle(lx, cy + 10, 11, ST77XX_YELLOW);
      tft.fillCircle(rx, cy + 8, 22, ST77XX_RED); tft.fillTriangle(rx - 22, cy + 8, rx + 22, cy + 8, rx, 34, ST77XX_RED);
      tft.fillCircle(rx, cy + 10, 11, ST77XX_YELLOW);
      break;
    case 31:
      tft.fillCircle(60, 62, 15, ST77XX_MAGENTA); tft.fillCircle(84, 62, 15, ST77XX_MAGENTA);
      tft.fillTriangle(45, 67, 99, 67, 72, 101, ST77XX_MAGENTA); tft.fillCircle(56, 58, 4, ST77XX_WHITE);
      tft.fillCircle(156, 62, 15, ST77XX_MAGENTA); tft.fillCircle(180, 62, 15, ST77XX_MAGENTA);
      tft.fillTriangle(141, 67, 195, 67, 168, 101, ST77XX_MAGENTA); tft.fillCircle(152, 58, 4, ST77XX_WHITE);
      break;
    case 32:
      tft.drawRoundRect(30, 44, 180, 56, 14, ST77XX_DARKGREY);
      tft.fillTriangle(32, 48, 40, 26, 56, 44, ST77XX_DARKGREY); tft.fillTriangle(208, 48, 200, 26, 184, 44, ST77XX_DARKGREY);
      tft.fillTriangle(48, 68, 102, 78, 52, 84, ST77XX_WHITE); tft.fillTriangle(192, 68, 138, 78, 188, 84, ST77XX_WHITE);
      break;
    case 33:
      tft.fillTriangle(38, 46, 104, 76, 72, 104, ST77XX_GREEN); tft.fillTriangle(38, 46, 78, 42, 104, 76, ST77XX_GREEN);
      tft.fillTriangle(202, 46, 136, 76, 168, 104, ST77XX_GREEN); tft.fillTriangle(202, 46, 162, 42, 136, 76, ST77XX_GREEN);
      tft.fillCircle(64, 64, 4, ST77XX_BLACK); tft.fillCircle(176, 64, 4, ST77XX_BLACK);
      break;
    case 34:
      tft.fillRoundRect(44, 42, 56, 60, 16, ST77XX_CYAN); tft.fillCircle(60, 56, 7, ST77XX_WHITE);
      tft.drawLine(115, 36, 215, 96, ST77XX_DARKGREY); tft.drawLine(115, 37, 215, 97, ST77XX_DARKGREY);
      tft.fillRoundRect(138, 46, 60, 48, 14, ST77XX_DARKGREY); tft.drawRoundRect(138, 46, 60, 48, 14, ST77XX_WHITE);
      break;
    case 35:
      tft.drawRect(36, 44, 72, 56, ST77XX_WHITE); tft.drawRect(37, 45, 70, 54, ST77XX_WHITE);
      tft.drawRect(132, 44, 72, 56, ST77XX_WHITE); tft.drawRect(133, 45, 70, 54, ST77XX_WHITE);
      tft.fillRect(108, 66, 24, 6, ST77XX_WHITE);
      tft.fillCircle(lx, cy, 10, ST77XX_CYAN); tft.fillCircle(rx, cy, 10, ST77XX_CYAN);
      break;
    case 36:
      for (int cx : {72, 168}) {
        tft.fillCircle(cx, 62, 24, ST77XX_WHITE); tft.fillRect(cx - 24, 62, 48, 30, ST77XX_WHITE);
        tft.fillTriangle(cx - 24, 92, cx - 8, 92, cx - 16, 82, ST77XX_BLACK);
        tft.fillTriangle(cx + 8, 92, cx + 24, 92, cx + 16, 82, ST77XX_BLACK);
        tft.fillCircle(cx - 8, 60, 5, ST77XX_BLACK); tft.fillCircle(cx + 8, 60, 5, ST77XX_BLACK);
      }
      break;
    case 37:
      for (int cx : {72, 168}) {
        tft.fillCircle(cx, 92, 6, ST77XX_CYAN); tft.drawCircle(cx, 92, 16, ST77XX_CYAN);
        tft.drawCircle(cx, 92, 26, ST77XX_CYAN); tft.fillRect(cx - 32, 94, 64, 30, ST77XX_BLACK);
      }
      break;
    case 38:
      for (int bx : {40, 136}) {
        tft.drawRect(bx, 52, 58, 38, ST77XX_WHITE); tft.fillRect(bx + 58, 62, 6, 18, ST77XX_WHITE);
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
// =========================================================================
// ЧАСТЬ 6/12: ПЕРЕНОС КИРИЛЛИЦЫ И ЭКРАНЫ 0, 1, 2 (ГЛАЗА, КАОМОДЗИ, ЭМОДЗИ)
// =========================================================================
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
        u8g2_gfx.setCursor(startX, startY + line * lineHeight);
        u8g2_gfx.print(currentLine.substring(0, lastSpace));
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

void drawEyesOnlyScreen(bool blink) {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_DARKGREY);
  tft.setTextSize(1);
  tft.setCursor(16, 10); tft.print("GLAZA");
  tft.setCursor(192, 10); tft.print(currentEyeStyle + 1); tft.print("/40");

  drawEyesByStyle(currentEyeStyle, blink);

  uint16_t mouthColor = (hunger < 30 || happiness < 30) ? ST77XX_RED : ST77XX_CYAN;
  if (happiness >= 50 && hunger >= 40) {
    tft.drawCircle(120, 152, 26, mouthColor);
    tft.fillRect(88, 122, 64, 32, ST77XX_BLACK);
  } else {
    tft.drawCircle(120, 182, 22, mouthColor);
    tft.fillRect(88, 182, 64, 26, ST77XX_BLACK);
  }

  tft.setTextColor(ST77XX_DARKGREY);
  tft.setCursor(28, 222);
  tft.print("1x: Glaza | 2x: Ekran");
}

void drawKaomojiScreen() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_DARKGREY);
  tft.setTextSize(1);
  tft.setCursor(86, 12); tft.print("KAOMOJI AI");

  tft.setTextColor(ST77XX_YELLOW);
  int sz = (aiEmoji.length() <= 5) ? 5 : 4;
  tft.setTextSize(sz);
  int charW = sz * 6;
  int x = max(6, (240 - (int)aiEmoji.length() * charW) / 2);
  tft.setCursor(x, 102);
  tft.print(aiEmoji);

  tft.setTextSize(1);
  tft.setTextColor(ST77XX_DARKGREY);
  tft.setCursor(26, 222);
  tft.print("1x: Novoe | 2x: Ekran");
}

void drawEmojiScreen() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_DARKGREY);
  tft.setTextSize(1);
  tft.setCursor(92, 12); tft.print("EMOJI AI");

  int cx = 120, cy = 120, r = 62;
  tft.fillCircle(cx, cy, r, ST77XX_YELLOW);
  tft.drawCircle(cx, cy, r, ST77XX_ORANGE);

  if (currentEmojiType == 1) {
    tft.fillCircle(96, 102, 11, ST77XX_RED); tft.fillCircle(112, 102, 11, ST77XX_RED);
    tft.fillTriangle(85, 106, 123, 106, 104, 126, ST77XX_RED);
    tft.fillCircle(128, 102, 11, ST77XX_RED); tft.fillCircle(144, 102, 11, ST77XX_RED);
    tft.fillTriangle(117, 106, 155, 106, 136, 126, ST77XX_RED);
  } else if (currentEmojiType == 2) {
    tft.fillTriangle(102, 88, 90, 114, 114, 114, ST77XX_RED);
    tft.fillTriangle(138, 88, 126, 114, 150, 114, ST77XX_RED);
  } else if (currentEmojiType == 3) {
    tft.fillCircle(98, 102, 12, ST77XX_WHITE); tft.fillCircle(98, 102, 5, ST77XX_BLACK);
    tft.fillCircle(142, 102, 12, ST77XX_WHITE); tft.fillCircle(142, 102, 5, ST77XX_BLACK);
    tft.fillCircle(cx, cy + 28, 14, ST77XX_BLACK);
    tft.setTextColor(ST77XX_DARKGREY);
    tft.setCursor(26, 222); tft.print("1x: Novyi | 2x: Ekran");
    return;
  } else if (currentEmojiType == 5) {
    tft.fillRect(82, 94, 32, 18, ST77XX_BLACK);
    tft.fillRect(126, 94, 32, 18, ST77XX_BLACK);
    tft.fillRect(114, 98, 12, 4, ST77XX_BLACK);
  } else {
    tft.fillCircle(98, 102, 9, ST77XX_BLACK);
    tft.fillCircle(142, 102, 9, ST77XX_BLACK);
  }

  for (int i = -2; i <= 2; i++) tft.drawCircle(cx, cy + 4, 34 + i, ST77XX_BLACK);
  tft.fillRect(cx - 40, cy - 34, 80, 42, ST77XX_YELLOW);

  tft.setTextColor(ST77XX_DARKGREY);
  tft.setCursor(26, 222);
  tft.print("1x: Novyi | 2x: Ekran");
}
// =========================================================================
// ЧАСТЬ 7/12: ЭКРАНЫ 3 И 4 (ШУТКИ ИИ НА КИРИЛЛИЦЕ И ПОГОДА НА 3 ДНЯ)
// =========================================================================
void drawJokesScreen() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(1);
  tft.setCursor(86, 12);
  tft.print("SHUTKI AI");

  tft.drawRoundRect(12, 30, 216, 178, 12, ST77XX_CYAN);
  drawWrappedCyrillicText(aiPhrase, 22, 54, 196, 7, 21);

  tft.setTextColor(ST77XX_DARKGREY);
  tft.setCursor(20, 222);
  tft.print("1x: Shutka | 2x: Ekran");
}

void drawWeatherScreen() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setTextSize(2);
  tft.setCursor(16, 12);
  tft.println(cityName);

  tft.drawLine(16, 36, 224, 36, ST77XX_DARKGREY);

  if (!weatherLoaded) {
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(20, 95);
    tft.println("Zagruzka...");
    return;
  }

  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(4);
  tft.setCursor(20, 48);
  tft.print(currentTemp, 1);
  tft.setTextSize(2);
  tft.print(" C");

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(20, 88);
  if (weatherCode == 0) tft.println("Yasno");
  else if (weatherCode <= 3) tft.println("Oblachno");
  else if (weatherCode <= 67) tft.println("Dozhd");
  else if (weatherCode <= 77 || weatherCode == 85 || weatherCode == 86) tft.println("Sneg");
  else tft.println("Pasmurno");

  tft.drawRoundRect(12, 120, 216, 86, 8, ST77XX_DARKGREY);
  tft.drawLine(84, 120, 84, 206, ST77XX_DARKGREY);
  tft.drawLine(156, 120, 156, 206, ST77XX_DARKGREY);

  for (int i = 0; i < 3; i++) {
    int colX = 18 + i * 72;
    tft.setTextSize(1);
    tft.setTextColor(ST77XX_YELLOW);
    tft.setCursor(colX + 10, 130);
    tft.print(forecast3[i].dayName);

    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(colX + 8, 152);
    if (forecast3[i].code == 0) tft.print("Yasno");
    else if (forecast3[i].code <= 3) tft.print("Oblach.");
    else if (forecast3[i].code <= 67) tft.print("Dozhd");
    else if (forecast3[i].code <= 77 || forecast3[i].code == 85 || forecast3[i].code == 86) tft.print("Sneg");
    else tft.print("Pasmur.");

    tft.setTextSize(2);
    tft.setTextColor(ST77XX_CYAN);
    tft.setCursor(colX + 8, 178);
    tft.print(forecast3[i].tempMax);
    tft.print("C");
  }

  tft.setTextColor(ST77XX_DARKGREY);
  tft.setTextSize(1);
  tft.setCursor(14, 222);
  tft.print("1x: Obnov | Uderzh: Gorod");
}
// =========================================================================
// ЧАСТЬ 8/12: ЭКРАНЫ 5 И 6 (ТАМАГОЧИ, СКРИНСЕЙВЕР И ПЕРЕРИСОВКА)
// =========================================================================
void drawTamagotchiScreen() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_MAGENTA);
  tft.setTextSize(2);
  tft.setCursor(52, 10);
  tft.println("TAMAGOTCHI");

  uint16_t petColor = (hunger < 30 || energy < 25) ? ST77XX_RED : ST77XX_GREEN;
  tft.fillRoundRect(92, 36, 56, 46, 10, petColor);
  tft.fillTriangle(92, 40, 100, 24, 110, 36, petColor);
  tft.fillTriangle(148, 40, 140, 24, 130, 36, petColor);
  tft.fillCircle(108, 56, 4, ST77XX_BLACK);
  tft.fillCircle(132, 56, 4, ST77XX_BLACK);

  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);

  tft.setCursor(18, 94); tft.print("EDA: "); tft.print(hunger); tft.print("%");
  tft.drawRect(82, 92, 140, 10, ST77XX_WHITE);
  tft.fillRect(84, 94, map(hunger, 0, 100, 0, 136), 6, ST77XX_ORANGE);

  tft.setCursor(18, 116); tft.print("RADOST: "); tft.print(happiness); tft.print("%");
  tft.drawRect(82, 114, 140, 10, ST77XX_WHITE);
  tft.fillRect(84, 116, map(happiness, 0, 100, 0, 136), 6, ST77XX_GREEN);

  tft.setCursor(18, 138); tft.print("ENERGIYA: "); tft.print(energy); tft.print("%");
  tft.drawRect(82, 136, 140, 10, ST77XX_WHITE);
  tft.fillRect(84, 138, map(energy, 0, 100, 0, 136), 6, ST77XX_CYAN);

  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(14, 168); tft.print("1x: Pogladit | 3x: Zaryadit");
  tft.setCursor(14, 184); tft.print("Uderzh: Pokormit | 2x: Ekran");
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
  tft.setCursor(75, 100);
  if (weatherLoaded) {
    tft.print(currentTemp, 1);
    tft.print(" C");
  } else {
    tft.print("Z-z-z...");
  }
  tft.setTextColor(ST77XX_DARKGREY);
  tft.setTextSize(1);
  tft.setCursor(66, 135);
  tft.print(WiFi.localIP().toString());
}

void redrawCurrentScreen() {
  if (currentMode == 0) drawEyesOnlyScreen(false);
  else if (currentMode == 1) drawKaomojiScreen();
  else if (currentMode == 2) drawEmojiScreen();
  else if (currentMode == 3) drawJokesScreen();
  else if (currentMode == 4) drawWeatherScreen();
  else if (currentMode == 5) drawTamagotchiScreen();
}
// =========================================================================
// ЧАСТЬ 9/12: ВЕБ-ПУЛЬТ УПРАВЛЕНИЯ И НАСТРОЕК (HTML-СТРАНИЦА)
// =========================================================================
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

void saveTamaProgress() {
  static unsigned long lastTamaSave = 0;
  if (millis() - lastTamaSave < 5000) return;
  lastTamaSave = millis();
  prefs.putInt("hunger", hunger);
  prefs.putInt("happy", happiness);
  prefs.putInt("energy", energy);
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<style>body{font-family:sans-serif;background:#121212;color:#fff;padding:16px;text-align:center;}";
  html += "input,button{width:92%;max-width:320px;padding:11px;margin:6px 0;border-radius:8px;border:none;font-size:15px;font-weight:bold;cursor:pointer;}";
  html += "input{background:#263238;color:#fff;font-weight:normal;}";
  html += ".card{background:#1e1e1e;padding:14px;border-radius:12px;margin:12px auto;max-width:350px;}</style></head><body>";
  html += "<h2>🤖 Настольный Робот</h2>";

  html += "<div class='card'><h3>Экраны (7 режимов)</h3>";
  html += "<a href='/action?do=m0'><button style='background:#00bcd4;color:#000;'>👀 1. Глаза (" + String(currentEyeStyle + 1) + "/40)</button></a>";
  html += "<a href='/action?do=m1'><button style='background:#ffca28;color:#000;'>( ^_^ ) 2. Каомодзи</button></a>";
  html += "<a href='/action?do=m2'><button style='background:#ff7043;color:#fff;'>😊 3. Эмодзи</button></a>";
  html += "<a href='/action?do=m3'><button style='background:#29b6f6;color:#000;'>💬 4. Шутки ИИ</button></a>";
  html += "<a href='/action?do=m4'><button style='background:#66bb6a;color:#000;'>🌤 5. Погода (" + htmlEscape(cityName) + ")</button></a>";
  html += "<a href='/action?do=m5'><button style='background:#ab47bc;color:#fff;'>🐾 6. Тамагочи</button></a></div>";

  html += "<div class='card'><h3>Действия и ИИ</h3>";
  html += "<a href='/action?do=eye'><button style='background:#7e57c2;color:#fff;'>🔄 Следующие глаза</button></a>";
  html += "<a href='/action?do=joke'><button style='background:#0288d1;color:#fff;'>✨ Новая шутка + каомодзи ИИ</button></a>";
  html += "<a href='/action?do=autoai'><button style='background:" + String(autoAiGen ? "#00897b" : "#546e7a") + ";color:#fff;'>" +
          String(autoAiGen ? "🤖 Автосмена (48 сек): ВКЛ" : "⏸ Автосмена (48 сек): ВЫКЛ") + "</button></a></div>";

  html += "<div class='card'><h3>Тамагочи (3 мелодии)</h3>";
  html += "<a href='/action?do=feed'><button style='background:#ffa726;color:#000;'>🍎 Покормить (" + String(hunger) + "%)</button></a>";
  html += "<a href='/action?do=pet'><button style='background:#ec407a;color:#fff;'>💖 Погладить (" + String(happiness) + "%)</button></a>";
  html += "<a href='/action?do=charge'><button style='background:#26c6da;color:#000;'>⚡ Зарядить (" + String(energy) + "%)</button></a></div>";

  html += "<div class='card'><h3>Город погоды и Wi-Fi</h3>";
  html += "<form action='/save' method='POST'>";
  html += "<input type='text' name='city' placeholder='Город (напр. Magnitogorsk, Moscow)' value='" + htmlEscape(cityName) + "'><br>";
  html += "<input type='text' name='lat' placeholder='Широта (необязательно)' value='" + htmlEscape(cityLat) + "'><br>";
  html += "<input type='text' name='lon' placeholder='Долгота (необязательно)' value='" + htmlEscape(cityLon) + "'><br>";
  html += "<input type='text' name='ssid' placeholder='Имя Wi-Fi (SSID)' value='" + htmlEscape(savedSSID) + "'><br>";
  html += "<input type='password' name='pass' placeholder='Новый пароль Wi-Fi (если меняется)' value=''><br>";
  html += "<button type='submit' style='background:#00e676;color:#000;'>💾 Сохранить настройки</button>";
  html += "</form></div></body></html>";

  server.send(200, "text/html", html);
}
// =========================================================================
// ЧАСТЬ 10/12: ОБРАБОТЧИКИ СОХРАНЕНИЯ НАСТРОЕК И КНОПОК ВЕБ-ПУЛЬТА
// =========================================================================
void handleSave() {
  bool wifiChanged = false;
  if (server.hasArg("ssid") && server.arg("ssid") != savedSSID) {
    savedSSID = server.arg("ssid");
    prefs.putString("ssid", savedSSID);
    wifiChanged = true;
  }
  if (server.hasArg("pass") && server.arg("pass").length() > 0) {
    savedPASS = server.arg("pass");
    prefs.putString("pass", savedPASS);
    wifiChanged = true;
  }
  if (server.hasArg("city") && server.arg("city").length() > 0) {
    cityName = server.arg("city");
    prefs.putString("city", cityName);
    if (server.hasArg("lat") && server.arg("lat").length() > 0 && server.hasArg("lon") && server.arg("lon").length() > 0) {
      cityLat = server.arg("lat");
      cityLon = server.arg("lon");
      prefs.putString("lat", cityLat);
      prefs.putString("lon", cityLon);
    } else {
      resolveCityCoords(cityName);
    }
    weatherLoaded = false;
    fetchWeather();
    currentMode = 4;
    playScreenMelody(4);
    redrawCurrentScreen();
  }

  if (wifiChanged) {
    server.send(200, "text/html", "<html><body style='background:#121212;color:#fff;text-align:center;padding:50px;'><h2>Wi-Fi сохранён! Перезагрузка...</h2></body></html>");
    delay(1500);
    ESP.restart();
  } else {
    server.sendHeader("Location", "/");
    server.send(303);
  }
}

void handleAction() {
  String act = server.arg("do");
  unsigned long now = millis();
  lastInteraction = now;
  lastAutoAiTick  = now;

  if (act == "m0") { currentMode = 0; playScreenMelody(0); }
  else if (act == "m1") { currentMode = 1; playScreenMelody(1); }
  else if (act == "m2") { currentMode = 2; playScreenMelody(2); }
  else if (act == "m3") { currentMode = 3; playScreenMelody(3); }
  else if (act == "m4") { currentMode = 4; playScreenMelody(4); }
  else if (act == "m5") { currentMode = 5; playScreenMelody(5); }
  else if (act == "eye") {
    currentMode = 0;
    currentEyeStyle = (currentEyeStyle + 1) % TOTAL_EYES;
    soundClick();
  } else if (act == "joke") {
    fetchAIPhrase();
    currentMode = 3;
    playScreenMelody(3);
  } else if (act == "autoai") {
    autoAiGen = !autoAiGen;
    soundClick();
  } else if (act == "feed") {
    hunger = min(100, hunger + 25);
    happiness = min(100, happiness + 5);
    saveTamaProgress();
    currentMode = 5;
    soundFeed();
  } else if (act == "pet") {
    happiness = min(100, happiness + 20);
    saveTamaProgress();
    currentMode = 5;
    soundPet();
  } else if (act == "charge") {
    energy = min(100, energy + 30);
    saveTamaProgress();
    currentMode = 5;
    soundCharge();
  }

  redrawCurrentScreen();
  server.sendHeader("Location", "/");
  server.send(303);
}
// =========================================================================
// ЧАСТЬ 11/12: ИНИЦИАЛИЗАЦИЯ ДИСПЛЕЯ ST7789, ПАМЯТИ И WI-FI (SETUP)
// =========================================================================
void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  setupBuzzer();

  tft.init(240, 240, SPI_MODE2);
  tft.setRotation(2);
  tft.fillScreen(ST77XX_BLACK);

  u8g2_gfx.begin(tft);
  u8g2_gfx.setFont(u8g2_font_6x12_t_cyrillic);

  prefs.begin("robot", false);
  savedSSID     = prefs.getString("ssid", "");
  savedPASS     = prefs.getString("pass", "");
  cityName      = prefs.getString("city", "Magnitogorsk");
  cityLat       = prefs.getString("lat", "53.40");
  cityLon       = prefs.getString("lon", "58.97");
  presetCityIdx = prefs.getInt("cityIdx", 0);
  hunger        = prefs.getInt("hunger", 80);
  happiness     = prefs.getInt("happy", 80);
  energy        = prefs.getInt("energy", 85);

  for (int i = 0; i < 25; i++) {
    starX[i] = random(0, 240);
    starY[i] = random(0, 240);
    starSpeed[i] = random(2, 7);
  }

  playScreenMelody(0);
  connectWiFi();

  if (WiFi.status() == WL_CONNECTED) {
    MDNS.begin("agusha");
    MDNS.addService("http", "tcp", 80);
  }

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
  lastAutoAiTick    = now;
  lastInteraction   = now;
  redrawCurrentScreen();
}
// =========================================================================
// ЧАСТЬ 12/12: ГЛАВНЫЙ ЦИКЛ (LOOP), ТАПЫ И РАЗВЕДЁННЫЕ ТАЙМЕРЫ
// =========================================================================
void loop() {
  server.handleClient();
  unsigned long now = millis();

  bool touchState = digitalRead(TOUCH_PIN);
  if (touchState && !lastTouchState) {
    touchPressTime = now;
    longPressHandled = false;
  }

  // 1. ДОЛГОЕ УДЕРЖАНИЕ (> 800 мс)
  if (touchState && !longPressHandled && (now - touchPressTime > 800)) {
    longPressHandled = true;
    tapCount = 0;
    lastInteraction = now;
    lastAutoAiTick  = now;

    if (currentMode == 6) {
      currentMode = 0;
      playScreenMelody(0);
      redrawCurrentScreen();
    } else if (currentMode == 5) {
      hunger = min(100, hunger + 25);
      happiness = min(100, happiness + 5);
      saveTamaProgress();
      soundFeed();
      redrawCurrentScreen();
    } else if (currentMode == 4) {
      soundClick();
      cyclePresetCity();
      redrawCurrentScreen();
    } else {
      soundClick();
      aiEmoji = "(o_O)";
      aiPhrase = "Думаю над шуткой...";
      if (currentMode == 3) drawJokesScreen();
      fetchAIPhrase();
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

  // 2. РАЗБОР 1, 2 ИЛИ 3 КОРОТКИХ ТАПОВ
  if (tapCount > 0 && !touchState && (now - lastTapReleaseTime > 270)) {
    lastAutoAiTick = now;

    if (currentMode == 6) {
      currentMode = 0;
      playScreenMelody(0);
      redrawCurrentScreen();
    } else if (tapCount == 1) {
      if (currentMode == 0) {
        currentEyeStyle = (currentEyeStyle + 1) % TOTAL_EYES;
        happiness = min(100, happiness + 1);
        soundClick();
      } else if (currentMode == 1) {
        fetchAIEmojiOnly();
        soundClick();
      } else if (currentMode == 2) {
        currentEmojiType = (currentEmojiType + 1) % 6;
        soundClick();
      } else if (currentMode == 3) {
        aiPhrase = "Думаю над шуткой...";
        drawJokesScreen();
        fetchAIPhrase();
        soundClick();
      } else if (currentMode == 4) {
        weatherLoaded = false;
        drawWeatherScreen();
        fetchWeather();
        soundClick();
      } else if (currentMode == 5) {
        happiness = min(100, happiness + 20);
        saveTamaProgress();
        soundPet();
      }
      redrawCurrentScreen();
    } else if (tapCount == 2) {
      currentMode = (currentMode + 1) % 6;
      playScreenMelody(currentMode);
      redrawCurrentScreen();
    } else if (tapCount >= 3) {
      if (currentMode == 5) {
        energy = min(100, energy + 30);
        saveTamaProgress();
        soundCharge();
        redrawCurrentScreen();
      } else if (currentMode == 4) {
        soundClick();
        cyclePresetCity();
        redrawCurrentScreen();
      } else {
        currentMode = 5;
        playScreenMelody(5);
        redrawCurrentScreen();
      }
    }
    tapCount = 0;
  }

  // 3. АВТОСМЕНА ИИ-ШУТОК И ГЛАЗ РАЗ В 48 СЕКУНД (ДО УХОДА В СКРИНСЕЙВЕР)
  if (autoAiGen && currentMode <= 3 && (now - lastAutoAiTick >= 48000) && (now - lastInteraction < 80000)) {
    lastAutoAiTick = now;
    isBlinking = false;
    fetchAIPhrase();
    redrawCurrentScreen();
  }

  // 4. МОРГАНИЕ ГЛАЗ РАЗ В 4.5 СЕКУНДЫ
  if (currentMode == 0 && !isBlinking && (now - lastBlink > 4500)) {
    lastBlink = now;
    isBlinking = true;
    drawEyesOnlyScreen(true);
  }
  if (isBlinking && (now - lastBlink > 110)) {
    isBlinking = false;
    if (currentMode == 0) drawEyesOnlyScreen(false);
  }

  // 5. ПЕРЕХОД В СКРИНСЕЙВЕР ЧЕРЕЗ 90 СЕКУНД БЕЗДЕЙСТВИЯ
  if (currentMode != 6 && (now - lastInteraction > 90000)) {
    currentMode = 6;
    playScreenMelody(6);
  }

  // 6. АНИМАЦИЯ ЗВЁЗД СКРИНСЕЙВЕРА
  if (currentMode == 6 && (now - lastSaverFrame > 50)) {
    lastSaverFrame = now;
    updateScreensaver();
  }

  // 7. ЖИЗНЕННЫЙ ЦИКЛ ТАМАГОЧИ (РАЗ В 3 МИНУТЫ)
  if (now - lastTamaTick > 180000) {
    lastTamaTick = now;
    hunger = max(0, hunger - 3);
    happiness = max(0, happiness - 2);
    energy = max(0, energy - 2);
    saveTamaProgress();
    if (currentMode == 5) redrawCurrentScreen();
  }

  // 8. ОБНОВЛЕНИЕ ПОГОДЫ РАЗ В 30 МИНУТ
  if (now - lastWeatherUpdate > 1800000) {
    lastWeatherUpdate = now;
    fetchWeather();
    if (currentMode == 4) redrawCurrentScreen();
  }
}

