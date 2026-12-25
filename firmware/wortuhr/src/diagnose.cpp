#include "diagnose.h"
#include <FS.h>

extern "C" {
#include <user_interface.h>
}

namespace {

// Der RTC-Speicher uebersteht Abstuerze, aber keinen Stromausfall.
// Die ersten 32 Bloecke braucht der Bootloader fuer Updates.
const uint32_t RTC_BLOCK = 64;
const uint32_t MAGIC = 0x574F5254;
struct Memory { uint32_t magic, crashes; } memory;

// Zaehlt Starts, nach denen die Uhr nicht lange genug lief. Liegt im Flash, weil eine
// einbrechende Versorgung wie ein Stromausfall aussieht und den RTC-Speicher loescht.
const char* const STARTS_PATH = "/wordclock_starts";
const uint8_t MAX_FAILED_STARTS = 3;
const uint32_t STABLE_MS = 5 * 60 * 1000;
bool safe = false;
bool stable = false;

uint8_t readStarts() {
  File file = SPIFFS.open(STARTS_PATH, "r");
  if (!file) return 0;
  const int value = file.read();
  file.close();
  return value > 0 && value <= MAX_FAILED_STARTS ? value : 0;
}

uint32_t lowest = UINT32_MAX;
uint32_t lastCheck = 0;

}  // namespace

void Diagnose::setup() {
  ESP.rtcUserMemoryRead(RTC_BLOCK, reinterpret_cast<uint32_t*>(&memory), sizeof(memory));
  const uint32_t reason = ESP.getResetInfoPtr()->reason;
  if (memory.magic != MAGIC || reason == REASON_DEFAULT_RST) memory = {MAGIC, 0};
  if (reason == REASON_WDT_RST || reason == REASON_EXCEPTION_RST || reason == REASON_SOFT_WDT_RST) memory.crashes++;
  ESP.rtcUserMemoryWrite(RTC_BLOCK, reinterpret_cast<uint32_t*>(&memory), sizeof(memory));

  const uint8_t starts = readStarts();
  safe = starts >= MAX_FAILED_STARTS;
  // Gewollte Neustarts (Einstellungen, Update, Reset-Taste) zaehlen nicht.
  const bool wanted = reason == REASON_SOFT_RESTART || reason == REASON_EXT_SYS_RST;
  if (!wanted && !safe) {
    File file = SPIFFS.open(STARTS_PATH, "w");
    if (file) file.write(uint8_t(starts + 1));
    file.close();
  }
}

void Diagnose::loop() {
  if (!stable && millis() > STABLE_MS) {
    stable = true;
    leaveSafeMode();
  }
  if (millis() - lastCheck < 1000 && lowest != UINT32_MAX) return;
  lastCheck = millis();
  lowest = min(lowest, uint32_t(ESP.getFreeHeap()));
}

String Diagnose::lastStart() {
  switch (ESP.getResetInfoPtr()->reason) {
    case REASON_DEFAULT_RST: return F("Strom eingeschaltet");
    case REASON_WDT_RST: return F("Absturz (Hardware-Watchdog)");
    case REASON_EXCEPTION_RST: return F("Absturz (Programmfehler)");
    case REASON_SOFT_WDT_RST: return F("Absturz (Programm hing)");
    case REASON_SOFT_RESTART: return F("Normaler Neustart");
    case REASON_EXT_SYS_RST: return F("Reset-Taste oder USB");
    default: return F("Unbekannt");
  }
}

bool Diagnose::safeMode() { return safe; }
void Diagnose::leaveSafeMode() { SPIFFS.remove(STARTS_PATH); }
uint32_t Diagnose::crashes() { return memory.crashes; }
uint32_t Diagnose::lowestHeap() { return min(lowest, uint32_t(ESP.getFreeHeap())); }
