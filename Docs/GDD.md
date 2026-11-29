# Millennium: The Unfallen - Game Design Document

Stand: 2026-11-29. Dieses Dokument ist die verbindliche Quelle für alle Design-Entscheidungen.
Spieltexte und Namen sind Englisch, das Dokument selbst ist Deutsch.

## 1. Steckbrief

| Punkt | Entscheidung |
| --- | --- |
| Titel | Millennium: The Unfallen (Teil 1 einer Reihe) |
| Genre | Third-Person Action-RPG mit Story-Fokus |
| Stil | Realistisch, mythische Welt (Sagen, Götter, raue Natur) |
| Spielzeit | 8-10 Stunden |
| Plattform | PC (Steam oder itch.io, Entscheidung am Ende) |
| Sprache | Nur Englisch |
| Vertonung | Stimmen aus Qwen3-TTS (KI, lokal erzeugt, Apache-2.0-Lizenz), entschieden am 2026-11-29. Echte Sprecher bleiben für später offen |
| Schwierigkeit | Hart, nicht einstellbar |
| Budget | 0 Euro während der Entwicklung |
| Engine | Unreal Engine 5.8, C++ |
| Assets | Blender 5.2, MetaHuman, kostenlose Inhalte |

## 2. Story

### Prämisse

Eskil war vor tausend Jahren ein einfacher Soldat. In einer verlorenen Schlacht bot ihm
ein Wesen, älter als die Götter, einen Pakt an: Sieg gegen das Leben aller, die neben ihm
stehen. Er sagte ja. Seine Kameraden starben, der Feind auch.

Die Legende machte daraus "den Einen, der allein ein ganzes Heer besiegte". Aus der Legende
wurde eine Religion. Niemand weiß, warum er allein war.

Der Pakt hatte eine Frist von tausend Jahren. Sie läuft jetzt ab, deshalb erwacht Eskil in
seinem eigenen Heiligtum. Er erinnert sich an nichts.

### Figuren und Namen

| Name | Rolle |
| --- | --- |
| Eskil | Held. Einfacher Soldat, männlich, feste Figur |
| Saint Eskil the Unfallen | Sein Name in der Legende |
| The Unfallen Order | Der Orden, der die Religion führt und die Lüge schützt |
| The Lender | Das Pakt-Wesen. Eskils Magie ist von ihm geliehen |
| The Collector | Herold des Lenders, Endboss von Teil 1 |
| Maren | Begleiterin. Junge Pilgerin, glaubt an Eskil, kämpft nicht |
| Askmark | Das Land |

Maren ist Nachfahrin von Runa, einer der geopferten Kameraden. Sie weiß es nicht.
Eskil heilt sich das ganze Spiel über mit Runas Echo. In Region 3 kommt das heraus.

### Aufbau

Lineare Hauptstory mit einem Ende, dazu freiwillige Nebenquests. Fünf offene Regionen,
nacheinander freigeschaltet, je rund 1,5 bis 2 Stunden.

| Region | Ort | Inhalt | Boss |
| --- | --- | --- | --- |
| 1 | Die Grabstätte | Erwachen im eigenen Heiligtum, Pilger beten zu ihm | Warden Osric |
| 2 | Das Pilgerland | Orte der Legende, alles wirkt heroisch | Ser Caddoc, the Saint's Mask |
| 3 | Die vergessenen Gräber | Namen der Kameraden, Erinnerung an den Pakt kehrt zurück | Captain Thora |
| 4 | Die Ordensfestung | Der Orden kennt die Wahrheit, Eskil ist Feind seiner Religion | High Confessor Aldous |
| 5 | Das Schlachtfeld | Ort von damals, Endkampf | The Collector |

Inquisitor Varn jagt Eskil wiederkehrend in Region 2 und 4.

### Ende und Teil 2

Teil 1 löst die Lüge und die Religion auf. Im Finale greift der Lender selbst ein und
fordert den zweiten Teil des Preises. Cliffhanger. Millennium 2 handelt vom Lender.

Der Lender nennt im Finale die Zahl, wie oft der Spieler die Echos gerufen hat
(Schuld-Zähler, siehe Kampf).

## 3. Kampf

Schwert plus Magie. Hart und nicht einstellbar.

### Grundkampf

| Aktion | Wirkung |
| --- | --- |
| Leichter Schlag | Kombo aus drei Schlägen |
| Schwerer Schlag | Langsam, viel Schaden, bricht Haltung |
| Ausweichen | Kurze Unverwundbarkeit, kostet Ausdauer |
| Blocken | Frontal, kostet Ausdauer pro Treffer. Leere Ausdauer bricht die Deckung |
| Anvisieren | Kamera und Held bleiben auf einem Gegner |

Werte: Leben, Ausdauer, Haltung. Ist die Haltung gebrochen, taumelt die Figur.

### Echos der Gefallenen

Jede Fähigkeit ist ein geopferter Kamerad. Geister-Soldaten handeln für Eskil.
Kein Mana, nur Abklingzeiten. Die Erinnerung an einen Namen schaltet das Echo frei.

