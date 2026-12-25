#pragma once
#include <stdint.h>
#include "../hardware.h"

// Reine Logik ohne Arduino-Abhaengigkeiten, damit sie am Computer testbar ist.
enum Animation {
  ANIMATION_FADE = 1,
  ANIMATION_TYPE,
  ANIMATION_RAIN,
  ANIMATION_WIPE,
  ANIMATION_CENTER,
  ANIMATION_SPARKLE,
  ANIMATION_RANDOM  // jedes Mal eine andere der oberen
};

const int FADE_MS = 700;
const int TYPE_MS = 70;      // pro Buchstabe
const int RAIN_MS = 70;      // pro Zeile
const int RAIN_MAX_DELAY = 6;
const int WIPE_MS = 80;      // pro Spalte
const int CENTER_MS = 25;    // pro Schritt nach aussen
const int SPARKLE_MS = 9;    // pro Buchstabenfeld
const int SOFT_MS = 200;     // so lange blendet ein einzelnes Feld ueber

// Farbe eines Felds: Mischung aus dem alten und dem neuen Bild.
struct Blend {
  int cell;       // aus welchem Feld die Farbe kommt (beim Regen verschoben)
  uint8_t mix;    // 0 = altes Bild, 255 = neues Bild
  bool hidden;    // im neuen Bild noch dunkel lassen
};

inline int animationLength(int animation, int letters) {
  switch (animation) {
    case ANIMATION_TYPE: return letters * TYPE_MS;
    case ANIMATION_RAIN: return (GRID_ROWS + RAIN_MAX_DELAY) * RAIN_MS;
    case ANIMATION_WIPE: return (GRID_COLS - 1) * WIPE_MS + SOFT_MS;
    case ANIMATION_CENTER: return (GRID_COLS + GRID_ROWS - 2) * CENTER_MS + SOFT_MS;
    case ANIMATION_SPARKLE: return (GRID_CELLS - 1) * SPARKLE_MS + SOFT_MS;
    default: return FADE_MS;
  }
}

inline uint8_t ramp(int elapsed, int length) {
  return elapsed <= 0 ? 0 : elapsed >= length ? 255 : elapsed * 255 / length;
}

// position: der wievielte leuchtende Buchstabe das Feld im neuen Bild ist, sonst -1
inline Blend animate(int animation, int cell, int position, int elapsed) {
  const int col = cell % GRID_COLS;
  const int row = cell / GRID_COLS;
  switch (animation) {
    case ANIMATION_TYPE:
      return {cell, 255, position >= 0 && elapsed < position * TYPE_MS};
    case ANIMATION_RAIN: {
      // Das neue Bild schiebt das alte nach unten hinaus, jede Spalte versetzt.
      int fallen = elapsed / RAIN_MS - (col * 3 + 2) % (RAIN_MAX_DELAY + 1);
      if (fallen < 0) fallen = 0;
      if (fallen > GRID_ROWS) fallen = GRID_ROWS;
      const bool isNew = row < fallen;
      return {(isNew ? row + GRID_ROWS - fallen : row - fallen) * GRID_COLS + col, uint8_t(isNew ? 255 : 0), false};
    }
    case ANIMATION_WIPE:
      return {cell, ramp(elapsed - col * WIPE_MS, SOFT_MS), false};
    case ANIMATION_CENTER: {
      const int dx = 2 * col - (GRID_COLS - 1);
      const int dy = 2 * row - (GRID_ROWS - 1);
      const int distance = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
      return {cell, ramp(elapsed - distance * CENTER_MS, SOFT_MS), false};
    }
    case ANIMATION_SPARKLE:
      // 37 und 110 sind teilerfremd: jedes Feld bekommt einen eigenen, verstreuten Zeitpunkt.
      return {cell, ramp(elapsed - cell * 37 % GRID_CELLS * SPARKLE_MS, SOFT_MS), false};
    default:
      return {cell, ramp(elapsed, FADE_MS), false};
  }
}
