# Wortuhr Firmware

Firmware für Wortuhren mit Wemos D1 mini (ESP8266) und 11 × 10 Buchstaben. Alle Uhren verwenden dieselbe
Datei `wortuhr.bin`. Voreingestellt ist die hochdeutsche Frontplatte.

`index.html` installiert sie per USB direkt aus Chrome oder Edge. Danach laufen Updates per WLAN über die
Einstellungsseite der Uhr.

## Updates verteilen

„Nach Update suchen“ auf der Einstellungsseite vergleicht die Version der Uhr mit `manifest.json` unter
`https://niclasben.github.io/Wortuhr-update/`. Ist dort eine neuere, lädt der Browser `wortuhr.bin` und schickt sie
an die Uhr. Für eine neue Version:

1. `FIRMWARE_VERSION` in `firmware/wortuhr/hardware.h` und `version` in `manifest.json` gleich setzen.
2. `firmware/build.sh` ausführen und auf einer Uhr testen.
3. `wortuhr.bin` und `manifest.json` in dieses Repository übernehmen.

Die Adresse steht in `firmware/wortuhr/src/special.h`. Sie darf sich nach dem Verteilen nicht mehr ändern.

## Adressen

Die erste Uhr im WLAN heißt `http://wortuhr.local`. Ist der Name schon vergeben, bekommt die neue Uhr
dauerhaft einen Namen mit ihrer Chip-Kennung, zum Beispiel `http://wortuhr-a3f2.local`. „Weitere Uhren suchen“
auf der Einstellungsseite listet alle Uhren im selben WLAN auf.

## Andere Frontplatten und LED-Platten

Beides steht auf der Einstellungsseite unter „Aufbau der Uhr“ und bleibt nach Updates erhalten:

- **Sprache:** Hochdeutsch oder Schweizerdeutsch. Eine weitere Frontplatte braucht nur einen Eintrag in
  `firmware/wortuhr/src/layout.cpp`.
- **LED-Platte:** um 0°, 90°, 180° oder 270° gedreht und bei Bedarf gespiegelt. 90° und 270° gelten für senkrecht
  verlegte Streifen (11 Streifen mit je 10 LEDs).

## Selbst bauen

Benötigt werden die Arduino IDE oder `arduino-cli`, das Board-Paket `esp8266` 3.0.2 und die Bibliotheken
ArduinoJson 6, FastLED 3.5 und WiFiManager 2.0.10 oder neuer.

```bash
firmware/build.sh
```

In der Arduino IDE: `firmware/wortuhr/wortuhr.ino` öffnen, Board „LOLIN(WEMOS) D1 R2 & mini“,
Flash Size „4MB (FS:2MB)“. Die Flash-Einteilung nicht ändern, sonst gehen die gespeicherten Einstellungen verloren.

Über `src/special.h` lassen sich Sonderversionen einzelner Uhren anschließen. Sie haben eine eigene Kennung, damit
Uhr und Update nicht verwechselt werden.

## Herkunft und Lizenz

Basiert auf
[panbachi/wordclock](https://github.com/panbachi/wordclock), [MIT-Lizenz](LICENSE).