| Echo | Region | Fähigkeit |
| --- | --- | --- |
| Hale, the Shieldbearer | 1 | Schild-Stoß: wirft Gegner vor Eskil zurück, lässt sie taumeln und bricht ihre Deckung. Danach blockt der Schild kurz Frontalangriffe, perfektes Timing kontert |
| Runa, the Field Medic | 1 | Heilt einen Teil sofort, den Rest über Zeit |
| Brann, the Spearman | 2 | Speerstoß in Linie, schließt Distanz |
| Signe, the Archer | 2 | Pfeilregen auf ein Zielgebiet |
| Ivar, the Rider | 3 | Geister-Reiter prescht durch Gegnerreihe, wirft um |
| Odd, the Standard-Bearer | 4 | Banner im Boden: mehr Schaden, Echos laden schneller |
| The Line | 5 | Ultimate. Die ganze Einheit stürmt, angeführt von Captain Thora |

Alle Geister teilen ein Skelett, einen Animationssatz und ein Material.

### Schuld-Zähler

Das Spiel zählt im Hintergrund jeden Echo-Einsatz. Der Spieler sieht die Zahl nicht.
Sie wird gespeichert und im Finale vom Lender genannt.

### Fortschritt

Neue Echos kommen fest über die Story. Pro Echo zwei Upgrade-Stufen, jeweils Wahl aus zwei
Varianten. Freigeschaltet durch Nebenquests zum jeweiligen Kameraden (Grab, Nachfahren,
Relikt). Kein großer Skilltree, kein Loot-Fokus.

## 4. Gegner

Nur Krieger des Unfallen Order. Alle sind Menschen und teilen ein Skelett.

| Typ | Rolle |
| --- | --- |
| Pilgrim Zealot | Schwach, kommt in Gruppen |
| Footman | Schwert und Schild, blockt |
| Archer | Fernkampf |
| Spearguard | Hält Abstand |
| Flagellant | Schnell, aggressiv, wenig Leben |
| Confessor | Heilt und stärkt andere |
| Relic-Bearer | Aura unterdrückt Echos |
| Choir | Wirkt aus der Ferne, muss unterbrochen werden |
| Knight of the Unfallen | Schwer gepanzert, langsam |
| Gravewarden | Zweihänder, Region 3 |
| Inquisitor | Elite, jagt Eskil |
| Oathsworn | Leibgarde des High Confessor |

Ausnahmen von der Regel "nur Orden": Captain Thora (Eskils Hauptfrau als Echo, das ihm
nicht gehorcht) und The Collector.

## 5. Vertical Slice

30 bis 40 Minuten, Anfang von Region 1. Setzt die Qualitätslatte.

1. Erwachen im Grab, Tutorial für Bewegung und Schwert
2. Draußen beten Pilger, Wachen halten Eskil für einen Grabräuber
3. Erste Erinnerung: Hale
4. Maren sieht ihn aus dem Grab kommen und glaubt
5. Zweite Erinnerung: Runa
6. Nebenquest an Hales Grab, erste Upgrade-Wahl
7. Boss: Warden Osric

Gegner im Slice: Pilgrim Zealot, Footman, Archer.

## 6. Meilensteine

Ablauf pro Meilenstein: bauen, spielen, Feedback, nachbessern.

| Nr. | Meilenstein | Fertig, wenn |
| --- | --- | --- |
| 1 | Setup | Ein Blender-Testobjekt steht im Unreal-Level |
| 2 | Graybox-Kampf | Der Kampf gegen drei Footmen fühlt sich gut an |
| 3 | Echos und Kernsysteme | Hale, Runa, Dialoge, Quests, Speichern, Maren läuft mit |
| 4 | Vertical Slice | 30-40 Minuten am Stück spielbar |
| 5 | Entscheidungspunkt | Scope bestätigt oder gekürzt |
| 6 | Region 1 komplett | |
| 7 | Regionen 2 bis 5 | Eine nach der anderen |
| 8 | Cutscenes, Ende, Cliffhanger | Dialoge final |
| 9 | Audio | Musik, Geräusche. Stimmen laufen seit Meilenstein 4 mit (Qwen3-TTS) |
| 10 | Polish | Balancing, Performance, Tests mit fremden Spielern |
| 11 | Release | Steam oder itch.io |

Der aktuelle Stand steht in [STATUS.md](STATUS.md).

## 7. Technik

- Unreal Engine 5.8, Gameplay in C++, damit alles als Text im Repository liegt.
- Gameplay Ability System für Werte, Fähigkeiten, Abklingzeiten und Zustände.
- Enhanced Input, Eingaben werden im Code angelegt.
- Git mit LFS für Binärdateien.
- Dieses Repository ist öffentlich. Inhalte von Epic (Mannequins, MetaHuman, Fab) dürfen
  nicht in editierbarer Form veröffentlicht werden und sind deshalb über `.gitignore`
  ausgeschlossen. `Tools/Setup-EpicContent.ps1` kopiert sie aus der lokalen Engine.

## 8. Risiken

- Kampfgefühl: hart und nicht einstellbar braucht viel Feintuning durch Playtests.
- Hardware: 16 GB RAM und 8 GB VRAM sind für realistische Grafik knapp.
- Scope: 8-10 Stunden sind groß. Der Entscheidungspunkt nach dem Vertical Slice fängt das ab.
- Eintönigkeit: nur menschliche Gegner.
- Musik bei 0 Euro Budget. Stimmen sind über Qwen3-TTS gelöst; ob sie gut genug
  klingen, entscheidet das Ohr, nicht ein Test.
