# Prüfauftrag PR #30, Runde 5

**Stand: BEREIT.** App-Code `190effd7`, Tests und Fallliste `495030c5` (der letzte Commit enthält nur Bericht, Liste der offenen Punkte und Prüfauftrag).

**Prüfauftrag: PR #30 (Qupil 2, Phase 3 Nacharbeiten), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `feature/phase-3-nacharbeiten`, PR #30, Basis `main` (dort ist PR #29 gemergt).

**Dein Auftrag ist wieder der gesamte neue und geänderte Code, in der Tiefe**, nicht nur die Reparaturen: der vollständige Diff
`main...feature/phase-3-nacharbeiten` (64 Dateien, rund +8600/−335 Zeilen ohne `i18n/`; erzeugte Übersetzungsdateien in `i18n/`
kannst du überspringen). Dazu gehören C++ (`src/app/Practice*`, `DataService*`, `NoteFormat*`, `AppController*`,
`SyncController*`, `WifiController*`, `BackgroundWork.h`, `ReminderAlert*`, `src/core/FolderSync*`, `UiTest*`), QML
(`qml/pages/StudentDetail.qml`, `qml/pages/SyncPage.qml`, `qml/editors/NoteEditor.qml`, `qml/editors/PlanFinish.qml`, `qml/Main.qml`,
`qml/components/*`, `qml/idea/*`), Tests (`tst_practice_history`, `tst_controllers`, `tst_reminders`, `tst_testmode`, `tst_notes`),
Werkzeuge (`tools/dev/check-rules.py`, `test_check_rules.py`, `sabotage-phase-3.json`, `.github/scripts/*`), `docs/tasks-model.md` und
`.qupil-wissen`.

Der Prüfbericht `.qupil-wissen/pruefberichte/2026-12-22-phase-3-nacharbeiten.md` beschreibt, was sich ändert (§1), wie es gebaut
ist (§2), die Läufe, **in §7 bis §10 jeden Befund der Runden 1 bis 4 mit Reparatur und Test**.

**Seit Runde 4 geändert** (Diff `d933af93...495030c5`; ein Hinweis, keine Grenze):
1. **Nextcloud-Ordner ohne brauchbare Schlüsseldatei, echte Daten:** Der alte Ordner wird vor dem Einrichten umbenannt und behält seinen Inhalt (`FolderSync::unlock`, `moveAside`, `keptAs`); der Name wird
   gesagt, auch wenn das Einrichten danach scheitert (`SyncController::setPassword`). Ein entfernter Ordner wird ganz vergessen (`syncNow`).
2. **Reihenfolge der Abschlüsse:** Ein neuer Abschluss kommt immer nach denen desselben Tages, die schon da sind, auch bei verstellter Uhr (`Practice::closeLesson`); eine Korrektur verschiebt ihre Stunde nicht (`lessonRows`, `lessonOfDay`).
3. **Abgebrochene Antworten:** Eine Antwort der Nextcloud, die nach dem Status abbricht, gilt als keine (`WebDavFolder::send`, für alle Anfragen).

**Befund B1 der Runde 4 („dran“ neuer Aufgaben in „Vorbereiten“) trifft nicht zu:** Dort lässt sich keine neue Aufgabe anlegen (`qml/idea/IdeaLessonTasks.qml`, Eingabezeile und Karte „Neu“ mit `!list.prepare`); im
Stundenfenster fehlt „dran“ bei neuen Aufgaben. Der UI-Fall `practice-preparation` hält das fest, Näheres in §10. Bitte nur erneut melden, wenn du einen Bedienweg dorthin zeigen kannst.

