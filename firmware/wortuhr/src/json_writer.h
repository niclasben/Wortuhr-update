#pragma once
#include <Arduino.h>

// Schreibt JSON stueckweise, statt den ganzen Text im Arbeitsspeicher aufzubauen.
class JsonWriter {
 public:
  explicit JsonWriter(Print& out) : out(out) {}

  void beginObject(const char* key = nullptr) { open(key, '{'); }
  void endObject() { close('}'); }
  void beginArray(const char* key = nullptr) { open(key, '['); }
  void endArray() { close(']'); }

  void add(const char* key, bool value) { name(key); text(value ? "true" : "false"); }
  void add(const char* key, int value) { number(key, "%d", value); }
  void add(const char* key, uint32_t value) { number(key, "%u", unsigned(value)); }
  void add(const char* key, float value) { number(key, "%.3f", double(value)); }
  void add(const char* key, const String& value) { add(key, value.c_str()); }
  void add(const char* key, const char* value) { name(key); quoted(value); }

  // Rest senden. false, wenn unterwegs etwas nicht geschrieben werden konnte.
  bool finish() { flush(); return ok; }

 private:
  Print& out;
  char buffer[256];
  size_t used = 0;
  bool comma = false;
  bool ok = true;

  void flush() {
    if (used && out.write(reinterpret_cast<const uint8_t*>(buffer), used) != used) ok = false;
    used = 0;
  }
  void put(char c) {
    if (used == sizeof(buffer)) flush();
    buffer[used++] = c;
  }
  void text(const char* value) { while (*value) put(*value++); }
  void quoted(const char* value) {
    put('"');
    for (; *value; value++) {
      if (uint8_t(*value) < 0x20) continue;  // Steuerzeichen kommen in Einstellungen nicht vor
      if (*value == '"' || *value == '\\') put('\\');
      put(*value);
    }
    put('"');
  }
  void name(const char* key) {
    if (comma) put(',');
    comma = true;
    if (key) { quoted(key); put(':'); }
  }
  template <typename T> void number(const char* key, const char* format, T value) {
    char digits[24];
    snprintf(digits, sizeof(digits), format, value);
    name(key);
    text(digits);
  }
  void open(const char* key, char bracket) { name(key); put(bracket); comma = false; }
  void close(char bracket) { put(bracket); comma = true; }
};
