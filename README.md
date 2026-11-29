# Millennium: The Unfallen

A mythic third-person action RPG built with Unreal Engine 5.8. Work in progress.

Ein mythisches Third-Person Action-RPG in Unreal Engine 5.8. In Arbeit.

Eskil, ein einfacher Soldat, erwacht nach tausend Jahren in seinem eigenen Heiligtum.
Seine Legende ist zur Religion geworden. Aber die Legende stimmt nicht.

## Dokumente

- [Game Design Document](Docs/GDD.md): alle Design-Entscheidungen
- [Status](Docs/STATUS.md): was gebaut und geprüft ist
- [Steuerung](Docs/CONTROLS.md): Tasten im aktuellen Build

## Voraussetzungen

- Unreal Engine 5.8
- Visual Studio Build Tools 2022 mit C++
- Blender 5.2 für die Assets
- Git mit Git LFS
- Nur zum Neu-Erzeugen der Stimmen: eine lokale Qwen3-TTS-Installation
  (siehe `Tools/GenerateVoices.ps1`). Die fertigen Aufnahmen liegen im Repository.

## Einrichten

Inhalte von Epic liegen nicht im Repository. Einmal kopieren:

```powershell
.\Tools\Setup-EpicContent.ps1
```

Code kompilieren:

```powershell
.\Tools\Build.ps1
```

Spielen, ohne den Editor zu öffnen: `Play.bat` doppelklicken (Grabstätte) oder
`PlayArena.bat` (Arena). Im Terminal:

```powershell
.\Tools\Play.ps1
```

Zum Bearbeiten `Millennium.uproject` mit Unreal Engine 5.8 öffnen.

## Ordner

| Ordner | Inhalt |
| --- | --- |
| `Source/` | C++-Code des Spiels |
| `Config/` | Einstellungen des Projekts |
| `Content/` | Unreal-Assets |
| `Art/` | Blender-Quelldateien und Exporte |
| `Tools/` | Skripte für Build, Import und Tests |
| `Docs/` | Design und Status |
