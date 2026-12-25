#pragma once

#define FIRMWARE_VERSION "2026.12.25.1"

// 11 x 10 Buchstaben im Zickzack. Bis zu 4 weitere LEDs am Ende des Streifens bleiben dunkel.
#define GRID_COLS 11
#define GRID_ROWS 10
#define GRID_CELLS (GRID_COLS * GRID_ROWS)
#define EXTRA_LEDS 4
#define NUM_LEDS (GRID_CELLS + EXTRA_LEDS)
#define DATA_PIN D4
