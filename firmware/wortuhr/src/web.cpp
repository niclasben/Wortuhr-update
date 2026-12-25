#include "web.h"
#include "animation.h"
#include "clock.h"
#include "config.h"
#include "diagnose.h"
#include "display.h"
#include "json_writer.h"
#include "layout.h"
#include "network.h"
#include "special.h"
#include "page.h"  // nach special.h
#include "../hardware.h"

#include <ArduinoJson.h>
#include <ESP8266WebServer.h>
#include <WiFiUdp.h>

// An dieser Kennung erkennt die Update-Seite, ob eine Datei fuer diese Uhr gebaut ist.
static const char MARKER[] PROGMEM = "WORTUHR-FIRMWARE:" HARDWARE_ID ":" FIRMWARE_VERSION ";";

static ESP8266WebServer server(80);
static uint32_t restartAt = 0;
static bool forgetWifi = false;
static bool updateAllowed = false;
static String updateError;

static String updateErrorText() { return String(F("Fehlercode ")) + Update.getError(); }

static void scheduleRestart() { restartAt = millis() + 800; }

static String toHex(const Rgb& c) {
  char out[8];
  snprintf_P(out, sizeof(out), PSTR("#%02x%02x%02x"), c.r, c.g, c.b);
  return out;
}

static bool parseHex(const char* text, Rgb& out) {
  if (!text || strlen(text) != 7 || text[0] != '#') return false;
  char* end;
  const long value = strtol(text + 1, &end, 16);
  if (*end) return false;
  out = {uint8_t(value >> 16), uint8_t(value >> 8), uint8_t(value)};
  return true;
}

static bool readBody(JsonDocument& doc) {
  if (!deserializeJson(doc, server.arg("plain"))) return true;
  server.send(400, F("text/plain"), F("Ungueltige Daten"));
  return false;
}

// Sendet die Antwort in kleinen Stuecken direkt ins Netzwerk.
class ChunkedPrint : public Print {
 public:
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t* data, size_t size) override {
    server.sendContent(reinterpret_cast<const char*>(data), size);
    return size;
  }
};

static void sendJson(void (*fill)(JsonWriter&)) {
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.client().setNoDelay(true);  // sonst wartet jedes Stueck auf eine Bestaetigung
  if (!server.chunkedResponseModeStart(200, F("application/json"))) {
    server.send(505, F("text/plain"), F("HTTP/1.1 noetig"));
    return;
  }
  ChunkedPrint out;
  JsonWriter json(out);
  fill(json);
  json.finish();
  server.chunkedResponseFinalize();
}

static void getConfig() {
  sendJson([](JsonWriter& json) {
    json.beginObject();
    json.add("hardware", HARDWARE_ID);
    json.add("version", FIRMWARE_VERSION);
    json.add("updateUrl", UPDATE_URL);
    json.add("lastStart", Diagnose::lastStart());
    json.add("crashes", Diagnose::crashes());
    json.add("safeMode", Diagnose::safeMode());
    json.add("uptime", uint32_t(micros64() / 1000000));
    json.add("heap", ESP.getFreeHeap());
    json.add("lowestHeap", Diagnose::lowestHeap());
    json.add("host", Network::hostname());
    json.add("setupWifi", Network::accessPoint());
    json.add("ip", WiFi.localIP().toString());
    json.add("rssi", int(WiFi.RSSI()));
    int now;
    if (Clock::now(now)) json.add("now", now);

    json.beginArray("languages");
    for (int i = 0; i < languageCount(); i++) {
      json.beginObject();
      json.add("id", languageId(i));
      json.add("name", languageName(i));
      json.endObject();
    }
    json.endArray();
    json.add("language", languageId(Config::language));
    json.add("hasThreeQuarter", languageHasThreeQuarter(Config::language));
    json.add("rotation", Config::rotation);
    json.add("mirrored", Config::mirrored);
    json.add("minuteMode", Config::minuteMode);
    json.add("threeQuarter", Config::threeQuarter);

    json.add("fg", toHex(Config::foreground));
    json.add("bg", toHex(Config::background));
    json.add("brightness", int(Config::brightness * 100 + 0.5));
    json.add("power", Config::powerSupply);
    json.add("animated", Config::animated);
    json.add("animation", Config::animation);
    json.add("ledCheck", Config::ledCheck);
    json.add("tzAuto", Config::autoTimezone);
    json.add("tz", Config::timezone);
    json.add("ntp", Config::ntpServer);
    json.add("night", Config::nightActive);
    json.add("nightStart", Config::nightStart);
    json.add("nightEnd", Config::nightEnd);
    json.add("nightBrightness", int(Config::nightBrightness * 100 + 0.5));
    Special::write(json);
    json.add("name", Config::name);

    json.endObject();
  });
}

