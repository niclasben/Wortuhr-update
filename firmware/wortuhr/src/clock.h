#pragma once

namespace Clock {
  void setup();            // Zeitzone + Zeitserver (auch nach geaenderten Einstellungen)
  bool now(int& minutes);  // Minuten seit Mitternacht; false, solange noch keine Zeit bekannt ist
}
