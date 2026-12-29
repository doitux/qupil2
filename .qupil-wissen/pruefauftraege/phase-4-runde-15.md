# Prüfauftrag PR #32, Runde 15 (Prüfstelle 2)

**Stand: BEREIT – Code-Commit `9da48263` (danach nur Bericht, Sabotage-Ausgabe und ein angepasster Sabotagefall, offene Punkte, Entscheidungen, Arbeitsplan und diese Datei).** Bitte genau diesen Stand prüfen
(oder den neuesten Stand des Branches, falls diese Datei dann einen neueren Commit nennt).

**Prüfauftrag: PR #32 (Qupil 2, Phase 4: Schüler-App „Das läuft“, Rückmeldung je Runde, Übetage), vollständiges Review**

Repository `github.com/doitux/qupil2`, Branch `feature/phase-4-schueler-app`, PR #32, Basis `main` (dort sind PR #30 und PR #31 gemergt).

**Dein Auftrag ist der gesamte neue und geänderte Code, in der Tiefe:** der vollständige Diff `main...feature/phase-4-schueler-app`
(99 Dateien, rund +15500/−810 Zeilen, ohne `i18n/`; erzeugte Übersetzungsdateien in `i18n/` kannst du überspringen). Dazu gehören C++ der Lehrer-App
(`src/app/DataServiceBooklet.cpp`, `DataServiceTasks.cpp`, `DataServicePractice.cpp`, `Practice*`, `BookletService*`, `SyncController.cpp`, `src/core/Schema*`,
`src/core/FolderSync*`, `DocumentService.cpp`, `src/core/Store.cpp`, `src/core/Database.cpp`, `UiTest.cpp`), der gemeinsame Teil (`src/shared/Booklet*`, neu `AnswerMerge.h` und `OldAppName.h`), die Schüler-App (`student/src`, `student/qml`, `student/i18n/strings.py`), QML der
Lehrer-App (`qml/AppDialog.qml`, `qml/components/PracticeTasksCard.qml`, `qml/editors/BookletSheet.qml`, `qml/pages/StudentDetail.qml`, `qml/pages/EventDetail.qml`, `qml/idea/*`), alle Tests, die
Werkzeuge (`.github/scripts/testflight-collect.py`, `.github/workflows/ui-test.yml`, `tools/dev/sabotage.py`, `check-rules.py`, `sabotage-phase-4.json`), `docs/student-app.md`, `docs/tasks-model.md`, `docs/sync.md` und `.qupil-wissen`.

Der Prüfbericht (Entwurf, inhaltlich vollständig) `.qupil-wissen/pruefberichte/2026-12-24-phase-4-schueler-app.md` beschreibt, was sich ändert (§1), wie es gebaut ist (§2), die Vorprüfung, **alle Befunde der Runden 1 bis 14 mit Reparatur
und Nachweis (Abschnitte „Review-Runde 1“ bis „Review-Runde 14“)**, die Läufe (§5) und Fragen (§6).

**Bitte gegen den Code prüfen und nicht als Befund melden, wenn es so ist:** Im Testmodus schreibt Qupil mit Absicht nichts in die Nextcloud. Echte Daten
bleiben bis Phase 6 auf Schema 8 und bekommen nur Format 1. Testdaten einer früheren Version müssen einmal zurückgesetzt werden. Gruppen und verbundene Karten
kommen in Phase 7 (OP-90). Die Punkte OP-91 bis OP-102, OP-104 bis OP-107, OP-109 und OP-111 sind bekannt und gehören zu Phase 6; OP-103, OP-108, OP-110, OP-112 und OP-113 gibt es auf `main` genauso. OP-103, OP-108, OP-110 und OP-113 bekommen nach Entscheidung des Nutzers einen eigenen PR direkt nach dem Merge, OP-112 ist dafür vorgeschlagen. Schüler-Apps von vor Format 2 haben eine Zeit für die ganze Antwort; dort bringt die neuere wie auf `main` alle Teile mit. Das
bisherige Heft (Format 1, echte Daten) trägt nur eine Zeit je Antwort; die Grenzen daraus, auch neben einem noch nicht aktualisierten Qupil der Lehrkraft, stehen in `docs/student-app.md`.

