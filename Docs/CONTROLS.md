# Steuerung

Stand: Graybox-Kampf. Die Belegung ist im Code festgelegt
(`Source/Millennium/Characters/MilPlayerCharacter.cpp`, Funktion `CreateInputAssets`).

| Aktion | Tastatur und Maus | Gamepad |
| --- | --- | --- |
| Bewegen | W A S D | Linker Stick |
| Kamera | Maus | Rechter Stick |
| Leichter Schlag (Kombo: mehrfach drücken) | Linke Maustaste | RB |
| Schwerer Schlag | F | RT |
| Blocken (halten) | Rechte Maustaste | LB |
| Ausweichen | Leertaste | B |
| Anvisieren an/aus | Tab oder mittlere Maustaste | Rechten Stick drücken |
| Echo: Hale (Schild-Stoß) | Q | LT |
| Echo: Runa (Heilung) | E | Steuerkreuz hoch |

## Regeln im Kampf

- Jede Aktion außer den Echos kostet Ausdauer (grüner Balken). Sie lädt nach kurzer Pause.
- Blocken wirkt nur nach vorne und kostet Ausdauer pro Treffer. Ist die Ausdauer leer,
  bricht die Deckung und Eskil taumelt.
- Ausweichen macht am Anfang kurz unverwundbar. In der Richtung der Bewegung, ohne
  Eingabe nach hinten.
- Ein Angriff lässt sich erst abbrechen, wenn der Schlag durch ist.
- Stirbt Eskil, geht es am letzten Checkpoint weiter.

## Gegner mit Schild

Gegner mit Schild heben ihn manchmal. Dann steht `GUARD` über ihnen und der schmale
Balken unter ihrem Leben wird hell. Leichte Schläge prallen ab (`BLOCKED`).

So kommt man durch:

- **Schwerer Schlag (F)** bricht die Deckung sofort: `GUARD BROKEN`, der Gegner taumelt
  knapp zwei Sekunden und kann in der Zeit nicht blocken. Genug für eine volle Kombo.
- **Hale (Q)** bricht die Deckung ebenfalls, siehe unten.
- Leichte Schläge auf den Schild leeren den schmalen Balken. Ist er leer, bricht die
  Deckung auch.
- Von hinten wirkt kein Schild.

## Echos

Echos kosten keine Ausdauer, nur Abklingzeit. Der Balken unten links zeigt, wann sie
wieder bereit sind.

- **Hale (Q), Schild-Stoß.** Hales Geist rammt seinen Schild nach vorne. Alle Gegner
  bis etwa 3,4 Meter vor Eskil werden zurückgeworfen, taumeln 1,6 Sekunden und verlieren
  ihre Deckung. Danach blockt der Schild noch gut eine Sekunde alles von vorne; trifft
  ein Schlag in der ersten Viertelsekunde, taumelt der Angreifer lange.
  Abklingzeit 8 Sekunden.
- **Runa (E), Heilung.** 25 Leben sofort, 35 weitere über 4 Sekunden. Der Lebensbalken
  leuchtet grün, solange sie wirkt. Bei vollem Leben lässt sie sich nicht rufen.
  Abklingzeit 20 Sekunden.
- Bosse erholen sich schneller vom Taumeln als normale Gegner.

## Warden Osric

- Ab 60 Prozent Leben ruft er zwei Zealots und wird gefährlicher.
- **Roter Ring am Boden:** Bodenschlag. Blocken hilft nicht, nur Ausweichen (Leertaste)
  raus aus dem Ring oder im richtigen Moment hindurch.
- **Er duckt sich auf Abstand:** Sturmangriff. Zur Seite ausweichen.
- Ab 30 Prozent ist er schneller und greift öfter an.
