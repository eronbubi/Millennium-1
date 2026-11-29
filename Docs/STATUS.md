# Status

Stand: 2026-11-29, nach der ersten Bau-Nacht.

## Kurzfassung

Es gibt ein startbares Unreal-Projekt mit einem spielbaren Kampf-Graybox:
Eskil kämpft in einer Arena gegen Wellen von Footmen und Zealots, mit Schwert, Ausweichen,
Blocken und den zwei Echos Hale und Runa. Dialoge, Quests, Speichern und Maren
als Begleiterin funktionieren als Systeme. Das ist das Fundament, kein fertiges Spiel.

Platzhalter sind überall dort, wo es um Aussehen geht: die Figuren sind Unreals
Standard-Mannequins, die Schläge sind Faust- und Tritt-Animationen, das Level ist
eine graue Arena.

## Meilensteine

| Nr. | Meilenstein | Stand |
| --- | --- | --- |
| 1 | Setup | Fertig. Grabstein, Schwert und Schild aus Blender stehen im Unreal-Level |
| 2 | Graybox-Kampf | Gebaut und automatisch getestet. Ob er sich gut anfühlt, muss ein Mensch spielen |
| 3 | Echos und Kernsysteme | Hale, Runa, Dialoge, Quests, Speichern, Maren: gebaut und getestet |
| 4 | Vertical Slice | Offen. Drehbuch der Szenen liegt als Daten vor, Level und Figuren fehlen |
| 5-11 | Rest | Offen |

## Was gebaut ist

### Kampf

- Eskil: Third-Person-Kamera, Bewegung, Anvisieren, Eingabe-Puffer
- Leichte Kombo aus drei Schlägen, schwerer Schlag, Ausweichen mit kurzer
  Unverwundbarkeit, Blocken gegen Ausdauer, Deckungsbruch
- Werte: Leben, Ausdauer, Haltung. Gebrochene Haltung lässt taumeln
- Treffer-Feedback: kurzer Stillstand, Kamera-Wackeln, Rückstoß
- Tod als Ragdoll, Neustart des Levels nach Eskils Tod

### Echos

- Hale: Geister-Schild für eine Sekunde, perfekter Block in der ersten Viertelsekunde
  lässt den Angreifer lange taumeln. Abklingzeit 6 Sekunden
- Runa: 45 Leben über 6 Sekunden. Abklingzeit 20 Sekunden
- Schuld-Zähler zählt jeden Echo-Einsatz unsichtbar mit und wird gespeichert
- Echos sind erst nutzbar, wenn sie freigeschaltet sind

### Gegner

- Footman mit Schwert und Schild: nähert sich, umkreist, greift mit zwei Schlägen
  oder schwerem Hieb an, blockt gelegentlich
- Pilgrim Zealot ohne Waffe: wenig Leben, schnell, schwache Schläge, blockt nie.
  Ein schwerer Schlag von Eskil reicht
- Kampf-Regie: in den ersten Begegnungen greift immer nur ein Gegner gleichzeitig an

### Story-Systeme

- Dialoge als Untertitel mit Sprechername, zeitgesteuert
- Quests mit Zielen, die über Ereignisse fortschreiten (Gegner besiegt, Ort betreten)
- Quest-Anzeige oben rechts
- Speichern und Laden: Schuld-Zähler, Echos, Quests, Story-Marker, Checkpoint
- Story-Auslöser im Level: starten Dialoge und Quests, setzen Checkpoints
- Alle Texte liegen als JSON in `Content/Data` und sind dort lesbar und änderbar
- Drehbuch des Vertical Slice (neun Szenen von Region 1) ist geschrieben

### Maren

- Folgt Eskil, bleibt im Kampf auf der vom Gegner abgewandten Seite, kämpft nie
- Gegner ignorieren sie, niemand wird von ihr blockiert

### Werkzeuge

| Befehl | Zweck |
| --- | --- |
| `.\Tools\Build.ps1` | Code kompilieren |
| `.\Tools\RunTests.ps1` | 19 automatische Tests, ohne Fenster |
| `.\Tools\RunSmokeTest.ps1` | Spiel starten, Bot kämpft, Screenshots nach `Tools/_out/smoke` |
| `.\Tools\RunUnrealPython.ps1 Tools\unreal\build_content.py` | Materialien, Import, Level neu erzeugen |
| `blender --background --python Tools/blender/make_weapons.py` | Schwert und Schild neu bauen |

