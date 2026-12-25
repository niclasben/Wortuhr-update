#define FASTLED_INTERNAL
#include <FastLED.h>

#include "display.h"
#include "animation.h"
#include "clock.h"
#include "config.h"
#include "diagnose.h"
#include "layout.h"
#include "special.h"
#include "timezone.h"

namespace {

const int CONTROLLER_MA = 170;  // Eigenverbrauch D1 mini
const int SAFE_MODE_MA = 500;     // im Notbetrieb mit moeglichst wenig Strom auskommen
const float SAFE_MODE_BRIGHTNESS = 0.2;
const int FRAME_MS = 33;        // 30 Bilder pro Sekunde, nur waehrend einer Animation

CRGB leds[NUM_LEDS];

// Ein Bild braucht nur zwei Farben. So kommen Animationen ohne weitere LED-Speicher aus.
struct Frame {
  Picture picture;
  CRGB on = CRGB::Black;
  CRGB off = CRGB::Black;
  uint8_t level = 0;  // Helligkeit 0-255, nachts eine andere als am Tag

  CRGB cell(int i) const { return picture.has(i) ? on : off; }
  bool operator==(const Frame& other) const {
    return picture == other.picture && on == other.on && off == other.off && level == other.level;
  }
};
Frame before;   // Bild vor der Animation
Frame current;  // sichtbares Bild oder Ziel der Animation

int minuteShown = -1;
int animation = 0;  // 0 = keine laeuft
uint32_t animationStart = 0;
uint32_t lastShow = 0;
uint8_t repeats = 0;

CRGB foreground() { return CRGB(Config::foreground.r, Config::foreground.g, Config::foreground.b); }

CRGB background() {
  return CRGB(Config::background.r / 5, Config::background.g / 5, Config::background.b / 5);
}

// Ein kleiner Wert bleibt sichtbar, statt auf 0 abgerundet zu werden.
uint8_t toLevel(float brightness) {
  if (Diagnose::safeMode()) brightness = min(brightness, SAFE_MODE_BRIGHTNESS);
  return brightness > 0 ? max(int(brightness * 255), 1) : 0;
}

void send(uint8_t level) {
  // FastLED dimmt selbst, falls das Bild mehr Strom braeuchte als das Netzteil liefert.
  const int supply = Diagnose::safeMode() ? min(Config::powerSupply, SAFE_MODE_MA) : Config::powerSupply;
  FastLED.setMaxPowerInVoltsAndMilliamps(5, max(supply - CONTROLLER_MA, 100));
  FastLED.setBrightness(level);
  FastLED.show();
  lastShow = millis();
}

void setCell(int cell, const CRGB& color) { leds[ledIndex(cell, Config::rotation, Config::mirrored)] = color; }

void show() {
  for (int i = 0; i < GRID_CELLS; i++) setCell(i, current.cell(i));
  send(current.level);
}

void finish() {
  animation = 0;
  show();
  // WLAN-Interrupts koennen eine Uebertragung stoeren: zweimal wiederholen.
  repeats = 2;
}

void nextFrame() {
  int letters = 0;
  for (int i = 0; i < GRID_CELLS; i++) letters += current.picture.has(i);
  const int elapsed = millis() - animationStart;
  const int length = animationLength(animation, letters);
  if (elapsed >= length) {
    finish();
    return;
  }

  int position = 0;
  for (int i = 0; i < GRID_CELLS; i++) {
    const Blend step = animate(animation, i, current.picture.has(i) ? position++ : -1, elapsed);
    setCell(i, step.hidden ? current.off : blend(before.cell(step.cell), current.cell(step.cell), step.mix));
  }
  const uint8_t progress = ramp(elapsed, length);
  send(before.level + (int(current.level) - before.level) * progress / 255);
}

void render(int now, bool withAnimation) {
  Frame next;
  next.level = toLevel(Config::brightness);
  const bool night = Config::nightActive && isNight(now, Config::nightStart, Config::nightEnd);
  if (!night || Config::nightBrightness > 0) {
    if (night) next.level = toLevel(Config::nightBrightness);
    next.on = foreground();
    next.off = background();
    if (!Special::replaceTime(now, next.picture)) {
      next.picture = timePicture(Config::language, now / 60, now % 60, {Config::minuteMode, Config::threeQuarter});
    }
  }

  // Bei gerundeter Anzeige aendert sich das Bild nur alle 5 Minuten.
  const bool changed = !(next == current);
  before = current;
  current = next;
  if (withAnimation && changed && Config::animated && !Diagnose::safeMode()) {
    // Nachts immer ruhig ueberblenden.
    animation = night ? int(ANIMATION_FADE) : Config::animation;
    if (animation == ANIMATION_RANDOM) animation = random(ANIMATION_FADE, ANIMATION_RANDOM);
    animationStart = millis();
  } else {
    finish();
  }
}

}  // namespace

void Display::setup() {
  FastLED.addLeds<NEOPIXEL, DATA_PIN>(leds, NUM_LEDS);
  // Dithering braucht staendig neue Bilder, die Uhr sendet aber nur bei Aenderungen.
  FastLED.setDither(DISABLE_DITHER);
  finish();
}

void Display::showConnecting() {
  // Die Verbindung blockiert loop(), das Bild bleibt so lange auf den LEDs stehen.
  current.picture = Picture();
  current.picture.set((GRID_ROWS - 1) * GRID_COLS);
  current.on = CRGB(255, 180, 0);
  current.off = CRGB::Black;
  current.level = toLevel(max(Config::brightness, 0.1f));
  for (int i = 0; i < 3; i++) {
    show();
    delay(5);
  }
}

bool Display::animating() { return animation != 0; }

void Display::loop() {
  if (animating()) {
    if (millis() - lastShow >= FRAME_MS) nextFrame();
    return;
  }
  int now;
  if (Clock::now(now) && now != minuteShown) {
    minuteShown = now;
    render(now, true);
  } else if (repeats && millis() - lastShow > 60) {
    repeats--;
    show();
  }
}

void Display::refresh(bool animate) {
  int now;
  if (!Clock::now(now)) return;
  minuteShown = now;
  if (animate) {
    current.picture = Picture();
    current.on = current.off = background();
  }
  render(now, animate);
}

void Display::ledCheck() {
  // In der Reihenfolge des Streifens, damit Verdrahtungsfehler auffallen.
  for (int i = 0; i < NUM_LEDS; i++) {
    fill_solid(leds, NUM_LEDS, background());
    leds[i] = foreground();
    send(toLevel(Config::brightness));
    delay(25);
  }
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  show();
}
