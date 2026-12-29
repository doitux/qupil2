# Prüfauftrag PR #32, Runde 2 (Prüfstelle 2)

**Stand: BEREIT – Code-Commit `e65b0c91` (danach nur Bericht, Offene Punkte, Sabotage-Ausgabe und diese Datei).** Bitte genau diesen Stand prüfen
(oder den neuesten Stand des Branches, falls diese Datei dann einen neueren Commit nennt).

**Prüfauftrag: PR #32 (Qupil 2, Phase 4: Schüler-App „Das läuft“, Rückmeldung je Runde, Übetage), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `feature/phase-4-schueler-app`, PR #32, Basis `main` (dort sind PR #30 und PR #31 gemergt).

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff `main...feature/phase-4-schueler-app`
(71 Dateien, rund +5400/−370 Zeilen, ohne `i18n/`; erzeugte Übersetzungsdateien in `i18n/` kannst du überspringen). Dazu gehören C++ der Lehrer-App
(`src/app/DataServiceBooklet.cpp`, `DataServiceTasks.cpp`, `DataServicePractice.cpp`, `Practice*`, `BookletService*`, `SyncController.cpp`, `src/core/Schema*`,
`src/core/FolderSync*`, `UiTest.cpp`), der gemeinsame Teil (`src/shared/Booklet*`, neu `AnswerMerge.h` und `OldAppName.h`), die Schüler-App (`student/src`, `student/qml`, `student/i18n/strings.py`), QML der
Lehrer-App (`qml/AppDialog.qml`, `qml/components/PracticeTasksCard.qml`, `qml/editors/BookletSheet.qml`, `qml/pages/StudentDetail.qml`, `qml/idea/*`), alle Tests, die
Werkzeuge (`.github/scripts/testflight-collect.py`, `tools/dev/sabotage.py`, `check-rules.py`, `sabotage-phase-4.json`), `docs/student-app.md`, `docs/tasks-model.md` und `.qupil-wissen`.

Der Prüfbericht (Entwurf, inhaltlich vollständig) `.qupil-wissen/pruefberichte/2026-12-24-phase-4-schueler-app.md` beschreibt, was sich ändert (§1), wie es gebaut ist (§2), die Vorprüfung, **alle Befunde der Runde 1 mit Reparatur
und Nachweis (Abschnitt „Review-Runde 1“)**, die Läufe (§5) und Fragen (§6).

**Bitte gegen den Code prüfen und nicht als Befund melden, wenn es so ist:** Im Testmodus schreibt Qupil mit Absicht nichts in die Nextcloud. Echte Daten
bleiben bis Phase 6 auf Schema 8 und bekommen nur Format 1. Testdaten einer früheren Version müssen einmal zurückgesetzt werden. Gruppen und verbundene Karten
kommen in Phase 7 (OP-90). Schüler-Apps von vor Format 2 haben eine Zeit für die ganze Antwort; dort bringt die neuere wie auf `main` alle Teile mit.

**Einstufung:** nach Leitplanke B und Ausstiegsregel Y (Leitlinien §4.4). **Freigabeblocker** ist, was bei normaler Nutzung passieren kann, auch mit Geräten
nacheinander. Was erst nach einer zentralen Absicherung passiert oder gleichzeitig offene Fenster braucht, ist „Später“. **Immer Blocker:** Privates beim
Schüler (S4), verlorene gespeicherte Notizen (S1), Testdaten in echten Daten oder umgekehrt, Gerätedaten durch leere ersetzt. Im Zweifel Blocker. Bitte schreibe
die Regel dazu. Merge nach `main` ist keine Freigabe (§5.3).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am wertvollsten sind Befunde dort, wo ich nichts vermutet habe):
- **Zusammenführen (neu):** `Booklet::mergeAnswers` entscheidet in beiden Apps, je Teil gilt das neueste Wort. Jedes Gerät schickt nur, was es selbst gesagt hat; bei der Lehrkraft bleibt
  jedes Wort als eigener Datensatz (`task_feedback.times`, nur Schema 9). Geht dabei etwas verloren, kommt Zurückgenommenes wieder, oder meldet Qupil bei jedem Nachsehen „neue Antworten“?
- **App wird dazwischen aktualisiert**, alte neben neuer App, Uhren vor oder nach, Datei einmal nicht lesbar, zwei Geräte der Lehrkraft mit verschiedenen Dateien.
- **S4:** `Practice::studentState` prüft jetzt Schüler, Karte und Aufgabe. Fällt etwas Berechtigtes weg (verbundene Karten, Lektionswechsel)? Kommt anderswo Privates oder ein Titel hinein, auch über `bookletFrame`?
- **`Practice::stateIsKnown`:** Gilt ein gültiger alter Abschluss irgendwo als unlesbar, sodass der Schüler nichts Neues bekommt?
- **Echte Daten:** `BookletService::publish`, `applyFeedback`, `BookletInbox` und das Heft im Format 1 – irgendwo anders als auf `main`?
- **Schüler-App mit Tastatur und Vorlesefunktion:** `TapArea.qml` ersetzt alle `MouseArea` zum Antippen. Leidet das Tippen mit dem Finger oder das Rollen?
- **Übetage:** Zeitzonen, mehrere Unterrichte (Entscheidung B: je Unterricht seit dessen letzter Stunde), Schalter aus und wieder an.
- **Reihenfolge der Dateien in der App:** heft2, heft, dann der alte öffentliche WebDAV; Fehleranzeige und ein altes Heft auf dem Gerät.
- **`key.json` und „neu beginnen“** laufen auf echten Daten (OP-85, OP-86): Kann ein gesunder Ordner beiseitegelegt werden?
- **`AppDialog`** rollt jetzt (OP-89): Wird ein anderes Fenster schlechter?

Bitte achte besonders auf:
- **Fachliche Richtigkeit** gegen `.qupil-wissen/projekt-entscheidungen.md` (vor allem 17.12. und 24.12.2026), das Gesamtkonzept (D-01 bis D-36, I-01 bis I-29) und die Roadmap der Phase 4.
- **Datenwege:** halbe Zustände, Abbruch mittendrin, fremde Daten, mehrere Einträge, jeder Zustand der Daten.
- **Sicherheitsgrenzen S1–S5** und die **Grenze echte Daten / Testmodus**.
- **Oberfläche:** Handy und Tablet, mit und ohne Bildschirmtastatur, Barrierefreiheit, alle vier Sprachen (Lehrer-App „Sie“, Schüler-App „du“).
- **Tests:** beweisen sie, was sie behaupten? Fehlen Gegenproben?
- **Abgleich mit den Leitlinien** und **Offene Punkte** im Bericht: stimmt beides?

**Stand der Prüfungen auf `e65b0c91`:** `check-all.sh` mit 29 UI-Fällen je Handy und breit grün, Tests der Schüler-App 59 grün, Sabotage 79 von 79 (Phase 4) und 306 von 306 (Phase 3). CI: jede
Prüfung mindestens einmal grün, auch macOS, iOS und der iPhone-Simulator der Schüler-App; je ein zweiter Lauf von macOS und iOS wurde mangels freiem Mac abgebrochen. OP-81 ist erst
mit zwei grünen Testläufen auf `main` erledigt; darum stehen die Punkte der Phase in `qupil2-offene-punkte.md` noch auf „offen“ (Bericht, „Offene Punkte“).

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter Ablauf (mit Angabe, ob gleichzeitig offene
Fenster nötig sind), kleinste Korrektur, gezielter Test; Antworten auf die Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht
gelesen hast und ob du Tests oder CI selbst geprüft hast.
