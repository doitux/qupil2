# Prüfauftrag PR #29, Runde 6

**Stand: BEREIT – Commit `6e065ace` (Code; diese Datei kam danach als reiner Doku-Commit dazu).** Bitte genau diesen Stand prüfen (oder den neuesten Stand des
Branches, falls er neuer ist und diese Datei dann einen neueren Commit nennt).

**Prüfauftrag: PR #29 (Qupil 2, Phase 3 Lehreroberfläche), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `feature/phase-3-lehreroberflaeche`, PR #29, Basis `main`.

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff
`main...feature/phase-3-lehreroberflaeche` (66 Dateien, +11949/−712 Zeilen; erzeugte Übersetzungsdateien in `i18n/` kannst du
überspringen). Dazu gehören C++ (`src/app/Practice*`, `DataService*`, `NoteFormat*`, `DocumentService.cpp`,
`UiTest*.cpp`), QML (`qml/pages/StudentDetail.qml`, `qml/editors/*`, `qml/components/*`, `qml/idea/*`, `qml/Main.qml`),
Tests (`tests/tst_practice_history.cpp` u. a.), Werkzeuge (`tools/dev/check-rules.py`, `test_check_rules.py`,
`sabotage.py`, `test_sabotage.py`, `sabotage-phase-3.json`), `docs/tasks-model.md` und `.qupil-wissen`.

Der Prüfbericht `.qupil-wissen/pruefberichte/2026-12-18-phase-3-lehreroberflaeche.md` beschreibt in §16 die
Reparaturen der Runde 5 und – neu – die **Vorprüfung durch einen frischen Agenten** (zwei Durchgänge, zusammen
7 Blocker und 12 „Später“, alle bearbeitet), in §17 die Läufe. Seit Runde 5 gilt: bis zum Merge keine neue Funktion,
nur Reparaturen (Entscheidung des Nutzers, OP-53 verschoben).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am
wertvollsten sind Befunde dort, wo ich nichts vermutet habe):
- **Die neue Regel `changedToPrivate`** (nur Testmodus: Inhalt seit dem Laden geändert und jetzt mit Bereich „Nur
  für mich“) in `updateNoteFrom`, `planToNote`, `planToTasks`, dem alten Aufgabeneditor und „Planen“ aus einer Notiz:
  Gibt es noch ein Fenster, das einen alten Stand über einen neueren privaten schreibt? Bleiben echte Daten
  unverändert?
- **Abgelehntes Speichern** verwirft die Eingabe im Fenster (bewusst, §16) – entsteht dabei irgendwo ein halber
  Zustand (Notiz, Sichtbarkeit, Aufgaben, Vorbereitung werden nacheinander gespeichert)?
- **Konfliktwahl und Pausenende** (`Practice::choose`): gewählte Fassung, beide pausiert, nachträglich gesetzte Pause.
- **Planungsabschluss** (`PlanFinish.qml`): private Blöcke als Notiz und gekoppelt, „Bearbeiten“ mit dem geladenen
  Stand.
- **Der alte Aufgabeneditor** (`TaskEditor.qml`) ist nur bei gekoppelten Schülern erreichbar; die gibt es im
  Testmodus nicht, echte Daten haben keine Bereiche. Seine neuen Prüfungen haben deshalb keinen eigenen Test –
  vertretbar?
- **Tabelle der Schreibwege** (`docs/tasks-model.md`): Stimmt jede Angabe?
- **Sabotage-Werkzeug:** Jeder Datenfall nennt jetzt seine erwartete Stelle (`expect`, auch in Actual/Expected),
  jeder UI-Fall seinen Schritt; Ergebnis 100 von 100 erkannt (69 Daten, 31 Oberfläche), `.qupil-wissen/pruefberichte/2026-12-18-phase-3-sabotage.txt`.

Bitte achte besonders auf:
- **Fachliche Richtigkeit** gegen `.qupil-wissen/projekt-entscheidungen.md`, das Gesamtkonzept (D-01 bis D-36,
  I-01 bis I-29) und die Roadmap der Phase.
- **Datenwege:** halbe Zustände, Abbruch mittendrin, fremde Daten, mehrere Einträge, jeder Zustand der Daten.
- **Sicherheitsgrenzen S1–S5** (Leitlinien). Befunde zu S1–S5 sind Freigabeblocker, auch wenn sie heute nur mit zwei
  Geräten erreichbar sind (Entscheidung des Nutzers vom 18.12.2026).
- **Grenze echte Daten / Testmodus:** echte Daten verhalten sich durch die Änderung nicht anders.
- **Oberfläche:** Handy und Tablet, mit und ohne Bildschirmtastatur, Barrierefreiheit, alle vier Sprachen.
- **Tests:** beweisen sie, was sie behaupten? Fehlen Gegenproben?
- **Abgleich mit den Leitlinien** im Bericht: stimmt er?
- **Offene Punkte** (`.qupil-wissen/themen/qupil2-offene-punkte.md`) dieser Phase (OP-01 bis OP-05 und OP-39
  erledigt, OP-53 verschoben): stimmt das?

**Stand der CI auf diesem Commit:** auf `6e065ace` Push- und PR-Lauf je: Linux, Windows, macOS, Sanitizer, Project rules (streng, mit Gegentests), TestFlight-Textlänge, iOS und Übersetzungen grün; Android im Push-Lauf grün, im PR-Lauf abgebrochen, weil Maven Central mit „429 Too Many Requests“ geantwortet hat (Abhängigkeiten nicht ladbar, kein Codefehler; nicht von Hand neu gestartet).

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter
Ablauf, kleinste Korrektur, gezielter Test; Antworten auf die Fragen des Berichts; **am Ende**, welche Dateien du
vollständig, teilweise oder nicht gelesen hast und ob du Tests oder CI selbst geprüft hast.