**Einstufung:** nach Leitplanke B und Ausstiegsregel Y (Leitlinien §4.4). **Freigabeblocker** ist, was bei normaler Nutzung passieren kann, auch mit Geräten
nacheinander. Was erst nach einer zentralen Absicherung passiert oder gleichzeitig offene Fenster braucht, ist „Später“. **Immer Blocker:** Privates beim
Schüler (S4), verlorene gespeicherte Notizen (S1), Testdaten in echten Daten oder umgekehrt, Gerätedaten durch leere ersetzt. Im Zweifel Blocker. Bitte schreibe
die Regel dazu. Merge nach `main` ist keine Freigabe (§5.3).

Stellen, an denen ich selbst etwas vermute (zusätzliche Hinweise, **sie begrenzen den Umfang nicht**; am wertvollsten sind Befunde dort, wo ich nichts vermutet habe):
- **Lesen und Schreiben in einem Schritt (Runden 13 und 14, Kern, echte Daten):** Der Abgleich hat eine eigene Verbindung. Rund 75 Funktionen beginnen jetzt ihre `Store::Transaction` vor dem ersten Lesen; `check_one_step` in
  `tools/dev/check-rules.py` erzwingt das für `DataService`, `DocumentService` und `Practice`. Hat der Umbau irgendwo das Verhalten geändert: Erfolg gemeldet, aber zurückgerollt; etwas Halbes festgeschrieben; eine Sperre, wo nur gelesen wird? Wo
  geschieht dasselbe in anderen Klassen oder über mehrere Aufrufe aus QML (bekannt: OP-103, OP-108, OP-110)? Stimmt die Regel für frühe Rückgaben im Destruktor von `Store::Transaction`?
- **Archiv der Veranstaltungen (Runde 14, echte Daten):** Ein Eintrag mit anderem Inhalt bleibt jetzt stehen. Kann noch ein Programm verloren gehen, oder entstehen unnötige Einträge?
- **Fragen und Übetage zusammengeführt (Runden 11 und 12, Kern des Abgleichs, echte Daten):** `Schema::joined` gilt in `Store::merge`, `Store::update` und beim Verdichten des Protokolls (`Database::compactChangeLog`). Gibt es
  noch eine Stelle, an der der neueste Wert als vollständig gilt? Kommt irgendwo etwas zurück, das weg sein soll? Haben alle Geräte in jeder Reihenfolge dasselbe, auch neben einem älteren Qupil und nach `catchUp`? Bekannt: was
  vor diesem Stand verschieden war oder verdichtet wurde (OP-102), `task.feedback` (OP-105).
- **Neuanfang ist, was beim Koppeln bekannt war (Runden 9 bis 11):** `DataService::startCoupling` notiert, was bekannt war; was früher ist, sagen jetzt alle Kopplungen, die zusammengehören, auch beendete (`couplingsTogether`,
  `knownTo`, `knownToBoth`). `theEndOfOneOfSeveralChangesNothing` prüft die Regel auf zufälligen Abläufen. Stimmt die Regel selbst, und was kann dieser Test nicht sehen? Erbt ein echter Neuanfang zu viel? Die Grenzen
  (Kopplungen früherer Versionen nach Uhren, dritte Kopplung, zweimal ausgeschaltet) stehen in `docs/student-app.md` und sind bekannt.
- **Ort statt Sache, „nicht da“ statt „keine“ (Runde 10):** Das war die Ursache. Wo gilt noch der Datensatz, in dem etwas steht, als das, was es ist, oder etwas noch nicht Angekommenes als nicht vorhanden? Das Heft
  mitten im Abgleich (OP-97) und neu angelegte Karten (OP-98) sind bekannt.
- **Zeiten zweier Geräte (Runde 9):** Das war die Ursache. Wo wird sonst noch aus Zeiten eine Reihenfolge geschlossen, die niemand verglichen hat?
- **Halb Angekommenes (Runde 9):** Antworten und Hefte warten, wenn eine Aufgabe noch nicht sagt, wem sie gehört. Bleibt dadurch etwas auf Dauer liegen?
- **Mehrere Anfragen zugleich (Runde 9):** `StudentApp::load`, `asked` und `shown`.
- **Einzige Datei (Runde 8):** `Booklet::collect` hält jetzt auch Fragen und Übetage fest, höchstens 120 Tage. Häufen sich Dateien, oder bringt eine alte etwas zurück, das weg sein soll?
- **Zwei Adressen (Runde 8):** Abschied und wartende Antworten der Schüler-App bei alter, neuer und gewechselter Nextcloud (`StudentApp::upload`, `fetch`). Geht etwas verloren, oder sendet die App endlos?
- **Schritte, die einzeln stimmen:** Das war die Ursache in Runde 8. Wo nimmt ein Schritt noch an, dass der vorige auf jedem Gerät schon angekommen ist?
- **Runde der Stunde (Runde 7):** `Practice::correct` fragt eine nachgetragene Aufgabe nur ab, wenn die Stunde selbst eine Runde begonnen hat. Wird irgendwo eine Aufgabe zu Unrecht nicht abgefragt, oder gilt anderswo
  noch die letzte Runde als die der letzten Stunde?