// Uebernimmt alle enthaltenen Einstellungen, fehlende bleiben unveraendert.
static void putConfig() {
  DynamicJsonDocument doc(1024);
  if (!readBody(doc)) return;

  parseHex(doc["fg"], Config::foreground);
  parseHex(doc["bg"], Config::background);
  Config::brightness = constrain(doc["brightness"] | int(Config::brightness * 100 + 0.5), 0, 100) / 100.0f;
  Config::powerSupply = constrain(doc["power"] | Config::powerSupply, 300, 20000);
  const int oldAnimation = Config::animated ? Config::animation : 0;
  Config::animated = doc["animated"] | Config::animated;
  Config::animation = constrain(doc["animation"] | Config::animation, int(ANIMATION_FADE), int(ANIMATION_RANDOM));

  Config::minuteMode = constrain(doc["minuteMode"] | Config::minuteMode, int(MINUTES_NEAREST), int(MINUTES_DOWN));
  Config::threeQuarter = doc["threeQuarter"] | Config::threeQuarter;
  if (doc.containsKey("language")) Config::language = languageById(doc["language"]);
  Config::rotation = constrain(doc["rotation"] | Config::rotation, 0, 3);
  Config::mirrored = doc["mirrored"] | Config::mirrored;
  Config::ledCheck = doc["ledCheck"] | Config::ledCheck;

  Config::nightActive = doc["night"] | Config::nightActive;
  Config::nightStart = constrain(doc["nightStart"] | Config::nightStart, 0, 1439);
  Config::nightEnd = constrain(doc["nightEnd"] | Config::nightEnd, 0, 1439);
  Config::nightBrightness = constrain(doc["nightBrightness"] | int(Config::nightBrightness * 100 + 0.5), 0, 100) / 100.0f;
  Special::read(doc);

  if (doc.containsKey("tzAuto")) {
    Config::autoTimezone = doc["tzAuto"] | Config::autoTimezone;
    Config::timezone = constrain(doc["tz"] | Config::timezone, -12 * 3600, 14 * 3600);
    String ntp = doc["ntp"] | "";
    ntp.trim();
    if (ntp.length() && ntp.length() <= 64) Config::ntpServer = ntp;
    Clock::setup();
  }

  // Eine neu gewaehlte Animation gleich einmal vorfuehren.
  Display::refresh(Config::animated && Config::animation != oldAnimation);
  if (Config::save()) {
    server.send(200, F("application/json"), F("{}"));
  } else {
    server.send(500, F("text/plain"), F("Speichern fehlgeschlagen"));
  }
}

static void getClocks() {
  sendJson([](JsonWriter& json) {
    json.beginArray();
    Network::findClocks(json);
    json.endArray();
  });
}

static void putName() {
  DynamicJsonDocument doc(256);
  if (!readBody(doc)) return;
  const String name = Config::cleanName(doc["name"] | "");
  if (!name.length()) {
    server.send(400, F("text/plain"), F("Bitte Buchstaben, Zahlen oder Bindestriche verwenden"));
    return;
  }
  Config::name = name;
  if (!Config::save()) {
    server.send(500, F("text/plain"), F("Speichern fehlgeschlagen"));
    return;
  }
  server.send(200, F("application/json"), "{\"name\":\"" + name + "\"}");
  scheduleRestart();
}

static void deleteSafeMode() {
  Diagnose::leaveSafeMode();
  server.send(200, F("application/json"), F("{}"));
  scheduleRestart();
}

static void deleteWifi() {
  server.send(200, F("application/json"), F("{}"));
  forgetWifi = true;
  scheduleRestart();
}

// Firmware-Update. Der eigene Header sorgt dafuer, dass fremde Webseiten kein
// Update ausloesen koennen, und enthaelt die Hardware-Kennung aus der gewaehlten Datei.
static void receiveUpdate() {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    updateError = "";
    updateAllowed = server.header("X-Wortuhr") == HARDWARE_ID;
    if (!updateAllowed) {
      updateError = F("Diese Datei passt nicht zu dieser Uhr");
      return;
    }
    WiFiUDP::stopAll();
    const uint32_t space = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
    if (!Update.begin(space, U_FLASH)) updateError = updateErrorText();
  } else if (!updateAllowed) {
    return;
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    Update.end();
    scheduleRestart();  // Netzwerkdienste wurden angehalten
  } else if (updateError.length()) {
    return;
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) updateError = updateErrorText();
  } else if (upload.status == UPLOAD_FILE_END) {
    if (server.header("X-Size").toInt() != long(upload.totalSize)) {
      updateError = F("Datei wurde unvollstaendig uebertragen");
      Update.end();
    } else if (!Update.end(true)) {
      updateError = updateErrorText();
    }
  }
  yield();
}

static void finishUpdate() {
  if (!updateAllowed) {
    server.send(400, F("text/plain"), updateError.length() ? updateError : String(F("Keine Datei empfangen")));
    return;
  }
  updateAllowed = false;
  if (updateError.length()) {
    server.send(500, F("text/plain"), updateError);
  } else {
    server.send(200, F("application/json"), F("{}"));
  }
  scheduleRestart();
}

void Web::setup() {
  Serial.println(FPSTR(MARKER));
  server.collectHeaders("X-Wortuhr", "X-Size");
  server.on("/", HTTP_GET, []() { server.send_P(200, PSTR("text/html; charset=utf-8"), PAGE); });
  server.on("/api/config", HTTP_GET, getConfig);
  server.on("/api/config", HTTP_PUT, putConfig);
  server.on("/api/clocks", HTTP_GET, getClocks);
  server.on("/api/name", HTTP_PUT, putName);
  server.on("/api/wifi", HTTP_DELETE, deleteWifi);
  server.on("/api/safe-mode", HTTP_DELETE, deleteSafeMode);
  server.on("/update", HTTP_POST, finishUpdate, receiveUpdate);
  server.onNotFound([]() { server.send(404, F("text/plain"), F("Nicht gefunden")); });
  server.begin();
}

void Web::loop() {
  server.handleClient();
  if (restartAt && int32_t(millis() - restartAt) >= 0) {
    if (forgetWifi) Network::forget();
    ESP.restart();
  }
}
