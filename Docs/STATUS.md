# Status

Stand: 2026-11-29, nach dem zweiten Playtest.

## Kurzfassung

Es gibt ein startbares Unreal-Projekt mit zwei spielbaren Leveln:

- **Grabstätte** (`L_Shrine`): der Anfang von Region 1. Das Heiligtum (Grabkammer,
  Säulenhalle, Vorhof) steht auf einem Bergplateau in einem offenen Tal. Von dort führt
  ein 320 m langer Pilgerpfad durch Fichtenwald, über ein altes Schlachtfeld und an einem
  Pilgerlager vorbei zu Warden Osrics Festung auf einem zweiten Hügel. Berge mit Schnee
  schließen das Tal ein. Alle Dialoge sind vertont.
- **Arena** (`L_Graybox`): Kampf gegen Wellen von Footmen und Zealots, mit allen Echos.
  Weiterhin graue Kisten, sie dient nur zum Üben.

Das ist das Fundament, kein fertiges Spiel. Die Figuren sind Unreals Standard-Mannequins,
die Schläge sind Faust- und Tritt-Animationen.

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

Steuerung und Kampfregeln stehen in [CONTROLS.md](CONTROLS.md).

## Meilensteine

| Nr. | Meilenstein | Stand |
| --- | --- | --- |
| 1 | Setup | Fertig |
| 2 | Graybox-Kampf | Gebaut, getestet, nach dem ersten Playtest überarbeitet |
| 3 | Echos und Kernsysteme | Hale, Runa, Dialoge, Quests, Speichern, Maren: gebaut und getestet |
| 4 | Vertical Slice | Läuft von Anfang bis Boss, mit Stimmen und erstem echten Look. Figuren und Animationen sind Platzhalter |
| 5-11 | Rest | Offen |

## Änderungen nach dem dritten Playtest

Rückmeldung: der Bosskampf ist langweilig, alle sehen gleich aus, nach dem Boss geht es
nicht weiter.

- **Warden Osric hat drei Phasen.** Unter 60 Prozent Leben brüllt er, ist kurz
  unverwundbar und ruft zwei Zealots. Ab dann setzt er einen Bodenschlag ein (roter Ring,
  0,95 s Vorwarnung, bricht jede Deckung, Ausweichen hilft) und einen Sturmangriff aus
  der Distanz. Unter 30 Prozent wird er schneller und aggressiver. Er hat jetzt 320
  statt 260 Leben. Zwei neue Sprüche, vertont.
- **Figuren sehen verschieden aus.** Jede Figur hat eigene Farben und Rüstungsteile aus
  Blender (`Tools/blender/make_gear.py`): Eskil dunkel mit Umhang, Lederschulter und
  Gürtel; Footmen mit Stahlhelm und rotem Wappenrock; Zealots mit Kapuze und
  Schulterüberwurf; Osric in schwarzem Stahl mit Topfhelm, Goldkamm, Schulterplatten und
  rotem Umhang; Maren in Grün mit Umhang. Die Teile hängen starr an je einem Knochen.
- **Nach dem Sieg geht es weiter.** Das hintere Tor der Festung öffnet sich, ein Damm
  führt zu einer Klippe über dem Tiefland von Region 2. Dort sprechen Maren und Eskil die
  letzten Zeilen, dann erscheint "END OF THE DEMO". Mehr ist noch nicht gebaut.
- Bug behoben: zwei Banner an der Festung waren 287 m breit (roter Strich am Himmel).

Geprüft: 24 von 24 Tests (neu: Boss-Phasen, Bodenschlag inklusive Ausweichen), ein
voller Bot-Lauf über 300 s: alle 11 Gegner inklusive Osric und Verstärkung besiegt, Tor
geöffnet, Aussichtspunkt erreicht, Quest abgeschlossen. Ein Lauf davor blieb an einem
Zelt im Pilgerlager hängen; die Zelte stehen jetzt abseits.

Nicht geprüft: wie sich die Phasen für einen Menschen anfühlen, ob die starren Umhänge
beim Laufen stören, wie gut man vom Aussichtspunkt ins Tiefland sieht.

