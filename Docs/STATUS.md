# Status

Stand: 2026-11-29, nach der ersten Bau-Nacht.

## Kurzfassung

Es gibt ein startbares Unreal-Projekt mit zwei spielbaren Graybox-Leveln:

- **Grabstätte** (`L_Shrine`): das Gerüst des Vertical Slice. Eskil erwacht in der
  Grabkammer, geht durch das Heiligtum, kämpft im Vorhof gegen drei Wachen, erinnert
  sich an Hale, trifft Maren, erinnert sich an Runa und steht am Ende Warden Osric
  gegenüber. Alle Szenen laufen mit Untertiteln und Quest-Zielen ab.
- **Arena** (`L_Graybox`): Kampf gegen Wellen von Footmen und Zealots, mit allen Echos.

Das ist das Fundament, kein fertiges Spiel. Überall, wo es um Aussehen geht, stehen
Platzhalter: die Figuren sind Unreals Standard-Mannequins, die Schläge sind Faust- und
Tritt-Animationen, die Level sind graue Kisten.

## Spielen

Am einfachsten per Doppelklick im Projektordner:

- `Play.bat` startet die Grabstätte in einem eigenen Fenster.
- `PlayArena.bat` startet die Arena.

Oder im Terminal:

```powershell
.\Tools\Play.ps1
```

```powershell
.\Tools\Play.ps1 -Level Graybox
```

Falls PowerShell das Skript wegen der Ausführungsrichtlinie ablehnt, die
`.bat`-Dateien nehmen. Beenden mit Alt+F4.

Steuerung steht in [CONTROLS.md](CONTROLS.md).

## Meilensteine

| Nr. | Meilenstein | Stand |
| --- | --- | --- |
| 1 | Setup | Fertig. Grabstein, Schwert und Schild aus Blender stehen im Unreal-Level |
| 2 | Graybox-Kampf | Gebaut und automatisch getestet. Ob er sich gut anfühlt, muss ein Mensch spielen |
| 3 | Echos und Kernsysteme | Hale, Runa, Dialoge, Quests, Speichern, Maren: gebaut und getestet |
| 4 | Vertical Slice | Gerüst steht als Graybox und läuft von Anfang bis Boss. Finaler Look fehlt komplett |
| 5-11 | Rest | Offen |

## Was gebaut ist

### Kampf

- Eskil: Third-Person-Kamera, Bewegung, Anvisieren, Eingabe-Puffer
- Leichte Kombo aus drei Schlägen, schwerer Schlag, Ausweichen mit kurzer
  Unverwundbarkeit, Blocken gegen Ausdauer, Deckungsbruch
- Werte: Leben, Ausdauer, Haltung. Gebrochene Haltung lässt taumeln
- Treffer-Feedback: kurzer Stillstand, Kamera-Wackeln, Rückstoß
- Tod als Ragdoll

### Echos

- Hale: Geister-Schild für eine Sekunde, perfekter Block in der ersten Viertelsekunde
  lässt den Angreifer lange taumeln. Abklingzeit 6 Sekunden
- Runa: 45 Leben über 6 Sekunden. Abklingzeit 20 Sekunden
- Schuld-Zähler zählt jeden Echo-Einsatz unsichtbar mit, wird gespeichert und
  vergisst auch nach einem Tod nichts
- Echos sind erst nutzbar, wenn Eskil sich erinnert hat: Hale nach den Wachen,
  Runa nach dem Treffen mit Maren

### Gegner

- Footman mit Schwert und Schild: nähert sich, umkreist, greift mit zwei Schlägen
  oder schwerem Hieb an, blockt gelegentlich
- Pilgrim Zealot ohne Waffe: wenig Leben, schnell, schwache Schläge, blockt nie.
  Ein schwerer Schlag von Eskil reicht
- Warden Osric, Boss: dreimal so viel Leben wie ein Footman, Dreier-Kombos, weiter
  Hieb, blockt oft. Eigener Lebensbalken oben in der Mitte
- Kampf-Regie: in den ersten Begegnungen greift immer nur ein Gegner gleichzeitig an

### Story-Systeme

- Dialoge als Untertitel mit Sprechername, zeitgesteuert
- Quests mit Zielen, die über Ereignisse fortschreiten (Gegner besiegt, Ort betreten)
- Quest-Anzeige oben rechts
- Story-Auslöser im Level: starten Dialoge und Quests, lassen Gegner erscheinen,
  schalten Echos frei, holen Maren dazu. Sie warten, bis ihre Bedingung erfüllt ist
- Checkpoints: nach Eskils Tod geht es am letzten Checkpoint weiter, mit dem
  Story-Stand von dort. Vor Warden Osric liegt einer
- Speichern und Laden: Schuld-Zähler, Echos, Quests, Story-Marker, Checkpoint
- Alle Texte liegen als JSON in `Content/Data` und sind dort lesbar und änderbar
- Drehbuch des Vertical Slice (neun Szenen von Region 1) ist geschrieben

### Maren

- Folgt Eskil, bleibt im Kampf auf der vom Gegner abgewandten Seite, kämpft nie
- Gegner ignorieren sie, niemand wird von ihr blockiert
- In der Grabstätte kommt sie im Vorhof dazu und bleibt dann

### Werkzeuge

