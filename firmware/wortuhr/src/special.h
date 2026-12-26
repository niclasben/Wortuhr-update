#pragma once
#include <ArduinoJson.h>
#include "json_writer.h"
#include "layout.h"

// Anschluss fuer Sonderversionen einzelner Uhren. Sie liegen ausserhalb des normalen Codes
// in einer eigenen Datei, die build.sh ueber WORTUHR_SPECIAL angibt.
#ifdef WORTUHR_SPECIAL
  #include WORTUHR_SPECIAL
#else
  // Die Uhr nimmt nur Updates mit derselben Kennung an.
  #define HARDWARE_ID "d1mini-11x10"
  #define DEFAULT_LANGUAGE "de"
  #define UPDATE_URL "https://niclasben.github.io/Wortuhr-update/"
  #define SPECIAL_HTML ""

  namespace Special {
    inline bool replaceTime(int, Picture&) { return false; }
    inline void read(const JsonDocument&) {}
    inline void write(JsonWriter&) {}
  }
#endif
