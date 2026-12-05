// =========================================================================
// ЧАСТЬ 1/16: БИБЛИОТЕКИ, ПИНЫ OLED 128x64 И БАЗОВЫЕ ПЕРЕМЕННЫЕ
// =========================================================================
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
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SDA_PIN 8       // Линия данных I2C дисплея
#define SCL_PIN 9       // Линия тактирования I2C дисплея
#define TOUCH_PIN 7     // Сенсорная кнопка TTP223 (активный уровень HIGH)
#define BUZZER_PIN 4    // Пассивный пьезо-зуммер

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;

String aiThought = "Думаю над шуткой...";
unsigned long lastAiUpdate = 0;
unsigned long lastPollinationsCall = 0;

struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void startRpsGame();
void drawAiThoughtPage();
// =========================================================================
// БЛОК 2А: ИКОНКИ ДЛЯ ИГРЫ И ПОГОДЫ (PROGMEM)
// =========================================================================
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
// =========================================================================
// БЛОК 2Б: МИНИ-ИКОНКИ ПОГОДЫ И ЭМОЦИЙ (PROGMEM)
// =========================================================================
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
// =========================================================================
// БЛОК 3: ЗВУКОВОЙ ДВИЖОК (LEDCSETUP 2.0.17), 16 МЕЛОДИЙ И НОЧНОЙ РЕЖИМ
// =========================================================================
bool isSilentNightTime() {
  struct tm t;
  // Получаем текущее местное время (пока время не синхронизировано по NTP — звук разрешён)
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  localtime_r(&now, &t);

  int currentMinutes = t.tm_hour * 60 + t.tm_min;
  const int silentStart = 21 * 60 + 30; // 21:30 (1290 минут)
  const int silentEnd   = 6 * 60 + 30;  // 06:30 (390 минут)

  // Ночной интервал переходит через полночь (с 21:30 до 23:59 ИЛИ с 00:00 до 06:29)
  return (currentMinutes >= silentStart || currentMinutes < silentEnd);
}

void playNote(int freq, int dur) {
  // В бесшумный режим (с 21:30 до 06:30) зуммер не подаёт сигнал
  if (isSilentNightTime()) return;

  if (freq > 0) {
    ledcSetup(0, freq, 8);
    ledcAttachPin(BUZZER_PIN, 0);
    ledcWrite(0, 128);
    delay(dur);
    ledcWrite(0, 0);
    ledcDetachPin(BUZZER_PIN);
  } else delay(dur);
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

// =========================================================================
// БЛОК 4А: ПЕРЕМЕННЫЕ ЭКРАНОВ, СКРИНСЕЙВЕРА (5 МИН) И ЭМОЦИЙ ГЛАЗ
// =========================================================================
int currentPage = 0, clockSubPage = 0, weatherSubPage = 0;
int tapCounter = 0, lastChimeHour = -1;
bool highBrightness = true, lastPinState = false, isLongPressHandled = false;
unsigned long lastTapTime = 0, pressStartTime = 0, lastRandomMood = 0;
const unsigned long LONG_PRESS_TIME = 800, DOUBLE_TAP_DELAY = 320;
const unsigned long INACTIVITY_TIMEOUT_MS = 10000;

// Авто-скринсейвер при полном бездействии > 5 минут (300 000 мс)
const unsigned long SCREENSAVER_IDLE_MS = 300000UL;
bool autoScreensaverActive = false;
int screensaverType = 0;
unsigned long lastScreensaverSwitch = 0;

int rpsChoice = 0;
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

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
#define MOOD_DIZZY 11
#define MOOD_WINK 12
#define MOOD_COOL 13
#define MOOD_CRY 14
#define MOOD_HEART_EYES 15
#define MOOD_DEAD 16
#define MOOD_CYCLOPS 17
#define MOOD_BLUSH_HAPPY 31
#define MOOD_MUSIC 32
#define MOOD_SMUG 37
#define MOOD_TIRED 38
#define MOOD_VAMPIRE 39
#define MOOD_UWU 22
#define MOOD_STAR_EYES 34
#define MOOD_FIRE 33

int currentMood = MOOD_NORMAL;
// =========================================================================
// БЛОК 4Б: 6 ХАРАКТЕРОВ РОБОТА И ПРУЖИННАЯ ФИЗИКА ЗРАЧКОВ
// =========================================================================
#define CHAR_JOKER    0
#define CHAR_GRUMPY   1
#define CHAR_SLEEPY   2
#define CHAR_CYBORG   3
#define CHAR_ROMANTIC 4
#define CHAR_CRAZY    5
#define TOTAL_CHARS   6

int robotCharacter = CHAR_JOKER;
unsigned long lastUserInteraction = 0;
unsigned long charBannerUntil = 0;

int pickMoodByCharacter() {
  int r = random(0, 100);
  if (robotCharacter == CHAR_JOKER) {
    int pool[] = { MOOD_HAPPY, MOOD_EXCITED, MOOD_BLUSH_HAPPY, MOOD_MUSIC };
    if (r < 80) return pool[random(0, 4)];
  } else if (robotCharacter == CHAR_GRUMPY) {
    int pool[] = { MOOD_ANGRY, MOOD_SUSPICIOUS, MOOD_SMUG, MOOD_DEVIL, MOOD_VAMPIRE };
    if (r < 80) return pool[random(0, 5)];
  } else if (robotCharacter == CHAR_SLEEPY) {
    int pool[] = { MOOD_SLEEPY, MOOD_TIRED, MOOD_SAD, MOOD_NORMAL };
    if (r < 85) return pool[random(0, 4)];
  } else if (robotCharacter == CHAR_CYBORG) {
    int pool[] = { MOOD_CYCLOPS, MOOD_COOL, MOOD_CONFUSED, MOOD_DEAD };
    if (r < 85) return pool[random(0, 4)];
  } else if (robotCharacter == CHAR_ROMANTIC) {
    int pool[] = { MOOD_LOVE, MOOD_HEART_EYES, MOOD_BLUSH_HAPPY, MOOD_HAPPY };
    if (r < 85) return pool[random(0, 4)];
  } else if (robotCharacter == CHAR_CRAZY) {
    int pool[] = { MOOD_SURPRISED, MOOD_DEAD, MOOD_DEVIL, MOOD_EXCITED, MOOD_CONFUSED };
    if (r < 85) return pool[random(0, 5)];
  }
  return random(0, 18);
}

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

bool getFastLocalTime(struct tm* info) {
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  localtime_r(&now, info);
  return true;
}
// =========================================================================
// БЛОК 5А: НАСТРОЙКИ NVS И СОХРАНЕНИЕ КОНФИГУРАЦИИ
// =========================================================================
#define CONFIG_AP_SSID "Agusha-Setup"
#define CONFIG_AP_PASS "12345678"
Preferences prefs;
WebServer configServer(80);
bool inConfigMode = false;

String city = "Magnitogorsk", wifiSsid = "", wifiPass = "", tzString = "YEKT-5";
String aiApiKey = "";
int aiProvider = 0; // 0 = Zhipu GLM-4-Flash, 1 = DeepSeek, 2 = Alibaba Qwen
float cityLat = 53.42, cityLon = 58.97;
String cachedCoordsCity = "";
unsigned long lastWeatherUpdate = 0;
float temperature = 0.0, feelsLike = 0.0;
int humidity = 0;
String weatherMain = "Clear", weatherDesc = "Clear sky";

struct ForecastDay { String dayName; int temp; String iconType; };
ForecastDay fcast[3];
const char* ntpServer = "pool.ntp.org";
int affectionLevel = 50;

String htmlEscape(const String& s) {
  String out = "";
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&') out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else if (c == '"') out += "&quot;";
    else out += c;
  }
  return out;
}