## Änderungen nach dem zweiten Playtest

Rückmeldung: alles passt, nur die Map war hässlich und viel zu klein. Entscheidung des
Nutzers: keine fremden Assets (Fab), alles selbst bauen.

- **Gelände.** Ein Tal von etwa 580 x 400 m mit Hügeln, Bergen und Schnee, dazu ferne
  Berge bis 2,5 km. Form und Höhen stehen in `Tools/world/region1.py`, das Blender und
  Unreal gemeinsam nutzen.
- **Pilgerpfad.** 320 m vom Hoftor zur Festung, nie steiler als 28 Grad. Unterwegs
  Wegschreine mit Kerzen, zwei Kämpfe (Schlachtfeld: 2 Zealots und 1 Footman, Lager:
  1 Footman und 1 Zealot) und ein Checkpoint beim Verlassen des Heiligtums.
- **Natur.** Rund 2200 Fichten in drei Formen, tote Bäume, Felsen, knapp 3900
  Grasbüschel. Bäume, Felsen und Gras sind Nanite-Instanzen; Bäume blockieren nur am
  Stamm, unter den Ästen kann man durch.
- **Orte.** Altes Schlachtfeld mit Gräberreihen, Schwertern in der Erde, Schilden und
  Mauerresten. Pilgerlager mit Zelten, Feuer und Banner. Osrics Festung mit Torwand und
  zwei Türmen.
- **Quest.** Neues Ziel zwischen Maren und Osric: "Follow the pilgrim road to the
  Warden's keep".
- **Bot-Tests ohne Fenster.** `RunSmokeTest.ps1` rendert unsichtbar (`-RenderOffscreen`),
  Screenshots entstehen trotzdem. Der Bot folgt einer Route aus `MilRoute`-Punkten.

## Änderungen nach dem ersten Playtest

Rückmeldung: Stimmen sollen her, die Map sah nach nichts aus, Schilde der Gegner ließen
sich nicht knacken, Q und E fühlten sich nutzlos an.

- **Stimmen.** Alle 36 Dialogzeilen sind mit Qwen3-TTS eingesprochen, zusammen knapp
  zwei Minuten. Jede Figur hat eine eigene Stimme. Der Untertitel bleibt so lange
  stehen, wie die Aufnahme dauert.
- **Map.** Die Grabstätte ist kein Graybox mehr: Mauerwerk, Steinplatten, Erdboden,
  Decken, Säulen, Feuerschalen mit flackerndem Licht, Kerzen, Banner, Zinnen, Gräber,
  ein Tor und eine Statue von Saint Eskil. Abendsonne, Dunst, Wolken.
- **Schilde.** Der schwere Schlag (F) bricht jede Deckung. Gegner zeigen ihre Deckung
  mit einem Balken und dem Wort `GUARD`; `BLOCKED` und `GUARD BROKEN` erscheinen am
  Gegner. Ein Hinweis erklärt die Regel, wenn der erste Schlag abprallt.
- **Hale (Q)** ist jetzt ein Schild-Stoß: Gegner vor Eskil werden zurückgeworfen,
  taumeln und verlieren ihre Deckung.
- **Runa (E)** heilt 25 Leben sofort und 35 über vier Sekunden. Vorher waren es 45 über
  sechs Sekunden, das war kaum zu sehen.
- **Kamera.** Gegner und Leichen schieben die Kamera nicht mehr in Eskil hinein. Steht
  eine Wand direkt hinter ihm, wird sein Körper ausgeblendet.
- **Boss.** Warden Osric lässt seine Begrüßung ausreden, solange man ihn nicht angreift.

## Was gebaut ist

### Kampf

- Eskil: Third-Person-Kamera, Bewegung, Anvisieren, Eingabe-Puffer
- Leichte Kombo aus drei Schlägen, schwerer Schlag (bricht Deckungen), Ausweichen mit
  kurzer Unverwundbarkeit, Blocken gegen Ausdauer, Deckungsbruch
