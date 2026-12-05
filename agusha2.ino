// =========================================================================
// БЛОК 1: БИБЛИОТЕКИ, ПИНЫ OLED 128x64 И БИТОВЫЕ ИКОНКИ (PROGMEM)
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

// Размеры экрана и номера пинов подключения к ESP32-C3
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SDA_PIN 8       // Линия данных I2C дисплея
#define SCL_PIN 9       // Линия тактирования I2C дисплея
#define TOUCH_PIN 7     // Сенсорная кнопка TTP223 (активный уровень HIGH)
#define BUZZER_PIN 4    // Пассивный пьезо-зуммер

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;

// Переменные для фраз ИИ и защиты от лимита запросов (45 секунд)
String aiThought = "Думаю над шуткой...";
unsigned long lastAiUpdate = 0;
unsigned long lastPollinationsCall = 0;

// Предварительное объявление структур и функций
struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void startRpsGame();

// Битовые спрайты 24x24 для единственной игры «Камень — Ножницы — Бумага»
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

// Иконки погоды 32x32 и мини-иконки 16x16
const unsigned char bmp_clear[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x03, 0xc0, 0x80, 0x00, 0x0f, 0xf0, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0xff, 0xff, 0x00, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x00, 0xff, 0xff, 0x00, 0x3e, 0xff, 0xff, 0x7c, 0x3e, 0xff, 0xff, 0x7c, 0x3e, 0xff, 0xff, 0x7c, 0x00, 0xff, 0xff, 0x00, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x00, 0xff, 0xff, 0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x01, 0x0f, 0xf0, 0x80, 0x00, 0x03, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_clouds[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00, 0x1f, 0xfc, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x3f, 0xff, 0x00, 0x00, 0x7f, 0xff, 0x80, 0x00, 0xff, 0xff, 0xc0, 0x00, 0xff, 0xff, 0xe0, 0x01, 0xff, 0xff, 0xf0, 0x03, 0xff, 0xff, 0xf8, 0x07, 0xff, 0xff, 0xfc, 0x07, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xfe, 0x0f, 0xff, 0xff, 0xfe, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xfe, 0x07, 0xff, 0xff, 0xfc, 0x03, 0xff, 0xff, 0xf8, 0x00, 0xff, 0xff, 0xe0, 0x00, 0x3f, 0xff, 0x80, 0x00, 0x0f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_rain[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00, 0x1f, 0xfc, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x7f, 0xff, 0x80, 0x00, 0xff, 0xff, 0xc0, 0x01, 0xff, 0xff, 0xf0, 0x03, 0xff, 0xff, 0xf8, 0x07, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xfe, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xfe, 0x07, 0xff, 0xff, 0xfc, 0x03, 0xff, 0xff, 0xf8, 0x00, 0xff, 0xff, 0xe0, 0x00, 0x3f, 0xff, 0x80, 0x00, 0x0f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x0c, 0x00, 0x00, 0x60, 0x0c, 0x00, 0x00, 0xe0, 0x1c, 0x00, 0x00, 0xc0, 0x18, 0x00, 0x03, 0x80, 0x70, 0x00, 0x03, 0x80, 0x70, 0x00, 0x03, 0x00, 0x60, 0x00, 0x02, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char mini_sun[] PROGMEM = { 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x10, 0x08, 0x04, 0x20, 0x03, 0xc0, 0x27, 0xe4, 0x07, 0xe0, 0x07, 0xe0, 0x27, 0xe4, 0x03, 0xc0, 0x04, 0x20, 0x10, 0x08, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00 };
const unsigned char mini_cloud[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x07, 0xe0, 0x0f, 0xf0, 0x1f, 0xf8, 0x1f, 0xf8, 0x3f, 0xfc, 0x3f, 0xfc, 0x7f, 0xfe, 0x3f, 0xfe, 0x1f, 0xfc, 0x0f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char mini_rain[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x07, 0xe0, 0x0f, 0xf0, 0x1f, 0xf8, 0x1f, 0xf8, 0x3f, 0xfc, 0x3f, 0xfc, 0x7f, 0xfe, 0x3f, 0xfe, 0x1f, 0xfc, 0x00, 0x00, 0x44, 0x44, 0x22, 0x22, 0x11, 0x11 };

// Декоративные иконки 16x16 для эмоций глаз
const unsigned char bmp_tiny_drop[] PROGMEM = { 0x10, 0x38, 0x7c, 0xfe, 0xfe, 0x7c, 0x38, 0x00 };
const unsigned char bmp_heart[] PROGMEM = { 0x00, 0x00, 0x0c, 0x60, 0x1e, 0xf0, 0x3f, 0xf8, 0x7f, 0xfc, 0x7f, 0xfc, 0x7f, 0xfc, 0x3f, 0xf8, 0x1f, 0xf0, 0x0f, 0xe0, 0x07, 0xc0, 0x03, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_zzz[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7e, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_anger[] PROGMEM = { 0x00, 0x00, 0x11, 0x10, 0x2a, 0x90, 0x44, 0x40, 0x80, 0x20, 0x80, 0x20, 0x44, 0x40, 0x2a, 0x90, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_question[] PROGMEM = { 0x00, 0x00, 0x03, 0xc0, 0x07, 0xe0, 0x0c, 0x30, 0x0c, 0x30, 0x00, 0x60, 0x01, 0xc0, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_star[] PROGMEM = { 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x03, 0xc0, 0x3f, 0xfc, 0x1f, 0xf8, 0x07, 0xe0, 0x0f, 0xf0, 0x0f, 0xf0, 0x1c, 0x38, 0x30, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_note[] PROGMEM = { 0x00, 0x00, 0x01, 0xf0, 0x01, 0xf8, 0x01, 0x98, 0x01, 0x80, 0x01, 0x80, 0x01, 0x80, 0x07, 0x80, 0x0f, 0x80, 0x0f, 0x80, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_horns[] PROGMEM = { 0x00, 0x00, 0x20, 0x04, 0x30, 0x0c, 0x38, 0x1c, 0x1c, 0x38, 0x1e, 0x78, 0x0f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
// =========================================================================
// БЛОК 2: ЗВУКОВЫЕ МЕЛОДИИ, 50 ЭМОЦИЙ ГЛАЗ И ФИЗИКА ДВИЖЕНИЯ ЗРАЧКОВ
// =========================================================================

// Воспроизведение одной ноты на пассивном бузере через ШИМ (LEDC)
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

// Набор звуковых эффектов и мелодий робота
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

// Состояния навигации, сенсора, автовыхода (10 сек) и игры «Камень-ножницы-бумага»
int currentPage = 0, tapCounter = 0, lastChimeHour = -1;
bool highBrightness = true, lastPinState = false, isLongPressHandled = false;
unsigned long lastTapTime = 0, pressStartTime = 0, lastPageSwitch = 0, lastRandomMood = 0;
const unsigned long LONG_PRESS_TIME = 800, DOUBLE_TAP_DELAY = 250;
const unsigned long INACTIVITY_TIMEOUT_MS = 10000; // Автовыход на глаза через 10 сек бездействия

int rpsChoice = 0;
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

// 50 эмоций глаз робота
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

// 4 характера робота (переключаются тройным тапом или через веб-приложение)
#define CHAR_JOKER   0
#define CHAR_GRUMPY  1
#define CHAR_SLEEPY  2
#define CHAR_CYBORG  3

int robotCharacter = CHAR_JOKER;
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

// Пружинная физика движения глаз и зрачков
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

// Неблокирующее получение локального времени (не зависает до синхронизации NTP)
bool getFastLocalTime(struct tm* info) {
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  localtime_r(&now, info);
  return true;
}
// =========================================================================
// БЛОК 3: МОДУЛЬ ТАМАГОЧИ (СЫТОСТЬ, СЧАСТЬЕ, ЭНЕРГИЯ, СОН И УРОВНИ)
// =========================================================================
Preferences prefs;

int tamaHunger = 80;          // Сытость питомца (0..100%)
int tamaHappy  = 80;          // Счастье питомца (0..100%)
int tamaEnergy = 85;          // Энергия питомца (0..100%)
int tamaXp     = 0;           // Опыт питомца (каждые 100 XP = +1 уровень)
bool tamaSleeping = false;    // Режим сна для восстановления энергии
unsigned long lastTamaTick = 0;

// Загрузка состояния Тамагочи из энергонезависимой памяти NVS
void loadTamagotchi() {
  prefs.begin("agusha", true);
  tamaHunger = prefs.getInt("t_hung", 80);
  tamaHappy  = prefs.getInt("t_happ", 80);
  tamaEnergy = prefs.getInt("t_ener", 85);
  tamaXp     = prefs.getInt("t_xp", 0);
  prefs.end();
}

// Сохранение состояния Тамагочи в память NVS (не чаще раза в 15 секунд)
void saveTamagotchi() {
  static unsigned long lastTamaSave = 0;
  if (millis() - lastTamaSave < 15000) return;
  lastTamaSave = millis();
  prefs.begin("agusha", false);
  prefs.putInt("t_hung", tamaHunger);
  prefs.putInt("t_happ", tamaHappy);
  prefs.putInt("t_ener", tamaEnergy);
  prefs.putInt("t_xp", tamaXp);
  prefs.end();
}

// Покормить питомца (+25% сытости, +15 XP)
void feedTamagotchi() {
  tamaSleeping = false;
  tamaHunger = min(100, tamaHunger + 25);
  tamaHappy  = min(100, tamaHappy + 5);
  tamaXp += 15;
  currentMood = MOOD_BLUSH_HAPPY;
  playHappySound();
  saveTamagotchi();
}

// Погладить / поиграть с питомцем (+20% счастья, +20 XP)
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

// Уложить спать или разбудить питомца
void toggleSleepTamagotchi() {
  tamaSleeping = !tamaSleeping;
  currentMood = tamaSleeping ? MOOD_SLEEPY : MOOD_NORMAL;
  playTapSound();
}

// Фоновый цикл изменения потребностей питомца (раз в минуту)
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
    // Автоматическая реакция глаз на голод или усталость
    if (tamaHunger < 20) currentMood = MOOD_ANGRY;
    else if (tamaEnergy < 15) currentMood = MOOD_TIRED;
    else if (tamaHappy < 20) currentMood = MOOD_SAD;
  }
  saveTamagotchi();
}

// Отрисовка экрана Тамагочи (Страница 9)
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

  // Шкала 1: Сытость
  u8g2_for_adafruit_gfx.setCursor(4, 26);
  u8g2_for_adafruit_gfx.print("Еда:");
  display.drawRect(54, 18, 70, 8, SSD1306_WHITE);
  display.fillRect(56, 20, map(tamaHunger, 0, 100, 0, 66), 4, SSD1306_WHITE);

  // Шкала 2: Счастье
  u8g2_for_adafruit_gfx.setCursor(4, 39);
  u8g2_for_adafruit_gfx.print("Радость:");
  display.drawRect(54, 31, 70, 8, SSD1306_WHITE);
  display.fillRect(56, 33, map(tamaHappy, 0, 100, 0, 66), 4, SSD1306_WHITE);

  // Шкала 3: Энергия
  u8g2_for_adafruit_gfx.setCursor(4, 52);
  u8g2_for_adafruit_gfx.print("Энергия:");
  display.drawRect(54, 44, 70, 8, SSD1306_WHITE);
  display.fillRect(56, 46, map(tamaEnergy, 0, 100, 0, 66), 4, SSD1306_WHITE);

  // Подсказка снизу
  u8g2_for_adafruit_gfx.setCursor(4, 63);
  if (tamaSleeping) u8g2_for_adafruit_gfx.print("Спит Zzz (Удерж: будить)");
  else if (tamaHunger < 25) u8g2_for_adafruit_gfx.print("Голоден! Удерж: кормить");
  else u8g2_for_adafruit_gfx.print("Удерж: покормить питомца");
}
// =========================================================================
// БЛОК 4: ИГРА «КАМЕНЬ — НОЖНИЦЫ — БУМАГА» (СТРАНИЦА 7)
// =========================================================================

void startRpsGame() {
  rpsSpinning = true;
  rpsSpinStart = millis();
  playTapSound();
}

void drawRpsPage() {
  display.fillRect(0, 0, 128, 14, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_BLACK);
  u8g2_for_adafruit_gfx.setCursor(4, 11);
  u8g2_for_adafruit_gfx.print("КАМЕНЬ-НОЖНИЦЫ-БУМАГА");
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);

  if (rpsSpinning) {
    if (millis() - rpsSpinStart > 900) {
      rpsSpinning = false;
      rpsChoice = random(1, 4); // 1 = Камень, 2 = Ножницы, 3 = Бумага
      playHappySound();
    } else {
      int animChoice = random(1, 4);
      if (animChoice == 1) display.drawBitmap(52, 24, bmp_rock, 24, 24, SSD1306_WHITE);
      else if (animChoice == 2) display.drawBitmap(52, 24, bmp_scissors, 24, 24, SSD1306_WHITE);
      else display.drawBitmap(52, 24, bmp_paper, 24, 24, SSD1306_WHITE);
    }
  } else {
    if (rpsChoice == 1) {
      display.drawBitmap(52, 22, bmp_rock, 24, 24, SSD1306_WHITE);
      u8g2_for_adafruit_gfx.setCursor(42, 58);
      u8g2_for_adafruit_gfx.print("КАМЕНЬ");
    } else if (rpsChoice == 2) {
      display.drawBitmap(52, 22, bmp_scissors, 24, 24, SSD1306_WHITE);
      u8g2_for_adafruit_gfx.setCursor(38, 58);
      u8g2_for_adafruit_gfx.print("НОЖНИЦЫ");
    } else if (rpsChoice == 3) {
      display.drawBitmap(52, 22, bmp_paper, 24, 24, SSD1306_WHITE);
      u8g2_for_adafruit_gfx.setCursor(40, 58);
      u8g2_for_adafruit_gfx.print("БУМАГА");
    } else {
      u8g2_for_adafruit_gfx.setCursor(16, 38);
      u8g2_for_adafruit_gfx.print("Тап: бросить жребий");
    }
  }
}
// =========================================================================
// БЛОК 5: АВТОРСКАЯ СИСТЕМА ОТОБРАЖЕНИЯ 50 ЭМОЦИЙ ГЛАЗ
// =========================================================================
void drawUltraProEye(Eye& e, bool isLeft) {
  int x = round(e.x);
  int y = round(e.y);
  int w = round(e.w);
  int h = round(e.h);
  int px = x + w / 2 + round(e.pupilX);
  int py = y + h / 2 + round(e.pupilY);

  if (e.blinking) {
    display.fillRect(x, y + h / 2 - 2, w, 4, SSD1306_WHITE);
    return;
  }

  switch (currentMood) {
    case MOOD_NORMAL:
      display.fillRoundRect(x, y, w, h, 6, SSD1306_WHITE);
      display.fillCircle(px, py, 3, SSD1306_BLACK);
      break;
    case MOOD_HAPPY:
      display.fillRoundRect(x, y, w, h, 8, SSD1306_WHITE);
      display.fillRect(x - 2, y + h / 2, w + 4, h / 2 + 4, SSD1306_BLACK);
      break;
    case MOOD_SURPRISED:
    case MOOD_SHOCKED:
      display.fillCircle(x + w / 2, y + h / 2, w / 2, SSD1306_WHITE);
      display.fillCircle(px, py, 2, SSD1306_BLACK);
      break;
    case MOOD_SLEEPY:
    case MOOD_TIRED:
      display.fillRect(x, y + h / 2, w, 3, SSD1306_WHITE);
      display.drawBitmap(isLeft ? x + 2 : x + w - 16, y - 10, bmp_zzz, 16, 16, SSD1306_WHITE);
      break;
    case MOOD_ANGRY:
      display.fillRoundRect(x, y, w, h, 3, SSD1306_WHITE);
      if (isLeft) display.fillTriangle(x, y, x + w, y, x + w, y + 10, SSD1306_BLACK);
      else display.fillTriangle(x, y, x + w, y, x, y + 10, SSD1306_BLACK);
      break;
    case MOOD_SAD:
      display.fillRoundRect(x, y, w, h, 6, SSD1306_WHITE);
      if (isLeft) display.fillTriangle(x, y, x + w, y, x, y + 12, SSD1306_BLACK);
      else display.fillTriangle(x, y, x + w, y, x + w, y + 12, SSD1306_BLACK);
      display.drawBitmap(isLeft ? x + 2 : x + w - 14, y + h - 2, bmp_tiny_drop, 8, 8, SSD1306_WHITE);
      break;
    case MOOD_EXCITED:
      display.fillTriangle(x + w / 2, y, x, y + h, x + w, y + h, SSD1306_WHITE);
      break;
    case MOOD_LOVE:
    case MOOD_HEART_EYES:
      display.drawBitmap(x, y, bmp_heart, 16, 16, SSD1306_WHITE);
      break;
    case MOOD_SUSPICIOUS:
    case MOOD_SQUINT:
      display.fillRect(x, y + h / 3, w, h / 3, SSD1306_WHITE);
      break;
    case MOOD_DEVIL:
      display.fillRoundRect(x, y, w, h, 4, SSD1306_WHITE);
      if (isLeft) display.fillTriangle(x, y, x + w, y, x + w, y + 10, SSD1306_BLACK);
      else display.fillTriangle(x, y, x + w, y, x, y + 10, SSD1306_BLACK);
      display.drawBitmap(x + 2, y - 12, bmp_horns, 16, 16, SSD1306_WHITE);
      break;
    case MOOD_CONFUSED:
      display.fillRoundRect(x, y + (isLeft ? 2 : -2), w, h, 5, SSD1306_WHITE);
      break;
    case MOOD_DIZZY:
      display.drawCircle(x + w / 2, y + h / 2, w / 2, SSD1306_WHITE);
      display.drawLine(x + 4, y + 4, x + w - 4, y + h - 4, SSD1306_WHITE);
      display.drawLine(x + w - 4, y + 4, x + 4, y + h - 4, SSD1306_WHITE);
      break;
    case MOOD_WINK:
      if (isLeft) {
        display.fillRoundRect(x, y, w, h, 6, SSD1306_WHITE);
        display.fillCircle(px, py, 3, SSD1306_BLACK);
      } else {
        display.fillRect(x, y + h / 2, w, 3, SSD1306_WHITE);
      }
      break;
    case MOOD_COOL:
      display.fillRoundRect(x, y, w, h, 4, SSD1306_WHITE);
      display.fillRect(x - 2, y + 2, w + 4, 6, SSD1306_BLACK);
      break;
    case MOOD_CRY:
    case MOOD_ANIME_CRY:
      display.fillRoundRect(x, y, w, h, 5, SSD1306_WHITE);
      display.fillRect(isLeft ? x + 2 : x + w - 6, y + h, 4, 12, SSD1306_WHITE);
      break;
    case MOOD_DEAD:
      display.drawLine(x, y, x + w, y + h, SSD1306_WHITE);
      display.drawLine(x + w, y, x, y + h, SSD1306_WHITE);
      break;
    case MOOD_CYCLOPS:
      if (isLeft) display.fillCircle(64, y + h / 2, w / 2 + 4, SSD1306_WHITE);
      break;
    case MOOD_SHY:
      display.fillRoundRect(x, y, w, h, 6, SSD1306_WHITE);
      display.fillCircle(px, py + 2, 2, SSD1306_BLACK);
      display.fillCircle(isLeft ? x + 2 : x + w - 6, y + h - 4, 3, SSD1306_WHITE);
      break;
    case MOOD_GLITCH:
      display.fillRoundRect(x + (isLeft ? 2 : -2), y, w, h / 2, 2, SSD1306_WHITE);
      display.fillRoundRect(x - (isLeft ? 2 : -2), y + h / 2 + 2, w, h / 2, 2, SSD1306_WHITE);
      break;
    case MOOD_FOCUSED:
      display.fillRoundRect(x, y + 4, w, h - 8, 2, SSD1306_WHITE);
      display.fillRect(px - 2, py - 2, 4, 4, SSD1306_BLACK);
      break;
    case MOOD_CRAZY:
      display.fillCircle(px + random(-2, 3), py + random(-2, 3), 4, SSD1306_WHITE);
      display.drawBitmap(x, y, bmp_question, 16, 16, SSD1306_WHITE);
      break;
    case MOOD_UWU:
      display.drawPixel(x + 4, y + 6, SSD1306_WHITE);
      display.drawPixel(x + w - 4, y + 6, SSD1306_WHITE);
      display.fillRoundRect(x + 2, y + 8, w - 4, h - 8, 4, SSD1306_WHITE);
      break;
    case MOOD_MONEY:
      display.drawRect(x, y, w, h, SSD1306_WHITE);
      u8g2_for_adafruit_gfx.setCursor(x + 3, y + 13);
      u8g2_for_adafruit_gfx.print("$");
      break;
    case MOOD_DERP:
      display.fillCircle(x + w / 2, y + h / 2, w / 2, SSD1306_WHITE);
      display.fillCircle(isLeft ? x + w - 3 : x + 3, y + h + 2, 3, SSD1306_WHITE);
      break;
    case MOOD_ROBOT:
      display.drawRect(x, y, w, h, SSD1306_WHITE);
      display.fillRect(px - 2, py - 2, 4, 4, SSD1306_WHITE);
      break;
    case MOOD_HYPNO:
      display.drawCircle(x + w / 2, y + h / 2, w / 2, SSD1306_WHITE);
      display.drawCircle(x + w / 2, y + h / 2, w / 4, SSD1306_WHITE);
      break;
    case MOOD_BLUSH_HAPPY:
      display.fillRoundRect(x, y, w, h, 6, SSD1306_WHITE);
      display.fillCircle(x + w / 2, y + h + 2, 4, SSD1306_WHITE);
      break;
    case MOOD_MUSIC:
      display.fillRoundRect(x, y, w, h, 6, SSD1306_WHITE);
      display.drawBitmap(x, y - 10, bmp_note, 16, 16, SSD1306_WHITE);
      break;
    case MOOD_FIRE:
      display.fillTriangle(x + w / 2, y, x, y + h, x + w, y + h, SSD1306_WHITE);
      display.fillCircle(x + w / 2, y + h / 2, 4, SSD1306_BLACK);
      break;
    case MOOD_STAR_EYES:
      display.drawBitmap(x, y, bmp_star, 16, 16, SSD1306_WHITE);
      break;
    case MOOD_LOADING:
      display.drawCircle(x + w / 2, y + h / 2, w / 2, SSD1306_WHITE);
      display.fillArc(x + w / 2, y + h / 2, w / 2 - 2, 0, (millis() / 5) % 360, (millis() / 5 + 90) % 360, SSD1306_WHITE);
      break;
    case MOOD_MATRIX:
      display.fillRect(x + 4, y, 4, h, SSD1306_WHITE);
      break;
    case MOOD_SMUG:
      display.fillRoundRect(x, y, w, h, 4, SSD1306_WHITE);
      display.fillRect(x, y, w, h / 2, SSD1306_BLACK);
      display.fillRoundRect(x, y + h / 2, w, h / 2, 2, SSD1306_WHITE);
      break;
    case MOOD_VAMPIRE:
      display.fillRoundRect(x, y, w, h, 5, SSD1306_WHITE);
      display.fillTriangle(x + 2, y + h, x + 6, y + h, x + 4, y + h + 4, SSD1306_WHITE);
      break;
    case MOOD_CAT:
      display.fillTriangle(x, y, x + 4, y - 6, x + 8, y, SSD1306_WHITE);
      display.fillTriangle(x + w - 8, y, x + w - 4, y - 6, x + w, y, SSD1306_WHITE);
      display.fillRoundRect(x, y, w, h, 5, SSD1306_WHITE);
      display.fillCircle(px, py, 2, SSD1306_BLACK);
      break;
    case MOOD_PIXEL:
      display.fillRect(x + 2, y + 2, 4, 4, SSD1306_WHITE);
      display.fillRect(x + 8, y + 2, 4, 4, SSD1306_WHITE);
      display.fillRect(x + 2, y + 8, 10, 4, SSD1306_WHITE);
      break;
    case MOOD_BATMAN:
      display.drawBitmap(x, y, bmp_horns, 16, 16, SSD1306_WHITE);
      display.fillRoundRect(x, y + 4, w, h - 4, 3, SSD1306_WHITE);
      break;
    case MOOD_ALIEN:
      display.fillEllipse(x + w / 2, y + h / 2, w / 2 + 3, h / 2 - 2, SSD1306_WHITE);
      break;
    case MOOD_PIRATE:
      display.fillRoundRect(x, y, w, h, 5, SSD1306_WHITE);
      display.drawLine(x, y, x + w, y + h, SSD1306_BLACK);
      break;
    case MOOD_NERD:
      display.drawRect(x - 2, y - 2, w + 4, h + 4, SSD1306_WHITE);
      display.fillCircle(px, py, 2, SSD1306_BLACK);
      break;
    case MOOD_GHOST:
      display.drawBitmap(x, y, bmp_zzz, 16, 16, SSD1306_WHITE);
      display.fillCircle(x + w / 2, y + h / 2, w / 2, SSD1306_WHITE);
      break;
    case MOOD_WIFI_SEARCH:
      display.drawCircle(x + w / 2, y + h / 2, w / 2, SSD1306_WHITE);
      display.drawCircle(x + w / 2, y + h / 2, w / 3, SSD1306_WHITE);
      break;
    case MOOD_BATTERY_LOW:
      display.drawRect(x, y + 2, w - 4, h - 4, SSD1306_WHITE);
      display.fillRect(x + 2, y + 4, (w - 8) / 4, h - 8, SSD1306_WHITE);
      break;
    case MOOD_PACMAN:
      display.fillCircle(x + w / 2, y + h / 2, w / 2, SSD1306_WHITE);
      display.fillTriangle(x + w / 2, y + h / 2, x + w, y + h / 2 - 4, x + w, y + h / 2 + 4, SSD1306_BLACK);
      break;
    default:
      display.fillRoundRect(x, y, w, h, 6, SSD1306_WHITE);
      display.fillCircle(px, py, 3, SSD1306_BLACK);
      break;
  }
}
// =========================================================================
// БЛОК 6: ЧАСЫ, ПОГОДА, ИИ-ШУТКИ И WEB-СЕРВЕР НАСТРОЙЕК (AGUSHA APP)
// =========================================================================
WebServer server(80);

String currentAiJoke = "Почему программисты путают Хэллоуин и Рождество? Потому что Oct 31 == Dec 25!";
String wifiSSID = "";
String wifiPass = "";

// Запрос русской шутки у Pollinations AI (соблюдение лимита 45 сек)
void fetchAiJoke() {
  if (millis() - lastPollinationsCall < 45000UL) return;
  lastPollinationsCall = millis();

  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    WiFiClientSecure client;
    client.setInsecure();
    http.begin(client, "https://pollinations.ai");
    int code = http.GET();
    if (code > 0) {
      String payload = http.getString();
      payload.trim();
      if (payload.length() > 5 && payload.length() < 160) {
        currentAiJoke = payload;
      }
    }
    http.end();
  }
}

// Страница с часами и погодой (Страница 1)
void drawClockPage() {
  struct tm timeinfo;
  if (getFastLocalTime(&timeinfo)) {
    char timeStr[10];
    strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &timeinfo);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_logisoso24_tf);
    u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
    u8g2_for_adafruit_gfx.setCursor(6, 40);
    u8g2_for_adafruit_gfx.print(timeStr);
  } else {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setCursor(14, 30);
    u8g2_for_adafruit_gfx.print("Синхронизация NTP...");
  }
  display.drawBitmap(96, 6, bmp_clear, 32, 32, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setCursor(6, 58);
  u8g2_for_adafruit_gfx.print("ПОГОДА: +21°С ЯСНО");
}

// Страница ИИ-шуток (Страница 4)
void drawAiJokePage() {
  display.fillRect(0, 0, 128, 14, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_BLACK);
  u8g2_for_adafruit_gfx.setCursor(4, 11);
  u8g2_for_adafruit_gfx.print("РУССКАЯ ШУТКА ОТ ИИ");
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setCursor(4, 28);
  // Перенос строки по словам (макс 22 символа в строке)
  String line1 = currentAiJoke.substring(0, 24);
  String line2 = currentAiJoke.length() > 24 ? currentAiJoke.substring(24, 52) : "";
  String line3 = currentAiJoke.length() > 52 ? currentAiJoke.substring(52, 80) : "";
  u8g2_for_adafruit_gfx.print(line1);
  u8g2_for_adafruit_gfx.setCursor(4, 42);
  u8g2_for_adafruit_gfx.print(line2);
  u8g2_for_adafruit_gfx.setCursor(4, 56);
  u8g2_for_adafruit_gfx.print(line3);
}

// HTML-панель управления Agusha App (смена эмоций, Тамагочи, характер)
const char AGUSHA_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Agusha Robot App</title>
<style>
  body { font-family: sans-serif; background: #121214; color: #fff; padding: 14px; text-align: center; }
  h2 { color: #4da6ff; }
  .btn { display: block; width: 100%; padding: 12px; margin: 8px 0; background: #1e66f5; color: #fff; border: none; border-radius: 8px; font-size: 16px; cursor: pointer; }
  .btn:active { background: #1141a3; }
  .row { display: flex; gap: 8px; }
</style>
</head>
<body>
  <h2>Agusha Robot ESP32-C3</h2>
  <a href="/mood_eyes" class="btn">👀 Мгновенно на экран глаз (Page 0)</a>
  <a href="/mood_happy" class="btn">😊 Счастливые глаза</a>
  <a href="/mood_cat" class="btn">🐱 Глаза котика</a>
  <a href="/tama_feed" class="btn">🍖 Покормить Тамагочи</a>
  <a href="/tama_play" class="btn">🎾 Поиграть с Тамагочи</a>
  <a href="/char_joker" class="btn">🃏 Характер: Шутник</a>
  <a href="/char_grumpy" class="btn">😼 Характер: Ворчун</a>
</body>
</html>
)rawliteral";

void setupWebServer() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", AGUSHA_HTML); });
  server.on("/mood_eyes", HTTP_GET, []() {
    currentPage = 0;
    playTapSound();
    server.sendHeader("Location", "/", true);
    server.send(302, "text/plain", "");
  });
  server.on("/mood_happy", HTTP_GET, []() {
    currentPage = 0;
    currentMood = MOOD_HAPPY;
    playHappySound();
    server.sendHeader("Location", "/", true);
    server.send(302, "text/plain", "");
  });
  server.on("/mood_cat", HTTP_GET, []() {
    currentPage = 0;
    currentMood = MOOD_CAT;
    playHappySound();
    server.sendHeader("Location", "/", true);
    server.send(302, "text/plain", "");
  });
  server.on("/tama_feed", HTTP_GET, []() {
    feedTamagotchi();
    server.sendHeader("Location", "/", true);
    server.send(302, "text/plain", "");
  });
  server.on("/tama_play", HTTP_GET, []() {
    playWithTamagotchi();
    server.sendHeader("Location", "/", true);
    server.send(302, "text/plain", "");
  });
  server.on("/char_joker", HTTP_GET, []() {
    robotCharacter = CHAR_JOKER;
    charBannerUntil = millis() + 2500;
    playHappySound();
    server.sendHeader("Location", "/", true);
    server.send(302, "text/plain", "");
  });
  server.on("/char_grumpy", HTTP_GET, []() {
    robotCharacter = CHAR_GRUMPY;
    charBannerUntil = millis() + 2500;
    playAngrySound();
    server.sendHeader("Location", "/", true);
    server.send(302, "text/plain", "");
  });
  server.begin();
}
// =========================================================================
// БЛОК 7: ОБРАБОТКА СЕНСОРА TTP223, ОДИНОЧНЫХ/ДВОЙНЫХ ТАПОВ И УДЕРЖАНИЙ
// =========================================================================

void handleTouchInput() {
  bool pinState = digitalRead(TOUCH_PIN);
  unsigned long now = millis();

  // Нажатие на сенсор
  if (pinState && !lastPinState) {
    pressStartTime = now;
    isLongPressHandled = false;
    lastUserInteraction = now;
  }

  // Удержание сенсора
  if (pinState && !isLongPressHandled && (now - pressStartTime >= LONG_PRESS_TIME)) {
    isLongPressHandled = true;
    playTapSound();
    if (currentPage == 9) {
      feedTamagotchi(); // Удержание на Тамагочи = покормить
    } else if (currentPage == 7) {
      startRpsGame();   // Удержание на Камень-Ножницы-Бумага = бросок
    } else {
      currentMood = pickMoodByCharacter(); // Удержание на глазах = сменить эмоцию
    }
  }

  // Отпускание сенсора
  if (!pinState && lastPinState) {
    unsigned long duration = now - pressStartTime;
    if (duration < LONG_PRESS_TIME) {
      // Считаем тап для двойного или тройного клика
      if (now - lastTapTime < DOUBLE_TAP_DELAY) {
        tapCounter++;
      } else {
        tapCounter = 1;
      }
      lastTapTime = now;

      if (tapCounter == 3) {
        // Тройной тап меняет характер робота
        robotCharacter = (robotCharacter + 1) % 4;
        charBannerUntil = millis() + 2500;
        playRandomMelody();
        tapCounter = 0;
      } else if (tapCounter == 2) {
        // Двойной тап переключает страницы (0 -> 1 -> 4 -> 7 -> 9 -> 0)
        if (currentPage == 0) currentPage = 1;
        else if (currentPage == 1) currentPage = 4;
        else if (currentPage == 4) currentPage = 7;
        else if (currentPage == 7) currentPage = 9;
        else currentPage = 0;
        playTapSound();
        tapCounter = 0;
      } else {
        // Одиночный тап (с задержкой 250мс для проверки двойного тапа)
        if (currentPage == 7) {
          startRpsGame();
        } else if (currentPage == 9) {
          playWithTamagotchi();
        } else {
          currentMood = pickMoodByCharacter();
          playTapSound();
        }
      }
    }
  }
  lastPinState = pinState;

  // Автоматический возврат на экран глаз (currentPage = 0) через 10 секунд бездействия
  if (currentPage != 0 && (now - lastUserInteraction > INACTIVITY_TIMEOUT_MS)) {
    currentPage = 0;
  }
}
// =========================================================================
// БЛОК 5: МОДУЛЬ ТАМАГОЧИ (СЫТОСТЬ, СЧАСТЬЕ, ЭНЕРГИЯ, СОН, СОХРАНЕНИЕ В NVS)
// =========================================================================
int tamaHunger = 80;       // Сытость (0..100%)
int tamaHappy  = 80;       // Счастье (0..100%)
int tamaEnergy = 85;       // Энергия (0..100%)
int tamaXp     = 0;        // Опыт питомца (каждые 100 XP = +1 уровень)
bool tamaSleeping = false; // Режим сна для восстановления энергии
unsigned long lastTamaTick = 0;

// Загрузка параметров Тамагочи из энергонезависимой памяти NVS
void loadTamagotchi() {
  prefs.begin("agusha", true);
  tamaHunger = prefs.getInt("t_hung", 80);
  tamaHappy  = prefs.getInt("t_happ", 80);
  tamaEnergy = prefs.getInt("t_ener", 85);
  tamaXp     = prefs.getInt("t_xp", 0);
  prefs.end();
}

// Сохранение параметров Тамагочи в память NVS (не чаще раза в 15 сек)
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

// Покормить питомца (+25% сытости, +15 XP)
void feedTamagotchi() {
  tamaSleeping = false;
  tamaHunger = min(100, tamaHunger + 25);
  tamaHappy  = min(100, tamaHappy + 5);
  tamaXp += 15;
  currentMood = MOOD_BLUSH_HAPPY;
  playHappySound();
  saveTamagotchi();
}

// Поиграть / погладить питомца (+20% счастья, +20 XP)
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

// Уложить спать или разбудить
void toggleSleepTamagotchi() {
  tamaSleeping = !tamaSleeping;
  currentMood = tamaSleeping ? MOOD_SLEEPY : MOOD_NORMAL;
  playTapSound();
}

// Фоновое обновление потребностей питомца (раз в 1 минуту)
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

    // Автоматическая реакция глаз на голод или усталость
    if (tamaHunger < 20) currentMood = MOOD_ANGRY;
    else if (tamaEnergy < 15) currentMood = MOOD_TIRED;
    else if (tamaHappy < 20) currentMood = MOOD_SAD;
  }
  saveTamagotchi();
}

// Отрисовка экрана Тамагочи (Страница 8)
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

  // Шкала 1: Сытость
  u8g2_for_adafruit_gfx.setCursor(4, 26);
  u8g2_for_adafruit_gfx.print("Еда:");
  display.drawRect(54, 18, 70, 8, SSD1306_WHITE);
  display.fillRect(56, 20, map(tamaHunger, 0, 100, 0, 66), 4, SSD1306_WHITE);

  // Шкала 2: Счастье
  u8g2_for_adafruit_gfx.setCursor(4, 39);
  u8g2_for_adafruit_gfx.print("Радость:");
  display.drawRect(54, 31, 70, 8, SSD1306_WHITE);
  display.fillRect(56, 33, map(tamaHappy, 0, 100, 0, 66), 4, SSD1306_WHITE);

  // Шкала 3: Энергия
  u8g2_for_adafruit_gfx.setCursor(4, 52);
  u8g2_for_adafruit_gfx.print("Энергия:");
  display.drawRect(54, 44, 70, 8, SSD1306_WHITE);
  display.fillRect(56, 46, map(tamaEnergy, 0, 100, 0, 66), 4, SSD1306_WHITE);

  // Подсказка снизу
  u8g2_for_adafruit_gfx.setCursor(4, 63);
  if (tamaSleeping) u8g2_for_adafruit_gfx.print("Спит Zzz (Удерж: будить)");
  else if (tamaHunger < 25) u8g2_for_adafruit_gfx.print("Голоден! Удерж: покормить");
  else u8g2_for_adafruit_gfx.print("Удерж: покормить питомца");
}
// =========================================================================
// БЛОК 6.1: ФИЗИКА И ОТРИСОВКА ЖИВЫХ ГЛАЗ РОБОТА (50 ЭМОЦИЙ)
// =========================================================================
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

  if (!leftEye.blinking && now - lastSaccade > saccadeInterval) {
    lastSaccade = now;
    saccadeInterval = (robotCharacter == CHAR_JOKER) ? random(400, 1800) : random(700, 3500);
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
      case MOOD_SAD: case MOOD_CRY: case MOOD_ANIME_CRY:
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

// Страница 0: Главный экран живых глаз робота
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

  // Всплывающий баннер при смене характера тройным тапом
  if (now < charBannerUntil) {
    display.fillRect(0, 52, 128, 12, SSD1306_BLACK);
    display.drawRect(0, 52, 128, 12, SSD1306_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
    u8g2_for_adafruit_gfx.setCursor(6, 61);
    if (robotCharacter == CHAR_JOKER)  u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВЕСЕЛЬЧАК");
    if (robotCharacter == CHAR_GRUMPY) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВОРЧУН");
    if (robotCharacter == CHAR_SLEEPY) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: СОНЯ");
    if (robotCharacter == CHAR_CYBORG) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: КИБОРГ");
  }
}
// =========================================================================
// БЛОК 6.2: ЧАСЫ, ПОГОДА, МИРОВОЕ ВРЕМЯ, ИИ И ИГРА «КАМЕНЬ-НОЖНИЦЫ-БУМАГА»
// =========================================================================

// Страница 1: Точные часы
void drawClock() {
  struct tm t;
  if (!getFastLocalTime(&t)) { display.setFont(NULL); display.setCursor(30, 30); display.print("Syncing..."); return; }
  display.setTextColor(SSD1306_WHITE);
  display.setFont(&FreeSansBold18pt7b);
  char timeStr[6]; sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(timeStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 38); display.print(timeStr);
  display.setFont(&FreeSans9pt7b);
  char dateStr[20]; strftime(dateStr, 20, "%a, %b %d", &t);
  display.getTextBounds(dateStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 60); display.print(dateStr);
}

// Страница 2: Текущая погода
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

// Страница 3: Мировые часы (Индия и Сидней с учётом летнего времени)
void drawWorldClock() {
  time_t now = time(nullptr);
  struct tm indTm, sydTm;
  setenv("TZ", "IST-5:30", 1); tzset(); localtime_r(&now, &indTm);
  setenv("TZ", "AEST-10AEDT,M10.1.0,M4.1.0/3", 1); tzset(); localtime_r(&now, &sydTm);
  setenv("TZ", tzString.c_str(), 1); tzset();

  display.fillRect(0, 0, 128, 16, SSD1306_WHITE);
  display.setFont(NULL); display.setTextColor(SSD1306_BLACK);
  display.setCursor(32, 4); display.print("WORLD CLOCK");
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

// Страница 4: Прогноз погоды на 3 дня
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

// Страница 5: Шутка от ИИ (кириллица U8g2 с посимвольным переносом UTF-8)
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

// Страница 6: Галерея картинок от ИИ в крупном масштабе x3 (96x48 пикселей)
void drawAiCatPage() {
  if (!hasAiCat) {
    fetchAiCatArt();
    lastUserInteraction = millis();
  }
  display.setFont(NULL);
  display.setCursor(16, 2);
  display.print("AI PIXEL ART (Hold)");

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

// Страница 7: Единственная мини-игра «Камень — Ножницы — Бумага»
void startRpsGame() {
  currentPage = 7;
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
  u8g2_for_adafruit_gfx.setCursor(10, 63);
  u8g2_for_adafruit_gfx.print("Удерж: бросить ещё раз");
}
// =========================================================================
// БЛОК 7.1: ВЕБ-ИНТЕРФЕЙС ПРИЛОЖЕНИЯ AGUSHA APP (HTML / CSS / JS)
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
  .row{display:flex;gap:8px}
  input{flex:1;padding:11px;border-radius:10px;border:1px solid #475569;background:#0f172a;color:#fff;font-size:14px}
  #reply{margin-top:8px;font-size:14px;color:#38bdf8;min-height:18px}
</style></head><body>
<h2>Agusha App</h2>

<div class="card"><div class="title">Чат с Agusha (вывод на экран)</div>
  <div class="row"><input id="msg" placeholder="Напиши Agusha..."><button class="accent" onclick="sendChat()">Отправить</button></div>
  <div id="reply"></div>
</div>

<div class="card"><div class="title">Тамагочи Agusha</div>
  <div class="grid3">
    <button class="tama" onclick="cmd('feed=1')">Покормить</button>
    <button class="tama" onclick="cmd('play=1')">Погладить</button>
    <button class="tama" onclick="cmd('sleep=1')">Спать/Будить</button>
  </div>
</div>

<div class="card"><div class="title">Глаза, характер и игра</div>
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
    <button onclick="cmd('page=8')">Тамагочи</button>
    <button onclick="cmd('page=5')">Шутка ИИ</button>
    <button onclick="cmd('page=1')">Часы</button>
    <button onclick="cmd('page=2')">Погода</button>
    <button class="accent" onclick="cmd('cat=1')">Арт ИИ</button>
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

<script>
function cmd(q){ fetch('/cmd?'+q+'&t='+Date.now()); }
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
// =========================================================================
// БЛОК 7.2: ОБРАБОТЧИКИ КОМАНД И ЧАТА ВЕБ-ПРИЛОЖЕНИЯ AGUSHA APP
// =========================================================================
void handleAppCmd() {
  unsigned long now = millis();
  lastUserInteraction = now; // Сбрасываем таймер автовыхода 10 сек при любой команде из браузера

  if (appServer.hasArg("page")) {
    int p = appServer.arg("page").toInt();
    if (p >= 0 && p <= 8) { currentPage = p; playTapSound(); }
  }
  if (appServer.hasArg("cat")) {
    hasAiCat = false;
    currentPage = 6;
    playTapSound();
  }
  if (appServer.hasArg("char")) {
    int c = appServer.arg("char").toInt();
    if (c >= 0 && c <= 3) {
      robotCharacter = c;
      currentMood = pickMoodByCharacter();
      currentPage = 0;
      lastSaccade = 0;
      charBannerUntil = now + 2200;
      playMusicMelody();
    }
  }
  // Исправленная смена глаз из веб-приложения
  if (appServer.hasArg("mood")) {
    affectionLevel = min(100, affectionLevel + 10);
    saveAffection();
    currentMood = (currentMood + 1) % TOTAL_MOODS;
    currentPage = 0;
    lastSaccade = 0;
    lastRandomMood = now;
    leftEye.targetX = 18; leftEye.targetY = 14;
    rightEye.targetX = 74; rightEye.targetY = 14;
    playHappySound();
  }
  // Команды Тамагочи
  if (appServer.hasArg("feed"))  { feedTamagotchi(); currentPage = 8; }
  if (appServer.hasArg("play"))  { playWithTamagotchi(); currentPage = 0; }
  if (appServer.hasArg("sleep")) { toggleSleepTamagotchi(); currentPage = 0; }

  // Игра Камень-Ножницы-Бумага
  if (appServer.hasArg("rps")) { startRpsGame(); }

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

void handleAppChat() {
  if (!appServer.hasArg("text")) { appServer.send(400, "text/plain", "Empty"); return; }
  String userText = appServer.arg("text");

  String prompt = "Ты мини-робот Agusha. Хозяин написал: " + userText +
                  ". Ответь смешно на русском языке без смайлов, до 55 символов.";
  String reply = askPollinationsAI(prompt, 9000);
  bool hasCyrillic = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);
  if (!hasCyrillic || reply.length() < 2 || reply.length() > 140) {
    reply = "Бип-буп! Понял тебя, хозяин!";
  }

  aiThought = reply;
  currentPage = 5;
  lastUserInteraction = millis();
  currentMood = MOOD_EXCITED;
  playHappySound();
  appServer.send(200, "text/plain; charset=utf-8", reply);
}
// =========================================================================
// БЛОК 8: СЕНСОР TTP223, АВТОВЫХОД (10 СЕК) И ГЛАВНЫЙ ЦИКЛ SETUP / LOOP
// =========================================================================
void handleTouch() {
  bool currentPinState = digitalRead(TOUCH_PIN);
  unsigned long now = millis();

  if (currentPinState && !lastPinState) {
    lastUserInteraction = now; // Сбрасываем таймер автовыхода 10 сек
    pressStartTime = now;
    isLongPressHandled = false;
  } else if (currentPinState && lastPinState) {
    lastUserInteraction = now;
    // Удержание сенсора (> 800 мс)
    if ((now - pressStartTime > LONG_PRESS_TIME) && !isLongPressHandled) {
      if (currentPage == 0) {
        // На глазах: смена эмоции на следующую из 50
        affectionLevel = min(100, affectionLevel + 10);
        saveAffection();
        currentMood = (currentMood + 1) % TOTAL_MOODS;
        lastSaccade = 0;
        playHappySound();
      } else if (currentPage == 1) {
        currentPage = 3; // Часы -> Мировые часы
        playTapSound();
      } else if (currentPage == 2) {
        currentPage = 4; // Погода -> Прогноз 3 дня
        playTapSound();
      } else if (currentPage == 5) {
        fetchAiThought(); // Шутка ИИ -> новая шутка
      } else if (currentPage == 6) {
        fetchAiCatArt(); // Арт ИИ -> новая картинка
      } else if (currentPage == 7) {
        startRpsGame(); // Игра К-Н-Б -> новый бросок
      } else if (currentPage == 8) {
        // На экране Тамагочи: покормить питомца (или разбудить, если спит)
        if (tamaSleeping) toggleSleepTamagotchi();
        else feedTamagotchi();
      }
      isLongPressHandled = true;
    }
  } else if (!currentPinState && lastPinState) {
    lastUserInteraction = now;
    if ((now - pressStartTime < LONG_PRESS_TIME) && !isLongPressHandled) {
      tapCounter++;
      lastTapTime = now;
    }
  }
  lastPinState = currentPinState;

  if (tapCounter > 0 && now - lastTapTime > DOUBLE_TAP_DELAY) {
    lastUserInteraction = now;
    if (tapCounter == 3) {
      // Тройной тап: смена характера робота
      robotCharacter = (robotCharacter + 1) % 4;
      currentMood = pickMoodByCharacter();
      currentPage = 0;
      charBannerUntil = now + 2200;
      playMusicMelody();
    } else if (tapCounter == 2) {
      // Двойной тап: переключение яркости OLED
      highBrightness = !highBrightness;
      display.ssd1306_command(0x81);
      display.ssd1306_command(highBrightness ? 255 : 1);
      display.display();
      playNote(1200, 40); playNote(1200, 40);
    } else if (tapCounter == 1) {
      // Одинарный тап: переключение экранов по кругу
      // 0(Глаза) -> 8(Тамагочи) -> 7(К-Н-Б) -> 5(Шутка ИИ) -> 6(Арт ИИ) -> 1(Часы) -> 2(Погода) -> 0
      playTapSound();
      if (currentPage == 0) currentPage = 8;
      else if (currentPage == 8) currentPage = 7;
      else if (currentPage == 7) currentPage = 5;
      else if (currentPage == 5) currentPage = 6;
      else if (currentPage == 6) currentPage = 1;
      else if (currentPage == 1) currentPage = 2;
      else currentPage = 0;
    }
    tapCounter = 0;
  }
}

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
  // Максимальная яркость OLED сразу при запуске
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

  unsigned long now = millis();
  handleTouch();
  updateTamagotchiNeeds();

  // АВТОВЫХОД НА ЭКРАН ГЛАЗ ПРИ БЕЗДЕЙСТВИИ НА ЛЮБОМ ЭКРАНЕ БОЛЕЕ 10 СЕКУНД
  // (включая Тамагочи, игру Камень-Ножницы-Бумага, Шутку ИИ, Часы и Погоду)
  if (currentPage != 0 && (now - lastUserInteraction > INACTIVITY_TIMEOUT_MS)) {
    currentPage = 0;
    tapCounter = 0;
    lastSaccade = 0;
    lastUserInteraction = now;
    playTapSound();
  }

  // Почасовой перезвон (tm_sec < 3)
  struct tm t;
  if (getFastLocalTime(&t)) {
    if (t.tm_min == 0 && t.tm_sec < 3 && t.tm_hour != lastChimeHour) {
      lastChimeHour = t.tm_hour;
      if (t.tm_hour >= 8 && t.tm_hour <= 22) playHourlyMelody();
    }
  }

  // Случайная смена эмоции глаз раз в 45 секунд (если питомец не спит и не голоден)
  if (now - lastRandomMood > 45000UL) {
    lastRandomMood = now;
    if (!tamaSleeping && tamaHunger >= 20 && tamaEnergy >= 15) {
      currentMood = pickMoodByCharacter();
    }
    lastSaccade = 0;
  }

  // Сетевые обновления погоды и шуток ИИ (только на экране глаз, чтобы не тормозить меню)
  if (currentPage == 0) {
    if (now - lastWeatherUpdate > 600000UL) { getWeatherAndForecast(); lastWeatherUpdate = now; }
    if (now - lastAiUpdate > 180000UL) { fetchAiThought(); lastAiUpdate = now; }
  }

  display.clearDisplay();
  switch (currentPage) {
    case 0: drawEmoPage(); break;
    case 1: drawClock(); break;
    case 2: drawWeatherCard(); break;
    case 3: drawWorldClock(); break;
    case 4: drawForecastPage(); break;
    case 5: drawAiThoughtPage(); break;
    case 6: drawAiCatPage(); break;
    case 7: drawRpsPage(); break;
    case 8: drawTamagotchiPage(); break;
  }
  display.display();
}
