// Wortuhr fuer Wemos D1 mini (ESP8266).
// Basiert auf https://github.com/panbachi/wordclock (MIT, (c) 2018 panbachi).

#include <ESP8266WiFi.h>
#include <FS.h>

#include "src/clock.h"
#include "src/config.h"
#include "src/diagnose.h"
#include "src/display.h"
#include "src/network.h"
#include "src/web.h"

void setup() {
  Serial.begin(115200);
  Serial.println();

  SPIFFS.begin();
  Diagnose::setup();
  Config::load();
  Display::setup();
  Display::showConnecting();
  Network::setup();
  Clock::setup();
  Web::setup();

  if (Config::ledCheck && !Diagnose::safeMode()) Display::ledCheck();
}

void loop() {
  Display::loop();
  Web::loop();
  Network::loop();
  Diagnose::loop();
  // Prozessor und Funkmodul koennen in der Pause schlafen.
  delay(Display::animating() ? 1 : 10);
}
