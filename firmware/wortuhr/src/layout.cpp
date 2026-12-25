#include "layout.h"
#include <string.h>

#ifdef ARDUINO
  #include <pgmspace.h>
#else
  #define PROGMEM
  #define pgm_read_byte(address) (*(address))
#endif

namespace {

const uint8_t END = 255;

// Liegt im Flash statt im knappen Arbeitsspeicher und darf nur mit pgm_read_byte gelesen werden.
struct Words {
  uint8_t itIs[7];
  uint8_t minutes[12][13];
  uint8_t hours[12][7];
  uint8_t oneOclock[4];    // "ein" statt "eins" zur vollen Stunde, leer = wie sonst
};

struct Language {
  const char* id;
  const char* name;
  bool threeQuarter;       // Platte enthaelt "dreiviertel"
  const Words* words;
};

const Words GERMAN PROGMEM = {
  {0, 1, 3, 4, 5, END},
  {
    {107, 108, 109, END},                                     // uhr
    {7, 8, 9, 10, 35, 36, 37, 38, END},                       // fuenf nach
    {11, 12, 13, 14, 35, 36, 37, 38, END},                    // zehn nach
    {26, 27, 28, 29, 30, 31, 32, 35, 36, 37, 38, END},        // viertel nach
    {15, 16, 17, 18, 19, 20, 21, 35, 36, 37, 38, END},        // zwanzig nach
    {7, 8, 9, 10, 39, 40, 41, 44, 45, 46, 47, END},           // fuenf vor halb
    {44, 45, 46, 47, END},                                    // halb
    {7, 8, 9, 10, 35, 36, 37, 38, 44, 45, 46, 47, END},       // fuenf nach halb
    {15, 16, 17, 18, 19, 20, 21, 39, 40, 41, END},            // zwanzig vor
    {26, 27, 28, 29, 30, 31, 32, 39, 40, 41, END},            // viertel vor
    {11, 12, 13, 14, 39, 40, 41, END},                        // zehn vor
    {7, 8, 9, 10, 39, 40, 41, END}                            // fuenf vor
  },
  {
    {49, 50, 51, 52, 53, END},         // zwoelf
    {57, 58, 59, 60, END},             // eins
    {55, 56, 57, 58, END},             // zwei
    {67, 68, 69, 70, END},             // drei
    {84, 85, 86, 87, END},             // vier
    {73, 74, 75, 76, END},             // fuenf
    {100, 101, 102, 103, 104, END},    // sechs
    {60, 61, 62, 63, 64, 65, END},     // sieben
    {89, 90, 91, 92, END},             // acht
    {80, 81, 82, 83, END},             // neun
    {93, 94, 95, 96, END},             // zehn
    {77, 78, 79, END}                  // elf
  },
  {57, 58, 59, END}
};

const Words SWISS PROGMEM = {
  {1, 2, 7, 8, 9, 10, END},
  {
    {END},                                                    // volle Stunde
    {22, 23, 24, 25, 44, 45, END},                            // foif ab
    {27, 28, 29, 44, 45, END},                                // zaeae ab
    {37, 38, 39, 40, 41, 42, 43, 44, 45, END},                // viertel ab
    {11, 12, 13, 14, 15, 16, 44, 45, END},                    // zwaenzg ab
    {22, 23, 24, 25, 46, 47, 48, 50, 51, 52, 53, 54, END},    // foif vor halbi
    {50, 51, 52, 53, 54, END},                                // halbi
    {22, 23, 24, 25, 44, 45, 50, 51, 52, 53, 54, END},        // foif ab halbi
    {11, 12, 13, 14, 15, 16, 46, 47, 48, END},                // zwaenzg vor
    {37, 38, 39, 40, 41, 42, 43, 46, 47, 48, END},            // viertel vor
    {27, 28, 29, 46, 47, 48, END},                            // zaeae vor
    {22, 23, 24, 25, 46, 47, 48, END}                         // foif vor
  },
  {
    {92, 93, 94, 95, 96, 97, END},     // zwoelfi
    {74, 75, 76, END},                 // eis
    {70, 71, 72, 73, END},             // zwei
    {63, 64, 65, END},                 // drue
    {104, 105, 106, 107, 108, END},    // vieri
    {66, 67, 68, 69, END},             // fuefi
    {77, 78, 79, 80, 81, 82, END},     // saechsi
    {99, 100, 101, 102, 103, END},     // sibni
    {83, 84, 85, 86, 87, END},         // achti
    {88, 89, 90, 91, END},             // nueni
    {55, 56, 57, 58, END},             // zaeni
    {59, 60, 61, 62, END}              // elfi
  },
  {END}
};

const Language LANGUAGES[] = {
  {"de", "Hochdeutsch", true, &GERMAN},
  {"ch", "Schweizerdeutsch", false, &SWISS}
};
const int LANGUAGE_COUNT = sizeof(LANGUAGES) / sizeof(LANGUAGES[0]);

const uint8_t QUARTER[] PROGMEM = {26, 27, 28, 29, 30, 31, 32, END};                        // viertel
const uint8_t THREE_QUARTER[] PROGMEM = {22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, END};  // dreiviertel

const Language& get(int language) {
  return LANGUAGES[language >= 0 && language < LANGUAGE_COUNT ? language : 0];
}

void add(Picture& picture, const uint8_t* cells) {
  for (;; cells++) {
    const uint8_t cell = pgm_read_byte(cells);
    if (cell == END) return;
    picture.set(cell);
  }
}

}  // namespace

