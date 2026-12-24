# Prüfauftrag PR #30, Runde 1

**Stand: BEREIT – Code-Commit `e209abfa` (danach nur Bericht, Sabotage-Ausgabe und -Fallliste, TestFlight-Text und diese Datei).** Bitte genau diesen
Stand prüfen (oder den neuesten Stand des Branches, falls diese Datei dann einen neueren Commit nennt).

**Prüfauftrag: PR #30 (Qupil 2, Phase 3 Nacharbeiten), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `feature/phase-3-nacharbeiten`, PR #30, Basis `main` (dort ist PR #29 gemergt).

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff
`main...feature/phase-3-nacharbeiten` (47 Dateien, rund +4350/−240 Zeilen ohne `i18n/`; erzeugte Übersetzungsdateien in `i18n/`
kannst du überspringen). Dazu gehören C++ (`src/app/Practice*`, `DataService*`, `NoteFormat*`, `AppController*`,
`SyncController*`, `WifiController*`, `BackgroundWork.h`, `ReminderAlert*`, `src/core/FolderSync*`, `UiTest.cpp`), QML
(`qml/pages/StudentDetail.qml`, `qml/editors/NoteEditor.qml`, `qml/editors/PlanFinish.qml`, `qml/Main.qml`, `qml/components/*`, `qml/idea/*`), Tests
(`tst_practice_history`, `tst_controllers`, `tst_reminders`, `tst_testmode`, `tst_notes`), Werkzeuge
(`tools/dev/check-rules.py`, `test_check_rules.py`, `sabotage-phase-3.json`), `docs/tasks-model.md` und `.qupil-wissen`.

Der Prüfbericht `.qupil-wissen/pruefberichte/2026-12-22-phase-3-nacharbeiten.md` beschreibt, was sich ändert (§1), wie es gebaut
ist (§2), die Vorprüfungen mit ihren Befunden, die Läufe (§5) und Fragen (§6).

**Worum es geht:**
1. **Vier Wünsche des Nutzers** (nur Testmodus, Bilder und drei Fragen am 22.12.2026 entschieden): Eine Vorbereitung zeigt ihre Aufgaben und
   wird zur Stunde (OP-58), zweite Stunde am selben Tag (OP-59), „dran“ steht bis zum Zurücknehmen (OP-60), Hinweis „nicht
   abgeschlossen“ erst ab Beginn (OP-61). Dazu die Reihenfolge der Schülerseite: Aufgaben, Vorbereitungen, Verlauf, Notizen.
2. **Ränder aus den Runden 7 und 14 bis 17** (OP-56, OP-64 bis OP-70, OP-72, OP-74 bis OP-77, OP-79, OP-80). Diese laufen zum
   Teil auf **echten Daten**: Ersetzen über Nextcloud und WLAN, Meldungen, Erinnerungen, Gerätekennung.

**Bitte gegen den Code prüfen und nicht als Befund melden, wenn es so ist:** „Die letzte Änderung gewinnt“ bleibt, mit der einen
Ausnahme im Türsteher (`gateAllows`, `docs/tasks-model.md`, „The privacy gate“). Neu lehnt er nur ab, was das Fenster nicht als
privat zeigte. Korrigieren geht weiter nur bei der neuesten Stunde. Gruppen kommen in Phase 7. OP-53 und OP-54 bleiben auf
Entscheidung des Nutzers eigene PRs.

**Einstufung:** nach Leitplanke B und Ausstiegsregel Y (Leitlinien §4.4). **Freigabeblocker** ist, was bei normaler Nutzung passieren
kann, auch mit Geräten nacheinander. Was erst nach einer zentralen Absicherung passiert oder gleichzeitig offene
Fenster braucht, ist „Später“. **Immer Blocker:** Privates beim Schüler (S4), verlorene gespeicherte Notizen (S1), Testdaten in
echten Daten oder umgekehrt, Gerätedaten durch leere ersetzt. Im Zweifel Blocker. Bitte schreibe die Regel dazu.
Merge nach `main` ist keine Freigabe (§5.3).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am wertvollsten sind
Befunde dort, wo ich nichts vermutet habe):
- **„dran“:** `Practice::standingMarks`, `setDue`, `moveLesson` – Folgen von Stunden, Verschieben, Verwerfen, abgesagte und zwei Stunden am
  Tag, verbundene Karten, zwei Geräte. In den Vorprüfungen lagen hier zwei der drei Blocker.
- **Türsteher (OP-56):** Er lehnt weniger ab als vorher. Kommt etwas Privates über ein altes Fenster, eine Kopie oder eine Planung
  wieder nach außen?
- **`planIntoNote`, `joinedNote`, Stundenfenster:** Kann Text verloren gehen oder doppelt stehen, auch wenn ein Speichern abgelehnt wird?
- **„prepared“ oder notiert:** Kann eine gehaltene Stunde als bloße Vorbereitung gelten und verschoben oder abgesagt werden?
- **Ersetzen auf echten Daten:** ein Weg gegen die letzte Entscheidung, ein stilles Scheitern, eine falsche Meldung?
- **`noteDeviceId` beim Start:** Kann ein noch benutztes Gerät aus der Geräteliste fallen?

Bitte achte besonders auf:
- **Fachliche Richtigkeit** gegen `.qupil-wissen/projekt-entscheidungen.md`, das Gesamtkonzept (D-01 bis D-36, I-01 bis I-29) und die Roadmap.
- **Datenwege:** halbe Zustände, Abbruch mittendrin, fremde Daten, mehrere Einträge, jeder Zustand der Daten.
- **Sicherheitsgrenzen S1–S5** und die **Grenze echte Daten / Testmodus**.
- **Oberfläche:** Handy und Tablet, mit und ohne Bildschirmtastatur, Barrierefreiheit, alle vier Sprachen (Deutsch: „Sie“).
- **Tests:** beweisen sie, was sie behaupten? Fehlen Gegenproben?
- **Abgleich mit den Leitlinien** und **Offene Punkte** im Bericht: stimmt beides?

**Stand der Prüfungen auf dem Code-Commit:** Linux und Windows mit allen UI-Fällen, Sanitizer, Project rules (streng, mit
Gegentests), Android, TestFlight-Textlänge und Übersetzungen grün, je Push- und PR-Lauf. **macOS und iOS stehen noch aus:** GitHub hatte keinen Mac
frei; vor dem Merge müssen sie grün sein. Sabotage: ein voller Lauf aller 248 Fälle, 246 im Gesamtlauf wie benannt erkannt, zwei im
Nachlauf, keiner unbemerkt. Lokal `tools/dev/check-all.sh` mit 27 UI-Fällen je Handy und Tablet grün. Alles in Bericht §5.

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter
Ablauf (mit Angabe, ob gleichzeitig offene Fenster nötig sind), kleinste Korrektur, gezielter Test; Antworten auf die
Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht gelesen hast und ob du Tests
oder CI selbst geprüft hast.
