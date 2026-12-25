#pragma once
#include <Arduino.h>
#include "json_writer.h"

namespace Network {
  void setup();
  void loop();
  void forget();       // WLAN-Zugangsdaten loeschen und neu starten
  String hostname();   // -> http://<hostname>.local
  String accessPoint();  // Name des eigenen WLANs bei der Einrichtung
  void findClocks(JsonWriter& json);  // andere Uhren im WLAN, dauert 1 Sekunde
}
