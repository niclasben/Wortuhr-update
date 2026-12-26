#pragma once

namespace Display {
  void setup();
  void showConnecting();          // gelbes Licht unten links, bis die Uhrzeit bekannt ist
  void loop();                    // aktualisiert bei Minutenwechsel und waehrend einer Animation
  void refresh(bool animate);     // uebernimmt geaenderte Einstellungen sofort
  bool animating();
  void ledCheck();
}
