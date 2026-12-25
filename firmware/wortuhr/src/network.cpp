#include "network.h"
#include "config.h"

#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WiFiManager.h>

static String activeName;
static volatile bool nameTaken = false;

// Vier Zeichen aus der Seriennummer des Chips, auf jeder Uhr anders und immer gleich.
static String chipSuffix() {
  char out[6];
  snprintf_P(out, sizeof(out), PSTR("-%04x"), ESP.getChipId() & 0xFFFF);
  return out;
}

// Die erste Uhr im WLAN heisst "wortuhr". Ist ein Name schon vergeben, bekommt die neue
// Uhr dauerhaft einen eigenen (z. B. "wortuhr-a3f2"). So tauschen zwei Uhren nie ihre
// Adressen, egal welche nach einem Stromausfall zuerst startet.
static void takeOwnName() {
  const String suffix = chipSuffix();
  if (Config::name.endsWith(suffix)) {
    // Eigener Name trotzdem belegt: vermutlich ein Echo im Netzwerk, nicht dauerhaft umbenennen.
    activeName = Config::name + "-2";
  } else {
    Config::name = Config::cleanName(Config::name.substring(0, 24)) + suffix;
    Config::save();
    activeName = Config::name;
  }
  MDNS.setHostname(activeName);
}

void Network::setup() {
  activeName = Config::name;
  WiFi.mode(WIFI_STA);
  WiFi.hostname(activeName);

  WiFiManager manager;
  manager.setHostname(activeName.c_str());
  manager.setConnectTimeout(30);
  if (manager.getWiFiIsSaved()) {
    // Nach einem Stromausfall startet der Router langsamer als die Uhr:
    // Einrichtungsmodus nach 3 Minuten verlassen und erneut verbinden.
    manager.setConfigPortalTimeout(180);
    manager.setAPClientCheck(true);
  }
  // Das Einrichtungs-WLAN ist offen. Darueber darf niemand fremde Firmware aufspielen.
  std::vector<const char*> menu = {"wifi", "info", "exit"};
  manager.setMenu(menu);
  manager.setWebServerCallback([&manager]() {
    // Zuerst angemeldete Adressen haben Vorrang vor denen der Bibliothek.
    const auto blocked = [&manager]() { manager.server->send(404, F("text/plain"), F("Nicht gefunden")); };
    manager.server->on("/update", blocked);
    manager.server->on("/u", blocked);
  });
  if (!manager.autoConnect(accessPoint().c_str())) {
    ESP.restart();
  }
  WiFi.setAutoReconnect(true);
  WiFi.setSleepMode(WIFI_MODEM_SLEEP);

  MDNS.begin(activeName);
  MDNS.setHostProbeResultCallback([](const char*, bool available) {
    if (!available) nameTaken = true;  // Umbenennen erst in loop(), nicht im Netzwerk-Interrupt
  });
  MDNS.addService("http", "tcp", 80);
  MDNS.addService("wortuhr", "tcp", 80);
  Serial.printf_P(PSTR("http://%s.local  (%s)\n"), activeName.c_str(), WiFi.localIP().toString().c_str());
}

void Network::loop() {
  MDNS.update();
  if (nameTaken) {
    nameTaken = false;
    takeOwnName();
  }
}

void Network::forget() {
  WiFi.persistent(true);
  WiFi.disconnect(true);
  delay(200);
  ESP.restart();
}

String Network::hostname() { return activeName; }

String Network::accessPoint() {
  String name = "Wortuhr" + chipSuffix();
  name.toUpperCase();
  return name;
}

void Network::findClocks(JsonWriter& json) {
  const uint32_t count = MDNS.queryService("wortuhr", "tcp");
  for (uint32_t i = 0; i < count; i++) {
    const char* host = MDNS.answerHostname(i);
    const IPAddress ip = MDNS.answerIP(i);
    if (!host || !ip.isSet() || ip == WiFi.localIP()) continue;
    json.beginObject();
    json.add("name", host);
    json.add("ip", ip.toString());
    json.endObject();
  }
  MDNS.removeQuery();
}