- Werte: Leben, Ausdauer, Haltung. Gebrochene Haltung lässt taumeln
- Treffer-Feedback: kurzer Stillstand, Kamera-Wackeln, Rückstoß, Worte am Gegner
- Hinweise im Bild, die eine Regel erklären, wenn sie zum ersten Mal wichtig wird
- Tod als Ragdoll

### Echos

- Hale: Schild-Stoß mit 3,4 Metern Reichweite, 1,6 Sekunden Taumeln, bricht Deckungen.
  Danach 1,2 Sekunden Schild nach vorne mit perfektem Block in der ersten
  Viertelsekunde. Abklingzeit 8 Sekunden
- Runa: 25 Leben sofort, 35 über 4 Sekunden. Abklingzeit 20 Sekunden. Nicht bei vollem
  Leben
- Schuld-Zähler zählt jeden Echo-Einsatz unsichtbar mit, wird gespeichert und
  vergisst auch nach einem Tod nichts
- Echos sind erst nutzbar, wenn Eskil sich erinnert hat: Hale nach den Wachen,
  Runa nach dem Treffen mit Maren

### Gegner

- Footman mit Schwert und Schild: nähert sich, umkreist, greift mit zwei Schlägen
  oder schwerem Hieb an, blockt gelegentlich
- Pilgrim Zealot ohne Waffe: wenig Leben, schnell, schwache Schläge, blockt nie
- Warden Osric, Boss: dreimal so viel Leben wie ein Footman, Dreier-Kombos, weiter
  Hieb, blockt oft, erholt sich schneller vom Taumeln. Eigener Lebensbalken oben
- Kampf-Regie: in den ersten Begegnungen greift immer nur ein Gegner gleichzeitig an

### Story-Systeme

- Dialoge als Untertitel mit Stimme
- Quests mit Zielen, die über Ereignisse fortschreiten (Gegner besiegt, Ort betreten)
- Story-Auslöser im Level: starten Dialoge und Quests, lassen Gegner erscheinen,
  schalten Echos frei, holen Maren dazu
- Checkpoints: nach Eskils Tod geht es am letzten Checkpoint weiter. Vor Warden Osric
  liegt einer
- Speichern und Laden: Schuld-Zähler, Echos, Quests, Story-Marker, Checkpoint
- Alle Texte liegen als JSON in `Content/Data` und sind dort lesbar und änderbar

### Stimmen

- Erzeugt mit Qwen3-TTS, Modell `Qwen3-TTS-12Hz-0.6B-CustomVoice`, lokal auf der
  Grafikkarte. Lizenz Apache 2.0, die Aufnahmen liegen im Repository
- Besetzung in `Tools/voice/cast.json`: Eskil = Ryan, Hale = Uncle_Fu, Warden Osric =
  Eric, Footman = Aiden, Pilgrim = Dylan, Maren = Serena, Runa = Vivian
- Das Modell kennt neun feste Stimmen. Nur Ryan und Aiden sind englische
  Muttersprachler-Stimmen, die anderen sprechen Englisch mit eigener Färbung
- Text ändern, Stimme neu erzeugen: Zeile in `Content/Data/Dialogue` ändern,
  `.\Tools\GenerateVoices.ps1` ausführen, dann
  `.\Tools\RunUnrealPython.ps1 Tools\unreal\import_voices.py`. Nur geänderte Zeilen
  werden neu gesprochen

### Maren

- Folgt Eskil, bleibt im Kampf auf der vom Gegner abgewandten Seite, kämpft nie
- Gegner ignorieren sie, niemand wird von ihr blockiert

### Level-Bau

- Texturen für Mauerwerk, Steinplatten, Erdboden und Holz werden berechnet
  (`Tools/blender/make_textures.py`), kacheln ohne Naht und liegen in `Art/Textures`
- Wände und Böden sind gestreckte Quader. Das Material legt die Textur im Raum aus,
  deshalb passen die Steine überall zusammen
- Requisiten aus Blender (`Tools/blender/make_shrine_kit.py`): Säule, Feuerschale,
  Sarkophag, Banner, Kerzen