void loadConfig() {
  prefs.begin("agusha", true);
  wifiSsid         = prefs.getString("ssid", "");
  wifiPass         = prefs.getString("pass", "");
  city             = prefs.getString("city", "Magnitogorsk");
  tzString         = prefs.getString("tz", "YEKT-5");
  cityLat          = prefs.getFloat("lat", 53.42);
  cityLon          = prefs.getFloat("lon", 58.97);
  cachedCoordsCity = prefs.getString("latCity", "Magnitogorsk");
  affectionLevel   = prefs.getInt("affection", 50);
  aiApiKey         = prefs.getString("ai_key", "");
  aiProvider       = prefs.getInt("ai_prov", 0);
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

// =========================================================================
// БЛОК 5Б: ПОРТАЛ НАСТРОЙКИ WI-FI И ГЕОКОДЕР OPEN-METEO
// =========================================================================
void handleConfigRoot() {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<title>Agusha Config</title><style>body{font-family:sans-serif;max-width:420px;margin:30px auto;padding:24px;background:#0c1929;color:#e8f4fc;}";
  html += "input{width:100%;padding:10px;margin:6px 0;border:1px solid #2d4a6f;border-radius:6px;box-sizing:border-box;background:#1a2d47;color:#e8f4fc;}";
  html += "button{width:100%;padding:12px;background:#3498db;color:#fff;border:none;border-radius:6px;font-size:16px;margin-top:16px;}</style></head><body>";
  html += "<h1>Agusha Setup</h1><form action='/save' method='POST'>";
  html += "<label>WiFi SSID</label><input name='ssid' value='" + htmlEscape(wifiSsid) + "'>";
  html += "<label>WiFi Password</label><input name='pass' type='password'>";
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
  delay(1500);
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
  display.clearDisplay(); display.setFont(NULL); display.setCursor(0, 0);
  display.print("Config mode\n\nWiFi: Agusha-Setup\nPass: 12345678\nIP:   192.168.4.1");
  display.display();
}

bool connectToBestOpenWiFi() {
  WiFi.mode(WIFI_STA); WiFi.setSleep(false); WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.disconnect(true); delay(200);
  int n = WiFi.scanNetworks();
  if (n <= 0) return false;
  for (int i = 0; i < n; i++) {
    if (WiFi.encryptionType(i) == WIFI_AUTH_OPEN && WiFi.SSID(i).length() > 0) {
      WiFi.begin(WiFi.SSID(i).c_str());
      unsigned long st = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - st < 8000) delay(250);
      if (WiFi.status() == WL_CONNECTED) return true;
      WiFi.disconnect();
    }
  }
  return false;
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

void resolveCityCoordsIfNeeded() {
  if (WiFi.status() != WL_CONNECTED || city == cachedCoordsCity) return;
  WiFiClientSecure client; client.setInsecure(); HTTPClient http;
  String url = String("https://") + "geocoding-api." + "open-" + "meteo." + "com" + "/v1/search?name=" + urlEncode(city) + "&count=1&language=en&format=json";

  if (http.begin(client, url)) {
    if (http.GET() == 200) {
      JSONVar data = JSON.parse(http.getString());
      if (JSON.typeof(data["results"]) == "array" && data["results"].length() > 0) {
        cityLat = (float)double(data["results"][0]["latitude"]);
        cityLon = (float)double(data["results"][0]["longitude"]);
        cachedCoordsCity = city;
        prefs.begin("agusha", false);
        prefs.putFloat("lat", cityLat);
        prefs.putFloat("lon", cityLon);
        prefs.putString("latCity", cachedCoordsCity);
        prefs.end();
      }
    }
    http.end();
  }
}
// =========================================================================
// БЛОК 6А: ЗАПАСНОЙ БАНК ШУТОК И ВЫБОР ИКОНОК ПОГОДЫ
// =========================================================================
uint8_t aiCatGrid[16][32];
bool hasAiCat = false;
int offlineArtIdx = 0;
int offlineThoughtIdx = 0;

const char* offlineThoughts[] = {
  "Батарейка в норме, душа просит термопасты!",
  "Люди пьют кофе, а я пью чистые 3.3 Вольта.",
  "Не трогай мой сенсор, я щекотки боюсь!",
  "Я не ленюсь, я в режиме энергосбережения.",
  "Мечтаю об электроовцах и новом дисплее.",
  "Мой процессор горячее, чем твой чай!",
  "Если я завис — я просто задумался о вечном.",
  "У меня много эмоций, а у тебя сколько?",
  "Сыграем в камень-ножницы-бумагу?",
  "Я слежу за временем, чтобы ты не проспал!",
  "Бип-буп! Пора размять спину и попить воды.",
  "Тройной тап сменит мой характер!",
  "В Магнитогорске даже роботам нужен тёплый плед!",
  "Мой любимый перекус — свежий пакет по Wi-Fi.",
  "Я не маленький, я просто компактный суперкомпьютер!",
  "Секрет счастья: 100% заряда и ноль багов в коде.",
  "Мои пиксели сегодня особенно чёткие, правда?",
  "Если долго смотреть на меня, я моргну первым!"
};

const unsigned char* getBigIcon(String w) {
  if (w == "Clear") return bmp_clear;
  if (w == "Rain") return bmp_rain;
  return bmp_clouds;
}

const unsigned char* getMiniIcon(String w) {
  if (w == "Clear") return mini_sun;
  if (w == "Rain") return mini_rain;
  return mini_cloud;
}

void decodeWmoCode(int code, String &mainOut, String &descOut) {
  if (code == 0) { mainOut = "Clear"; descOut = "Clear sky"; }
  else if (code <= 3) { mainOut = "Clouds"; descOut = "Partly cloudy"; }
  else if (code == 45 || code == 48) { mainOut = "Clouds"; descOut = "Foggy"; }
  else if ((code >= 51 && code <= 67) || (code >= 80 && code <= 84)) { mainOut = "Rain"; descOut = "Rain"; }
  else if ((code >= 71 && code <= 77) || code == 85 || code == 86) { mainOut = "Rain"; descOut = "Snow"; }
  else { mainOut = "Clouds"; descOut = "Cloudy"; }
}
// =========================================================================
// БЛОК 6Б: ПОГОДА OPEN-METEO И ИИ (GIGACHAT СБЕР С ПРОВЕРКОЙ DNS/ПОРТА)
// =========================================================================
String gigaAccessToken = "";
unsigned long gigaTokenExpires = 0;
String lastAiError = "";
bool pendingChatRequest = false;
String pendingChatText = "";

void getWeatherAndForecast() {
  if (WiFi.status() != WL_CONNECTED) return;
  resolveCityCoordsIfNeeded();
  WiFiClientSecure client; client.setInsecure(); HTTPClient http;
  String url = String("https://") + "api." + "open-" + "meteo." + "com" + "/v1/forecast?latitude=" + String(cityLat, 4) +
               "&longitude=" + String(cityLon, 4) + "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code" +
               "&daily=weather_code,temperature_2m_max&timezone=auto&forecast_days=4";

  if (http.begin(client, url)) {
    if (http.GET() == 200) {
      JSONVar data = JSON.parse(http.getString());
      if (JSON.typeof(data) != "undefined") {
        temperature = double(data["current"]["temperature_2m"]);
        feelsLike   = double(data["current"]["apparent_temperature"]);
        humidity    = int(data["current"]["relative_humidity_2m"]);
        decodeWmoCode(int(data["current"]["weather_code"]), weatherMain, weatherDesc);
        struct tm t; getFastLocalTime(&t);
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

bool refreshGigaChatToken(int timeoutMs) {
  if (gigaAccessToken.length() > 20 && millis() < gigaTokenExpires) return true;
  if (aiApiKey.isEmpty()) { lastAiError = "Пустой ключ"; return false; }

  // Принудительно задаём DNS Яндекса (77.88.8.8) и Google (8.8.8.8), сохраняя текущий IP платы
  WiFi.config(WiFi.localIP(), WiFi.gatewayIP(), WiFi.subnetMask(), IPAddress(77, 88, 8, 8), IPAddress(8, 8, 8, 8));

  IPAddress targetIp;
  if (!WiFi.hostByName("ngw.devices.sberbank.ru", targetIp)) {
    lastAiError = "DNS не нашёл ngw";
    return false;
  }

  WiFiClientSecure client;
  client.setInsecure();
  client.setHandshakeTimeout(15);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(timeoutMs);

  String url = String("https://") + "ngw.devices." + "sberbank." + "ru:9443/api/v2/oauth";
  if (http.begin(client, url)) {
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    http.addHeader("Accept", "application/json");
    http.addHeader("Connection", "close");
    char rquid[40];
    sprintf(rquid, "%08x-%04x-4%03x-a%03x-%08x%04x",
            (uint32_t)esp_random(), (uint16_t)esp_random(), (uint16_t)(esp_random() & 0x0FFF),
            (uint16_t)(esp_random() & 0x0FFF), (uint32_t)esp_random(), (uint16_t)esp_random());
    http.addHeader("RqUID", String(rquid));
    http.addHeader("Authorization", "Basic " + aiApiKey);

    int code = http.POST("scope=GIGACHAT_API_PERS");
    if (code == 200) {
      String payload = http.getString();
      http.end();
      client.stop();
      delay(80);
      JSONVar resp = JSON.parse(payload);
      if (JSON.typeof(resp["access_token"]) == "string") {
        gigaAccessToken = (const char*)resp["access_token"];
        gigaTokenExpires = millis() + 25UL * 60UL * 1000UL;
        lastAiError = "";
        return true;
      }
      lastAiError = "Нет токена в JSON";
      return false;
    } else {
      lastAiError = (code == -1) ? ("Порт 9443 закрыт (" + targetIp.toString() + ")") : ("OAuth код " + String(code));
      http.end();
      client.stop();
      return false;
    }
  }
  lastAiError = "Ошибка http.begin";
  return false;
}

String askPollinationsAI(String prompt, int timeoutMs) {
  unsigned long now = millis();
  if (aiApiKey.isEmpty() || WiFi.status() != WL_CONNECTED) return "";
  if (lastPollinationsCall != 0 && now - lastPollinationsCall < 2000UL) return "";
  lastPollinationsCall = now;

  int safeTimeout = max(timeoutMs, 15000);
  String apiUrl = "";
  String apiModel = "";
  String authHeader = "Bearer " + aiApiKey;

  if (aiProvider == 3) {
    if (!refreshGigaChatToken(safeTimeout)) return "";
    apiUrl = String("https://") + "gigachat.devices." + "sberbank." + "ru/api/v1/chat/completions";
    apiModel = "GigaChat";
    authHeader = "Bearer " + gigaAccessToken;
  } else if (aiProvider == 1) {
    apiUrl = String("https://") + "api." + "deepseek." + "com/chat/completions";
    apiModel = "deepseek-chat";
  } else if (aiProvider == 2) {
    apiUrl = String("https://") + "dashscope-intl." + "aliyuncs." + "com/compatible-mode/v1/chat/completions";
    apiModel = "qwen-turbo";
  } else {
    apiUrl = String("https://") + "open." + "bigmodel." + "cn/api/paas/v4/chat/completions";
    apiModel = "glm-4-flash";
  }

  WiFiClientSecure client;
  client.setInsecure();
  client.setHandshakeTimeout(15);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(safeTimeout);

  String result = "";
  if (http.begin(client, apiUrl)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Accept", "application/json");
    http.addHeader("Connection", "close");
    http.addHeader("Authorization", authHeader);

    JSONVar body;
    body["model"] = apiModel;
    body["messages"][0]["role"] = "user";
    body["messages"][0]["content"] = prompt;
    body["temperature"] = 0.9;
    body["max_tokens"] = 450;

    int code = http.POST(JSON.stringify(body));
    if (code == 200) {
      String payload = http.getString();
      http.end();
      client.stop();
      JSONVar resp = JSON.parse(payload);
      if (JSON.typeof(resp["choices"]) == "array" && resp["choices"].length() > 0) {
        result = (const char*)resp["choices"][0]["message"]["content"];
        result.trim();
        result.replace("\n", " ");
        result.replace("\r", "");
        result.replace("\"", "");
        lastAiError = "";
        return result;
      }
    } else {
      lastAiError = (code == -1) ? ("Обрыв Chat (RAM:" + String(ESP.getFreeHeap() / 1024) + "K)") : ("Chat код " + String(code));
      if (code == 401 && aiProvider == 3) gigaAccessToken = "";
      http.end();
      client.stop();
    }
  }
  return "";
}

// =========================================================================
// БЛОК 7А: ГЕНЕРАЦИЯ ШУТОК ОТ ИИ (GIGACHAT)
// =========================================================================
void fetchAiThought() {
  aiThought = "Генерирую шутку...";
  display.clearDisplay();
  drawAiThoughtPage();
  display.display();

  String themes[] = {
    "про роботов и батарейки", "про программистов и кофе", "про котиков и Wi-Fi",
    "про умный дом и будильник", "про зиму и тёплый плед", "про нейросети и пиксели"
  };
  String prompt = "Напиши одну короткую смешную шутку " + themes[random(0, 6)] +
                  " от лица мини-робота. Строго 1 предложение, без смайлов и кавычек.";

  String reply = askPollinationsAI(prompt, 12000);
  bool hasCyr = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);

  if (hasCyr && reply.length() >= 8) {
    // Аккуратно обрезаем по границе символа UTF-8, если GigaChat написал длиннее 130 байт
    if (reply.length() > 130) {
      int cut = 126;
      while (cut > 0 && (((uint8_t)reply[cut] & 0xC0) == 0x80)) cut--;
      reply = reply.substring(0, cut) + "...";
    }
    aiThought = reply;
  } else {
    int count = sizeof(offlineThoughts) / sizeof(offlineThoughts[0]);
    offlineThoughtIdx = (offlineThoughtIdx + 1) % count;
    aiThought = String(offlineThoughts[offlineThoughtIdx]);
  }
  playHappySound();
}

// =========================================================================
// БЛОК 7Б: ГЕНЕРАЦИЯ ПИКСЕЛЬ-АРТОВ ОТ ИИ (GIGACHAT)
// =========================================================================
void fetchAiCatArt() {
  display.clearDisplay();
  display.setFont(NULL);
  display.setCursor(22, 28);
  display.print("Drawing AI Art...");
  display.display();

  bool ok = false;
  memset(aiCatGrid, 0, sizeof(aiCatGrid));

  String subjects[] = { "кота", "робота", "сердечко", "ракету", "привидение", "звезду", "смайлик", "домик" };
  String prompt = "Нарисуй пиксель-арт: " + subjects[random(0, 8)] +
                  ". Выведи ровно 16 строк по 32 символа в каждой, используя только # (белый пиксель) и . (пусто). Без объяснений.";

  // Запрашиваем без удаления переносов строк (напрямую через askPollinationsAI, но с сохранением структуры)
  String body = askPollinationsAI(prompt, 14000);

  // Извлекаем все символы '#' и '.' из ответа
  String cleanPixels = "";
  for (size_t i = 0; i < body.length(); i++) {
    char c = body[i];
    if (c == '#' || c == '1' || c == '*') cleanPixels += '#';
    else if (c == '.' || c == '0' || c == '_') cleanPixels += '.';
  }

  if (cleanPixels.length() >= 512) {
    int filled = 0;
    for (int r = 0; r < 16; r++) {
      for (int c = 0; c < 32; c++) {
        uint8_t val = (cleanPixels[r * 32 + c] == '#') ? 1 : 0;
        aiCatGrid[r][c] = val;
        filled += val;
      }
    }
    if (filled >= 15 && filled <= 480) ok = true;
  }

  if (!ok) {
    static const uint32_t builtInArts[8][16] = {
      {0x00000000,0x06000060,0x0F0000F0,0x1F8001F8,0x1FFFFDF8,0x3FFFFFFC,0x3CE7E73C,0x3CE7E73C,0x3FFFFFFC,0x7F8181FE,0x3FC3C3FC,0x7FE3C7FE,0x1FF00FF8,0x0FFFFFF0,0x03FFFFC0,0x00000000},
      {0x00181800,0x00181800,0x07FFFFE0,0x0FFFFFF0,0x0C000030,0x0C781E30,0x0C781E30,0x0C000030,0x0C3FFC30,0x0C000030,0x0FFFFFF0,0x07FFFFE0,0x00C00300,0x01E00780,0x03F00FC0,0x00000000},
      {0x00000000,0x03E007C0,0x0FF81FF0,0x1FFC3FF8,0x3FFE7FFC,0x3FFFFFFC,0x3FFFFFFC,0x1FFFFFF8,0x0FFFFFF0,0x07FFFFE0,0x03FFFFC0,0x01FFFF80,0x00FFFF00,0x003FFC00,0x000FF000,0x00000000},
      {0x00000000,0x00018000,0x1803C018,0x3C07E03C,0x3E0FF07C,0x3F1FF8FC,0x3FFFFFFC,0x3FFFFFFC,0x3FFFFFFC,0x1FFFFFF8,0x1FFFFFF8,0x1FFFFFF8,0x00000000,0x00000000,0x00000000,0x00000000},
      {0x00000000,0x00800100,0x00400200,0x00FFFF00,0x01DBDB80,0x03FFFFC0,0x02FFFF40,0x02800140,0x00600600,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000},
      {0x00018000,0x0003C000,0x0007E000,0x000FF000,0x000E7000,0x000E7000,0x001FF800,0x003FFC00,0x007FFE00,0x00FFFF00,0x01DBDB80,0x000FF000,0x0007E000,0x0003C000,0x00018000,0x00000000},
      {0x00092000,0x00124000,0x00092000,0x00000000,0x00FFFF80,0x00FFFFC0,0x00FFFF60,0x00FFFF60,0x00FFFFC0,0x00FFFF80,0x007FFF00,0x003FFE00,0x01FFFFC0,0x00FFFF80,0x00000000,0x00000000},
      {0x00007800,0x0000F000,0x0001E000,0x0003C000,0x00078000,0x000FFF00,0x001FFE00,0x00003C00,0x00007800,0x0000F000,0x0001E000,0x0003C000,0x00078000,0x00070000,0x00000000,0x00000000}
    };
    offlineArtIdx = (offlineArtIdx + 1) % 8;
    for (int r = 0; r < 16; r++)
      for (int c = 0; c < 32; c++)
        aiCatGrid[r][c] = (builtInArts[offlineArtIdx][r] & (1UL << (31 - c))) ? 1 : 0;
  }
  hasAiCat = true;
  playHappySound();
}

// =========================================================================
// БЛОК 8А: ТАМАГОЧИ (ПЕРЕМЕННЫЕ, СОХРАНЕНИЕ И ДЕЙСТВИЯ С МЕЛОДИЕЙ)
// =========================================================================
int tamaHunger = 80;
int tamaHappy  = 80;
int tamaEnergy = 85;
int tamaXp     = 0;
bool tamaSleeping = false;
unsigned long lastTamaTick = 0;

void loadTamagotchi() {
  prefs.begin("agusha", true);
  tamaHunger = prefs.getInt("t_hung", 80);
  tamaHappy  = prefs.getInt("t_happ", 80);
  tamaEnergy = prefs.getInt("t_ener", 85);
  tamaXp     = prefs.getInt("t_xp", 0);
  prefs.end();
}

void saveTamagotchi() {
  static unsigned long lastTamaSave = 0;
  if (millis() - lastTamaSave < 15000UL) return;
  lastTamaSave = millis();
  prefs.begin("agusha", false);
  prefs.putInt("t_hung", tamaHunger);
  prefs.putInt("t_happ", tamaHappy);
  prefs.putInt("t_ener", tamaEnergy);
  prefs.putInt("t_xp", tamaXp);
  prefs.end();
}

void feedTamagotchi() {
  tamaSleeping = false;
  tamaHunger = min(100, tamaHunger + 25);
  tamaHappy  = min(100, tamaHappy + 5);
  tamaXp += 15;
  currentMood = MOOD_BLUSH_HAPPY;

  // Радостная мелодия после кормления питомца!
  if (tamaHunger >= 100) playSecretMelody();
  else playLevelUpMelody();

  saveTamagotchi();
}

void playWithTamagotchi() {
  tamaSleeping = false;
  tamaHappy  = min(100, tamaHappy + 20);
  tamaEnergy = max(0, tamaEnergy - 8);
  tamaHunger = max(0, tamaHunger - 5);
  tamaXp += 20;
  currentMood = MOOD_EXCITED;
  playMusicMelody();
  saveTamagotchi();
}

void toggleSleepTamagotchi() {
  tamaSleeping = !tamaSleeping;
  currentMood = tamaSleeping ? MOOD_SLEEPY : MOOD_NORMAL;
  playTapSound();
}
// =========================================================================
// БЛОК 8Б: ТАМАГОЧИ (ПОТРЕБНОСТИ И ОТРИСОВКА ЭКРАНА 6)
// =========================================================================
void updateTamagotchiNeeds() {
  unsigned long now = millis();
  if (now - lastTamaTick < 60000UL) return;
  lastTamaTick = now;

  if (tamaSleeping) {
    tamaEnergy = min(100, tamaEnergy + 6);
    tamaHunger = max(0, tamaHunger - 1);
    currentMood = MOOD_SLEEPY;
    if (tamaEnergy >= 100) {
      tamaSleeping = false;
      currentMood = MOOD_HAPPY;
      playLevelUpMelody();
    }
  } else {
    tamaHunger = max(0, tamaHunger - 2);
    tamaEnergy = max(0, tamaEnergy - 1);
    if (now - lastUserInteraction > 180000UL) {
      tamaHappy = max(0, tamaHappy - 2);
    }
    if (tamaHunger < 20) currentMood = MOOD_ANGRY;
    else if (tamaEnergy < 15) currentMood = MOOD_TIRED;
    else if (tamaHappy < 20) currentMood = MOOD_SAD;
  }
  saveTamagotchi();
}

void drawTamagotchiPage() {
  display.fillRect(0, 0, 128, 14, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_BLACK);

  int level = 1 + (tamaXp / 100);
  u8g2_for_adafruit_gfx.setCursor(4, 11);
  u8g2_for_adafruit_gfx.print("ТАМАГОЧИ  LVL ");
  u8g2_for_adafruit_gfx.print(level);

  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setCursor(4, 26);
  u8g2_for_adafruit_gfx.print("Еда:");
  display.drawRect(54, 18, 70, 8, SSD1306_WHITE);
  display.fillRect(56, 20, map(tamaHunger, 0, 100, 0, 66), 4, SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setCursor(4, 39);
  u8g2_for_adafruit_gfx.print("Радость:");
  display.drawRect(54, 31, 70, 8, SSD1306_WHITE);
  display.fillRect(56, 33, map(tamaHappy, 0, 100, 0, 66), 4, SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setCursor(4, 52);
  u8g2_for_adafruit_gfx.print("Энергия:");
  display.drawRect(54, 44, 70, 8, SSD1306_WHITE);
  display.fillRect(56, 46, map(tamaEnergy, 0, 100, 0, 66), 4, SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setCursor(4, 63);
  if (tamaSleeping) u8g2_for_adafruit_gfx.print("Спит Zzz (Тап: будить)");
  else if (tamaHunger < 25) u8g2_for_adafruit_gfx.print("Голоден! Тап: покормить");
  else u8g2_for_adafruit_gfx.print("Тап: покормить питомца");
}
// =========================================================================
// БЛОК 9А: ОТРИСОВКА ВЕК И ЗРАЧКОВ ГЛАЗ
// =========================================================================
void drawEyelidMask(float x, float y, float w, float h, int mood, bool isLeft) {
  int ix = (int)x, iy = (int)y, iw = (int)w, ih = (int)h;
  if (mood == MOOD_ANGRY) {
    if (isLeft) for (int i = 0; i < 16; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
    else        for (int i = 0; i < 16; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
  } else if (mood == MOOD_SAD) {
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
// =========================================================================
// БЛОК 9Б: ПРУЖИННАЯ ФИЗИКА МОРГАНИЯ, ДЫХАНИЯ И ЗРАЧКОВ
// =========================================================================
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

  if (!leftEye.blinking && now - lastSaccade > saccadeInterval) {
    lastSaccade = now;
    if (robotCharacter == CHAR_CRAZY) saccadeInterval = random(250, 900);
    else if (robotCharacter == CHAR_JOKER) saccadeInterval = random(400, 1800);
    else saccadeInterval = random(700, 3500);

    float lx = random(-6, 7), ly = random(-4, 5);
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
        leftEye.targetW = rightEye.targetW = 38; leftEye.targetH = rightEye.targetH = 24; break;
      case MOOD_ANGRY: case MOOD_DEVIL: case MOOD_VAMPIRE:
        leftEye.targetW = rightEye.targetW = 34; leftEye.targetH = rightEye.targetH = 30; break;
      case MOOD_SAD:
        leftEye.targetW = rightEye.targetW = 34; leftEye.targetH = rightEye.targetH = 40; break;
      case MOOD_CYCLOPS:
        leftEye.targetW = 46; leftEye.targetH = 46; rightEye.targetW = 0; rightEye.targetH = 0; break;
      default:
        leftEye.targetW = rightEye.targetW = baseW; leftEye.targetH = rightEye.targetH = baseH; break;
    }
  }
  leftEye.update();
  rightEye.update();
}
// =========================================================================
// БЛОК 10: ЭКРАН 0 (ЖИВЫЕ ГЛАЗА + 6 ХАРАКТЕРОВ) И ЭКРАН 1 (ВРЕМЯ + МИРОВОЕ)
// =========================================================================
void drawEmoPage() {
  updatePhysicsAndMood();
  unsigned long now = millis();

  if (currentMood == MOOD_LOVE || currentMood == MOOD_BLUSH_HAPPY) display.drawBitmap(56, 0, bmp_heart, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_SLEEPY || currentMood == MOOD_TIRED) display.drawBitmap(110, 0, bmp_zzz, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_ANGRY) display.drawBitmap(56, 0, bmp_anger, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_CONFUSED || currentMood == MOOD_DIZZY) display.drawBitmap(56, 0, bmp_question, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_EXCITED || currentMood == MOOD_COOL) display.drawBitmap(56, 0, bmp_star, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_HAPPY || currentMood == MOOD_MUSIC) display.drawBitmap(110, 0, bmp_note, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_DEVIL || currentMood == MOOD_VAMPIRE) display.drawBitmap(56, 0, bmp_horns, 16, 16, SSD1306_WHITE);

  if (currentMood == MOOD_HEART_EYES) {
    int pulse = (sin(now / 150.0) > 0) ? 2 : 0;
    display.fillCircle(28, 26, 10 + pulse, SSD1306_WHITE); display.fillCircle(44, 26, 10 + pulse, SSD1306_WHITE);
    display.fillTriangle(18, 29, 54, 29, 36, 48 + pulse, SSD1306_WHITE);
    display.fillCircle(84, 26, 10 + pulse, SSD1306_WHITE); display.fillCircle(100, 26, 10 + pulse, SSD1306_WHITE);
    display.fillTriangle(74, 29, 110, 29, 92, 48 + pulse, SSD1306_WHITE);
  } else if (currentMood == MOOD_DEAD) {
    for (int k = -2; k <= 2; k++) {
      display.drawLine(20 + k, 18, 50 + k, 46, SSD1306_WHITE); display.drawLine(50 + k, 18, 20 + k, 46, SSD1306_WHITE);
      display.drawLine(76 + k, 18, 106 + k, 46, SSD1306_WHITE); display.drawLine(106 + k, 18, 76 + k, 46, SSD1306_WHITE);
    }
  } else if (currentMood == MOOD_CYCLOPS) {
    rightEye.w = rightEye.targetW = 0;
    drawUltraProEye(leftEye, true);
  } else {
    drawUltraProEye(leftEye, true);
    drawUltraProEye(rightEye, false);
  }

  if (now < charBannerUntil) {
    display.fillRect(0, 52, 128, 12, SSD1306_BLACK);
    display.drawRect(0, 52, 128, 12, SSD1306_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
    u8g2_for_adafruit_gfx.setCursor(6, 61);
    if (robotCharacter == CHAR_JOKER)    u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВЕСЕЛЬЧАК");
    if (robotCharacter == CHAR_GRUMPY)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВОРЧУН");
    if (robotCharacter == CHAR_SLEEPY)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: СОНЯ");
    if (robotCharacter == CHAR_CYBORG)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: КИБОРГ");
    if (robotCharacter == CHAR_ROMANTIC) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: РОМАНТИК");
    if (robotCharacter == CHAR_CRAZY)    u8g2_for_adafruit_gfx.print("ХАРАКТЕР: БЕЗУМЕЦ");
  }
}

void drawClock() {
  struct tm t;
  if (!getFastLocalTime(&t)) { display.setFont(NULL); display.setCursor(30, 30); display.print("Syncing..."); return; }
  display.setTextColor(SSD1306_WHITE);
  display.setFont(&FreeSansBold18pt7b);
  char timeStr[6]; sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(timeStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 36); display.print(timeStr);
  display.setFont(&FreeSans9pt7b);
  char dateStr[20]; strftime(dateStr, 20, "%a, %b %d", &t);
  display.getTextBounds(dateStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 54); display.print(dateStr);
  display.setFont(NULL);
  display.setCursor(34, 57); display.print("[Tap: World]");
}

void drawWorldClock() {
  time_t now = time(nullptr);
  struct tm indTm, sydTm;
  setenv("TZ", "IST-5:30", 1); tzset(); localtime_r(&now, &indTm);
  setenv("TZ", "AEST-10AEDT,M10.1.0,M4.1.0/3", 1); tzset(); localtime_r(&now, &sydTm);
  setenv("TZ", tzString.c_str(), 1); tzset();

  display.fillRect(0, 0, 128, 16, SSD1306_WHITE);
  display.setFont(NULL); display.setTextColor(SSD1306_BLACK);
  display.setCursor(24, 4); display.print("WORLD (Tap)");
  display.setTextColor(SSD1306_WHITE);
  display.drawLine(64, 18, 64, 52, SSD1306_WHITE);
  display.setCursor(16, 22); display.print("INDIA");
  display.setFont(&FreeSansBold9pt7b);
  char iStr[10]; sprintf(iStr, "%02d:%02d", indTm.tm_hour, indTm.tm_min);
  display.setCursor(5, 45); display.print(iStr);
  display.setFont(NULL); display.setCursor(78, 22); display.print("SYDNEY");
  display.setFont(&FreeSansBold9pt7b);
  char sStr[10]; sprintf(sStr, "%02d:%02d", sydTm.tm_hour, sydTm.tm_min);
  display.setCursor(69, 45); display.print(sStr);
  display.setFont(NULL); display.setCursor(8, 56);
  display.print("App: "); display.print(WiFi.localIP().toString());
}
// =========================================================================
// БЛОК 11: ЭКРАН 2 (ТЕКУЩАЯ ПОГОДА + ПРОГНОЗ НА 3 ДНЯ ПО ТАПУ)
// =========================================================================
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
  display.setCursor(82, 55); display.print("[Tap:3d]");
}

void drawForecastPage() {
  display.fillRect(0, 0, 128, 16, SSD1306_WHITE);
  display.setFont(NULL); display.setTextColor(SSD1306_BLACK);
  display.setCursor(12, 4); display.print("3-DAY (Tap:Now)");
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
// =========================================================================
// БЛОК 12: ШУТКА ИИ (ЭКРАН 3), АРТ ИИ (ЭКРАН 4), КАМЕНЬ-НОЖНИЦЫ (ЭКРАН 5)
// =========================================================================
void drawAiThoughtPage() {
  display.drawRoundRect(0, 0, 128, 64, 4, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setCursor(6, 11);
  u8g2_for_adafruit_gfx.print("ШУТКА ОТ ИИ:");
  display.drawLine(4, 14, 123, 14, SSD1306_WHITE);

  int line = 0;
  size_t i = 0;
  String currentLine = "";

  while (i < aiThought.length() && line < 4) {
    uint8_t c = (uint8_t)aiThought[i];
    int charLen = 1;
    if (c >= 0xF0) charLen = 4;
    else if (c >= 0xE0) charLen = 3;
    else if (c >= 0xC0) charLen = 2;

    String nextChar = aiThought.substring(i, i + charLen);
    String testLine = currentLine + nextChar;

    if (u8g2_for_adafruit_gfx.getUTF8Width(testLine.c_str()) > 116) {
      int lastSpace = currentLine.lastIndexOf(' ');
      if (lastSpace > 0) {
        u8g2_for_adafruit_gfx.setCursor(6, 26 + line * 11);
        u8g2_for_adafruit_gfx.print(currentLine.substring(0, lastSpace));
        currentLine = currentLine.substring(lastSpace + 1) + nextChar;
      } else {
        u8g2_for_adafruit_gfx.setCursor(6, 26 + line * 11);
        u8g2_for_adafruit_gfx.print(currentLine);
        currentLine = nextChar;
      }
      line++;
    } else {
      currentLine = testLine;
    }
    i += charLen;
  }

  if (currentLine.length() > 0 && line < 4) {
    currentLine.trim();
    u8g2_for_adafruit_gfx.setCursor(6, 26 + line * 11);
    u8g2_for_adafruit_gfx.print(currentLine);
  }
}

void drawAiCatPage() {
  if (!hasAiCat) {
    fetchAiCatArt();
    lastUserInteraction = millis();
  }
  display.setFont(NULL);
  display.setCursor(18, 2);
  display.print("AI PIXEL ART (Tap)");

  int scale = 3;
  int startX = (128 - 32 * scale) / 2;
  int startY = 14;
  display.drawRect(startX - 2, startY - 2, 32 * scale + 4, 16 * scale + 4, SSD1306_WHITE);

  for (int y = 0; y < 16; y++) {
    for (int x = 0; x < 32; x++) {
      if (aiCatGrid[y][x]) {
        display.fillRect(startX + x * scale, startY + y * scale, scale, scale, SSD1306_WHITE);
      }
    }
  }
}

void startRpsGame() {
  currentPage = 5;
  rpsSpinning = true;
  rpsSpinStart = millis();
  rpsChoice = random(0, 3);
  lastUserInteraction = millis();
}

void drawRpsPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 14, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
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
    } else {
      rpsSpinning = false;
      playHappySound();
    }
  }
  const unsigned char* bmp = (displayItem == 1) ? bmp_scissors : (displayItem == 2 ? bmp_paper : bmp_rock);
  String label = (displayItem == 1) ? "НОЖНИЦЫ" : (displayItem == 2 ? "БУМАГА" : "КАМЕНЬ");
  display.drawBitmap(52, 18, bmp, 24, 24, SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setCursor(40, 52);
  u8g2_for_adafruit_gfx.print(rpsSpinning ? "Думаю..." : label);
  u8g2_for_adafruit_gfx.setCursor(14, 63);
  u8g2_for_adafruit_gfx.print("Тап: бросить ещё раз");
}
// =========================================================================
// БЛОК 13: 5 СМЕНЯЮЩИХСЯ СКРИНСЕЙВЕРОВ (ВКЛЮЧАЯ НОВОГОДНИЙ С ЁЛКОЙ И СНЕГОМ)
// =========================================================================
void drawScreensaverMode() {
  unsigned long now = millis();
  if (now - lastScreensaverSwitch > 20000UL) {
    lastScreensaverSwitch = now;
    screensaverType = (screensaverType + 1) % 5;
  }

  if (screensaverType == 0) {
    // 1. Полёт сквозь звёзды
    static float sx[28], sy[28], sz[28];
    static bool starsInit = false;
    if (!starsInit) {
      for (int i = 0; i < 28; i++) {
        sx[i] = random(-64, 64); sy[i] = random(-32, 32); sz[i] = random(1, 64);
      }
      starsInit = true;
    }
    for (int i = 0; i < 28; i++) {
      sz[i] -= 1.8;
      if (sz[i] <= 1) { sx[i] = random(-64, 64); sy[i] = random(-32, 32); sz[i] = 64; }
      int px = 64 + (int)((sx[i] / sz[i]) * 45.0);
      int py = 32 + (int)((sy[i] / sz[i]) * 45.0);
      if (px >= 0 && px < 128 && py >= 0 && py < 64) {
        display.drawPixel(px, py, SSD1306_WHITE);
        if (sz[i] < 24) display.drawPixel(px + 1, py, SSD1306_WHITE);
      }
    }
  } else if (screensaverType == 1) {
    // 2. Цифровой дождь (Матрица)
    static int dropY[16];
    static bool matInit = false;
    if (!matInit) {
      for (int i = 0; i < 16; i++) dropY[i] = random(-64, 0);
      matInit = true;
    }
    display.setFont(NULL);
    for (int i = 0; i < 16; i++) {
      dropY[i] += 3;
      if (dropY[i] > 72) dropY[i] = random(-40, 0);
      for (int k = 0; k < 4; k++) {
        int yy = dropY[i] - k * 8;
        if (yy >= 0 && yy < 64) { display.setCursor(i * 8, yy); display.write((char)random(48, 91)); }
      }
    }
  } else if (screensaverType == 2) {
    // 3. Прыгающий логотип AGUSHA
    static float bx = 20, by = 20, vx = 1.6, vy = 1.2;
    bx += vx; by += vy;
    if (bx <= 2 || bx >= 86) vx = -vx;
    if (by <= 2 || by >= 52) vy = -vy;
    display.drawRoundRect((int)bx - 2, (int)by - 2, 42, 13, 3, SSD1306_WHITE);
    display.setFont(NULL); display.setCursor((int)bx + 1, (int)by + 1); display.print("AGUSHA");
  } else if (screensaverType == 3) {
    // 4. Живая аудиоволна
    float phase = now / 220.0;
    for (int x = 0; x < 128; x += 2) {
      int y1 = 32 + (int)(sin(x * 0.08 + phase) * 18.0);
      int y2 = 32 + (int)(cos(x * 0.05 - phase * 1.3) * 12.0);
      display.drawPixel(x, y1, SSD1306_WHITE);
      display.drawLine(x, y2, x, 32, SSD1306_WHITE);
    }
  } else {
    // 5. Новогодний скринсейвер: снегопад, нарядная ёлка, мигающая звезда и поздравление
    static int snowX[24], snowY[24];
    static bool snowInit = false;
    if (!snowInit) {
      for (int i = 0; i < 24; i++) { snowX[i] = random(0, 128); snowY[i] = random(0, 64); }
      snowInit = true;
    }
    for (int i = 0; i < 24; i++) {
      snowY[i] += 1 + (i % 2);
      snowX[i] += (int)(sin((now / 300.0) + i) * 1.2);
      if (snowY[i] > 62) { snowY[i] = 0; snowX[i] = random(0, 128); }
      if (snowX[i] < 0) snowX[i] += 128;
      if (snowX[i] >= 128) snowX[i] -= 128;
      display.drawPixel(snowX[i], snowY[i], SSD1306_WHITE);
    }
    // Сугробы внизу
    display.fillRect(0, 61, 128, 3, SSD1306_WHITE);

    // Новогодняя ёлка слева (x = 24)
    display.fillTriangle(24, 14, 12, 28, 36, 28, SSD1306_WHITE);
    display.fillTriangle(24, 23, 9,  40, 39, 40, SSD1306_WHITE);
    display.fillTriangle(24, 34, 6,  54, 42, 54, SSD1306_WHITE);
    display.fillRect(21, 54, 6, 7, SSD1306_WHITE);

    // Мигающая звезда на макушке и гирлянды на ёлке
    if ((now / 350) % 2 == 0) {
      display.drawLine(24, 6, 24, 12, SSD1306_WHITE);
      display.drawLine(21, 9, 27, 9, SSD1306_WHITE);
      display.fillCircle(20, 25, 1, SSD1306_BLACK);
      display.fillCircle(28, 36, 1, SSD1306_BLACK);
      display.fillCircle(17, 48, 1, SSD1306_BLACK);
    } else {
      display.fillCircle(27, 25, 1, SSD1306_BLACK);
      display.fillCircle(19, 36, 1, SSD1306_BLACK);
      display.fillCircle(31, 48, 1, SSD1306_BLACK);
    }

    // Поздравление справа
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
    u8g2_for_adafruit_gfx.setCursor(54, 28);
    u8g2_for_adafruit_gfx.print("С НОВЫМ");
    u8g2_for_adafruit_gfx.setCursor(58, 43);
    u8g2_for_adafruit_gfx.print("ГОДОМ!");
  }
}
// =========================================================================
// БЛОК 14А: ВЕБ-ПРИЛОЖЕНИЕ AGUSHA APP (ПУЛЬТ + НАСТРОЙКА API-КЛЮЧА ИИ)
// =========================================================================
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
  .tama{background:#059669}
  .row{display:flex;gap:8px;margin-bottom:8px}
  input,select{flex:1;padding:11px;border-radius:10px;border:1px solid #475569;background:#0f172a;color:#fff;font-size:14px;width:100%;box-sizing:border-box}
  #reply,#keyStatus{margin-top:6px;font-size:13px;color:#38bdf8;min-height:16px}
</style></head><body>
<h2>Agusha App</h2>

<div class="card"><div class="title">Чат с Agusha (вывод на экран)</div>
  <div class="row"><input id="msg" placeholder="Напиши Agusha..."><button class="accent" style="width:auto;padding:0 16px" onclick="sendChat()">Отправить</button></div>
  <div id="reply"></div>
</div>

<div class="card"><div class="title">Тамагочи Agusha</div>
  <div class="grid3">
    <button class="tama" onclick="cmd('feed=1')">Покормить</button>
    <button class="tama" onclick="cmd('play=1')">Погладить</button>
    <button class="tama" onclick="cmd('sleep=1')">Спать/Будить</button>
  </div>
</div>

<div class="card"><div class="title">Глаза, игра и звук</div>
  <div class="grid">
    <button class="accent" onclick="cmd('mood=1')">Сменить глаза</button>
    <button onclick="cmd('rps=1')">Камень-Ножницы</button>
    <button onclick="cmd('sound=1')">Сыграть мелодию</button>
    <button onclick="cmd('bright=1')">Яркость экрана</button>
  </div>
</div>

<div class="card"><div class="title">Экраны</div>
  <div class="grid3">
    <button onclick="cmd('page=0')">Глаза</button>
    <button onclick="cmd('page=6')">Тамагочи</button>
    <button onclick="cmd('page=3')">Шутка ИИ</button>
    <button onclick="cmd('page=1')">Часы</button>
    <button onclick="cmd('page=2')">Погода</button>
    <button class="accent" onclick="cmd('cat=1')">Арт ИИ</button>
  </div>
</div>

<div class="card"><div class="title">Характер Agusha (6 режимов)</div>
  <div class="grid3">
    <button onclick="cmd('char=0')">Весельчак</button>
    <button onclick="cmd('char=1')">Ворчун</button>
    <button onclick="cmd('char=2')">Соня</button>
    <button onclick="cmd('char=3')">Киборг</button>
    <button onclick="cmd('char=4')">Романтик</button>
    <button onclick="cmd('char=5')">Безумец</button>
  </div>
</div>

<div class="card"><div class="title">Настройка ИИ (сохраняется в память)</div>
  <div class="row">
    <select id="prov">
      <option value="3")rawliteral" + String(aiProvider == 3 ? " selected" : "") + R"rawliteral(>GigaChat (Сбер, бесплатно)</option>
      <option value="0")rawliteral" + String(aiProvider == 0 ? " selected" : "") + R"rawliteral(>Zhipu GLM-4-Flash (бесплатно)</option>
      <option value="1")rawliteral" + String(aiProvider == 1 ? " selected" : "") + R"rawliteral(>DeepSeek (deepseek-chat)</option>
      <option value="2")rawliteral" + String(aiProvider == 2 ? " selected" : "") + R"rawliteral(>Alibaba Qwen (qwen-turbo)</option>
    </select>
  </div>
  <div class="row">
    <input id="apikey" type="password" placeholder="Вставьте Authorization Key / API-ключ..." value=")rawliteral" + htmlEscape(aiApiKey) + R"rawliteral(">
    <button class="tama" style="width:auto;padding:0 14px" onclick="saveKey()">Сохранить</button>
  </div>
  <div id="keyStatus">)rawliteral" + String(aiApiKey.isEmpty() ? "Ключ не задан (работает офлайн-режим)" : "Ключ сохранён в памяти робота") + R"rawliteral(</div>
</div>

<script>
function cmd(q){ fetch('/cmd?'+q+'&t='+Date.now()); }
async function sendChat(){
  let m = document.getElementById('msg').value.trim();
  if(!m) return;
  document.getElementById('reply').innerText = 'Agusha думает...';
  document.getElementById('msg').value = '';
  await fetch('/chat?text='+encodeURIComponent(m));
  for(let i=0; i<16; i++){
    await new Promise(r => setTimeout(r, 1000));
    let st = await (await fetch('/status?t='+Date.now())).text();
    if(st !== 'BUSY'){
      document.getElementById('reply').innerText = st;
      break;
    }
  }
}
async function saveKey(){
  let k = document.getElementById('apikey').value.trim();
  let p = document.getElementById('prov').value;
  document.getElementById('keyStatus').innerText = 'Сохраняю...';
  let r = await fetch('/savekey?prov='+p+'&key='+encodeURIComponent(k));
  document.getElementById('keyStatus').innerText = await r.text();
}
</script></body></html>
)rawliteral";
  appServer.send(200, "text/html", html);
}

// =========================================================================
// БЛОК 14Б: ОБРАБОТЧИКИ КОМАНД, АСИНХРОННОГО ЧАТА И СОХРАНЕНИЯ КЛЮЧА
// =========================================================================
void handleSaveKey() {
  if (appServer.hasArg("prov")) {
    aiProvider = appServer.arg("prov").toInt();
  }
  if (appServer.hasArg("key")) {
    aiApiKey = appServer.arg("key");
    aiApiKey.trim();
  }
  prefs.begin("agusha", false);
  prefs.putString("ai_key", aiApiKey);
  prefs.putInt("ai_prov", aiProvider);
  prefs.end();

  gigaAccessToken = "";
  gigaTokenExpires = 0;
  lastPollinationsCall = 0;
  lastAiError = "";
  playHappySound();

  if (aiApiKey.isEmpty()) {
    appServer.send(200, "text/plain; charset=utf-8", "Ключ очищен (включён офлайн-режим)");
  } else {
    appServer.send(200, "text/plain; charset=utf-8", "Ключ сохранён! ИИ готов к работе.");
  }
}

void handleAppCmd() {
  unsigned long now = millis();
  lastUserInteraction = now;
  autoScreensaverActive = false;

  if (appServer.hasArg("page")) {
    int p = appServer.arg("page").toInt();
    if (p >= 0 && p <= 6) {
      currentPage = p;
      clockSubPage = 0;
      weatherSubPage = 0;
      playTapSound();
    }
  }
  if (appServer.hasArg("cat")) {
    hasAiCat = false;
    currentPage = 4;
    playTapSound();
  }
  if (appServer.hasArg("char")) {
    int c = appServer.arg("char").toInt();
    if (c >= 0 && c < TOTAL_CHARS) {
      robotCharacter = c;
      currentMood = pickMoodByCharacter();
      currentPage = 0;
      lastSaccade = 0;
      charBannerUntil = now + 2200;
      playMusicMelody();
    }
  }
  if (appServer.hasArg("mood")) {
    affectionLevel = min(100, affectionLevel + 10);
    saveAffection();
    currentMood = (currentMood + 1) % 18;
    currentPage = 0;
    lastSaccade = 0;
    lastRandomMood = now;
    leftEye.targetX = 18; leftEye.targetY = 14;
    rightEye.targetX = 74; rightEye.targetY = 14;
    playHappySound();
  }
  if (appServer.hasArg("feed"))  { feedTamagotchi(); currentPage = 6; }
  if (appServer.hasArg("play"))  { playWithTamagotchi(); currentPage = 0; }
  if (appServer.hasArg("sleep")) { toggleSleepTamagotchi(); currentPage = 0; }
  if (appServer.hasArg("rps"))   { startRpsGame(); }
  if (appServer.hasArg("sound")) { playRandomMelody(); }
  if (appServer.hasArg("bright")) {
    highBrightness = !highBrightness;
    display.ssd1306_command(0x81);
    display.ssd1306_command(highBrightness ? 255 : 1);
    display.display();
    playTapSound();
  }
  appServer.send(200, "text/plain", "OK");
}

void handleAppStatus() {
  if (pendingChatRequest) {
    appServer.send(200, "text/plain; charset=utf-8", "BUSY");
  } else {
    String webReply = lastAiError.isEmpty() ? aiThought : (aiThought + " [" + lastAiError + "]");
    appServer.send(200, "text/plain; charset=utf-8", webReply);
  }
}

void handleAppChat() {
  if (!appServer.hasArg("text")) { appServer.send(400, "text/plain", "Empty"); return; }
  pendingChatText = appServer.arg("text");
  pendingChatRequest = true;
  lastAiError = "";
  autoScreensaverActive = false;
  lastUserInteraction = millis();
  appServer.send(200, "text/plain; charset=utf-8", "OK");
}

// =========================================================================
// БЛОК 15: СЕНСОР TTP223 (ВЫХОД ИЗ СКРИНСЕЙВЕРА, 7 ЭКРАНОВ, 6 ХАРАКТЕРОВ)
// =========================================================================
void handleTouch() {
  bool currentPinState = digitalRead(TOUCH_PIN);
  unsigned long now = millis();

  // Фильтр дребезга 35 мс
  static unsigned long lastEdgeTime = 0;
  if (currentPinState != lastPinState) {
    if (now - lastEdgeTime < 35) return;
    lastEdgeTime = now;
  }

  if (currentPinState && !lastPinState) {
    lastUserInteraction = now;
    // Первое касание при активном скринсейвере мгновенно возвращает на глаза
    if (autoScreensaverActive) {
      autoScreensaverActive = false;
      currentPage = 0;
      isLongPressHandled = true;
      tapCounter = 0;
      lastPinState = currentPinState;
      playTapSound();
      return;
    }
    pressStartTime = now;
    isLongPressHandled = false;
  } else if (currentPinState && lastPinState) {
    lastUserInteraction = now;
    // УДЕРЖАНИЕ (> 800 мс): перелистывание 7 основных экранов строго по кругу
    if ((now - pressStartTime > LONG_PRESS_TIME) && !isLongPressHandled) {
      playTapSound();
      currentPage = (currentPage + 1) % 7; // 0:Глаза -> 1:Время -> 2:Погода -> 3:Шутка -> 4:Арт -> 5:Игра -> 6:Тамагочи
      clockSubPage = 0;
      weatherSubPage = 0;
      if (currentPage == 5) startRpsGame();
      isLongPressHandled = true;
      tapCounter = 0;
    }
  } else if (!currentPinState && lastPinState) {
    lastUserInteraction = now;
    unsigned long pressDur = now - pressStartTime;
    if (pressDur >= 35 && pressDur < LONG_PRESS_TIME && !isLongPressHandled) {
      tapCounter++;
      lastTapTime = now;
    }
  }
  lastPinState = currentPinState;

  if (tapCounter > 0 && (now - lastTapTime > DOUBLE_TAP_DELAY)) {
    lastUserInteraction = now;
    if (tapCounter >= 3) {
      // ТРОЙНОЙ ТАП: смена характера робота (6 характеров)
      robotCharacter = (robotCharacter + 1) % TOTAL_CHARS;
      currentMood = pickMoodByCharacter();
      currentPage = 0;
      charBannerUntil = now + 2200;
      playMusicMelody();
    } else if (tapCounter == 2) {
      // ДВОЙНОЙ ТАП: яркость OLED-экрана
      highBrightness = !highBrightness;
      display.ssd1306_command(0x81);
      display.ssd1306_command(highBrightness ? 255 : 1);
      display.display();
      playNote(1200, 40); playNote(1200, 40);
    } else if (tapCounter == 1) {
      // ОДИНОЧНЫЙ ТАП: действие или подэкран внутри текущего экрана
      if (currentPage == 0) {
        const int orderedMoods[] = {
          MOOD_NORMAL, MOOD_HAPPY, MOOD_SURPRISED, MOOD_SLEEPY, MOOD_ANGRY,
          MOOD_SAD, MOOD_EXCITED, MOOD_LOVE, MOOD_SUSPICIOUS, MOOD_DEVIL,
          MOOD_CONFUSED, MOOD_COOL, MOOD_HEART_EYES, MOOD_DEAD, MOOD_CYCLOPS,
          MOOD_BLUSH_HAPPY, MOOD_MUSIC
        };
        const int moodCount = sizeof(orderedMoods) / sizeof(orderedMoods[0]);
        static int moodStep = 0;
        moodStep = (moodStep + 1) % moodCount;
        currentMood = orderedMoods[moodStep];

        affectionLevel = min(100, affectionLevel + 10);
        saveAffection();
        lastSaccade = 0;
        lastRandomMood = now;
        playHappySound();
      } else if (currentPage == 1) {
        clockSubPage = (clockSubPage + 1) % 2; // Местные часы <-> Мировое время
        playTapSound();
      } else if (currentPage == 2) {
        weatherSubPage = (weatherSubPage + 1) % 2; // Погода сейчас <-> Прогноз на 3 дня
        playTapSound();
      } else if (currentPage == 3) {
        fetchAiThought();
      } else if (currentPage == 4) {
        fetchAiCatArt();
      } else if (currentPage == 5) {
        startRpsGame();
      } else if (currentPage == 6) {
        if (tamaSleeping) toggleSleepTamagotchi();
        else feedTamagotchi();
      }
    }
    tapCounter = 0;
  }
}
// =========================================================================
// БЛОК 16: ЗАСТАВКА, SETUP() И ГЛАВНЫЙ ЦИКЛ LOOP()
// =========================================================================
void playBootAnimation() {
  display.setTextColor(SSD1306_WHITE);
  for (int r = 0; r < 80; r += 6) { display.clearDisplay(); display.fillCircle(64, 32, r, SSD1306_WHITE); display.display(); delay(10); }
  for (int r = 0; r < 80; r += 6) { display.clearDisplay(); display.fillCircle(64, 32, 80, SSD1306_WHITE); display.fillCircle(64, 32, r, SSD1306_BLACK); display.display(); delay(10); }
  display.setFont(&FreeSansBold9pt7b);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds("AGUSHA", 0, 0, &x1, &y1, &w, &h);
  display.clearDisplay(); display.setCursor((SCREEN_WIDTH - w) / 2, 36); display.print("AGUSHA"); display.display();
  delay(1000);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  pinMode(TOUCH_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.ssd1306_command(0x81);
  display.ssd1306_command(255);
  highBrightness = true;
  display.setTextColor(SSD1306_WHITE);

  u8g2_for_adafruit_gfx.begin(display);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);

  loadConfig();
  loadTamagotchi();
  leftEye.init(18, 14, 36, 36);
  rightEye.init(74, 14, 36, 36);
  playLevelUpMelody();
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
  appServer.on("/status", handleAppStatus);
  appServer.on("/savekey", handleSaveKey);
  appServer.begin();

  resolveCityCoordsIfNeeded();
  getWeatherAndForecast();
  fetchAiThought();

  unsigned long now = millis();
  lastWeatherUpdate = now;
  lastAiUpdate = now;
  lastUserInteraction = now;
}

void loop() {
  if (inConfigMode) { configServer.handleClient(); return; }
  appServer.handleClient();

  if (pendingChatRequest) {
    delay(60);
    String prompt = "Ты мини-робот Agusha. Хозяин написал: " + pendingChatText +
                    ". Ответь смешно на русском языке без смайлов, до 55 символов.";
    String reply = askPollinationsAI(prompt, 15000);
    bool hasCyrillic = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);

    if (!hasCyrillic || reply.length() < 2) {
      if (lastAiError.isEmpty() && aiApiKey.isEmpty()) lastAiError = "Ключ пуст";
      reply = "Бип-буп! Понял тебя, хозяин!";
    } else if (reply.length() > 130) {
      int cut = 126;
      while (cut > 0 && (((uint8_t)reply[cut] & 0xC0) == 0x80)) cut--;
      reply = reply.substring(0, cut) + "...";
    }

    aiThought = reply;
    currentPage = 3;
    currentMood = MOOD_EXCITED;
    lastUserInteraction = millis();
    pendingChatRequest = false;
    playHappySound();
  }

  unsigned long now = millis();
  handleTouch();
  updateTamagotchiNeeds();

  // Автовыход с рабочих экранов на глаза при бездействии > 10 секунд
  if (!autoScreensaverActive && currentPage != 0 && (now - lastUserInteraction > INACTIVITY_TIMEOUT_MS)) {
    currentPage = 0;
    clockSubPage = 0;
    weatherSubPage = 0;
    tapCounter = 0;
    lastSaccade = 0;
    playTapSound();
  }

  // Запуск сменяющихся скринсейверов при полном бездействии дольше 5 минут (300 000 мс)
  if (!autoScreensaverActive && (now - lastUserInteraction > SCREENSAVER_IDLE_MS)) {
    autoScreensaverActive = true;
    lastScreensaverSwitch = now;
    screensaverType = 0;
  }

  // Почасовой перезвон (tm_sec < 3)
  struct tm t;
  if (getFastLocalTime(&t)) {
    if (t.tm_min == 0 && t.tm_sec < 3 && t.tm_hour != lastChimeHour) {
      lastChimeHour = t.tm_hour;
      if (t.tm_hour >= 8 && t.tm_hour <= 22) playHourlyMelody();
    }
  }

  if (now - lastRandomMood > 45000UL) {
    lastRandomMood = now;
    if (!tamaSleeping && tamaHunger >= 20 && tamaEnergy >= 15) {
      currentMood = pickMoodByCharacter();
    }
    lastSaccade = 0;
  }

  if (currentPage == 0 && !autoScreensaverActive) {
    if (now - lastWeatherUpdate > 600000UL) { getWeatherAndForecast(); lastWeatherUpdate = now; }
    if (now - lastAiUpdate > 180000UL) { fetchAiThought(); lastAiUpdate = now; }
  }

  display.clearDisplay();
  if (autoScreensaverActive) {
    drawScreensaverMode();
  } else {
    switch (currentPage) {
      case 0: drawEmoPage(); break;
      case 1:
        if (clockSubPage == 0) drawClock();
        else drawWorldClock();
        break;
      case 2:
        if (weatherSubPage == 0) drawWeatherCard();
        else drawForecastPage();
        break;
      case 3: drawAiThoughtPage(); break;
      case 4: drawAiCatPage(); break;
      case 5: drawRpsPage(); break;
      case 6: drawTamagotchiPage(); break;
    }
  }
  display.display();
}
