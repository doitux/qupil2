# Prüfauftrag PR #32, Runde 4 (Prüfstelle 2)

**Stand: BEREIT – Code-Commit `cd9b3976` (danach nur Bericht, Offene Punkte, Sabotage-Ausgabe und diese Datei).** Bitte genau diesen Stand prüfen
(oder den neuesten Stand des Branches, falls diese Datei dann einen neueren Commit nennt).

**Prüfauftrag: PR #32 (Qupil 2, Phase 4: Schüler-App „Das läuft“, Rückmeldung je Runde, Übetage), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `feature/phase-4-schueler-app`, PR #32, Basis `main` (dort sind PR #30 und PR #31 gemergt).

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff `main...feature/phase-4-schueler-app`
(75 Dateien, rund +7950/−460 Zeilen, ohne `i18n/`; erzeugte Übersetzungsdateien in `i18n/` kannst du überspringen). Dazu gehören C++ der Lehrer-App
(`src/app/DataServiceBooklet.cpp`, `DataServiceTasks.cpp`, `DataServicePractice.cpp`, `Practice*`, `BookletService*`, `SyncController.cpp`, `src/core/Schema*`,
`src/core/FolderSync*`, `UiTest.cpp`), der gemeinsame Teil (`src/shared/Booklet*`, neu `AnswerMerge.h` und `OldAppName.h`), die Schüler-App (`student/src`, `student/qml`, `student/i18n/strings.py`), QML der
Lehrer-App (`qml/AppDialog.qml`, `qml/components/PracticeTasksCard.qml`, `qml/editors/BookletSheet.qml`, `qml/pages/StudentDetail.qml`, `qml/idea/*`), alle Tests, die
Werkzeuge (`.github/scripts/testflight-collect.py`, `tools/dev/sabotage.py`, `check-rules.py`, `sabotage-phase-4.json`), `docs/student-app.md`, `docs/tasks-model.md` und `.qupil-wissen`.

Der Prüfbericht (Entwurf, inhaltlich vollständig) `.qupil-wissen/pruefberichte/2026-12-24-phase-4-schueler-app.md` beschreibt, was sich ändert (§1), wie es gebaut ist (§2), die Vorprüfung, **alle Befunde der Runden 1 bis 3 mit Reparatur
und Nachweis (Abschnitte „Review-Runde 1“ bis „Review-Runde 3“)**, die Läufe (§5) und Fragen (§6).

**Bitte gegen den Code prüfen und nicht als Befund melden, wenn es so ist:** Im Testmodus schreibt Qupil mit Absicht nichts in die Nextcloud. Echte Daten
bleiben bis Phase 6 auf Schema 8 und bekommen nur Format 1. Testdaten einer früheren Version müssen einmal zurückgesetzt werden. Gruppen und verbundene Karten
kommen in Phase 7 (OP-90). Die Punkte OP-91 bis OP-94 sind bekannt und gehören zu Phase 6. Schüler-Apps von vor Format 2 haben eine Zeit für die ganze Antwort; dort bringt die neuere wie auf `main` alle Teile mit. Das
bisherige Heft (Format 1, echte Daten) trägt nur eine Zeit je Antwort; die Grenzen daraus stehen in `docs/student-app.md`.

**Einstufung:** nach Leitplanke B und Ausstiegsregel Y (Leitlinien §4.4). **Freigabeblocker** ist, was bei normaler Nutzung passieren kann, auch mit Geräten
nacheinander. Was erst nach einer zentralen Absicherung passiert oder gleichzeitig offene Fenster braucht, ist „Später“. **Immer Blocker:** Privates beim
Schüler (S4), verlorene gespeicherte Notizen (S1), Testdaten in echten Daten oder umgekehrt, Gerätedaten durch leere ersetzt. Im Zweifel Blocker. Bitte schreibe
die Regel dazu. Merge nach `main` ist keine Freigabe (§5.3).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am wertvollsten sind Befunde dort, wo ich nichts vermutet habe):
- **Aufräumen der Dateien (in Runde 3 umgebaut):** Im bisherigen Heft bleibt eine ältere Datei, solange nur sie das neueste Wort zu einem Teil sagt (`Booklet::collect`). Antworten zu noch
  unbekannten Aufgaben, Stunden und Korrekturen warten (`waiting`, `mayStillCome`, OP-93). Kann trotzdem etwas gehen, das nirgends sonst steht? Können sich Dateien im Alltag anhäufen?
- **Zusammenführen mit `seen`** (`AnswerMerge.h`): Die Zeit eines Worts, das gerade nicht zählt, geht mit. Kann sie eine spätere Antwort verfälschen oder verschwinden lassen?
- **Neu gekoppelt, bevor der Abschied hinausging** (`StudentApp::addLink`, `removeTeacher`, `upload`): Ungesendetes wird übernommen, `since` kennzeichnet den Eintrag. Bleibt etwas hängen oder geht doppelt hinaus?
- **Bisheriges Heft auf echten Daten:** jede Mischung aus alter und neuer Schüler-App, altem und neuem Lehrer-Qupil, zwei Geräten der Lehrkraft und einer fehlenden Datei: irgendwo schlechter als auf `main`?
- **Wechsel zwischen beiden Heften** in beide Richtungen, App dazwischen aktualisiert, Uhren vor oder nach (`lastFileOfAnOlderApp`).
- **S4:** `Practice::studentState` prüft Schüler, Karte, Aufgabe, „geplant“, Entwurf und jetzt auch, ob ein Abschluss die Aufgabe nach seinem internen Stand gegeben hat (`ever`, `allHere`). Fällt etwas Berechtigtes weg (verbundene Karten, Lektionswechsel)? Kommt anderswo Privates oder ein Titel hinein, auch über `bookletFrame`?
- **`Practice::stateIsKnown`** prüft jetzt jede Aufgabe und jeden Punkt: Gilt ein gültiger alter Abschluss irgendwo als unlesbar, sodass der Schüler nichts Neues bekommt?
- **Schüler-App mit Tastatur und Vorlesefunktion:** `TapArea.qml` ersetzt alle `MouseArea` zum Antippen. Leidet das Tippen mit dem Finger oder das Rollen?
- **Übetage:** Zeitzonen, mehrere Unterrichte mit jedem Abstand (Entscheidung B: je Unterricht seit dessen letzter Stunde; in Runde 3 geändert: jeder hat sein Fenster, das früheste zählt), die Kopplung entscheidet
  statt des Schalters der Karte, Schalter aus und wieder an.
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

**Stand der Prüfungen:** `check-all.sh` mit 29 UI-Fällen je Handy und breit grün (`a6ecf46e`, danach nur Tests), Tests der Schüler-App 71 grün, Sabotage 136 von 136 (Phase 4, in zwei Läufen, Bericht §5) und
306 von 306 (Phase 3). CI auf `21c3e45e`: alle Plattformen beider Apps grün, auch macOS und iOS; ein doppelter macOS-Lauf fiel mangels freiem Mac aus.
OP-81 ist erst
mit zwei grünen Testläufen auf `main` erledigt; darum stehen die Punkte der Phase in `qupil2-offene-punkte.md` noch auf „offen“ (Bericht, „Offene Punkte“).

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter Ablauf (mit Angabe, ob gleichzeitig offene
Fenster nötig sind), kleinste Korrektur, gezielter Test; Antworten auf die Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht
gelesen hast und ob du Tests oder CI selbst geprüft hast.