- Gelände (`Tools/blender/make_terrain.py`): ein Netz mit 2,5 m Raster im Tal und
  gröberen Ringen nach außen, dazu eine Bodenmaske für Pfad und Waldboden. Das Material
  mischt Gras, Erde, Fels an steilen Hängen und Schnee in der Höhe
- Natur (`Tools/blender/make_nature.py`): Fichten, toter Baum, vier Felsen, Gras, Zelt,
  unsichtbarer Stamm-Kollider
- Das ganze Level entsteht aus `Tools/unreal/build_content.py` und lässt sich jederzeit
  neu erzeugen

### Werkzeuge

| Befehl | Zweck |
| --- | --- |
| `Play.bat`, `PlayArena.bat` | Spiel starten per Doppelklick |
| `.\Tools\Build.ps1` | Code kompilieren |
| `.\Tools\RunTests.ps1` | 22 automatische Tests, ohne Fenster |
| `.\Tools\RunSmokeTest.ps1` | Spiel starten, Bot kämpft, Screenshots nach `Tools/_out/smoke` |
| `.\Tools\GenerateVoices.ps1` | Dialogzeilen einsprechen |
| `.\Tools\RunUnrealPython.ps1 Tools\unreal\import_voices.py` | Aufnahmen ins Spiel holen |
| `.\Tools\RunUnrealPython.ps1 Tools\unreal\build_content.py` | Materialien, Import, beide Level neu erzeugen |
| `blender --background --python Tools/blender/make_textures.py` | Texturen neu berechnen |
| `blender --background --python Tools/blender/make_shrine_kit.py` | Requisiten neu bauen |
| `blender --background --python Tools/blender/make_terrain.py` | Gelände und Bodenmaske neu bauen |
| `blender --background --python Tools/blender/make_nature.py` | Bäume, Felsen, Gras, Zelt neu bauen |

## Wie geprüft wurde

Nach dem Umbau zur großen Map:

- 22 automatische Tests, alle grün.
- Gelände-Höhen per Strahl im Level gegen `region1.py` geprüft: Abweichung 0 cm.
- Bot-Läufe auf der neuen Grabstätte, je bis 220 Sekunden: zweimal komplett durch,
  alle 9 Gegner inklusive Osric besiegt, Quest abgeschlossen (75 und 23 Leben übrig).
  Einmal an den Wachen im Vorhof gestorben. Zwei frühere Läufe deckten Fehler auf, die
  behoben sind: eine Ruinenmauer quer über dem Pfad und ein 8 m hoher Absatz vor dem
  Festungstor.
- Screenshots angesehen: Waldpfad, Schlachtfeld, Kampf, Festung, Berge.

Vorher, nach dem ersten Playtest:

- 22 automatische Tests, alle grün. Neu: schwerer Schlag bricht Deckung, Hales Stoß
  bricht Deckung, Runa heilt sofort und wird bei vollem Leben nicht verbraucht.
- Bot-Spieltest im echten Spiel mit Grafik, nach dem Umbau:
  - Grabstätte, fünf Läufe von bis zu 60 Sekunden: dreimal komplett durchgespielt
    inklusive Sieg über Warden Osric und abgeschlossener Quest (81, 44 und 72 Leben
    übrig), einmal nach 27 Sekunden im Vorhof an den Wachen gestorben, einmal nach
    33 Sekunden an Osric.
  - Arena, ein Lauf: 35 Sekunden überlebt, 8 Gegner besiegt, dritte Welle, 56 Leben.
- Stimmen: jede Aufnahme wird auf Länge und Lautstärke geprüft. Drei Zeilen waren beim
  ersten Versuch auffällig langsam und wurden neu erzeugt. 36 von 36 sind im Spiel.
- Screenshots aus dem Spiel angesehen: Grabkammer, Halle, Vorhof, Torhof, Kampf gegen
  Osric, Hinweise, Echo-Anzeige.

## Was nicht geprüft ist