| Befehl | Zweck |
| --- | --- |
| `.\Tools\Play.ps1` | Spiel starten, ohne Editor |
| `.\Tools\Build.ps1` | Code kompilieren |
| `.\Tools\RunTests.ps1` | 20 automatische Tests, ohne Fenster |
| `.\Tools\RunSmokeTest.ps1` | Spiel starten, Bot kämpft, Screenshots nach `Tools/_out/smoke` |
| `.\Tools\RunUnrealPython.ps1 Tools\unreal\build_content.py` | Materialien, Import, beide Level neu erzeugen |
| `blender --background --python Tools/blender/make_weapons.py` | Schwert und Schild neu bauen |

## Wie geprüft wurde

- 20 automatische Tests: Schaden, Tod, Block, Deckungsbruch, Ausweichen, Haltung,
  Kombo, Ausdauer, beide Echos, Echo-Sperre, Angriffs-Regie, Footman-KI, Zealot-KI,
  Begleiterin, Story-Daten, Quests, Speichern, Checkpoint, Dialog-Ablauf. Alle grün.
- Bot-Spieltest im echten Spiel mit Grafik: ein Bot spielt Eskil über dieselben
  Eingaben wie ein Mensch.
  - Grabstätte: in 46 Sekunden von der Grabkammer bis zu Warden Osric. Drei Wachen
    besiegt, Hale und Runa freigeschaltet, Maren getroffen, alle Quest-Ziele bis
    "Defeat Warden Osric" erreicht. Osric hat den Bot dann besiegt.
  - Arena mit zwei Footmen und zwei Zealots pro Welle, zwei Läufe: einmal 30 Sekunden
    überlebt mit 16 Leben und 5 Gegner besiegt, einmal nach 17 Sekunden gefallen.
- Screenshots aus dem Spiel angesehen: Figuren, Waffen in den Händen, Geister,
  Untertitel, Quest-Anzeige, Boss-Balken.

## Was nicht geprüft ist

- **Spielgefühl.** Kein Mensch hat bisher gespielt. Steuerung, Kamera, Timing und
  Schwierigkeit sind nach Messwerten und Bot-Läufen eingestellt, nicht nach Gefühl.
- **Maus und Gamepad.** Die Eingabe ist im Code angelegt, wurde aber nur über den Bot
  ausgelöst, nicht über echte Tasten. Auch die Mausrichtung (hoch/runter) ist ungeprüft.
- **Sieg über Warden Osric.** Der Bot ist an ihm gestorben. Dass die Quest nach seinem
  Tod abschließt, ist nur über die Quest-Tests abgedeckt, nicht im Level gesehen.
- **Rückkehr zum Checkpoint.** Die Logik ist getestet, der Ablauf im laufenden Spiel
  (sterben, neu laden, am Checkpoint stehen) wurde nicht beobachtet.
- **Nebenquest an Hales Grab.** Der Auslöser steht im Level, der Bot läuft nicht hin.
- **Performance.** Nicht gemessen.
- **Fertiges Spiel als Paket.** Bisher läuft alles über die Engine-Installation.

Der Start über `Play.bat` ist geprüft: Fenster öffnet sich, die Grabstätte lädt mit
dem Story-Spielmodus.

## Bekannte Schwächen

- Animationen passen nicht zum Schwert: es sind Faustschläge und ein Tritt.
- Blocken hat keine Animation, nur einen Stahl-Balken vor der Brust als Markierung.
- Gegner und Maren laufen gerade Linien ohne Wegfindung. Reicht für offene Flächen,
  nicht für Level mit Hindernissen.
- Beim Anvisieren läuft Eskil seitwärts mit der Vorwärts-Animation.
- Warden Osric greift schon an, während sein Begrüßungstext noch läuft.
- Die Pilger im Heiligtum sind nur als Stimmen im Untertitel da, nicht als Figuren.
- Die Upgrade-Wahl an Hales Grab ist noch nicht gebaut, die Nebenquest endet am Grab.
- Kein Ton.
- Die Balance ist ein erster Wurf. In der Arena fiel Eskil in acht Bot-Läufen von je
  30 Sekunden dreimal und überlebte fünfmal. Der Bot spielt schlechter als ein Mensch,
  das sagt also wenig über die echte Härte.

## Was als Nächstes kommt

1. Du spielst beide Level und sagst, was sich falsch anfühlt.
2. Schwert-Animationen besorgen (siehe unten), dann Kampf darauf umstellen.
3. Archer als Fernkämpfer.
4. Upgrade-Wahl für die Echos.
5. Eskil und Maren als MetaHumans.
6. Die Grabstätte vom Graybox zum finalen Look.

## Was du tun musst

Diese Schritte kann nur ein Mensch mit Account erledigen:

1. **Spielen.** `.\Tools\Play.ps1` ausführen. Steuerung steht in [CONTROLS.md](CONTROLS.md).
2. **Schwert-Animationen holen.** Im Epic Games Launcher unter Fab nach kostenlosen
   Schwert- und Schild-Animationen für den UE5-Mannequin suchen und zum Projekt
   hinzufügen. Alternativ Mixamo (kostenloser Adobe-Account).
3. **Später: MetaHuman.** Für Eskil und Maren, über den Epic-Account.

## Hinweise zum Repository

- Das Repository ist öffentlich. Inhalte von Epic liegen deshalb nicht darin.
  Nach dem Klonen einmal `.\Tools\Setup-EpicContent.ps1` ausführen.
- Git-Commits tragen als Absender die GitHub-Adresse ohne echte E-Mail.
- Der Rechner hat 16 GB RAM. Unreal und Blender nicht gleichzeitig offen lassen.
