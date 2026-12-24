# Prüfauftrag PR #30, Runde 3

**Stand: BEREIT – App-Code `a442c78f`, Tests und Fallliste `e8809ec7` (danach nur Bericht, Sabotage-Ausgabe und diese Datei).** Bitte genau diesen
Stand prüfen (oder den neuesten Stand des Branches, falls diese Datei dann einen neueren Commit nennt).

**Prüfauftrag: PR #30 (Qupil 2, Phase 3 Nacharbeiten), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `feature/phase-3-nacharbeiten`, PR #30, Basis `main` (dort ist PR #29 gemergt).

**Dein Auftrag ist wieder der gesamte neue und geänderte Code, in der Tiefe**, nicht nur die Reparaturen: der vollständige Diff
`main...feature/phase-3-nacharbeiten` (56 Dateien, rund +6700/−310 Zeilen ohne `i18n/`; erzeugte Übersetzungsdateien in `i18n/`
kannst du überspringen). Dazu gehören C++ (`src/app/Practice*`, `DataService*`, `NoteFormat*`, `AppController*`,
`SyncController*`, `WifiController*`, `BackgroundWork.h`, `ReminderAlert*`, `src/core/FolderSync*`, `UiTest*`), QML
(`qml/pages/StudentDetail.qml`, `qml/pages/SyncPage.qml`, `qml/editors/NoteEditor.qml`, `qml/editors/PlanFinish.qml`, `qml/Main.qml`,
`qml/components/*`, `qml/idea/*`), Tests (`tst_practice_history`, `tst_controllers`, `tst_reminders`, `tst_testmode`, `tst_notes`),
Werkzeuge (`tools/dev/check-rules.py`, `test_check_rules.py`, `sabotage-phase-3.json`, `.github/scripts/*`), `docs/tasks-model.md` und
`.qupil-wissen`.

Der Prüfbericht `.qupil-wissen/pruefberichte/2026-12-22-phase-3-nacharbeiten.md` beschreibt, was sich ändert (§1), wie es gebaut
ist (§2), die Läufe, **in §7 und §8 jeden Befund der Runden 1 und 2 mit Reparatur und Test**.

**Seit Runde 2 geändert** (Diff `d5380064...a442c78f`; ein Hinweis, keine Grenze):
1. **„dran“ neu gespeichert:** `lesson_entry.dran` hält je Stunde nur die Änderungen (`set`, `taken`, `dropped`) statt einer ganzen Liste; was gilt, ist die Summe aller
   Stunden bis dahin (`src/app/Practice.cpp`: `lessonMarks`, `changeMark`, `settleDay`, `moveLesson`, `handMarks`, `setDue`). Alte Listen (nur Testdaten) werden als Änderungen gelesen.
2. **Zufallstest** `marksInAnyOrder` mit eigenem Protokoll (`tests/tst_practice_history.cpp`).
3. **Vorbereitungen der Version davor:** nur Stunden, die noch kommen (`AppController::markPreparations`).
4. **Nextcloud, echte Daten:** „Ersetzen“ legt nie einen Ordner an (`FolderSync::unlock(…, create)`); ein Passwort für einen neuen Ordner tritt keinem bei, der doch da
   ist (`SyncController::setPassword`, `forNew`).
5. **Kleines:** Gegenproben zu `planIntoNote`, `docs/tasks-model.md` berichtigt, die Regelprüfung hält eine innere Struktur nicht mehr für die Klasse der Datei.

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
- **„dran“ außerhalb des Zufallstests:** erledigte, wieder aufgenommene und gelöschte Aufgaben, Korrektur einer abgeschlossenen Stunde, zwei Geräte nacheinander, zusammengelegte Karten.
- **Ist das Protokoll des Zufallstests selbst richtig**, oder bestätigt es einen Fehler des Codes?
- **`setPassword`:** erstes und zweites Gerät, ohne Netz, ohne eigene Daten, gleiche Daten über WLAN; eine Frage ohne Antwortmöglichkeit oder eine Schleife.
- **Türsteher:** ein weiterer Unterschied zwischen dem privaten Teil und dem öffentlichen Text, der einen Vergleich täuscht.
- **`planIntoNote`, `joinedNote`, Stundenfenster:** Text verloren oder doppelt, auch wenn ein Speichern abgelehnt wird?

Bitte achte besonders auf:
- **Fachliche Richtigkeit** gegen `.qupil-wissen/projekt-entscheidungen.md`, das Gesamtkonzept (D-01 bis D-36, I-01 bis I-29) und die Roadmap.
- **Datenwege:** halbe Zustände, Abbruch mittendrin, fremde Daten, mehrere Einträge, jeder Zustand der Daten.
- **Sicherheitsgrenzen S1–S5** und die **Grenze echte Daten / Testmodus**.
- **Oberfläche:** Handy und Tablet, mit und ohne Bildschirmtastatur, Barrierefreiheit, alle vier Sprachen (Deutsch: „Sie“).
- **Tests:** beweisen sie, was sie behaupten? Fehlen Gegenproben?
- **Abgleich mit den Leitlinien** und **Offene Punkte** im Bericht: stimmt beides? In Runde 1 standen zwei Punkte zu früh auf „erledigt“ (OP-79, OP-80).

**Stand der Prüfungen auf dem App-Code:** Linux und Windows mit allen UI-Fällen, Sanitizer, Project rules (streng, mit Gegentests), Android und
TestFlight-Textlänge grün, je Push- und PR-Lauf; macOS und iOS je einmal grün, einmal mangels freiem Mac abgebrochen. Sabotage: ein voller Lauf aller
281 Fälle, 277 wie benannt erkannt, drei unbemerkt (zwei Tests geschärft, ein doppelter Fall entfallen), einer am falschen Schritt; im Nachlauf alle erkannt. Lokal
`tools/dev/check-all.sh` mit 27 UI-Fällen je Handy und Tablet grün. Alles in Bericht §8.

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter
Ablauf (mit Angabe, ob gleichzeitig offene Fenster nötig sind), kleinste Korrektur, gezielter Test; Antworten auf die
Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht gelesen hast und ob du Tests
oder CI selbst geprüft hast.
