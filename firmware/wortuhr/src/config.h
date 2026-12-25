#pragma once
#include <Arduino.h>

struct Rgb { uint8_t r, g, b; };

namespace Config {
  extern Rgb foreground;
  extern Rgb background;
  extern int powerSupply;      // mA
  extern float brightness;     // 0..1
  extern bool animated;
  extern int animation;        // siehe Animation in animation.h
  extern bool ledCheck;

  extern bool autoTimezone;    // Mitteleuropa inkl. Sommer-/Winterzeit
  extern int timezone;         // Sekunden, nur wenn autoTimezone aus ist
  extern String ntpServer;

  extern bool nightActive;
  extern int nightStart;       // Minuten seit Mitternacht
  extern int nightEnd;
  extern float nightBrightness;  // 0..1, 0 = ganz aus

  extern int language;         // Nummer aus layout.h
  extern bool rotated;         // Einbaulage der LEDs, siehe ledIndex()
  extern bool mirrored;
  extern int minuteMode;       // siehe MinuteMode in layout.h
  extern bool threeQuarter;

  extern String name;          // -> http://<name>.local

  void load();
  bool save();
  String cleanName(const String& input);
}