**Bitte gegen den Code prüfen und nicht als Befund melden, wenn es so ist:** „Die letzte Änderung gewinnt“ bleibt, mit der einen
Ausnahme im Türsteher (`gateAllows`, `docs/tasks-model.md`, „The privacy gate“). Er lehnt nur ab, was das Fenster nicht als
privat zeigte. Korrigieren geht weiter nur bei der neuesten Stunde. Gruppen kommen in Phase 7. OP-53 und OP-54 bleiben auf
Entscheidung des Nutzers eigene PRs. OP-81 (Nachtläufe nach dem Merge ansehen), OP-82 (dritte Antwort für ein wartendes WLAN-Gerät) und OP-83
(Thread unter Windows), OP-84 (übernommene Stunden in Phase 6) stehen mit Grund und Test in `.qupil-wissen/themen/qupil2-offene-punkte.md`.

**Einstufung:** nach Leitplanke B und Ausstiegsregel Y (Leitlinien §4.4). **Freigabeblocker** ist, was bei normaler Nutzung passieren
kann, auch mit Geräten nacheinander. Was erst nach einer zentralen Absicherung passiert oder gleichzeitig offene
Fenster braucht, ist „Später“. **Immer Blocker:** Privates beim Schüler (S4), verlorene gespeicherte Notizen (S1), Testdaten in
echten Daten oder umgekehrt, Gerätedaten durch leere ersetzt. Im Zweifel Blocker. Bitte schreibe die Regel dazu.
Merge nach `main` ist keine Freigabe (§5.3).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am wertvollsten sind
Befunde dort, wo ich nichts vermutet habe):
- **`setPassword` und `unlock`:** erstes und zweites Gerät, neu beginnen, ohne Netz, ohne eigene Daten, gleiche Daten über WLAN; eine Frage ohne Antwortmöglichkeit, eine falsche Meldung oder
  eine Schleife.
- **„dran“ außerhalb des Zufallstests:** erledigte, wieder aufgenommene und gelöschte Aufgaben, Korrektur einer abgeschlossenen Stunde, zwei Geräte nacheinander.
- **Türsteher:** ein weiterer Unterschied zwischen dem privaten Teil und dem öffentlichen Text, der einen Vergleich täuscht.
- **`planIntoNote`, `joinedNote`, Stundenfenster:** Text verloren oder doppelt, auch wenn ein Speichern abgelehnt wird?

Bitte achte besonders auf:
- **Fachliche Richtigkeit** gegen `.qupil-wissen/projekt-entscheidungen.md`, das Gesamtkonzept (D-01 bis D-36, I-01 bis I-29) und die Roadmap.
- **Datenwege:** halbe Zustände, Abbruch mittendrin, fremde Daten, mehrere Einträge, jeder Zustand der Daten.
- **Sicherheitsgrenzen S1–S5** und die **Grenze echte Daten / Testmodus**.
- **Oberfläche:** Handy und Tablet, mit und ohne Bildschirmtastatur, Barrierefreiheit, alle vier Sprachen (Deutsch: „Sie“).
- **Tests:** beweisen sie, was sie behaupten? Fehlen Gegenproben?
- **Abgleich mit den Leitlinien** und **Offene Punkte** im Bericht: stimmt beides? In Runde 1 standen zwei Punkte zu früh auf „erledigt“ (OP-79, OP-80).

**Stand der Prüfungen auf `495030c5`:** Linux, Windows, **macOS**, Sanitizer, Project rules, Android und TestFlight-Textlänge im Push- und im PR-Lauf grün; **iOS in beiden Läufen abgebrochen**, zuletzt grün auf dem Stand der Runde 4 (`d933af93`, einmal; macOS dort ebenfalls) (vor dem Merge Pflicht). Sabotage: ein voller Lauf aller 306 Fälle, alle wie benannt erkannt. Lokal `tools/dev/check-all.sh` mit 27 UI-Fällen je Handy und
Tablet grün. Alles in Bericht §10.

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter
Ablauf (mit Angabe, ob gleichzeitig offene Fenster nötig sind), kleinste Korrektur, gezielter Test; Antworten auf die
Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht gelesen hast und ob du Tests
oder CI selbst geprüft hast.