- **Wie die Stimmen klingen.** Kein Mensch hat sie im Spiel gehört. Geprüft ist nur,
  dass jede Datei Sprache in passender Länge enthält, nicht Aussprache, Betonung oder
  ob die Stimme zur Figur passt.
- **Spielgefühl.** Der Umbau von Schild, Hale und Runa ist nach Regeln und Bot-Läufen
  eingestellt, nicht nach Gefühl. Der Bot gewinnt gegen Osric jetzt meistens; gut
  möglich, dass der Schild-Stoß zu stark ist.
- **Maus und Gamepad.** Die Mausrichtung (hoch/runter) ist weiter unbestätigt.
- **Rückkehr zum Checkpoint** im laufenden Spiel.
- **Nebenquest an Hales Grab.** Der Auslöser steht im Level, der Bot läuft nicht hin.
- **Performance.** Nicht gemessen. Die Grabstätte hat jetzt rund 6400 Instanzen
  (Bäume, Felsen, Gras), 25 Lichter, Dunst und ein Gelände mit 110.000 Dreiecken.
- **Fertiges Spiel als Paket.** Bisher läuft alles über die Engine-Installation.

## Bekannte Schwächen

- Animationen passen nicht zum Schwert: es sind Faustschläge und ein Tritt.
- Blocken hat keine Animation. Dass ein Gegner blockt, zeigt nur die Anzeige über ihm.
- Die Flammen sind leuchtende Kegel, kein echtes Feuer.
- Die Mauern sind sauber und gleichmäßig. Für den realistischen Stil fehlen Schäden,
  Moos, Schutt und gescannte Oberflächen.
- Die Statue von Saint Eskil ist ein Mannequin aus Stein.
- Gegner und Maren laufen gerade Linien ohne Wegfindung. Wer abseits des Pfads in den
  Wald läuft, verliert Maren; sie springt nach, wenn der Abstand über 35 m wächst.
- Bäume und Felsen sind einfache Formen, keine Fotoscans. Das Heiligtum hat flache
  Dächer, die von außen wie Kisten wirken.
- Beim Anvisieren läuft Eskil seitwärts mit der Vorwärts-Animation.
- Die Pilger im Heiligtum sind nur als Stimmen da, nicht als Figuren.
- Die Upgrade-Wahl an Hales Grab ist noch nicht gebaut.
- Außer den Stimmen gibt es keinen Ton: keine Schläge, keine Schritte, keine Musik.

## Was als Nächstes kommt

1. Du spielst die Grabstätte noch einmal und sagst, ob Stimmen, Map, Schild und Echos
   jetzt passen.
2. Schwert-Animationen besorgen (siehe unten), dann Kampf darauf umstellen.
3. Geräusche für Schläge, Treffer und Schritte.
4. Archer als Fernkämpfer.
5. Upgrade-Wahl für die Echos.
6. Eskil und Maren als MetaHumans.

## Was du tun musst

Diese Schritte kann nur ein Mensch mit Account erledigen:

1. **Spielen.** `Play.bat` doppelklicken. Steuerung steht in [CONTROLS.md](CONTROLS.md).
2. **Schwert-Animationen holen.** Im Epic Games Launcher unter Fab nach kostenlosen
   Schwert- und Schild-Animationen für den UE5-Mannequin suchen und zum Projekt
   hinzufügen. Alternativ Mixamo (kostenloser Adobe-Account).
3. **Später: MetaHuman.** Für Eskil und Maren, über den Epic-Account.

## Hinweise zum Repository

- Das Repository ist öffentlich. Inhalte von Epic liegen deshalb nicht darin.
  Nach dem Klonen einmal `.\Tools\Setup-EpicContent.ps1` ausführen.
- Die Stimmen brauchen zum Neu-Erzeugen eine lokale Qwen3-TTS-Installation. Ihre Pfade
  stehen in `Tools/voice/local.json`, die Datei gehört nicht zum Repository.
- Git-Commits tragen als Absender die GitHub-Adresse ohne echte E-Mail.
- Der Rechner hat 16 GB RAM. Unreal und Blender nicht gleichzeitig offen lassen.
