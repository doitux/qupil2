# Prüfauftrag PR #30, Runde 2

**Stand: BEREIT – App-Code `25252072`, Tests und Fallliste `3f3c0eb3` (danach nur Bericht, Sabotage-Ausgabe und diese Datei).** Bitte genau diesen
Stand prüfen (oder den neuesten Stand des Branches, falls diese Datei dann einen neueren Commit nennt).

**Prüfauftrag: PR #30 (Qupil 2, Phase 3 Nacharbeiten), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `feature/phase-3-nacharbeiten`, PR #30, Basis `main` (dort ist PR #29 gemergt).

**Dein Auftrag ist wieder der gesamte neue und geänderte Code, in der Tiefe**, nicht nur die Reparaturen: der vollständige Diff
`main...feature/phase-3-nacharbeiten` (52 Dateien, rund +5400/−300 Zeilen ohne `i18n/`; erzeugte Übersetzungsdateien in `i18n/`
kannst du überspringen). Dazu gehören C++ (`src/app/Practice*`, `DataService*`, `NoteFormat*`, `AppController*`,
`SyncController*`, `WifiController*`, `BackgroundWork.h`, `ReminderAlert*`, `src/core/FolderSync*`, `UiTest*`), QML
(`qml/pages/StudentDetail.qml`, `qml/pages/SyncPage.qml`, `qml/editors/NoteEditor.qml`, `qml/editors/PlanFinish.qml`, `qml/Main.qml`,
`qml/components/*`, `qml/idea/*`), Tests (`tst_practice_history`, `tst_controllers`, `tst_reminders`, `tst_testmode`, `tst_notes`),
Werkzeuge (`tools/dev/check-rules.py`, `test_check_rules.py`, `sabotage-phase-3.json`, `.github/scripts/*`), `docs/tasks-model.md` und
`.qupil-wissen`.

Der Prüfbericht `.qupil-wissen/pruefberichte/2026-12-22-phase-3-nacharbeiten.md` beschreibt, was sich ändert (§1), wie es gebaut
ist (§2), die Vorprüfungen, die Läufe (§5) und **in §7 jeden Befund der Runde 1 mit Reparatur und Test**.

**Seit Runde 1 geändert** (Diff `d23ac6a3...25252072`; ein Hinweis, keine Grenze):
1. **Türsteher (S4):** private Teile werden ohne Rücksicht auf Leerzeichen mit dem öffentlichen Text verglichen (`DataService::changedToPrivate`).
2. **„dran“:** Verschieben nimmt mit, was am neuen Tag noch steht (`Practice::moveLesson`); mehrere verworfene Vorbereitungen eines Tages sagen
   dasselbe (`Practice::alignCancelled`).
3. **Vorbereitungen der Version davor** werden einmal erkannt (`AppController::markPreparations`, nur Testdaten).
4. **Ersetzen auf echten Daten:** ein Schein je Weg (`AppController::ReplaceBy`); wer neu entscheidet, wie die Daten zusammenkommen, nimmt beide zurück;
   jedes andere WLAN-Gerät wartet auf seine eigene Antwort (`WifiController::finishJoin`).
5. **Kleines:** die zuletzt abgeschlossene von zwei Stunden (`lessonOfDay`), der Hinweis kommt mit der Uhr (`lessonClock`), ein Thread, den das System
   verweigert, meldet sich sofort (`detail::startWorker`), schärfere Regel „Ersetzen“.
6. **Nachtläufe:** der Oberflächentest scrollt an schwebenden Knöpfen vorbei (`UiTest::underFloatingButton`).

