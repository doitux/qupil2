> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – neues Logo und App-Icon (Stand 19.10.2026)

Freigegeben am 19.10.2026 im Chat zum Website-Relaunch (qupil.de). Ersetzt das bisherige blaue Icon (#3D84A8) in **allen Paketen auf allen Plattformen**.

## Gestaltung
- Aufbau wie das bisherige Logo: zwei Figuren hintereinander, Schultern verschränkt. Vorn links Weiß, dahinter rechts oben Limette.
- Neu: mehr Abstand zwischen den Köpfen und **gleicher Abstand Kopf–Rumpf** bei beiden Figuren. Die vordere Figur hat einen schmalen Rand in Kachelfarbe, der die hintere Schulter freistellt.
- Farben wie in der App (qml/Theme.qml): Kachel Pflaume **#6E3C5A** (`defaultAccent`), hintere Figur Limette **#C9F36B** (`defaultHighlight`), vordere Figur Weiß **#FFFFFF**.
- Geometrie im 64er-Raster: hinterer Kopf (44|18) r 8, Schultern `M34 43.5c0-7 4.5-12 10-12s10 5 10 12` (Strich 4); vorderer Kopf (24|25) r 9, Schultern `M11 53.75c0-8 5.8-14 13-14s13 6 13 14` (Strich 4,5); Rand vorn: Kreis r 11,6 und Schulterstrich 10 in Kachelfarbe.
- Auf qupil.de: `images/logo/qupil-logo.svg` (wechselt im Dunkelmodus der Website auf Pflaume aufgehellt #A35C88). Für die App-Icons gilt immer #6E3C5A.

## Dateien (hier im Projekt unter claude/logo/)
- `qupil-icon.svg` – Kachel mit runden Ecken (rx 16 von 64): Fenster-/Taskleisten-Icon, Linux, „Über Qupil“, README.
- `qupil-icon-square.svg` – randlos quadratisch: iOS-AppIcon (iOS rundet selbst), Windows-.ico-Quelle, Android-Legacy-Icon, wenn das System maskiert.
- `qupil-icon-macos.svg` – 1024er-Raster nach macOS-Vorgabe (Kachel 824 × 824 bei 100|100, Radius 185) für die .icns.
- `qupil-icon-android-foreground.svg` – adaptives Icon, Vordergrund (108 dp, Motiv in der Sicherheitszone, transparent). Hintergrund: Farbe **#6E3C5A** (`ic_launcher_background`).
- `qupil-icon-android-monochrome.svg` – Themen-Icon (Android 13+), einfarbig weiß, Rand als Aussparung.

## Umgesetzt in der App (Commit bd553cf, Nightly-Build 60, 19.10.2026)
- **Quellen im Repo:** `assets/icons/qupil.svg`, `qupil-square.svg`, `qupil-macos.svg`, `qupil-android-foreground.svg`, `qupil-android-monochrome.svg` (byte-gleich mit den Dateien hier). Alle Rastergrößen erzeugt `tools/icons/make_icons.py` (resvg + Pillow); nach einer Logo-Änderung nur die SVGs tauschen und das Skript laufen lassen.
- **Windows:** `platform/windows/qupil.ico` aus `qupil.svg`, 16/20/24/32/40/48/64/96/128 px als BMP, 256 px als PNG.
- **macOS:** `assets/icons/qupil.icns` aus `qupil-macos.svg` (16–512 pt, jeweils 1x und 2x). Das Dock zeigt das Bundle-Icon; Qupil setzt auf dem Mac kein Fenster-Icon mehr, das sonst die randlose Kachel ins Dock legen würde.
- **Linux:** Desktop-Eintrag `share/applications/de.qupil.app.desktop` und Icons `share/icons/hicolor/<16…512>/apps/de.qupil.app.png` plus `scalable/…svg` im Archiv. Die App meldet `de.qupil.app` als Desktop-Datei, damit Wayland das Icon zeigt.
- **Fenster-Icon** (Windows, Linux) aus sieben PNG-Größen 16–256 px; „Über Qupil“ zeigt `qupil-256.png`. README zeigt `qupil.svg`.
- **Android:** `mipmap-*/ic_launcher_foreground.png` (108–432 px), neu `ic_launcher_monochrome.png` als Themen-Icon, Legacy `ic_launcher.png` aus `qupil.svg` (48–192 px), Hintergrund #6E3C5A.
- **iOS:** `AppIcon-1024.png` aus `qupil-icon-square.svg`, ohne Transparenz.
- Geprüft in den Nightly-Paketen: Icons in APK, Linux-Archiv, macOS-App, Windows-Exe und iOS-App (Pflaume) sind die neuen. 16 px unter Windows ist erkennbar; der Rand der vorderen Figur verschwimmt dort erwartungsgemäß.

## Helle Variante: geprüft und verworfen (21.10.2026)
- Drei helle Varianten mit gleichen Formen und Farben angesehen: A Weiß, B Pflaume hell (#F1E7EE), C Limette (vorn Pflaume, hinten Weiß).
- Entscheidung: Es bleibt bei der dunklen Pflaumen-Kachel, ihr Kontrast ist besser. Auf hellem Grund wird die Limetten-Figur blass, bei C die weiße Figur.

## SVG-Quellen

### qupil-icon.svg

```svg
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" width="1024" height="1024"><rect width="64" height="64" rx="16" fill="#6E3C5A"/><circle cx="44" cy="18" r="8" fill="#C9F36B"/><path d="M34 43.5c0-7 4.5-12 10-12s10 5 10 12" fill="none" stroke="#C9F36B" stroke-width="4" stroke-linecap="round"/><path d="M11 53.75c0-8 5.8-14 13-14s13 6 13 14" fill="none" stroke="#6E3C5A" stroke-width="10" stroke-linecap="round"/><circle cx="24" cy="25" r="11.6" fill="#6E3C5A"/><circle cx="24" cy="25" r="9" fill="#FFFFFF"/><path d="M11 53.75c0-8 5.8-14 13-14s13 6 13 14" fill="none" stroke="#FFFFFF" stroke-width="4.5" stroke-linecap="round"/></svg>
```

### qupil-icon-square.svg

```svg
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" width="1024" height="1024"><rect width="64" height="64" fill="#6E3C5A"/><circle cx="44" cy="18" r="8" fill="#C9F36B"/><path d="M34 43.5c0-7 4.5-12 10-12s10 5 10 12" fill="none" stroke="#C9F36B" stroke-width="4" stroke-linecap="round"/><path d="M11 53.75c0-8 5.8-14 13-14s13 6 13 14" fill="none" stroke="#6E3C5A" stroke-width="10" stroke-linecap="round"/><circle cx="24" cy="25" r="11.6" fill="#6E3C5A"/><circle cx="24" cy="25" r="9" fill="#FFFFFF"/><path d="M11 53.75c0-8 5.8-14 13-14s13 6 13 14" fill="none" stroke="#FFFFFF" stroke-width="4.5" stroke-linecap="round"/></svg>
```

### qupil-icon-macos.svg

```svg
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1024 1024" width="1024" height="1024"><rect x="100" y="100" width="824" height="824" rx="185" fill="#6E3C5A"/><g transform="translate(100 100) scale(12.875)"><circle cx="44" cy="18" r="8" fill="#C9F36B"/><path d="M34 43.5c0-7 4.5-12 10-12s10 5 10 12" fill="none" stroke="#C9F36B" stroke-width="4" stroke-linecap="round"/><path d="M11 53.75c0-8 5.8-14 13-14s13 6 13 14" fill="none" stroke="#6E3C5A" stroke-width="10" stroke-linecap="round"/><circle cx="24" cy="25" r="11.6" fill="#6E3C5A"/><circle cx="24" cy="25" r="9" fill="#FFFFFF"/><path d="M11 53.75c0-8 5.8-14 13-14s13 6 13 14" fill="none" stroke="#FFFFFF" stroke-width="4.5" stroke-linecap="round"/></g></svg>
```

### qupil-icon-android-foreground.svg

```svg
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 108 108" width="432" height="432"><g transform="translate(54 54) scale(1.05) translate(-32.4 -33)"><circle cx="44" cy="18" r="8" fill="#C9F36B"/><path d="M34 43.5c0-7 4.5-12 10-12s10 5 10 12" fill="none" stroke="#C9F36B" stroke-width="4" stroke-linecap="round"/><path d="M11 53.75c0-8 5.8-14 13-14s13 6 13 14" fill="none" stroke="#6E3C5A" stroke-width="10" stroke-linecap="round"/><circle cx="24" cy="25" r="11.6" fill="#6E3C5A"/><circle cx="24" cy="25" r="9" fill="#FFFFFF"/><path d="M11 53.75c0-8 5.8-14 13-14s13 6 13 14" fill="none" stroke="#FFFFFF" stroke-width="4.5" stroke-linecap="round"/></g></svg>
```

### qupil-icon-android-monochrome.svg

```svg
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 108 108" width="432" height="432"><defs><mask id="m" maskUnits="userSpaceOnUse" x="0" y="0" width="108" height="108"><rect width="108" height="108" fill="#fff"/><g transform="translate(54 54) scale(1.05) translate(-32.4 -33)"><path d="M11 53.75c0-8 5.8-14 13-14s13 6 13 14" fill="none" stroke="#000" stroke-width="10" stroke-linecap="round"/><circle cx="24" cy="25" r="11.6" fill="#000"/></g></mask></defs><g mask="url(#m)"><g transform="translate(54 54) scale(1.05) translate(-32.4 -33)"><circle cx="44" cy="18" r="8" fill="#FFFFFF"/><path d="M34 43.5c0-7 4.5-12 10-12s10 5 10 12" fill="none" stroke="#FFFFFF" stroke-width="4" stroke-linecap="round"/></g></g><g transform="translate(54 54) scale(1.05) translate(-32.4 -33)"><circle cx="24" cy="25" r="9" fill="#FFFFFF"/><path d="M11 53.75c0-8 5.8-14 13-14s13 6 13 14" fill="none" stroke="#FFFFFF" stroke-width="4.5" stroke-linecap="round"/></g></svg>
```