- **„Die neueste Zeile ist die richtige“:** Das war die Ursache in Runde 7. Wo wird sonst noch die neueste, erste oder einzige Zeile genommen, obwohl es zwei geben kann?
- **Aufgaben, nach denen keine Runde fragt (Runde 6):** im bisherigen Heft nur zum Lesen. Kommt eine Antwort darauf irgendwo falsch an, oder steht dort etwas, das nicht hineingehört?
- **Abschluss vor seiner Aufgabe** (`Practice::stateIsKnown`): Bleibt ein Heft auf Dauer stehen, weil ein Datensatz nie kommt?
- **Alter jedes Antwortteils auf dem ganzen Kreis (Runden 4 und 5, echte Daten):** Qupil speichert es in `task.feedback` (`partTimes`), schickt es neben den Antworten zurück (`feedbackTimes`), die App
  wiederholt nicht Angetipptes damit (`echoTimes`, `updateFeedback`). Entsteht irgendwo noch eine zu junge Zeit? Geht ein ungesendetes Wort verloren?
- **Runde nach einer Runde** (`BookletService`, `m_again`): Schreibt Qupil nach neuen Antworten endlos oder zu oft?
- **Aufräumen der Dateien** (`Booklet::collect`): Die einzige Datei mit dem neuesten Wort und beschädigte ältere Dateien bleiben höchstens 120 Tage. Kann etwas gehen, das nicht gespeichert ist?
- **Abgelehnter Upload (403)** (`StudentApp::upload`): späterer Dateiname, dreimal sofort, dann mit dem nächsten Aktualisieren. Endlosschleife, hängender Eintrag, mehrere Lehrkräfte?
- **„Gegeben“ aus dem internen Stand** (`Practice::givenTasks`, genutzt von `studentState` und `stateIsKnown`): Verliert der Schüler irgendwo eine zu Recht gegebene Aufgabe, oder bleibt sein Heft
  stehen, obwohl alle Abschlüsse in Ordnung sind?
- **Bisheriges Heft auf echten Daten:** jede Mischung aus alter und neuer Schüler-App, altem und neuem Lehrer-Qupil, zwei Geräten der Lehrkraft und einer fehlenden Datei: irgendwo schlechter als auf `main`?
- **Wechsel zwischen beiden Heften** in beide Richtungen, App dazwischen aktualisiert, Uhren vor oder nach (`lastFileOfAnOlderApp`).
- **S4:** `Practice::studentState` prüft Schüler, Karte, Aufgabe, „geplant“, Entwurf und ob ein Abschluss die Aufgabe gegeben hat. Fällt etwas Berechtigtes weg (verbundene Karten, Lektionswechsel)? Kommt anderswo Privates oder ein Titel hinein, auch über `bookletFrame`?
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

**Stand der Prüfungen:** `check-all.sh` mit 29 UI-Fällen je Handy und breit grün, Sabotage 278 von 278 (Phase 4) und 306 von 306 (Phase 3; eine Probe danach an den Code angepasst und einzeln wiederholt, siehe Bericht §5), alles auf dem Code von `9da48263`; Tests der Schüler-App 98 grün auf `3e25ed1e` (ihr Code ist seitdem unverändert).
CI der Lehrer-App auf `9da48263` grün für Linux, Windows, macOS und Android; iOS bekam dort keinen freien Mac und war zuletzt auf `5fd7b0e1` grün (Pflicht vor dem Merge). Schüler-App auf `a224df5e` grün (Linux, Android-Emulator, iOS-Archiv, iPhone-Simulator). OP-81 ist nachgewiesen (Bericht, „Offene Punkte“); die Punkte der Phase stehen in
`qupil2-offene-punkte.md` bis zu einer Runde ohne Blocker auf „offen“.

**Antwortformat:** je Befund Einstufung (Freigabeblocker / Später / Bewusst akzeptiert), Datei und Zeile, konkreter Ablauf (mit Angabe, ob gleichzeitig offene
Fenster nötig sind), kleinste Korrektur, gezielter Test; Antworten auf die Fragen des Berichts; **am Ende**, welche Dateien du vollständig, teilweise oder nicht
gelesen hast und ob du Tests oder CI selbst geprüft hast.