## Wie geprüft wurde

- 19 automatische Tests: Schaden, Tod, Block, Deckungsbruch, Ausweichen, Haltung,
  Kombo, Ausdauer, beide Echos, Echo-Sperre, Angriffs-Regie, Footman-KI, Zealot-KI, Begleiterin,
  Story-Daten, Quests, Speichern, Dialog-Ablauf. Alle grün.
- Bot-Spieltest im echten Spiel mit Grafik: ein Bot spielt Eskil über dieselben
  Eingaben wie ein Mensch. Letzter Lauf gegen zwei Footmen und zwei Zealots pro Welle:
  30 Sekunden überlebt mit 16 Leben, Welle 2 erreicht, 5 Gegner besiegt, 19 Treffer
  ausgeteilt, 4 kassiert, Hale 4-mal und Runa 1-mal benutzt.
- Screenshots aus dem Spiel angesehen: Figuren, Waffen in den Händen, Geister,
  Untertitel, Quest-Anzeige.

## Was nicht geprüft ist

- **Spielgefühl.** Kein Mensch hat bisher gespielt. Steuerung, Kamera, Timing und
  Schwierigkeit sind nach Messwerten und Bot-Läufen eingestellt, nicht nach Gefühl.
- **Maus und Gamepad.** Die Eingabe ist im Code angelegt, wurde aber nur über den Bot
  ausgelöst, nicht über echte Tasten. Auch die Mausrichtung (hoch/runter) ist ungeprüft.
- **Speichern auf Festplatte.** Getestet ist Speichern und Laden im Arbeitsspeicher.
  Laden beim Spielstart und Rückkehr zum Checkpoint sind noch nicht eingebaut.
- **Performance.** Nicht gemessen.
- **Fertiges Spiel als Paket.** Bisher läuft alles über den Editor.

## Bekannte Schwächen

- Animationen passen nicht zum Schwert: es sind Faustschläge und ein Tritt.
- Blocken hat keine Animation, nur einen Balken vor der Brust als Markierung.
- Gegner und Maren laufen gerade Linien ohne Wegfindung. Reicht für die Arena,
  nicht für Level mit Hindernissen.
- Beim Anvisieren läuft Eskil seitwärts mit der Vorwärts-Animation.
- Kein Ton.
- Die Balance ist ein erster Wurf. Mit den aktuellen Werten fiel Eskil in sieben
  Bot-Läufen von je 30 Sekunden zweimal (nach 24 und 29 Sekunden) und überlebte fünfmal.
  Der Bot spielt schlechter als ein Mensch, das sagt also wenig über die echte Härte.

## Was als Nächstes kommt

1. Du spielst den Graybox und sagst, was sich falsch anfühlt.
2. Schwert-Animationen besorgen (siehe unten), dann Kampf darauf umstellen.
3. Archer als Fernkämpfer.
4. Level für den Vertical Slice: Grabkammer, Heiligtum, Vorhof.
5. Eskil und Maren als MetaHumans.
6. Warden Osric als Boss.

## Was du tun musst

Diese Schritte kann nur ein Mensch mit Account erledigen:

1. **Spielen.** `Millennium.uproject` doppelklicken, im Editor oben auf Play.
   Steuerung steht in [CONTROLS.md](CONTROLS.md).
2. **Schwert-Animationen holen.** Im Epic Games Launcher unter Fab nach kostenlosen
   Schwert- und Schild-Animationen für den UE5-Mannequin suchen und zum Projekt
   hinzufügen. Alternativ Mixamo (kostenloser Adobe-Account).
3. **Später: MetaHuman.** Für Eskil und Maren, über den Epic-Account.

## Hinweise zum Repository

- Das Repository ist öffentlich. Inhalte von Epic liegen deshalb nicht darin.
  Nach dem Klonen einmal `.\Tools\Setup-EpicContent.ps1` ausführen.
- Git-Commits tragen als Absender die GitHub-Adresse ohne echte E-Mail.
- Der Rechner hat 16 GB RAM. Unreal und Blender nicht gleichzeitig offen lassen.