**Bitte gegen den Code prüfen und nicht als Befund melden, wenn es so ist:** „Die letzte Änderung gewinnt“ bleibt, mit der einen
Ausnahme im Türsteher (`gateAllows`, `docs/tasks-model.md`, „The privacy gate“). Er lehnt nur ab, was das Fenster nicht als
privat zeigte. Korrigieren geht weiter nur bei der neuesten Stunde. Gruppen kommen in Phase 7. OP-53 und OP-54 bleiben auf
Entscheidung des Nutzers eigene PRs. OP-81 (Nachtläufe nach dem Merge ansehen), OP-82 (dritte Antwort für ein wartendes WLAN-Gerät) und OP-83
(Thread unter Windows) stehen mit Grund und Test in `.qupil-wissen/themen/qupil2-offene-punkte.md`.

**Einstufung:** nach Leitplanke B und Ausstiegsregel Y (Leitlinien §4.4). **Freigabeblocker** ist, was bei normaler Nutzung passieren
kann, auch mit Geräten nacheinander. Was erst nach einer zentralen Absicherung passiert oder gleichzeitig offene
Fenster braucht, ist „Später“. **Immer Blocker:** Privates beim Schüler (S4), verlorene gespeicherte Notizen (S1), Testdaten in
echten Daten oder umgekehrt, Gerätedaten durch leere ersetzt. Im Zweifel Blocker. Bitte schreibe die Regel dazu.
Merge nach `main` ist keine Freigabe (§5.3).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am wertvollsten sind
Befunde dort, wo ich nichts vermutet habe):
- **„dran“:** Folgen von Vorbereiten, Pausieren, Verwerfen, Verschieben, zweiter Stunde und Abschluss über mehrere Tage. Hier lagen bisher die meisten Fehler.
- **Türsteher:** ein weiterer Unterschied zwischen dem privaten Teil und dem öffentlichen Text, der einen Vergleich täuscht.
- **`markPreparations`:** eine gehaltene Stunde, die als Vorbereitung gilt; ein Zustand der Testdaten, in dem es nie oder zweimal läuft.
- **Ersetzen:** ein Weg gegen die letzte Entscheidung, ein Gerät, das alte Daten ungefragt zurückbringt, eine Frage ohne Antwortmöglichkeit.
- **`planIntoNote`, `joinedNote`, Stundenfenster:** Text verloren oder doppelt, auch wenn ein Speichern abgelehnt wird?

Bitte achte besonders auf:
- **Fachliche Richtigkeit** gegen `.qupil-wissen/projekt-entscheidungen.md`, das Gesamtkonzept (D-01 bis D-36, I-01 bis I-29) und die Roadmap.
- **Datenwege:** halbe Zustände, Abbruch mittendrin, fremde Daten, mehrere Einträge, jeder Zustand der Daten.
- **Sicherheitsgrenzen S1–S5** und die **Grenze echte Daten / Testmodus**.
- **Oberfläche:** Handy und Tablet, mit und ohne Bildschirmtastatur, Barrierefreiheit, alle vier Sprachen (Deutsch: „Sie“).
- **Tests:** beweisen sie, was sie behaupten? Fehlen Gegenproben?
- **Abgleich mit den Leitlinien** und **Offene Punkte** im Bericht: stimmt beides? In Runde 1 standen zwei Punkte zu früh auf „erledigt“.

**Stand der Prüfungen auf dem App-Code:** Linux und Windows mit allen UI-Fällen, Sanitizer, Project rules (streng, mit Gegentests), Android und
TestFlight-Textlänge grün, je Push- und PR-Lauf; macOS und iOS im PR-Lauf grün, im Push-Lauf mangels freiem Mac abgebrochen. Sabotage: ein voller Lauf aller
269 Fälle, 263 wie benannt erkannt, sechs mit berichtigter Erwartung im Nachlauf, keiner unbemerkt. Lokal `tools/dev/check-all.sh` mit 27 UI-Fällen je Handy und
Tablet grün. Alles in Bericht §7.

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter
Ablauf (mit Angabe, ob gleichzeitig offene Fenster nötig sind), kleinste Korrektur, gezielter Test; Antworten auf die
Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht gelesen hast und ob du Tests
oder CI selbst geprüft hast.
