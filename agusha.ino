#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Arduino_JSON.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "time.h"
#include <math.h>
#include <initializer_list>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SDA_PIN 8
#define SCL_PIN 9
#define TOUCH_PIN 7
#define BUZZER_PIN 4

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;

String aiThought = "Думаю над шуткой...";
unsigned long lastAiUpdate = 0;

struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void startRpsGame();
void startDinoGame();
void startSpaceGame();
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
const unsigned char bmp_clear[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x03, 0xc0, 0x80, 0x00, 0x0f, 0xf0, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0xff, 0xff, 0x00, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x00, 0xff, 0xff, 0x00, 0x3e, 0xff, 0xff, 0x7c, 0x3e, 0xff, 0xff, 0x7c, 0x3e, 0xff, 0xff, 0x7c, 0x00, 0xff, 0xff, 0x00, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x00, 0xff, 0xff, 0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x01, 0x0f, 0xf0, 0x80, 0x00, 0x03, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_clouds[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00, 0x1f, 0xfc, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x3f, 0xff, 0x00, 0x00, 0x7f, 0xff, 0x80, 0x00, 0xff, 0xff, 0xc0, 0x00, 0xff, 0xff, 0xe0, 0x01, 0xff, 0xff, 0xf0, 0x03, 0xff, 0xff, 0xf8, 0x07, 0xff, 0xff, 0xfc, 0x07, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xfe, 0x0f, 0xff, 0xff, 0xfe, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xfe, 0x07, 0xff, 0xff, 0xfc, 0x03, 0xff, 0xff, 0xf8, 0x00, 0xff, 0xff, 0xe0, 0x00, 0x3f, 0xff, 0x80, 0x00, 0x0f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_rain[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00, 0x1f, 0xfc, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x7f, 0xff, 0x80, 0x00, 0xff, 0xff, 0xc0, 0x01, 0xff, 0xff, 0xf0, 0x03, 0xff, 0xff, 0xf8, 0x07, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xfe, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xfe, 0x07, 0xff, 0xff, 0xfc, 0x03, 0xff, 0xff, 0xf8, 0x00, 0xff, 0xff, 0xe0, 0x00, 0x3f, 0xff, 0x80, 0x00, 0x0f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x0c, 0x00, 0x00, 0x60, 0x0c, 0x00, 0x00, 0xe0, 0x1c, 0x00, 0x00, 0xc0, 0x18, 0x00, 0x03, 0x80, 0x70, 0x00, 0x03, 0x80, 0x70, 0x00, 0x03, 0x00, 0x60, 0x00, 0x02, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char mini_sun[] PROGMEM = { 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x10, 0x08, 0x04, 0x20, 0x03, 0xc0, 0x27, 0xe4, 0x07, 0xe0, 0x07, 0xe0, 0x27, 0xe4, 0x03, 0xc0, 0x04, 0x20, 0x10, 0x08, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00 };
const unsigned char mini_cloud[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x07, 0xe0, 0x0f, 0xf0, 0x1f, 0xf8, 0x1f, 0xf8, 0x3f, 0xfc, 0x3f, 0xfc, 0x7f, 0xfe, 0x3f, 0xfe, 0x1f, 0xfc, 0x0f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char mini_rain[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x07, 0xe0, 0x0f, 0xf0, 0x1f, 0xf8, 0x1f, 0xf8, 0x3f, 0xfc, 0x3f, 0xfc, 0x7f, 0xfe, 0x3f, 0xfe, 0x1f, 0xfc, 0x00, 0x00, 0x44, 0x44, 0x22, 0x22, 0x11, 0x11 };
const unsigned char bmp_tiny_drop[] PROGMEM = { 0x10, 0x38, 0x7c, 0xfe, 0xfe, 0x7c, 0x38, 0x00 };
const unsigned char bmp_heart[] PROGMEM = { 0x00, 0x00, 0x0c, 0x60, 0x1e, 0xf0, 0x3f, 0xf8, 0x7f, 0xfc, 0x7f, 0xfc, 0x7f, 0xfc, 0x3f, 0xf8, 0x1f, 0xf0, 0x0f, 0xe0, 0x07, 0xc0, 0x03, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_zzz[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7e, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_anger[] PROGMEM = { 0x00, 0x00, 0x11, 0x10, 0x2a, 0x90, 0x44, 0x40, 0x80, 0x20, 0x80, 0x20, 0x44, 0x40, 0x2a, 0x90, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_question[] PROGMEM = { 0x00, 0x00, 0x03, 0xc0, 0x07, 0xe0, 0x0c, 0x30, 0x0c, 0x30, 0x00, 0x60, 0x01, 0xc0, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_star[] PROGMEM = { 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x03, 0xc0, 0x3f, 0xfc, 0x1f, 0xf8, 0x07, 0xe0, 0x0f, 0xf0, 0x0f, 0xf0, 0x1c, 0x38, 0x30, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_note[] PROGMEM = { 0x00, 0x00, 0x01, 0xf0, 0x01, 0xf8, 0x01, 0x98, 0x01, 0x80, 0x01, 0x80, 0x01, 0x80, 0x07, 0x80, 0x0f, 0x80, 0x0f, 0x80, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_horns[] PROGMEM = { 0x00, 0x00, 0x20, 0x04, 0x30, 0x0c, 0x38, 0x1c, 0x1c, 0x38, 0x1e, 0x78, 0x0f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
void playNote(int freq, int dur) {
  if (freq > 0) {
    ledcAttach(BUZZER_PIN, freq, 8);
    ledcWrite(BUZZER_PIN, 128);
    delay(dur);
    ledcWrite(BUZZER_PIN, 0);
    ledcDetach(BUZZER_PIN);
  } else {
    delay(dur);
  }
  delay(dur * 0.15);
}

void playHappySound() { playNote(988, 70); playNote(1319, 220); }
void playLevelUpMelody() { int n[] = { 1319, 1568, 2637, 2093, 2349, 3136 }; for (int i = 0; i < 6; i++) playNote(n[i], 65); }
void playSecretMelody() { int n[] = { 1568, 1480, 1245, 880, 831, 1319, 1661, 2093 }; for (int i = 0; i < 8; i++) playNote(n[i], 70); }
void playAngrySound() { playNote(440, 160); playNote(440, 160); playNote(440, 160); playNote(349, 120); playNote(523, 50); playNote(440, 200); }
void playSadSound() { playNote(494, 120); playNote(698, 120); playNote(698, 120); playNote(659, 120); playNote(587, 120); playNote(523, 220); }
void playSurprisedSound() { playNote(600, 50); playNote(1200, 50); playNote(1800, 90); }
void playMusicMelody() { int n[] = { 523, 659, 784, 1047, 784, 1047 }; for (int i = 0; i < 6; i++) playNote(n[i], 65); }
void playHourlyMelody() { playNote(659, 150); playNote(523, 150); playNote(587, 150); playNote(392, 280); }
void playTapSound() { playNote(850, 35); }

void playR2D2Sound() { int n[] = { 1800, 2400, 1400, 2900, 1600, 2200, 3100 }; for (int i = 0; i < 7; i++) playNote(n[i], 45); }
void playBatmanMelody() { int n[] = { 294, 294, 277, 277, 262, 262, 277, 277, 294 }; int d[] = { 90, 90, 90, 90, 90, 90, 90, 90, 240 }; for (int i = 0; i < 9; i++) playNote(n[i], d[i]); }
void playPiratesMelody() { int n[] = { 330, 392, 440, 440, 440, 494, 523, 523 }; int d[] = { 80, 80, 130, 130, 80, 80, 130, 180 }; for (int i = 0; i < 8; i++) playNote(n[i], d[i]); }
void playPacmanMelody() { int n[] = { 494, 988, 740, 622, 988, 740, 622 }; int d[] = { 75, 75, 75, 75, 50, 90, 160 }; for (int i = 0; i < 7; i++) playNote(n[i], d[i]); }
void playTetrisMelody() { int n[] = { 659, 494, 523, 587, 523, 494, 440 }; int d[] = { 130, 75, 75, 130, 75, 75, 160 }; for (int i = 0; i < 7; i++) playNote(n[i], d[i]); }
void playGhostMelody() { int n[] = { 440, 659, 587, 659, 784, 659 }; int d[] = { 130, 130, 130, 130, 130, 240 }; for (int i = 0; i < 6; i++) playNote(n[i], d[i]); }
void playLowBatSound() { playNote(880, 90); playNote(659, 90); playNote(440, 220); }

void playRandomMelody() {
  int r = random(0, 11);
  if (r == 0) playLevelUpMelody();
  else if (r == 1) playSecretMelody();
  else if (r == 2) playMusicMelody();
  else if (r == 3) playR2D2Sound();
  else if (r == 4) playBatmanMelody();
  else if (r == 5) playPiratesMelody();
  else if (r == 6) playPacmanMelody();
  else if (r == 7) playTetrisMelody();
  else if (r == 8) playGhostMelody();
  else if (r == 9) playHourlyMelody();
  else playHappySound();
}

int currentPage = 0, tapCounter = 0, lastChimeHour = -1;
bool highBrightness = true, lastPinState = false, isLongPressHandled = false;
unsigned long lastTapTime = 0, pressStartTime = 0, lastPageSwitch = 0, lastRandomMood = 0;
const unsigned long LONG_PRESS_TIME = 800, DOUBLE_TAP_DELAY = 250;

int rpsChoice = 0;
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

float dinoY = 0, dinoVy = 0, cactusX = 128;
int dinoScore = 0, dinoBest = 0;
bool dinoGameOver = false;

int shipLane = 0;
float meteorX = 128;
int meteorLane = 1, spaceScore = 0;
bool spaceGameOver = false;
#define MOOD_NORMAL       0
#define MOOD_HAPPY        1
#define MOOD_SURPRISED    2
#define MOOD_SLEEPY       3
#define MOOD_ANGRY        4
#define MOOD_SAD          5
#define MOOD_EXCITED      6
#define MOOD_LOVE         7
#define MOOD_SUSPICIOUS   8
#define MOOD_DEVIL        9
#define MOOD_CONFUSED     10
#define MOOD_DIZZY        11
#define MOOD_WINK         12
#define MOOD_COOL         13
#define MOOD_CRY          14
#define MOOD_HEART_EYES   15
#define MOOD_DEAD         16
#define MOOD_CYCLOPS      17
#define MOOD_SHY          18
#define MOOD_GLITCH       19
#define MOOD_FOCUSED      20
#define MOOD_CRAZY        21
#define MOOD_UWU          22
#define MOOD_MONEY        23
#define MOOD_DERP         24
#define MOOD_ROBOT        25
#define MOOD_HYPNO        26
#define MOOD_SQUINT       27
#define MOOD_SHOCKED      28
#define MOOD_ANIME_CRY    29
#define MOOD_SCANNER      30
#define MOOD_BLUSH_HAPPY  31
#define MOOD_MUSIC        32
#define MOOD_FIRE         33
#define MOOD_STAR_EYES    34
#define MOOD_LOADING      35
#define MOOD_MATRIX       36
#define MOOD_SMUG         37
#define MOOD_TIRED        38
#define MOOD_VAMPIRE      39
#define MOOD_CAT          40
#define MOOD_PIXEL        41
#define MOOD_BATMAN       42
#define MOOD_ALIEN        43
#define MOOD_PIRATE       44
#define MOOD_NERD         45
#define MOOD_GHOST        46
#define MOOD_WIFI_SEARCH  47
#define MOOD_BATTERY_LOW  48
#define MOOD_PACMAN       49
#define TOTAL_MOODS       50

int currentMood = MOOD_NORMAL;

#define CHAR_JOKER   0
#define CHAR_GRUMPY  1
#define CHAR_SLEEPY  2
#define CHAR_CYBORG  3

int robotCharacter = CHAR_JOKER;
int affectionLevel = 50;
unsigned long lastUserInteraction = 0;
unsigned long charBannerUntil = 0;

int pickMoodByCharacter() {
  int r = random(0, 100);
  if (robotCharacter == CHAR_JOKER) {
    int pool[] = { MOOD_HAPPY, MOOD_EXCITED, MOOD_UWU, MOOD_BLUSH_HAPPY, MOOD_CAT, MOOD_MUSIC, MOOD_WINK };
    if (r < 75) return pool[random(0, 7)];
  } else if (robotCharacter == CHAR_GRUMPY) {
    int pool[] = { MOOD_ANGRY, MOOD_SUSPICIOUS, MOOD_SMUG, MOOD_SQUINT, MOOD_DEVIL, MOOD_VAMPIRE };
    if (r < 75) return pool[random(0, 6)];
  } else if (robotCharacter == CHAR_SLEEPY) {
    int pool[] = { MOOD_SLEEPY, MOOD_TIRED, MOOD_SHY, MOOD_SAD, MOOD_NORMAL };
    if (r < 80) return pool[random(0, 5)];
  } else if (robotCharacter == CHAR_CYBORG) {
    int pool[] = { MOOD_ROBOT, MOOD_MATRIX, MOOD_SCANNER, MOOD_LOADING, MOOD_PIXEL, MOOD_HYPNO };
    if (r < 80) return pool[random(0, 6)];
  }
  return random(0, TOTAL_MOODS);
}

String city, countryCode, apiKey, wifiSsid, wifiPass, tzString;
unsigned long lastWeatherUpdate = 0;
float temperature = 0.0, feelsLike = 0.0;
int humidity = 0;
String weatherMain = "Loading", weatherDesc = "Wait...";

struct ForecastDay { String dayName; int temp; String iconType; };
ForecastDay fcast[3];
const char* ntpServer = "pool.ntp.org";

struct Eye {
  float x, y, w, h, targetX, targetY, targetW, targetH;
  float pupilX, pupilY, targetPupilX, targetPupilY;
  float velX, velY, velW, velH, pVelX, pVelY;
  float k = 0.12, d = 0.60, pk = 0.08, pd = 0.50;
  bool blinking;
  unsigned long lastBlink, nextBlinkTime;

  void init(float _x, float _y, float _w, float _h) {
    x = targetX = _x; y = targetY = _y; w = targetW = _w; h = targetH = _h;
    pupilX = targetPupilX = pupilY = targetPupilY = 0;
    nextBlinkTime = millis() + random(1000, 4000);
  }

  void update() {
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
#define CONFIG_AP_SSID "Agusha-Setup"
#define CONFIG_AP_PASS "12345678"
Preferences prefs;
WebServer configServer(80);
bool inConfigMode = false;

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

void loadConfig() {
  prefs.begin("agusha", true);
  wifiSsid       = prefs.getString("ssid", "");
  wifiPass       = prefs.getString("pass", "");
  city           = prefs.getString("city", "Magnitogorsk");
  tzString       = prefs.getString("tz", "YEKT-5");
  affectionLevel = prefs.getInt("affection", 50);
  prefs.end();
}

void saveConfig(const String& s, const String& p, const String& cty, const String& tz) {
  prefs.begin("agusha", false);
  prefs.putString("ssid", s);
  prefs.putString("pass", p);
  prefs.putString("city", cty);
  prefs.putString("tz", tz);
  prefs.end();
}

void saveAffection() {
  static unsigned long lastAffSave = 0;
  if (millis() - lastAffSave < 10000) return;
  lastAffSave = millis();
  prefs.begin("agusha", false);
  prefs.putInt("affection", affectionLevel);
  prefs.end();
}

void handleConfigRoot() {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<title>Agusha Config</title><style>body{font-family:sans-serif;max-width:420px;margin:30px auto;padding:24px;background:#0c1929;color:#e8f4fc;}";
  html += "input{width:100%;padding:10px;margin:6px 0;border:1px solid #2d4a6f;border-radius:6px;box-sizing:border-box;background:#1a2d47;color:#e8f4fc;}";
  html += "button{width:100%;padding:12px;background:#3498db;color:#fff;border:none;border-radius:6px;font-size:16px;margin-top:16px;}</style></head><body>";
  html += "<h1>Agusha Setup</h1><form action='/save' method='POST'>";
  html += "<label>WiFi SSID</label><input name='ssid' value='" + htmlEscape(wifiSsid) + "'>";
  html += "<label>WiFi Password</label><input name='pass' type='password' value=''>";
  html += "<label>City</label><input name='city' value='" + htmlEscape(city) + "'>";
  html += "<label>Timezone</label><input name='tz' value='" + htmlEscape(tzString) + "'>";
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
  display.clearDisplay();
  display.setFont(NULL);
  display.setCursor(0, 0);
  display.print("Config mode\n\nConnect to:\n");
  display.print(CONFIG_AP_SSID);
  display.print("\n\nThen open:\n192.168.4.1");
  display.display();
}

bool connectToBestOpenWiFi() {
  display.clearDisplay();
  display.setFont(NULL);
  display.setCursor(0, 10);
  display.print("Scanning 2.4G WiFi...");
  display.display();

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
    display.clearDisplay();
    display.setCursor(0, 5);
    display.print("Open ("); display.print(k + 1); display.print("/"); display.print(openCount); display.print("):");
    display.setCursor(0, 20);
    display.print(openSsid);
    display.display();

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
  "Мечтаю об электроовцах и новом дисплее.",
  "Мой процессор горячее, чем твой чай!",
  "Если я завис — я просто задумался о вечном.",
  "У меня 50 эмоций, а у тебя сколько?",
  "Сыграем в камень-ножницы-бумагу? Удерживай!",
  "За окном то ли снег, то ли пиксели падают...",
  "Я слежу за временем, чтобы ты не проспал!",
  "Бип-буп! Пора размять спину и попить воды.",
  "Мои глаза — два светодиода, полных интеллекта.",
  "Тройной тап сменит мой характер!"
};
int offlineThoughtIdx = 0;

uint8_t aiCatGrid[16][32];
bool hasAiCat = false;
int offlineArtIdx = 0;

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
  else if (temperature > 25) m = MOOD_EXCITED;
  else if (temperature < 5) m = MOOD_SLEEPY;
  currentMood = m;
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

String urlEncode(const String &str) {
  String encoded = "";
  char hex[] = "0123456789ABCDEF";
  for (size_t i = 0; i < str.length(); i++) {
    uint8_t c = (uint8_t)str[i];
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') encoded += (char)c;
    else if (c == ' ') encoded += "%20";
    else { encoded += '%'; encoded += hex[c >> 4]; encoded += hex[c & 0x0F]; }
  }
  return encoded;
}

String askPollinationsAI(String prompt, int timeoutMs) {
  if (WiFi.status() != WL_CONNECTED) return "";
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.useHTTP10(true);
  http.setTimeout(timeoutMs);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setUserAgent("Mozilla/5.0 (Windows NT 10.0; Win64; x64)");

  String url = String("https://") + "text." + "pollinations.ai/" + urlEncode(prompt) +
               "?seed=" + String(random(1, 999999));

  String result = "";
  if (http.begin(client, url)) {
    int httpCode = http.GET();
    if (httpCode == 200) {
      result = http.getString();
      result.trim();
      result.replace("\n", " ");
      result.replace("\r", "");
      result.replace("\"", "");
    } else {
      Serial.print("AI HTTP Error: ");
      Serial.println(httpCode);
    }
    http.end();
  }
  return result;
}

void fetchAiThought() {
  bool updatedFromNet = false;
  if (WiFi.status() == WL_CONNECTED) {
    struct tm t; int hour = getLocalTime(&t) ? t.tm_hour : 12;
    String role = "весёлый";
    if (robotCharacter == CHAR_GRUMPY) role = "ворчливый";
    else if (robotCharacter == CHAR_SLEEPY) role = "сонный";
    else if (robotCharacter == CHAR_CYBORG) role = "киборг";

    String prompt = "Ты " + role + " мини-робот Agusha. Сейчас " + String(hour) + "ч, погода " +
                    String((int)temperature) + "C. Напиши 1 смешную фразу на русском до 50 символов.";

    String text = askPollinationsAI(prompt, 12000);
    if (text.length() > 2 && text.length() < 160) { aiThought = text; updatedFromNet = true; }
  }
  if (!updatedFromNet) { aiThought = String(offlineThoughts[offlineThoughtIdx]); offlineThoughtIdx = (offlineThoughtIdx + 1) % 15; }
  if (currentPage == 6) { currentMood = pickMoodByCharacter(); playHappySound(); }
}

void fetchAiCatArt() {
  bool ok = false;
  int theme = random(0, 3);
  if (WiFi.status() == WL_CONNECTED) {
    String subject = "a cute pixel-art cat with ears and whiskers";
    if (theme == 1) subject = "a cute kawaii bunny, bear, or fox face with big eyes";
    else if (theme == 2) subject = "a cute expressive pixel-art smiley emoji face (happy, winking, or heart-eyes)";

    String prompt = "Draw " + subject + " on a 32x16 grid using ONLY '#' for white and '.' for black. "
                    "Output strictly 16 lines of 32 chars. No text.";
    String body = askPollinationsAI(prompt, 12000);
    if (body.length() > 100) {
      int row = 0, col = 0;
      memset(aiCatGrid, 0, sizeof(aiCatGrid));
      for (size_t i = 0; i < body.length() && row < 16; i++) {
        char c = body[i];
        if (c == '#' || c == '1' || c == '@' || c == '*') { if (col < 32) aiCatGrid[row][col++] = 1; }
        else if (c == '.' || c == '0' || c == '-' || c == '_') { if (col < 32) aiCatGrid[row][col++] = 0; }
        else if (c == '\n' || col == 32) { if (col > 8) { row++; col = 0; } }
      }
      if (row >= 10) ok = true;
    }
  }
  if (!ok) {
    const char* fallbackArts[3][16] = {
      {
        "................................",
        "......##................##......",
        ".....####..............####.....",
        ".....######..........######.....",
        ".....######################.....",
        "....########################....",
        "....####..############..####....",
        "....####..############..####....",
        "....########################....",
        "..######......####......######..",
        "....########..####..########....",
        "..##########..####..##########..",
        ".....########......########.....",
        "......####################......",
        "........################........",
        "................................"
      },
      {
        "................................",
        ".....####..............####.....",
        "....######............######....",
        "....###..##############..###....",
        ".....######################.....",
        "....########################....",
        "....####..############..####....",
        "....####..############..####....",
        "....#########......#########....",
        "....########..####..########....",
        "....#########......#########....",
        ".....##########..##########.....",
        "......#######......#######......",
        "........################........",
        "................................",
        "................................"
      },
      {
        "................................",
        "..........############..........",
        "........################........",
        ".......##################.......",
        "......####################......",
        "......####..########..####......",
        "......####..########..####......",
        "......####################......",
        "......####################......",
        "......###..##########..###......",
        "......####............####......",
        ".......#####........#####.......",
        "........################........",
        "..........############..........",
        "................................",
        "................................"
      }
    };
    for (int y = 0; y < 16; y++)
      for (int x = 0; x < 32; x++)
        aiCatGrid[y][x] = (fallbackArts[offlineArtIdx][y][x] == '#') ? 1 : 0;
    offlineArtIdx = (offlineArtIdx + 1) % 3;
  }
  hasAiCat = true;
  playHappySound();
}
void drawEyelidMask(float x, float y, float w, float h, int mood, bool isLeft) {
  int ix = (int)x, iy = (int)y, iw = (int)w, ih = (int)h;
  if (mood == MOOD_ANGRY) {
    if (isLeft) for (int i = 0; i < 16; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
    else        for (int i = 0; i < 16; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
  } else if (mood == MOOD_SAD || mood == MOOD_CRY || mood == MOOD_ANIME_CRY) {
    if (isLeft) for (int i = 0; i < 16; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
    else        for (int i = 0; i < 16; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
  } else if (mood == MOOD_HAPPY || mood == MOOD_LOVE || mood == MOOD_EXCITED || mood == MOOD_BLUSH_HAPPY || mood == MOOD_MUSIC) {
    display.fillRect(ix, iy + ih - 12, iw, 14, SSD1306_BLACK);
    display.fillCircle(ix + iw / 2, iy + ih + 6, iw / 1.3, SSD1306_BLACK);
  } else if (mood == MOOD_SLEEPY || mood == MOOD_TIRED) {
    display.fillRect(ix, iy, iw, ih / 2 + 2, SSD1306_BLACK);
  } else if (mood == MOOD_SUSPICIOUS || mood == MOOD_SMUG) {
    if (isLeft) display.fillRect(ix, iy, iw, ih / 2 - 2, SSD1306_BLACK);
    else        display.fillRect(ix, iy + ih - 8, iw, 8, SSD1306_BLACK);
  } else if (mood == MOOD_DEVIL || mood == MOOD_VAMPIRE) {
    if (isLeft) for (int i = 0; i < 14; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
    else        for (int i = 0; i < 14; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
    display.fillRect(ix, iy + ih - 8, iw, 10, SSD1306_BLACK);
  }
}

void drawUltraProEye(Eye& e, bool isLeft) {
  int ix = (int)e.x, iy = (int)e.y, iw = (int)e.w, ih = (int)e.h;
  if (iw <= 0 || ih <= 0) return;
  int r = (iw < 20) ? 3 : 8;
  display.fillRoundRect(ix, iy, iw, ih, r, SSD1306_WHITE);

  int pw = iw / 2.2, ph = ih / 2.2;
  int px = constrain(ix + iw / 2 + (int)e.pupilX - pw / 2, ix, ix + iw - pw);
  int py = constrain(iy + ih / 2 + (int)e.pupilY - ph / 2, iy, iy + ih - ph);
  display.fillRoundRect(px, py, pw, ph, r / 2, SSD1306_BLACK);

  if (iw > 15 && ih > 15) display.fillCircle(px + pw - 4, py + 4, 2, SSD1306_WHITE);
  drawEyelidMask(e.x, e.y, e.w, e.h, currentMood, isLeft);
}

void updatePhysicsAndMood() {
  unsigned long now = millis();
  breathVal = sin(now / 800.0) * 1.5;

  if (now > leftEye.nextBlinkTime && currentMood != MOOD_DEAD && currentMood != MOOD_HEART_EYES &&
      currentMood != MOOD_UWU && currentMood != MOOD_STAR_EYES && currentMood != MOOD_FIRE) {
    leftEye.blinking = rightEye.blinking = true;
    leftEye.lastBlink = now;
    leftEye.nextBlinkTime = now + (robotCharacter == CHAR_SLEEPY ? random(1000, 3000) : random(2000, 6000));
  }
  if (leftEye.blinking) {
    leftEye.targetH = rightEye.targetH = 2;
    if (now - leftEye.lastBlink > 120) leftEye.blinking = rightEye.blinking = false;
  }

  if (currentMood == MOOD_DIZZY) {
    float angle = now / 120.0;
    leftEye.targetPupilX = cos(angle) * 7;  leftEye.targetPupilY = sin(angle) * 7;
    rightEye.targetPupilX = -cos(angle) * 7; rightEye.targetPupilY = -sin(angle) * 7;
  } else if (currentMood == MOOD_DERP) {
    leftEye.targetPupilX = 8;  leftEye.targetPupilY = 2;
    rightEye.targetPupilX = -8; rightEye.targetPupilY = -2;
  } else if (currentMood == MOOD_SCANNER) {
    leftEye.targetPupilX = rightEye.targetPupilX = sin(now / 250.0) * 9;
    leftEye.targetPupilY = rightEye.targetPupilY = 0;
  } else if (currentMood == MOOD_MUSIC) {
    float bounce = sin(now / 140.0) * 5;
    leftEye.targetY = 14 + bounce; rightEye.targetY = 14 - bounce;
    leftEye.targetPupilX = rightEye.targetPupilX = 0;
  } else if (currentMood == MOOD_SMUG) {
    leftEye.targetPupilX = rightEye.targetPupilX = 6;
    leftEye.targetPupilY = rightEye.targetPupilY = -2;
  } else if (currentMood == MOOD_SHOCKED) {
    leftEye.targetPupilX = rightEye.targetPupilX = 0;
    leftEye.targetPupilY = rightEye.targetPupilY = 0;
  } else if (currentMood == MOOD_CRAZY && now - lastSaccade > 250) {
    lastSaccade = now;
    leftEye.targetPupilX = random(-8, 9);  leftEye.targetPupilY = random(-6, 7);
    rightEye.targetPupilX = random(-8, 9); rightEye.targetPupilY = random(-6, 7);
  } else if (!leftEye.blinking && now - lastSaccade > saccadeInterval) {
    lastSaccade = now;
    saccadeInterval = (robotCharacter == CHAR_JOKER) ? random(400, 1800) : random(700, 3500);
    int dir = random(0, 10);
    float lx = 0, ly = 0;
    if (dir == 4) { lx = -6; ly = -4; } else if (dir == 5) { lx = 6; ly = -4; }
    else if (dir == 6) { lx = -6; ly = 4; } else if (dir == 7) { lx = 6; ly = 4; }
    else if (dir == 8) { lx = 8; ly = 0; } else if (dir == 9) { lx = -8; ly = 0; }
    if (currentMood == MOOD_SHY) { lx = -7; ly = 4; }

    leftEye.targetPupilX = rightEye.targetPupilX = lx;
    leftEye.targetPupilY = rightEye.targetPupilY = ly;
    if (currentMood == MOOD_CYCLOPS) {
      leftEye.targetX = 42 + lx * 0.3; leftEye.targetY = 10 + ly * 0.3;
    } else {
      leftEye.targetX = 18 + lx * 0.3; leftEye.targetY = 14 + ly * 0.3;
      rightEye.targetX = 74 + lx * 0.3; rightEye.targetY = 14 + ly * 0.3;
    }
  }

  if (!leftEye.blinking) {
    float baseW = 36, baseH = 36 + breathVal;
    switch (currentMood) {
      case MOOD_HAPPY: case MOOD_LOVE: case MOOD_EXCITED: case MOOD_BLUSH_HAPPY: case MOOD_MUSIC:
        leftEye.targetW = rightEye.targetW = 40; leftEye.targetH = rightEye.targetH = 32; break;
      case MOOD_SURPRISED:
        leftEye.targetW = rightEye.targetW = 30; leftEye.targetH = rightEye.targetH = 45; break;
      case MOOD_SLEEPY: case MOOD_TIRED:
        leftEye.targetW = rightEye.targetW = 38; leftEye.targetH = rightEye.targetH = 26; break;
      case MOOD_ANGRY: case MOOD_DEVIL: case MOOD_VAMPIRE:
        leftEye.targetW = rightEye.targetW = 34; leftEye.targetH = rightEye.targetH = 30; break;
      case MOOD_SAD: case MOOD_CRY: case MOOD_ANIME_CRY:
        leftEye.targetW = rightEye.targetW = 34; leftEye.targetH = rightEye.targetH = 40; break;
      case MOOD_SUSPICIOUS: case MOOD_SMUG:
        leftEye.targetW = 36; leftEye.targetH = 20; rightEye.targetW = 36; rightEye.targetH = 38; break;
      case MOOD_CONFUSED:
        leftEye.targetW = 42; leftEye.targetH = 42; rightEye.targetW = 24; rightEye.targetH = 24; break;
      case MOOD_WINK:
        leftEye.targetW = 40; leftEye.targetH = 14; rightEye.targetW = 38; rightEye.targetH = 38; break;
      case MOOD_COOL:
        leftEye.targetW = rightEye.targetW = 44; leftEye.targetH = rightEye.targetH = 24; break;
      case MOOD_CYCLOPS:
        leftEye.targetW = 46; leftEye.targetH = 46; rightEye.targetW = 0; rightEye.targetH = 0; break;
      case MOOD_SHY: case MOOD_CAT:
        leftEye.targetW = rightEye.targetW = 32; leftEye.targetH = rightEye.targetH = 30; break;
      case MOOD_GLITCH:
        leftEye.targetW = random(20, 44); leftEye.targetH = random(12, 42);
        rightEye.targetW = random(20, 44); rightEye.targetH = random(12, 42);
        leftEye.targetX = 18 + random(-4, 5); rightEye.targetX = 74 + random(-4, 5); break;
      case MOOD_FOCUSED: case MOOD_SCANNER:
        leftEye.targetW = rightEye.targetW = 40; leftEye.targetH = rightEye.targetH = 14; break;
      case MOOD_SQUINT:
        leftEye.targetW = rightEye.targetW = 42; leftEye.targetH = rightEye.targetH = 8; break;
      case MOOD_CRAZY:
        leftEye.targetW = 44; leftEye.targetH = 44; rightEye.targetW = 22; rightEye.targetH = 22; break;
      default:
        leftEye.targetW = rightEye.targetW = baseW; leftEye.targetH = rightEye.targetH = baseH; break;
    }
  }
  leftEye.update();
  rightEye.update();
}
void drawCharBannerIfActive() {
  if (millis() < charBannerUntil) {
    display.fillRect(0, 52, 128, 12, SSD1306_BLACK);
    display.drawRect(0, 52, 128, 12, SSD1306_WHITE);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
    u8g2_for_adafruit_gfx.setCursor(6, 61);
    if (robotCharacter == CHAR_JOKER)  u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВЕСЕЛЬЧАК");
    if (robotCharacter == CHAR_GRUMPY) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВОРЧУН");
    if (robotCharacter == CHAR_SLEEPY) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: СОНЯ");
    if (robotCharacter == CHAR_CYBORG) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: КИБОРГ");
  }
}

void drawEmoPage() {
  updatePhysicsAndMood();
  unsigned long now = millis();

  if (currentMood == MOOD_LOVE || currentMood == MOOD_BLUSH_HAPPY) display.drawBitmap(56, 0, bmp_heart, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_SLEEPY || currentMood == MOOD_TIRED) display.drawBitmap(110, 0, bmp_zzz, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_ANGRY) display.drawBitmap(56, 0, bmp_anger, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_CONFUSED || currentMood == MOOD_DIZZY || currentMood == MOOD_DERP) display.drawBitmap(56, 0, bmp_question, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_EXCITED || currentMood == MOOD_COOL || currentMood == MOOD_MONEY) display.drawBitmap(56, 0, bmp_star, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_HAPPY || currentMood == MOOD_UWU || currentMood == MOOD_MUSIC) display.drawBitmap(110, 0, bmp_note, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_DEVIL || currentMood == MOOD_VAMPIRE) display.drawBitmap(56, 0, bmp_horns, 16, 16, SSD1306_WHITE);

  if (currentMood == MOOD_LOVE) {
    display.fillRoundRect(16, 14, 40, 38, 12, SSD1306_WHITE);
    display.fillRoundRect(72, 14, 40, 38, 12, SSD1306_WHITE);
    for (int cx : {36, 92}) {
      display.fillCircle(cx - 5, 30, 5, SSD1306_BLACK); display.fillCircle(cx + 5, 30, 5, SSD1306_BLACK);
      display.fillTriangle(cx - 10, 32, cx + 10, 32, cx, 43, SSD1306_BLACK);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_DEVIL) {
    display.fillRoundRect(18, 18, 36, 30, 8, SSD1306_WHITE);
    display.fillRoundRect(74, 18, 36, 30, 8, SSD1306_WHITE);
    for (int i = 0; i < 12; i++) {
      display.drawLine(18, 18 + i, 54, 12 + i, SSD1306_BLACK);
      display.drawLine(74, 12 + i, 110, 18 + i, SSD1306_BLACK);
    }
    display.fillRoundRect(33, 24, 6, 20, 3, SSD1306_BLACK);
    display.fillRoundRect(89, 24, 6, 20, 3, SSD1306_BLACK);
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_FOCUSED) {
    for (int cx : {36, 92}) {
      display.drawRoundRect(cx - 20, 18, 40, 28, 6, SSD1306_WHITE);
      display.drawCircle(cx + (int)leftEye.pupilX, 32, 7, SSD1306_WHITE);
      display.drawLine(cx - 12, 32, cx + 12, 32, SSD1306_WHITE);
      display.drawLine(cx, 22, cx, 42, SSD1306_WHITE);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_EXCITED) {
    for (int cx : {36, 92}) {
      display.fillCircle(cx, 32, 19, SSD1306_WHITE);
      display.fillCircle(cx, 32, 11, SSD1306_BLACK);
      display.fillCircle(cx - 4, 27, 3, SSD1306_WHITE);
      display.fillCircle(cx + 5, 36, 2, SSD1306_WHITE);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_BATMAN) {
    display.fillTriangle(12, 22, 16, 4, 26, 18, SSD1306_WHITE);
    display.fillTriangle(116, 22, 112, 4, 102, 18, SSD1306_WHITE);
    display.drawRoundRect(12, 16, 104, 34, 10, SSD1306_WHITE);
    display.fillTriangle(20, 28, 52, 34, 22, 38, SSD1306_WHITE);
    display.fillTriangle(108, 28, 76, 34, 106, 38, SSD1306_WHITE);
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_ALIEN) {
    display.fillTriangle(14, 18, 54, 34, 34, 50, SSD1306_WHITE);
    display.fillTriangle(14, 18, 38, 16, 54, 34, SSD1306_WHITE);
    display.fillTriangle(114, 18, 74, 34, 94, 50, SSD1306_WHITE);
    display.fillTriangle(114, 18, 90, 16, 74, 34, SSD1306_WHITE);
    display.fillCircle(28, 26, 2, SSD1306_BLACK);
    display.fillCircle(100, 26, 2, SSD1306_BLACK);
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_PIRATE) {
    drawUltraProEye(leftEye, true);
    display.drawLine(64, 12, 124, 44, SSD1306_WHITE);
    display.drawLine(64, 13, 124, 45, SSD1306_WHITE);
    display.fillRoundRect(74, 18, 38, 28, 10, SSD1306_WHITE);
    display.drawRoundRect(76, 20, 34, 24, 8, SSD1306_BLACK);
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_NERD) {
    display.drawRect(12, 14, 44, 36, SSD1306_WHITE);
    display.drawRect(13, 15, 42, 34, SSD1306_WHITE);
    display.drawRect(72, 14, 44, 36, SSD1306_WHITE);
    display.drawRect(73, 15, 42, 34, SSD1306_WHITE);
    display.fillRect(56, 26, 16, 4, SSD1306_WHITE);
    display.fillCircle(34 + (int)leftEye.pupilX, 32 + (int)leftEye.pupilY, 6, SSD1306_WHITE);
    display.fillCircle(94 + (int)rightEye.pupilX, 32 + (int)rightEye.pupilY, 6, SSD1306_WHITE);
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_GHOST) {
    int dy = sin(now / 180.0) * 4;
    for (int cx : {36, 92}) {
      display.fillCircle(cx, 26 + dy, 14, SSD1306_WHITE);
      display.fillRect(cx - 14, 26 + dy, 28, 18, SSD1306_WHITE);
      display.fillTriangle(cx - 14, 44 + dy, cx - 5, 44 + dy, cx - 9, 38 + dy, SSD1306_BLACK);
      display.fillTriangle(cx + 5, 44 + dy, cx + 14, 44 + dy, cx + 9, 38 + dy, SSD1306_BLACK);
      display.fillCircle(cx - 4, 25 + dy, 3, SSD1306_BLACK);
      display.fillCircle(cx + 4, 25 + dy, 3, SSD1306_BLACK);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_WIFI_SEARCH) {
    int wave = (now / 150) % 4;
    for (int cx : {36, 92}) {
      display.fillCircle(cx, 44, 4, SSD1306_WHITE);
      for (int w = 1; w <= wave; w++) display.drawCircle(cx, 44, w * 7, SSD1306_WHITE);
      display.fillRect(cx - 22, 45, 44, 19, SSD1306_BLACK);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_BATTERY_LOW) {
    bool blink = (now / 300) % 2 == 0;
    for (int bx : {16, 74}) {
      display.drawRect(bx, 20, 36, 22, SSD1306_WHITE);
      display.fillRect(bx + 36, 26, 4, 10, SSD1306_WHITE);
      if (blink) display.fillRect(bx + 4, 24, 7, 14, SSD1306_WHITE);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_PACMAN) {
    int mouth = abs((int)((now / 80) % 16) - 8) * 2;
    for (int cx : {36, 92}) {
      display.fillCircle(cx, 32, 17, SSD1306_WHITE);
      display.fillTriangle(cx, 32, cx + 20, 32 - mouth, cx + 20, 32 + mouth, SSD1306_BLACK);
      display.fillCircle(cx - 2, 22, 2, SSD1306_BLACK);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_HEART_EYES) {
    int pulse = (sin(now / 150.0) > 0) ? 2 : 0;
    display.fillCircle(28, 26, 10 + pulse, SSD1306_WHITE); display.fillCircle(44, 26, 10 + pulse, SSD1306_WHITE);
    display.fillTriangle(18, 29, 54, 29, 36, 48 + pulse, SSD1306_WHITE);
    display.fillCircle(84, 26, 10 + pulse, SSD1306_WHITE); display.fillCircle(100, 26, 10 + pulse, SSD1306_WHITE);
    display.fillTriangle(74, 29, 110, 29, 92, 48 + pulse, SSD1306_WHITE);
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_DEAD) {
    for (int k = -2; k <= 2; k++) {
      display.drawLine(20 + k, 18, 50 + k, 46, SSD1306_WHITE); display.drawLine(50 + k, 18, 20 + k, 46, SSD1306_WHITE);
      display.drawLine(76 + k, 18, 106 + k, 46, SSD1306_WHITE); display.drawLine(106 + k, 18, 76 + k, 46, SSD1306_WHITE);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_UWU) {
    for (int k = -1; k <= 1; k++) {
      display.drawLine(22, 20 + k, 48, 32 + k, SSD1306_WHITE); display.drawLine(48, 32 + k, 22, 44 + k, SSD1306_WHITE);
      display.drawLine(106, 20 + k, 80, 32 + k, SSD1306_WHITE); display.drawLine(80, 32 + k, 106, 44 + k, SSD1306_WHITE);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_MONEY) {
    display.setFont(&FreeSansBold18pt7b); display.setTextColor(SSD1306_WHITE);
    display.setCursor(26, 44); display.print("$"); display.setCursor(82, 44); display.print("$");
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_ROBOT) {
    display.drawRoundRect(12, 20, 104, 22, 6, SSD1306_WHITE);
    int scanX = 18 + (int)((sin(now / 200.0) + 1.0) * 38);
    display.fillRoundRect(scanX, 24, 18, 14, 3, SSD1306_WHITE);
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_HYPNO) {
    int phase = (now / 80) % 6;
    for (int r = 18 - phase; r > 2; r -= 6) {
      display.drawCircle(36, 32, r, SSD1306_WHITE); display.drawCircle(92, 32, r, SSD1306_WHITE);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_SHOCKED) {
    display.fillCircle(36, 32, 20, SSD1306_WHITE); display.fillCircle(92, 32, 20, SSD1306_WHITE);
    display.fillCircle(36 + random(-1, 2), 32, 4, SSD1306_BLACK);
    display.fillCircle(92 + random(-1, 2), 32, 4, SSD1306_BLACK);
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_STAR_EYES) {
    int s = (sin(now / 150.0) > 0) ? 2 : 0;
    for (int cx : {36, 92}) {
      display.fillTriangle(cx, 12 - s, cx - 14 - s, 42 + s, cx + 14 + s, 42 + s, SSD1306_WHITE);
      display.fillTriangle(cx, 48 + s, cx - 14 - s, 20 - s, cx + 14 + s, 20 - s, SSD1306_WHITE);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_FIRE) {
    int f = (now / 70) % 5;
    for (int cx : {36, 92}) {
      display.fillCircle(cx, 38, 14, SSD1306_WHITE);
      display.fillTriangle(cx - 14, 38, cx + 14, 38, cx + random(-4, 5), 12 + f, SSD1306_WHITE);
      display.fillCircle(cx, 40, 6, SSD1306_BLACK);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_LOADING) {
    float a = now / 100.0;
    for (int cx : {36, 92}) {
      display.drawCircle(cx, 32, 16, SSD1306_WHITE);
      display.fillCircle(cx + cos(a) * 11, 32 + sin(a) * 11, 4, SSD1306_WHITE);
      display.fillCircle(cx + cos(a - 0.8) * 11, 32 + sin(a - 0.8) * 11, 2, SSD1306_WHITE);
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_MATRIX) {
    for (int cx : {18, 74}) {
      display.drawRect(cx, 14, 36, 36, SSD1306_WHITE);
      for (int col = 0; col < 5; col++) {
        int drop = ((now / 45) + col * 9) % 30;
        display.fillRect(cx + 4 + col * 6, 16 + drop, 3, 5, SSD1306_WHITE);
      }
    }
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_PIXEL) {
    display.fillRect(18, 16, 34, 34, SSD1306_WHITE); display.fillRect(76, 16, 34, 34, SSD1306_WHITE);
    display.fillRect(28 + (int)leftEye.pupilX, 26 + (int)leftEye.pupilY, 14, 14, SSD1306_BLACK);
    display.fillRect(86 + (int)rightEye.pupilX, 26 + (int)rightEye.pupilY, 14, 14, SSD1306_BLACK);
    drawCharBannerIfActive(); return;
  }
  if (currentMood == MOOD_CYCLOPS) {
    rightEye.w = rightEye.targetW = 0;
    drawUltraProEye(leftEye, true);
    drawCharBannerIfActive(); return;
  }

  drawUltraProEye(leftEye, true);
  drawUltraProEye(rightEye, false);

  if (currentMood == MOOD_COOL) {
    display.fillRect(14, 18, 44, 18, SSD1306_WHITE); display.fillRect(70, 18, 44, 18, SSD1306_WHITE);
    display.fillRect(56, 20, 16, 4, SSD1306_WHITE);
    display.drawLine(18, 22, 26, 30, SSD1306_BLACK); display.drawLine(74, 22, 82, 30, SSD1306_BLACK);
  } else if (currentMood == MOOD_CRY) {
    int dropY = (now / 40) % 20;
    display.fillCircle(24, 44 + dropY, 2, SSD1306_WHITE);
    display.fillCircle(104, 44 + ((dropY + 10) % 20), 2, SSD1306_WHITE);
  } else if (currentMood == MOOD_ANIME_CRY) {
    int offset = (now / 50) % 4;
    display.fillRect(22, 44, 5, 20, SSD1306_WHITE); display.fillRect(101, 44, 5, 20, SSD1306_WHITE);
    for (int y = 46 + offset; y < 64; y += 6) {
      display.drawLine(22, y, 26, y, SSD1306_BLACK); display.drawLine(101, y, 105, y, SSD1306_BLACK);
    }
  } else if (currentMood == MOOD_SHY || currentMood == MOOD_BLUSH_HAPPY) {
    for (int x = 18; x <= 34; x += 6) display.drawLine(x, 54, x + 3, 49, SSD1306_WHITE);
    for (int x = 90; x <= 106; x += 6) display.drawLine(x, 54, x + 3, 49, SSD1306_WHITE);
  } else if (currentMood == MOOD_WINK) {
    display.fillRect(16, 26, 42, 16, SSD1306_BLACK);
  } else if (currentMood == MOOD_TIRED) {
    display.drawLine(20, 46, 50, 46, SSD1306_WHITE); display.drawLine(24, 49, 46, 49, SSD1306_WHITE);
    display.drawLine(78, 46, 108, 46, SSD1306_WHITE); display.drawLine(82, 49, 104, 49, SSD1306_WHITE);
  } else if (currentMood == MOOD_VAMPIRE) {
    display.fillTriangle(48, 52, 54, 52, 51, 61, SSD1306_WHITE);
    display.fillTriangle(74, 52, 80, 52, 77, 61, SSD1306_WHITE);
  } else if (currentMood == MOOD_CAT) {
    display.drawCircle(60, 54, 4, SSD1306_WHITE); display.drawCircle(68, 54, 4, SSD1306_WHITE);
    display.fillRect(56, 49, 17, 5, SSD1306_BLACK);
  }
  drawCharBannerIfActive();
}
void drawForecastPage() {
  display.fillRect(0, 0, 128, 16, SSD1306_WHITE);
  display.setFont(NULL); display.setTextColor(SSD1306_BLACK);
  display.setCursor(20, 4); display.print("3-DAY FORECAST");
  display.setTextColor(SSD1306_WHITE);
  display.drawLine(42, 16, 42, 64, SSD1306_WHITE);
  display.drawLine(85, 16, 85, 64, SSD1306_WHITE);
  for (int i = 0; i < 3; i++) {
    int centerX = i * 43 + 21;
    display.setFont(NULL);
    String d = fcast[i].dayName.isEmpty() ? "Wait" : fcast[i].dayName;
    display.setCursor(centerX - (d.length() * 3), 20); display.print(d);
    display.drawBitmap(centerX - 8, 28, getMiniIcon(fcast[i].iconType), 16, 16, SSD1306_WHITE);
    display.setFont(&FreeSansBold9pt7b);
    int16_t x1, y1; uint16_t w, h;
    display.getTextBounds(String(fcast[i].temp).c_str(), 0, 0, &x1, &y1, &w, &h);
    display.setCursor(centerX - (w / 2) - 2, 60); display.print(fcast[i].temp);
    display.fillCircle(centerX + (w / 2) + 1, 52, 2, SSD1306_WHITE);
  }
}

void drawClock() {
  struct tm t;
  if (!getLocalTime(&t)) { display.setFont(NULL); display.setCursor(30, 30); display.print("Syncing..."); return; }
  String ampm = (t.tm_hour >= 12) ? "PM" : "AM";
  int h12 = t.tm_hour % 12; if (h12 == 0) h12 = 12;
  display.setTextColor(SSD1306_WHITE); display.setFont(NULL); display.setTextSize(1);
  display.setCursor(114, 0); display.print(ampm);
  display.setFont(&FreeSansBold18pt7b);
  char timeStr[6]; sprintf(timeStr, "%02d:%02d", h12, t.tm_min);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(timeStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 42); display.print(timeStr);
  display.setFont(&FreeSans9pt7b);
  char dateStr[20]; strftime(dateStr, 20, "%a, %b %d", &t);
  display.getTextBounds(dateStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 62); display.print(dateStr);
}

int currentSaver = 0;
unsigned long lastSaverSwitch = 0;
float flakeX[25], flakeY[25], flakeSpeed[25]; bool flakesInit = false;
int matrixDrops[16]; bool matrixInit = false;
float starX[30], starY[30], starZ[30]; bool starsInit = false;
float dvdX = 20, dvdY = 15, dvdVx = 1.6, dvdVy = 1.2;

void drawScreensaverPage() {
  unsigned long now = millis();
  if (now - lastSaverSwitch > 15000) { currentSaver = (currentSaver + 1) % 10; lastSaverSwitch = now; }

  if (currentSaver == 0) {
    if (!flakesInit) { for (int i = 0; i < 25; i++) { flakeX[i] = random(0, 128); flakeY[i] = random(0, 64); flakeSpeed[i] = random(5, 18) / 10.0; } flakesInit = true; }
    for (int i = 0; i < 25; i++) {
      flakeY[i] += flakeSpeed[i]; flakeX[i] += sin(flakeY[i] / 10.0) * 0.3;
      if (flakeY[i] > 64) { flakeY[i] = 0; flakeX[i] = random(0, 128); }
      if (flakeSpeed[i] > 1.3) display.fillCircle((int)flakeX[i], (int)flakeY[i], 1, SSD1306_WHITE);
      else display.drawPixel((int)flakeX[i], (int)flakeY[i], SSD1306_WHITE);
    }
  } else if (currentSaver == 1) {
    if (!matrixInit) { for (int i = 0; i < 16; i++) matrixDrops[i] = random(-64, 0); matrixInit = true; }
    display.setFont(NULL); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
    for (int i = 0; i < 16; i++) {
      matrixDrops[i] += 3; if (matrixDrops[i] > 72) matrixDrops[i] = random(-30, 0);
      for (int tail = 0; tail < 4; tail++) {
        int y = matrixDrops[i] - tail * 8;
        if (y >= 0 && y < 64) { display.setCursor(i * 8, y); display.print((char)random(48, 91)); }
      }
    }
  } else if (currentSaver == 2) {
    if (!starsInit) { for (int i = 0; i < 30; i++) { starX[i] = random(-64, 64); starY[i] = random(-32, 32); starZ[i] = random(1, 64); } starsInit = true; }
    for (int i = 0; i < 30; i++) {
      starZ[i] -= 1.8; if (starZ[i] <= 1) { starX[i] = random(-64, 64); starY[i] = random(-32, 32); starZ[i] = 64; }
      int sx = 64 + (int)((starX[i] / starZ[i]) * 45.0), sy = 32 + (int)((starY[i] / starZ[i]) * 45.0);
      if (sx >= 0 && sx < 128 && sy >= 0 && sy < 64) {
        if (starZ[i] < 22) display.fillCircle(sx, sy, 1, SSD1306_WHITE); else display.drawPixel(sx, sy, SSD1306_WHITE);
      }
    }
  } else if (currentSaver == 3) {
    dvdX += dvdVx; dvdY += dvdVy;
    if (dvdX <= 0 || dvdX >= 86) dvdVx = -dvdVx; if (dvdY <= 0 || dvdY >= 48) dvdVy = -dvdVy;
    display.fillRoundRect((int)dvdX, (int)dvdY, 42, 16, 4, SSD1306_WHITE);
    display.setFont(NULL); display.setTextColor(SSD1306_BLACK);
    display.setCursor((int)dvdX + 4, (int)dvdY + 4); display.print("AGUSHA");
    display.setTextColor(SSD1306_WHITE);
  } else if (currentSaver == 4) {
    display.drawCircle(64, 32, 30, SSD1306_WHITE); display.drawCircle(64, 32, 18, SSD1306_WHITE); display.drawCircle(64, 32, 6, SSD1306_WHITE);
    float angle = millis() / 400.0;
    display.drawLine(64, 32, 64 + (int)(cos(angle) * 30), 32 + (int)(sin(angle) * 30), SSD1306_WHITE);
    if ((millis() / 300) % 2 == 0) { display.fillCircle(78, 22, 2, SSD1306_WHITE); display.fillCircle(48, 42, 2, SSD1306_WHITE); }
  } else if (currentSaver == 5) {
    display.drawCircle(64, 32, 30, SSD1306_WHITE);
    struct tm t;
    if (getLocalTime(&t)) {
      float secA = (t.tm_sec - 15) * PI / 30.0, minA = (t.tm_min - 15) * PI / 30.0, hrA = ((t.tm_hour % 12) - 3 + t.tm_min / 60.0) * PI / 6.0;
      display.drawLine(64, 32, 64 + cos(secA) * 25, 32 + sin(secA) * 25, SSD1306_WHITE);
      display.drawLine(64, 32, 64 + cos(minA) * 21, 32 + sin(minA) * 21, SSD1306_WHITE);
      display.drawLine(64, 32, 64 + cos(hrA) * 14, 32 + sin(hrA) * 14, SSD1306_WHITE);
    }
  } else if (currentSaver == 6) {
    int scan = (now / 15) % 128;
    display.drawLine(0, 56, 128, 56, SSD1306_WHITE);
    display.fillTriangle(scan - 4, 56, scan, 44, scan + 4, 56, SSD1306_WHITE);
    int beat = (sin(now / 160.0) > 0.6) ? 2 : 0;
    display.fillCircle(14, 10, 4 + beat, SSD1306_WHITE); display.fillCircle(21, 10, 4 + beat, SSD1306_WHITE);
    display.fillTriangle(10, 11, 25, 11, 17, 19 + beat, SSD1306_WHITE);
  } else if (currentSaver == 7) {
    for (int i = 0; i < 20; i++) {
      int rx = (i * 19 + (now / 12)) % 128;
      int ry = (i * 13 + (now / 8)) % 64;
      display.drawLine(rx, ry, rx - 3, ry + 6, SSD1306_WHITE);
    }
    if ((now / 100) % 45 == 0) display.drawRect(0, 0, 128, 64, SSD1306_WHITE);
  } else if (currentSaver == 8) {
    for (int b = 0; b < 16; b++) {
      int bh = 8 + (int)((sin(now / 130.0 + b * 0.7) + 1.0) * 24);
      display.fillRect(b * 8 + 1, 64 - bh, 6, bh, SSD1306_WHITE);
    }
  } else if (currentSaver == 9) {
    for (int i = 0; i < 36; i++) {
      float a = i * 0.35 + now / 300.0;
      float r = i * 0.85;
      display.fillCircle(64 + cos(a) * r, 32 + sin(a) * r, 1, SSD1306_WHITE);
    }
  }

  if (currentSaver != 3 && currentSaver != 5 && currentSaver != 8) {
    struct tm t;
    if (getLocalTime(&t)) {
      char timeStr[6]; sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
      display.fillRoundRect(34, 20, 60, 24, 4, SSD1306_BLACK);
      display.drawRoundRect(34, 20, 60, 24, 4, SSD1306_WHITE);
      display.setFont(&FreeSansBold9pt7b); display.setTextColor(SSD1306_WHITE);
      display.setCursor(41, 38); display.print(timeStr);
    }
  }
}
void drawWeatherCard() {
  if (WiFi.status() != WL_CONNECTED) { display.setFont(NULL); display.setCursor(0, 0); display.print("No WiFi"); return; }
  display.drawBitmap(96, 0, getBigIcon(weatherMain), 32, 32, SSD1306_WHITE);
  display.setFont(&FreeSansBold9pt7b);
  String c = city; c.toUpperCase();
  display.setCursor(0, 14);
  if (c.length() > 9) c = c.substring(0, 8) + ".";
  display.print(c);
  display.setFont(&FreeSansBold18pt7b);
  int tempInt = (int)temperature;
  display.setCursor(0, 48); display.print(tempInt);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(String(tempInt).c_str(), 0, 48, &x1, &y1, &w, &h);
  display.fillCircle(x1 + w + 5, 26, 4, SSD1306_WHITE);
  display.setFont(NULL);
  display.drawBitmap(88, 32, bmp_tiny_drop, 8, 8, SSD1306_WHITE);
  display.setCursor(100, 32); display.print(humidity); display.print("%");
  display.setCursor(88, 45); display.print("~"); display.print((int)feelsLike);
  display.drawLine(0, 52, 128, 52, SSD1306_WHITE);
  display.setCursor(0, 55); display.print(weatherDesc);
}

void drawWorldClock() {
  time_t now; time(&now);
  struct tm* indiatm = gmtime(&(now += (5 * 3600 + 30 * 60)));
  int i_h = indiatm->tm_hour, i_m = indiatm->tm_min;
  now += (5 * 3600 + 30 * 60);
  struct tm* sydneytm = gmtime(&now);
  int s_h = sydneytm->tm_hour, s_m = sydneytm->tm_min;
  display.fillRect(0, 0, 128, 16, SSD1306_WHITE);
  display.setFont(NULL); display.setTextColor(SSD1306_BLACK);
  display.setCursor(32, 4); display.print("WORLD CLOCK");
  display.setTextColor(SSD1306_WHITE);
  display.drawLine(64, 18, 64, 52, SSD1306_WHITE);
  display.setFont(NULL); display.setCursor(16, 22); display.print("INDIA");
  display.setFont(&FreeSansBold9pt7b);
  char iStr[10]; sprintf(iStr, "%02d:%02d", i_h, i_m);
  display.setCursor(5, 45); display.print(iStr);
  display.setFont(NULL); display.setCursor(78, 22); display.print("SYDNEY");
  display.setFont(&FreeSansBold9pt7b);
  char sStr[10]; sprintf(sStr, "%02d:%02d", s_h, s_m);
  display.setCursor(69, 45); display.print(sStr);
  display.setFont(NULL); display.setCursor(8, 56);
  display.print("App: "); display.print(WiFi.localIP().toString());
}

void startRpsGame() {
  currentPage = 7; rpsSpinning = true; rpsSpinStart = millis(); rpsChoice = random(0, 3);
}

void drawRpsPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 14, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_BLACK);
  u8g2_for_adafruit_gfx.setCursor(18, 11);
  u8g2_for_adafruit_gfx.print("КАМЕНЬ-НОЖНИЦЫ");

  int displayItem = rpsChoice;
  if (rpsSpinning) {
    unsigned long elapsed = now - rpsSpinStart;
    if (elapsed < 1200) {
      displayItem = (elapsed / 120) % 3;
      static int lastTick = -1;
      if (displayItem != lastTick) { lastTick = displayItem; playNote(600 + displayItem * 200, 25); }
    } else { rpsSpinning = false; playHappySound(); }
  }
  const unsigned char* bmp = (displayItem == 1) ? bmp_scissors : (displayItem == 2 ? bmp_paper : bmp_rock);
  String label = (displayItem == 1) ? "НОЖНИЦЫ" : (displayItem == 2 ? "БУМАГА" : "КАМЕНЬ");
  display.drawBitmap(52, 18, bmp, 24, 24, SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setCursor(40, 52);
  u8g2_for_adafruit_gfx.print(rpsSpinning ? "Думаю..." : label);
  u8g2_for_adafruit_gfx.setCursor(2, 63);
  u8g2_for_adafruit_gfx.print("Тап: ещё | Удерж: выход");
}

void drawAiThoughtPage() {
  display.drawRoundRect(2, 2, 124, 52, 8, SSD1306_WHITE);
  display.fillCircle(24, 57, 3, SSD1306_WHITE);
  display.fillCircle(16, 61, 2, SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setCursor(10, 12);
  u8g2_for_adafruit_gfx.print("МЫСЛИ AGUSHA:");
  display.drawLine(8, 15, 118, 15, SSD1306_WHITE);

  int line = 0, i = 0, charCount = 0;
  String currentLine = "";
  while (i < aiThought.length() && line < 3) {
    int charLen = ((uint8_t)aiThought[i] >= 0xC0) ? 2 : 1;
    currentLine += aiThought.substring(i, i + charLen);
    i += charLen;
    charCount++;

    if (charCount >= 18 || i >= aiThought.length()) {
      if (i < aiThought.length() && aiThought[i] != ' ') {
        int lastSpace = currentLine.lastIndexOf(' ');
        if (lastSpace > 0) {
          i -= (currentLine.length() - lastSpace);
          currentLine = currentLine.substring(0, lastSpace);
        }
      }
      currentLine.trim();
      u8g2_for_adafruit_gfx.setCursor(8, 27 + line * 11);
      u8g2_for_adafruit_gfx.print(currentLine);
      currentLine = ""; charCount = 0; line++;
      while (i < aiThought.length() && aiThought[i] == ' ') i++;
    }
  }
}

void drawAiCatPage() {
  if (!hasAiCat) {
    display.setFont(NULL);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(18, 28);
    display.print("AI drawing art...");
    display.display();
    fetchAiCatArt();
    lastPageSwitch = millis();
    return;
  }

  for (int y = 0; y < 16; y++) {
    for (int x = 0; x < 32; x++) {
      if (aiCatGrid[y][x]) {
        display.fillRect(x * 4, y * 4, 4, 4, SSD1306_WHITE);
      }
    }
  }
}

void startDinoGame() {
  currentPage = 9; dinoY = 0; dinoVy = 0; cactusX = 128; dinoScore = 0; dinoGameOver = false;
  playHappySound();
}

void drawDinoGamePage() {
  display.drawLine(0, 52, 128, 52, SSD1306_WHITE);
  display.setFont(NULL); display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 2); display.print("CAT RUN  S:"); display.print(dinoScore);
  display.setCursor(86, 2); display.print("HI:"); display.print(dinoBest);

  if (!dinoGameOver) {
    dinoY += dinoVy;
    if (dinoY > 0) dinoVy -= 1.3;
    else { dinoY = 0; dinoVy = 0; }

    float speed = 3.2 + min(4.0f, dinoScore * 0.15f);
    cactusX -= speed;
    if (cactusX < -10) {
      cactusX = 128 + random(0, 30);
      dinoScore++;
      if (dinoScore > dinoBest) dinoBest = dinoScore;
      playNote(1100, 20);
    }

    if (cactusX < 26 && cactusX > 10 && dinoY < 11) {
      dinoGameOver = true;
      playLowBatSound();
    }
  }

  int catBottom = 52 - (int)dinoY;
  display.fillRoundRect(14, catBottom - 12, 12, 12, 3, SSD1306_WHITE);
  display.fillTriangle(14, catBottom - 12, 17, catBottom - 16, 19, catBottom - 12, SSD1306_WHITE);
  display.fillTriangle(21, catBottom - 12, 23, catBottom - 16, 26, catBottom - 12, SSD1306_WHITE);
  display.drawPixel(23, catBottom - 9, SSD1306_BLACK);

  display.fillRect((int)cactusX, 40, 6, 12, SSD1306_WHITE);
  display.fillRect((int)cactusX - 2, 43, 2, 5, SSD1306_WHITE);
  display.fillRect((int)cactusX + 6, 42, 2, 5, SSD1306_WHITE);

  if (dinoGameOver) {
    display.fillRect(22, 18, 84, 22, SSD1306_BLACK);
    display.drawRect(22, 18, 84, 22, SSD1306_WHITE);
    display.setCursor(36, 25); display.print("GAME OVER");
  }
}

void startSpaceGame() {
  currentPage = 10; shipLane = 0; meteorX = 128; meteorLane = 1; spaceScore = 0; spaceGameOver = false;
  playR2D2Sound();
}

void drawSpaceGamePage() {
  display.setFont(NULL); display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 2); display.print("SPACE DODGE  S:"); display.print(spaceScore);
  for (int x = 0; x < 128; x += 8) display.drawPixel(x, 34, SSD1306_WHITE);

  if (!spaceGameOver) {
    float speed = 3.5 + min(4.5f, spaceScore * 0.18f);
    meteorX -= speed;
    if (meteorX < -10) {
      meteorX = 128;
      meteorLane = random(0, 2);
      spaceScore++;
      playNote(1300, 20);
    }
    if (meteorX < 26 && meteorX > 10 && shipLane == meteorLane) {
      spaceGameOver = true;
      playLowBatSound();
    }
  }

  int shipY = (shipLane == 0) ? 22 : 48;
  display.fillTriangle(12, shipY - 6, 12, shipY + 6, 25, shipY, SSD1306_WHITE);

  int metY = (meteorLane == 0) ? 22 : 48;
  display.fillCircle((int)meteorX, metY, 6, SSD1306_WHITE);
  display.drawCircle((int)meteorX - 2, metY - 2, 2, SSD1306_BLACK);

  if (spaceGameOver) {
    display.fillRect(22, 22, 84, 22, SSD1306_BLACK);
    display.drawRect(22, 22, 84, 22, SSD1306_WHITE);
    display.setCursor(36, 29); display.print("CRASHED!");
  }
}
WebServer appServer(80);

void handleAppPage() {
  String html = R"rawliteral(
<!DOCTYPE html><html lang="ru"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="apple-mobile-web-app-capable" content="yes"><meta name="theme-color" content="#0f172a">
<title>Agusha App</title>
<style>
  body{font-family:-apple-system,sans-serif;background:#0f172a;color:#f8fafc;margin:0;padding:14px;max-width:460px;margin:auto;touch-action:manipulation}
  h2{text-align:center;color:#38bdf8;margin:4px 0 12px}
  .card{background:#1e293b;border-radius:14px;padding:12px;margin-bottom:12px;box-shadow:0 4px 12px rgba(0,0,0,.3)}
  .title{font-size:11px;text-transform:uppercase;color:#94a3b8;margin-bottom:8px;letter-spacing:.5px}
  .grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}
  .grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
  button{background:#334155;color:#fff;border:none;padding:12px 6px;border-radius:10px;font-size:13px;font-weight:600;cursor:pointer}
  button:active{background:#0284c7;transform:scale(.96)}
  .accent{background:#0284c7}
  .actbtn{width:100%;margin-top:8px;padding:16px;font-size:15px;background:#10b981;color:#052e16;font-weight:700}
  .actbtn:active{background:#059669}
  .row{display:flex;gap:8px}
  input{flex:1;padding:11px;border-radius:10px;border:1px solid #475569;background:#0f172a;color:#fff;font-size:14px}
  #reply{margin-top:8px;font-size:14px;color:#38bdf8;min-height:18px}
</style></head><body>
<h2>Agusha App</h2>

<div class="card"><div class="title">Чат с Agusha (вывод на экран)</div>
  <div class="row"><input id="msg" placeholder="Напиши Agusha..."><button class="accent" onclick="sendChat()">Отправить</button></div>
  <div id="reply"></div>
</div>

<div class="card"><div class="title">Мини-игры (управление с телефона)</div>
  <div class="grid3">
    <button onclick="cmd('rps=1')">К-Н-Б</button>
    <button onclick="cmd('dino=1')">Котик</button>
    <button onclick="cmd('space=1')">Космос</button>
  </div>
  <button class="actbtn" onpointerdown="cmd('act=1')">ПРЫЖОК / ДЕЙСТВИЕ В ИГРЕ</button>
</div>

<div class="card"><div class="title">Экраны</div>
  <div class="grid">
    <button onclick="cmd('page=0')">Глаза</button>
    <button onclick="cmd('page=6')">Мысли ИИ</button>
    <button onclick="cmd('page=1')">Часы</button>
    <button onclick="cmd('page=2')">Погода</button>
    <button onclick="cmd('saver=1')">След. скринсейвер</button>
    <button class="accent" onclick="cmd('cat=1')">Новый арт ИИ</button>
  </div>
</div>

<div class="card"><div class="title">Характер Agusha</div>
  <div class="grid">
    <button onclick="cmd('char=0')">Весельчак</button>
    <button onclick="cmd('char=1')">Ворчун</button>
    <button onclick="cmd('char=2')">Соня</button>
    <button onclick="cmd('char=3')">Киборг</button>
  </div>
</div>

<div class="card"><div class="title">Действия и звук</div>
  <div class="grid">
    <button onclick="cmd('mood=1')">Сменить эмоцию</button>
    <button onclick="cmd('sound=1')">Сыграть мелодию</button>
    <button onclick="cmd('bright=1')">Яркость</button>
    <button onclick="cmd('page=0')">Выход в глаза</button>
  </div>
</div>

<script>
function cmd(q){ fetch('/cmd?'+q); }
async function sendChat(){
  let m = document.getElementById('msg').value.trim();
  if(!m) return;
  document.getElementById('reply').innerText = 'Agusha думает...';
  let r = await fetch('/chat?text='+encodeURIComponent(m));
  document.getElementById('reply').innerText = await r.text();
  document.getElementById('msg').value = '';
}
</script></body></html>
)rawliteral";
  appServer.send(200, "text/html", html);
}

void handleAppCmd() {
  unsigned long now = millis();
  lastPageSwitch = now;
  lastUserInteraction = now;

  if (appServer.hasArg("page")) { currentPage = appServer.arg("page").toInt(); playTapSound(); }
  if (appServer.hasArg("saver")) {
    if (currentPage != 5) currentPage = 5;
    else currentSaver = (currentSaver + 1) % 10;
    lastSaverSwitch = now;
    playTapSound();
  }
  if (appServer.hasArg("cat")) { hasAiCat = false; currentPage = 8; playTapSound(); }
  if (appServer.hasArg("char")) {
    robotCharacter = appServer.arg("char").toInt() % 4;
    currentMood = pickMoodByCharacter();
    currentPage = 0;
    charBannerUntil = now + 2200;
    playMusicMelody();
  }
  if (appServer.hasArg("mood")) {
    affectionLevel = min(100, affectionLevel + 10);
    saveAffection();
    currentMood = (currentMood + 1) % TOTAL_MOODS;
    currentPage = 0;
    playHappySound();
  }
  if (appServer.hasArg("sound")) { playRandomMelody(); }
  if (appServer.hasArg("bright")) {
    highBrightness = !highBrightness;
    display.ssd1306_command(0x81); display.ssd1306_command(highBrightness ? 255 : 1);
    display.display(); playTapSound();
  }
  if (appServer.hasArg("rps")) { startRpsGame(); }
  if (appServer.hasArg("dino")) { startDinoGame(); }
  if (appServer.hasArg("space")) { startSpaceGame(); }
  if (appServer.hasArg("act")) {
    if (currentPage == 9) {
      if (dinoGameOver) startDinoGame();
      else if (dinoY == 0) { dinoVy = 9.5; playNote(750, 25); }
    } else if (currentPage == 10) {
      if (spaceGameOver) startSpaceGame();
      else { shipLane = 1 - shipLane; playNote(900, 25); }
    } else if (currentPage == 7) {
      startRpsGame();
    } else {
      startDinoGame();
    }
  }
  appServer.send(200, "text/plain", "OK");
}

void handleAppChat() {
  if (!appServer.hasArg("text")) { appServer.send(400, "text/plain", "Empty"); return; }
  String userText = appServer.arg("text");

  String prompt = "Ты мини-робот Agusha. Хозяин написал: " + userText +
                  ". Ответь смешно на русском до 50 символов.";
  String reply = askPollinationsAI(prompt, 12000);
  if (reply.length() < 2 || reply.length() > 160) {
    reply = "Бип-буп! Не расслышал, повтори!";
  }

  aiThought = reply;
  currentPage = 6;
  lastPageSwitch = millis();
  currentMood = MOOD_EXCITED;
  playHappySound();
  appServer.send(200, "text/plain; charset=utf-8", reply);
}
void handleTouch() {
  bool currentPinState = digitalRead(TOUCH_PIN);
  unsigned long now = millis();

  if (currentPinState && !lastPinState) {
    lastUserInteraction = now;
    if (currentPage == 9) {
      if (dinoGameOver) startDinoGame();
      else if (dinoY == 0) { dinoVy = 9.5; playNote(750, 25); }
      pressStartTime = now; isLongPressHandled = false; lastPinState = currentPinState;
      return;
    }
    if (currentPage == 10) {
      if (spaceGameOver) startSpaceGame();
      else { shipLane = 1 - shipLane; playNote(900, 25); }
      pressStartTime = now; isLongPressHandled = false; lastPinState = currentPinState;
      return;
    }
    pressStartTime = now;
    isLongPressHandled = false;
  } else if (currentPinState && lastPinState) {
    if ((now - pressStartTime > LONG_PRESS_TIME) && !isLongPressHandled) {
      lastPageSwitch = now;
      if (currentPage == 0) {
        affectionLevel = min(100, affectionLevel + 10);
        saveAffection();
        currentMood++;
        if (currentMood >= TOTAL_MOODS) currentMood = 0;
        lastSaccade = 0;
        if (robotCharacter == CHAR_GRUMPY && affectionLevel < 80) playAngrySound();
        else if (currentMood == MOOD_BATMAN) playBatmanMelody();
        else if (currentMood == MOOD_PIRATE) playPiratesMelody();
        else if (currentMood == MOOD_PACMAN) playPacmanMelody();
        else if (currentMood == MOOD_NERD || currentMood == MOOD_PIXEL || currentMood == MOOD_MATRIX) playTetrisMelody();
        else if (currentMood == MOOD_GHOST || currentMood == MOOD_HYPNO) playGhostMelody();
        else if (currentMood == MOOD_ALIEN || currentMood == MOOD_ROBOT || currentMood == MOOD_WIFI_SEARCH) playR2D2Sound();
        else if (currentMood == MOOD_BATTERY_LOW) playLowBatSound();
        else if (currentMood == MOOD_EXCITED || currentMood == MOOD_BLUSH_HAPPY) playLevelUpMelody();
        else if (currentMood == MOOD_MONEY || currentMood == MOOD_STAR_EYES || currentMood == MOOD_COOL) playSecretMelody();
        else if (currentMood == MOOD_MUSIC || currentMood == MOOD_UWU || currentMood == MOOD_CAT) playMusicMelody();
        else if (currentMood == MOOD_ANGRY || currentMood == MOOD_DEVIL || currentMood == MOOD_VAMPIRE || currentMood == MOOD_FIRE) playAngrySound();
        else if (currentMood == MOOD_SAD || currentMood == MOOD_SLEEPY || currentMood == MOOD_CRY || currentMood == MOOD_ANIME_CRY || currentMood == MOOD_DEAD) playSadSound();
        else if (currentMood == MOOD_SURPRISED || currentMood == MOOD_SHOCKED) playSurprisedSound();
        else playHappySound();
      } else if (currentPage == 1) { currentPage = 3; playTapSound(); }
      else if (currentPage == 2) { currentPage = 4; playTapSound(); }
      else if (currentPage == 5) { currentSaver = (currentSaver + 1) % 10; lastSaverSwitch = now; playTapSound(); }
      else if (currentPage == 6) { startRpsGame(); }
      else if (currentPage == 7 || currentPage == 9 || currentPage == 10) { currentPage = 0; playTapSound(); }
      else if (currentPage == 8) { hasAiCat = false; playTapSound(); }
      isLongPressHandled = true;
    }
  } else if (!currentPinState && lastPinState) {
    if ((now - pressStartTime < LONG_PRESS_TIME) && !isLongPressHandled && currentPage != 9 && currentPage != 10) {
      tapCounter++; lastTapTime = now;
    }
  }
  lastPinState = currentPinState;

  if (tapCounter > 0 && now - lastTapTime > DOUBLE_TAP_DELAY) {
    lastPageSwitch = now;
    if (tapCounter == 3) {
      robotCharacter = (robotCharacter + 1) % 4;
      currentMood = pickMoodByCharacter();
      currentPage = 0;
      charBannerUntil = now + 2200;
      if (robotCharacter == CHAR_JOKER)  playMusicMelody();
      if (robotCharacter == CHAR_GRUMPY) playAngrySound();
      if (robotCharacter == CHAR_SLEEPY) playSadSound();
      if (robotCharacter == CHAR_CYBORG) playSurprisedSound();
    } else if (tapCounter == 2) {
      highBrightness = !highBrightness;
      display.ssd1306_command(0x81); display.ssd1306_command(highBrightness ? 255 : 1);
      display.display();
      playNote(1200, 40); playNote(1200, 40);
    } else if (tapCounter == 1) {
      if (currentPage == 7) startRpsGame();
      else {
        playTapSound();
        if (currentPage == 3) currentPage = 1;
        else if (currentPage == 4) currentPage = 2;
        else if (currentPage == 0) currentPage = 6;
        else if (currentPage == 6) currentPage = 1;
        else if (currentPage == 1) currentPage = 2;
        else if (currentPage == 2) currentPage = 5;
        else if (currentPage == 5) currentPage = 8;
        else currentPage = 0;
      }
    }
    tapCounter = 0;
  }
}

void playBootAnimation() {
  display.setTextColor(SSD1306_WHITE);
  for (int r = 0; r < 80; r += 4) { display.clearDisplay(); display.fillCircle(64, 32, r, SSD1306_WHITE); display.display(); delay(10); }
  for (int r = 0; r < 80; r += 4) { display.clearDisplay(); display.fillCircle(64, 32, 80, SSD1306_WHITE); display.fillCircle(64, 32, r, SSD1306_BLACK); display.display(); delay(10); }
  display.setFont(&FreeSansBold9pt7b);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds("AGUSHA", 0, 0, &x1, &y1, &w, &h);
  display.clearDisplay(); display.setCursor((SCREEN_WIDTH - w) / 2, 36); display.print("AGUSHA"); display.display();
  delay(1500);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  pinMode(TOUCH_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  playLevelUpMelody();
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.setTextColor(SSD1306_WHITE);

  u8g2_for_adafruit_gfx.begin(display);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);

  loadConfig();
  leftEye.init(18, 14, 36, 36);
  rightEye.init(74, 14, 36, 36);
  playBootAnimation();

  bool connected = false;
  if (!wifiSsid.isEmpty()) {
    display.clearDisplay(); display.setFont(NULL); display.setCursor(30, 30); display.print("Connecting..."); display.display();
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

  MDNS.begin("agusha");
  appServer.on("/", handleAppPage);
  appServer.on("/cmd", handleAppCmd);
  appServer.on("/chat", handleAppChat);
  appServer.begin();

  getWeatherAndForecast();

  unsigned long now = millis();
  lastWeatherUpdate = now;
  lastAiUpdate = now - 172000;
  lastPageSwitch = now;
  lastUserInteraction = now;
}

void loop() {
  if (inConfigMode) { configServer.handleClient(); return; }
  appServer.handleClient();

  unsigned long now = millis();
  handleTouch();

  struct tm t;
  if (getLocalTime(&t)) {
    if (t.tm_min == 0 && t.tm_sec == 0 && t.tm_hour != lastChimeHour) {
      lastChimeHour = t.tm_hour;
      if (t.tm_hour >= 8 && t.tm_hour <= 22) playHourlyMelody();
    }
  }

  if (now - lastRandomMood > 60000) {
    lastRandomMood = now;
    if (now - lastUserInteraction > 300000) {
      currentMood = (robotCharacter == CHAR_GRUMPY) ? MOOD_ANGRY : MOOD_SAD;
      aiThought = "Эй, ты про меня забыл? Погладь!";
    } else {
      currentMood = pickMoodByCharacter();
    }
    lastSaccade = 0;
  }

  if (now - lastWeatherUpdate > 600000) { getWeatherAndForecast(); lastWeatherUpdate = now; }
  if (now - lastAiUpdate > 180000) { fetchAiThought(); lastAiUpdate = now; }

  unsigned long currentInterval = 7000;
  if (currentPage == 0) currentInterval = 25000;
  else if (currentPage == 2 || currentPage == 4) currentInterval = 10000;
  else if (currentPage == 8) currentInterval = 6000;

  if ((currentPage <= 6 || currentPage == 8) && now - lastPageSwitch > currentInterval) {
    if (currentPage == 0) currentPage = 6;
    else if (currentPage == 6) currentPage = 1;
    else if (currentPage == 1) currentPage = 2;
    else if (currentPage == 2) currentPage = 0;
    else if (currentPage == 4) currentPage = 0;
    else currentPage = 0;
    lastPageSwitch = now; lastSaccade = 0;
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
    case 8: drawAiCatPage(); break;
    case 9: drawDinoGamePage(); break;
    case 10: drawSpaceGamePage(); break;
  }
  display.display();
}