int languageCount() { return LANGUAGE_COUNT; }
const char* languageId(int language) { return get(language).id; }
const char* languageName(int language) { return get(language).name; }
bool languageHasThreeQuarter(int language) { return get(language).threeQuarter; }

int languageById(const char* id) {
  for (int i = 0; i < LANGUAGE_COUNT; i++) {
    if (id && strcmp(id, LANGUAGES[i].id) == 0) return i;
  }
  return 0;
}

Picture timePicture(int language, int hour, int minute, const WordOptions& options) {
  const Words& words = *get(language).words;
  const bool threeQuarter = options.threeQuarter && get(language).threeQuarter;
  Picture picture;

  if (options.minuteMode == MINUTES_NEAREST) {
    minute += 2;
    if (minute >= 60) {
      minute -= 60;
      hour += 1;
    }
  }

  const int step = minute / 5;
  bool nextHour = step >= 5;  // ab "fuenf vor halb" zaehlt die naechste Stunde
  const uint8_t* minuteWords = words.minutes[step];

  if (threeQuarter && step == 3) {
    minuteWords = QUARTER;
    nextHour = true;
  } else if (threeQuarter && step == 9) {
    minuteWords = THREE_QUARTER;
  }

  hour = (hour + (nextHour ? 1 : 0)) % 12;

  add(picture, words.itIs);
  add(picture, minuteWords);
  const bool one = hour == 1 && step == 0 && pgm_read_byte(words.oneOclock) != END;
  add(picture, one ? words.oneOclock : words.hours[hour]);
  return picture;
}

int ledIndex(int cell, int rotation, bool mirrored) {
  int col = cell % GRID_COLS;
  const int row = cell / GRID_COLS;
  if (mirrored) col = GRID_COLS - 1 - col;

  // along = Position im Streifen, strip = Nummer des Streifens, je ab der ersten LED
  int along, strip, length;
  switch (rotation & 3) {
    case 1:  along = row;                  strip = col;                  length = GRID_ROWS; break;
    case 2:  along = GRID_COLS - 1 - col;  strip = row;                  length = GRID_COLS; break;
    case 3:  along = GRID_ROWS - 1 - row;  strip = GRID_COLS - 1 - col;  length = GRID_ROWS; break;
    default: along = col;                  strip = GRID_ROWS - 1 - row;  length = GRID_COLS; break;
  }
  return strip * length + (strip % 2 ? length - 1 - along : along);
}
