#pragma once
#include <Arduino.h>

// Zeigt auf der Einstellungsseite, ob und warum die Uhr abgestuerzt ist.
namespace Diagnose {
  void setup();           // nach SPIFFS.begin()
  void loop();
  String lastStart();     // Grund des letzten Starts
  uint32_t crashes();     // seit dem letzten Einschalten

  // Notbetrieb: Faellt die Uhr dreimal kurz nach dem Start aus, leuchtet sie danach nur
  // schwach und ohne Animation. So bleibt sie erreichbar und kann ein Update bekommen.
  bool safeMode();
  void leaveSafeMode();   // gilt ab dem naechsten Start

  uint32_t lowestHeap();  // kleinster freier Arbeitsspeicher seit dem Start
}
