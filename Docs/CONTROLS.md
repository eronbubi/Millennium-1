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
| Echo: Hale (Geister-Schild) | Q | LT |
| Echo: Runa (Heilung) | E | Steuerkreuz hoch |

## Regeln im Kampf

- Jede Aktion außer den Echos kostet Ausdauer (grüner Balken). Sie lädt nach kurzer Pause.
- Blocken wirkt nur nach vorne und kostet Ausdauer pro Treffer. Ist die Ausdauer leer,
  bricht die Deckung und Eskil taumelt.
- Ausweichen macht am Anfang kurz unverwundbar. In der Richtung der Bewegung, ohne
  Eingabe nach hinten.
- Hales Schild blockt eine Sekunde lang alles von vorne. Trifft ein Schlag in der ersten
  Viertelsekunde, taumelt der Angreifer lange. Abklingzeit 6 Sekunden.
- Runa heilt 45 Leben über 6 Sekunden. Abklingzeit 20 Sekunden.
- Ein Angriff lässt sich erst abbrechen, wenn der Schlag durch ist.
- Stirbt Eskil, startet das Level nach wenigen Sekunden neu.
