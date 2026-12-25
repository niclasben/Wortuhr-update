#pragma once
#include <stdint.h>
#include <string.h>
#include "../hardware.h"

// Reine Logik ohne Arduino-Abhaengigkeiten, damit sie am Computer testbar ist.
// Buchstabenfelder: 0 = oben links, zeilenweise bis 109 = unten rechts.

struct Picture {
  uint8_t cells[(GRID_CELLS + 7) / 8] = {};  // ein Bit pro Buchstabenfeld

  void set(int cell) { cells[cell / 8] |= 1 << (cell % 8); }
  bool has(int cell) const { return cells[cell / 8] >> (cell % 8) & 1; }
  bool operator==(const Picture& other) const {
    return memcmp(cells, other.cells, sizeof(cells)) == 0;
  }
};

enum MinuteMode {
  MINUTES_NEAREST,  // naechster 5er-Schritt: 8:53 bis 8:57 zeigt "fuenf vor neun"
  MINUTES_DOWN      // abrunden: 8:55 bis 8:59 zeigt "fuenf vor neun"
};

struct WordOptions {
  int minuteMode;
  bool threeQuarter;  // nur Deutsch: "viertel zwei / dreiviertel zwei"
};

// Sprachen. Eine neue Frontplatte braucht nur einen weiteren Eintrag in layout.cpp.
int languageCount();
const char* languageId(int language);
const char* languageName(int language);
bool languageHasThreeQuarter(int language);
int languageById(const char* id);           // unbekannt: 0 (Deutsch)

Picture timePicture(int language, int hour, int minute, const WordOptions& options);

// Einbaulage der LEDs, von vorne gesehen. rotation = Vierteldrehungen im Uhrzeigersinn:
//   0  erste LED unten links, Streifen waagrecht     1  oben links, senkrecht
//   2  oben rechts, waagrecht                        3  unten rechts, senkrecht
// mirrored spiegelt danach links und rechts.
int ledIndex(int cell, int rotation, bool mirrored);
