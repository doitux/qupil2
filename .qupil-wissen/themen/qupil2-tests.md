# Qupil 2 – Automatische Tests

**Stand:** 16.12.2026 (Grundlage vom 06./07.11.2026)  
**Status:** Beschreibt die gebauten Testregeln und gibt einen kurzen Überblick; die Technik steht in `docs/testing.md`.

Ziel (gewünscht 06.11.2026): Die wichtigen Abläufe werden auf allen Plattformen automatisch durchgetippt, damit bei neuen Funktionen nichts kaputtgeht. Der ausführende Agent wertet die Bilder selbst aus. Immer nur Testdaten (Beispieldaten-Generator), nie echte Daten.

## Regeln
- **Neue Funktion → Testfall für ihren Ablauf** im Oberflächentest (`src/app/UiTest.cpp`, `addCases()`), gleich mit der Funktion committen. Neue Bedienelemente bekommen ein `Accessible.name` (braucht auch der Screenreader). Zusätzliche Fälle nur zum Absichern einzelner Bedienelemente gibt es nicht (Nutzerentscheidung 25.11.2026, siehe Leitlinien §4.6).
- **Datenlogik** (`src/core`) bekommt Unit-Tests; die Regelprüfung warnt, wenn `src/core` ohne Tests geändert wird.
- **Plattform-Läufe abends auf main, nur bei Änderungen** (gewünscht 07.11.2026): Der Sammellauf um 22:05 startet Android, Desktop (mit Tour auf Linux und Bildvergleich) und iOS – jeden nur, wenn sich seit seinem letzten Lauf etwas geändert hat, das er testet (Doku, TestFlight-Texte und die Ordner anderer Plattformen zählen nicht). Grund: GitHubs eigene Zeitpläne liefen stundenlang verspätet oder gar nicht. Für Fix- und Feature-Zweige startet der ausführende Agent die Läufe selbst.
- **Auto-Fix:** siehe Leitlinien §4.8.
- Der vollständige Oberflächentest auf Android ist ausdrücklich wichtig (06.11.2026).
- Ergebnisse liegen auf Branches (nur der letzte Lauf), lesbar per `git fetch`. Artefakte lassen sich aus der Cloud-Umgebung nicht herunterladen (Proxy), Annotationen über die API schon.
- Lokal: `tools/dev/check-all.sh` (Regeln, Qt-6.4-Bau, ctest ohne Oberfläche, optional einzelne Oberflächenfälle). Volle Oberflächenläufe stürzen unter Qt 6.4 offscreen ab (bekannter Qt-6.4-Fehler); maßgeblich ist die CI mit Qt 6.8.3.

## Was es gibt (kurz)

- **Bei jedem Push:** Unit-Tests der Datenschicht (`core`, `notes`, `tasks`, `metronome`, `languagemanager`), `qml_smoke` (die ganze Oberfläche lädt ohne QML-Warnung), der Oberflächentest im Handy- und Breitformat, die Regelprüfung `rules` und ein Sanitizer-Lauf.
- **Der Oberflächentest** (`qupil --ui-test <ordner>`) tippt die wichtigen Abläufe durch wie ein Mensch: Er findet Knöpfe über ihre Namen für Screenreader, tippt, schreibt und prüft Bildschirm und Daten. „Heute“ ist ein Dienstag um 14:20, damit eine Stunde läuft. Jedes Bild wird auf lesbaren Kontrast geprüft.
- **Abends auf `main`**, nur bei Änderungen: echte Fenster auf Linux, Windows und macOS (mit Bildvergleich), iPhone- und iPad-Simulator, Android-Emulator. Ergebnisse auf je einem Branch.
- **Schüler-App:** eigene Tests und eigener Workflow.

Technische Einzelheiten (Befehle, Muster, Emulator- und Simulator-Besonderheiten): `docs/testing.md`, `docs/text-touch.md`, `docs/student-app.md`. Die Prüfberichte unter `.qupil-wissen/pruefberichte/` nennen die Tests einzelner Änderungen.
