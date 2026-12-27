# Feldtest: Anleitung für Tester
Alles hier wird im Serial Monitor eingegeben: **115200 Baud, Zeilenende "LF" oder "CRLF"**. Mit "Kein Zeilenende" oder nur "CR" reagiert die Fernbedienung auf keinen Befehl.

**Sicherheit:** Stuhl aufbocken, die Räder müssen frei drehen. Es sitzt niemand drin. Der Not-Halt-Taster bleibt in Reichweite.

## Was bedeuten LEDs und Pieptöne?
**Blaue LED (Verbindung)**

| Blau | Bedeutung |
|---|---|
| aus | Startphase, noch keine Verbindungssuche |
| blinkt langsam (1x pro Sekunde) | kein Rad verbunden, sucht |
| blinkt schnell (2x pro Sekunde) | **nur ein Rad** verbunden |
| leuchtet dauerhaft | beide Räder verbunden |
| 3x kurz geflackert | scharf geschaltet, Fahren möglich |
| 1x kurz geflackert | nicht mehr scharf, oder ein Schritt der Scharfschalt-Geste erkannt |

**Andere LEDs**

| LED | Bedeutung |
|---|---|
| Status blinkt langsam | verbindet gerade |
| Status blinkt schnell | Not-Halt aktiv |
| Hill-Hold an | Hill-Hold eingeschaltet |
| Assist aus / an / blinkt langsam | Innen / Außen / Lernmodus |

**Pieptöne**

| Ton | Bedeutung |
|---|---|
| 3x, jeder länger | eingeschaltet |
| 2x kurz | verbunden und bereit, oder Einstellung übernommen |
| 1x kurz | Tastendruck oder Kalibrierschritt erkannt |
| 3x gleich lang | Not-Halt oder Fehler (Status blinkt schnell), sonst: Aktion abgelehnt |
| 3x, jeder kürzer | nicht mehr scharf, oder ausgeschaltet |

2x Piepen heißt nicht immer, dass beide Räder da sind. Entscheidend ist Blau: Nur **Dauerlicht** heißt beide Räder.

**Nach dem Einschalten sind die LEDs aus, das ist normal.** Joystick loslassen und 5 Sekunden nicht berühren. Erst danach beginnt die Verbindungssuche, und Blau blinkt.

**Not-Halt-Taster:** 1x drücken stoppt. Nochmal drücken hebt den Not-Halt auf und verbindet neu.

## Schritt 1: Alten Log sichern
Die Fernbedienung speichert Zustände, Tastendrücke und Fehler selbst, auch über Neustarts hinweg. Zuerst sichern:

```
logfile dump
```

Das kann über eine Minute dauern. Alles bis `----- end -----` in eine Textdatei kopieren.

## Schritt 2: Firmware aktualisieren
Solange das Links/Rechts-Kabel des Joysticks (GPIO 33) kein Signal liefert, diesen Stand verwenden. Er fährt nur vor und zurück, **Lenken ist darin abgeschaltet**.

```
git fetch
git switch temp/fwd-bwd-only
git pull
pio run -t upload
```

Kontrolle: Nach dem Start muss in der ersten Zeile `+5c57eb8` stehen. `+1b2333a` ist der alte Stand, der beim Trennen abstürzen kann.

## Schritt 3: Logging einstellen
Einmal eingeben, bleibt gespeichert:

```
log level debug
log all on
log tag tx off
log tag motor off
log tag joystick off
```

**Nicht `log all off` verwenden.** Das schaltet auch Sicherheitsmeldungen ab, und die lassen sich nur mit `log all on` zurückholen.

`log` zeigt die aktuelle Einstellung.

## Schritt 4: Testablauf
Zwischen den Tests nichts anderes ausprobieren. Zu jedem Test die Uhrzeit notieren und was Blau macht.

**Test A: Hält die Verbindung?**

```
logfile clear
restart
```

1. Joystick 5 Sekunden loslassen, warten bis Blau dauerhaft leuchtet.
2. `status` eingeben.
3. **3 Minuten nichts anfassen.** Fängt Blau an zu blinken? Nach wie vielen Sekunden?
4. `status` eingeben.

**Test B: Liegt es am automatischen Entschärfen?**

```
idledisarm 180
restart
```

1. Wie Test A, aber **5 Minuten** warten. Die Fernbedienung bleibt dabei 3 Minuten scharf, also Joystick nicht berühren.
2. Danach zurückstellen: `idledisarm 60`

Bricht die Verbindung in Test A nach etwa 75 Sekunden ab und in Test B erst nach etwa 195 Sekunden, ist der Auslöser gefunden.

**Test C: Was hilft, wenn ein Rad weg ist?**
Wenn Blau länger als eine Minute schnell blinkt:

1. `reconnect` eingeben, 1 Minute warten. Ist Blau dauerhaft an?
2. Wenn nicht: `restart` eingeben, 1 Minute warten. Ist Blau dauerhaft an?
3. Wenn nicht: Rad aus- und wieder einschalten. Ist Blau dauerhaft an?

## Schritt 5: Log schicken
```
sysinfo
logfile dump
```

Den **ganzen** Text aus dem Serial Monitor als Datei schicken, dazu die Notizen:

```
Test A: Blau dauerhaft nach ___ s, Abbruch nach ___ s / kein Abbruch
Test B: Blau dauerhaft nach ___ s, Abbruch nach ___ s / kein Abbruch
Test C: geholfen hat: reconnect / restart / Rad aus und ein / nichts
Aufgefallen: ___
```

Der Log enthält die Bluetooth-Adressen der Räder. Nicht öffentlich posten.

## Joystick prüfen
```
js
```

Einmal in Ruhe, einmal ganz links, einmal ganz rechts eingeben. Bei `raw` müssen sich die Werte ändern. Bleibt ein Wert immer bei 0, ist das Kabel unterbrochen. Nach der Reparatur: Firmware von `main` aufspielen, `cal full` eingeben und den Anweisungen folgen. Erst dann funktioniert Lenken.

## Bekannte Meldungen
| Meldung | Bedeutung |
|---|---|
| `retrieveDescriptors() ... Unknown` | harmlos, kommt beim Verbinden |
| `Pin is not configured as analog channel` | kommt beim Start, bisher ohne Auswirkung |
| `Connection failed ... status=133` | Verbindungsversuch zum Rad gescheitert |
| `Connection failed ... status=255` | Verbindung beim Aufbau abgebrochen |
| `ADC near rail` | ein Joystick-Signal fehlt, Kabel prüfen |
| `assert failed` und `Rebooting...` | Absturz, bitte den ganzen Text schicken |

## Weitere Befehle
| Befehl | Wirkung |
|---|---|
| `help` | alle Befehle anzeigen |
| `status` | Zustand, Räder, Akku |
| `ble` | kurzer Verbindungsstatus |
| `stop` | Not-Halt per Software |
| `reset` | Not-Halt aufheben, neu verbinden |
| `restart` | Fernbedienung neu starten |
