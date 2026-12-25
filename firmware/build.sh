#!/bin/bash
# Baut die Firmware. Voraussetzungen: siehe README.
# Zwischenstaende liegen in .build/ und beschleunigen den naechsten Lauf.
set -euo pipefail
cd "$(dirname "$0")"
CLI="${ARDUINO_CLI:-$(command -v arduino-cli || echo "/Applications/Arduino IDE.app/Contents/Resources/app/node_modules/arduino-ide-extension/build/arduino-cli")}"

# Die alte E-Mail-Funktion enthielt Zugangsdaten. Nichts davon darf je wieder veroeffentlicht werden.
no_credentials() { # Dateien oder Ordner
  local found
  found=$(LC_ALL=C /usr/bin/grep -rliaE 'smtp|@(gmail|googlemail)\.|AUTHOR_(EMAIL|PASSWORD)' "$@" || true)
  if [ -n "$found" ]; then echo "ABBRUCH: moegliche Zugangsdaten in: $found"; return 1; fi
}
no_credentials wortuhr ../index.html ../README.md ../manifest.json

build() { # Name, Ziel, Compiler-Flags
  local dir="$PWD/.build/$1"
  mkdir -p "$dir/out" "$dir/cache" "$(dirname "$2")"
  if "$CLI" compile --fqbn "esp8266:esp8266:d1_mini:eesz=4M2M" --build-path "$dir/out" --build-cache-path "$dir/cache" \
      --build-property "compiler.cpp.extra_flags=$3" --warnings default wortuhr > "$dir/log.txt" 2>&1; then
    no_credentials "$dir/out/wortuhr.ino.bin" || return 1
    cp "$dir/out/wortuhr.ino.bin" "$2"
    echo "OK      $1 -> $2"
  else
    echo "FEHLER  $1"; cat "$dir/log.txt"; return 1
  fi
}

pids=()
build standard ../wortuhr.bin "" & pids+=($!)
# Sonderversion einer einzelnen Uhr, nur wenn ihr Ordner vorhanden ist (nicht veroeffentlicht)
if [ -f ch-spezial/special.h ]; then
  build ch-spezial ../privat/wortuhr-ch.bin "-DWORTUHR_SPECIAL=<special.h> \"-I$PWD/ch-spezial\"" & pids+=($!)
fi
status=0
for pid in "${pids[@]}"; do wait "$pid" || status=1; done
exit $status
