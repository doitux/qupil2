# Prüfbericht Phase 4: Schüler-App „Das läuft“, Rückmeldung je Runde, Übetage (Prüfstelle 2)

**Entwurf vom 24.12.2026.** Inhaltlich vollständig. Er kommt als `2026-12-24-phase-4-schueler-app.md` zu den Prüfberichten, sobald die zwei Testläufe auf `main` für OP-81 grün
sind; bis dahin stehen die erledigten Punkte in der Liste der offenen Punkte noch auf „offen“.

Datum: 24.12.2026. Branch `feature/phase-4-schueler-app`, Basis `main` mit PR #30 und PR #31 (`76bb3820`). Auftrag: Roadmap Phase 4,
Entscheidungen des Nutzers vom 24.12.2026 (Bilder vorab). Ergebnis: Die neue Schüler-Datei, die Schüler-App dazu und der Rückweg sind gebaut. Auf echten
Daten (Schema 8) schreibt Qupil weiter nur das bisherige Heft.

## 1. Was sich ändert

**Schüler (neue App, neues Heft):**
- Eine Liste „Das läuft · n“; bei mehreren Unterrichten je ein Abschnitt („Einzelunterricht · Di“, „Ensemble · Do“). Darunter zugeklappt
  „Pausiert · n“ und „Geschafft · n“, ohne Fragen.
- Offene Punkte stehen sofort da, erledigte eingeklappt mit Anzahl. „Geübt“ in vier Wörtern (neu „gar nicht“), „Klappt“ in drei. Nach
  jeder Stunde fragt die App neu.
- Übetage: Der Schüler tippt an, an welchen Tagen er seit der letzten Stunde geübt hat.

**Schüler (neue App, bisheriges Heft; das ist bis Phase 6 jeder echte Schüler):** Hinweise stehen sofort da, Wörter in eigenen Zeilen von wenig nach viel.
Weiter drei Stufen, keine Übetage, Überschrift „Aufgaben vom …“.

**Lehrkraft (nur Aufgabenmodell):** „An 2 Tagen geübt“ mit Wochentagen auf der Aufgabenkarte, Schalter „Übetage zeigen“ auf der Kopplungsseite. Die Balken
gehören zur laufenden Runde und sind nach einer Stunde wieder leer.

**Alle, auch echte Daten:** OP-85, OP-86, OP-87 (nur Testmodus) und OP-89.

## 2. Wie es gebaut ist

- **Eine Quelle:** `Practice::studentState` (veröffentlichter Stand ohne das, was jetzt privat oder gelöscht ist) → `DataService::practiceBooklet` (Format 2)
  → `practiceBookletForOldApps` (Format 1, aus Format 2 gemacht). Es gibt keinen zweiten Weg vom Modell in eine Schüler-Datei.
- **Zwei Dateien:** `heft2.qupil` und `heft.qupil` (`DataService::bookletContents`, `BookletService::publish`). Die neue App sucht `heft2`, dann `heft`, dann beide am
  alten öffentlichen WebDAV; nur „nicht da“ führt weiter.
- **Runde:** Jede Antwort nennt Aufgabe und Runde. Jeder Teil („Geübt“, „Klappt“, Haken) hat seine eigene Zeit. `Practice::recordFeedback` lehnt Fremdes und Falsches ab und hebt auf, was jedes Gerät gesagt hat; was gilt, entscheidet in beiden Apps dieselbe Funktion `Booklet::mergeAnswers` (`src/shared/AnswerMerge.h`).
  Alte Apps bekommen je Runde einen neuen Aufgabennamen (`<Aufgabe>~<Runde, 22 Zeichen>`, `src/shared/OldAppName.h`), daran findet ihre Antwort die Runde.
- **Kaputte Kette oder nicht lesbarer Abschluss (OP-10):** `bookletReady` ist falsch, nichts wird geschrieben; Antworten werden trotzdem geholt.
- **Schema 9 (nur Testmodus):** `coupling.allow_days`, `coupling.practice_days` und `task_feedback.times`. Testdaten einer früheren Version lassen sich nicht mehr öffnen;
  die App sagt es, „Testdaten zurücksetzen“ hilft. Echte Daten bleiben auf Schema 8.
- **Übetage:** bei der Lehrkraft je Unterricht ab dem Tag nach dessen letzter gehaltener Stunde (Variante B, `Practice::lastLesson`), auch wenn sie nichts Neues zum Üben gab, je Tag gilt das neuere Wort, 120 Tage aufgehoben.

Format und Regeln: `docs/student-app.md`, `docs/tasks-model.md`.

## 3. Test zuerst

Rot vor Grün, je eigener Commit: `f3fc9ad4`/`f70132e4` (Schüler-Datei), `d3cfbfb9`/`20e5f02f` (Rückweg), `84fb8695`/`4e4e55fb` (Schüler-App),
`b4da0efa`/`39ed6a33` (Balken der Runde), `8bb3f674` und `80d03d47`/`a4638466` (OP-85 bis OP-87, OP-89), `57e71f2a`/`9dbdfbb2` (Vorprüfung), `11df20ae`/`d6f6106e` (Übetage je Unterricht).
Zwei rote Tests hatten selbst einen Fehler (falscher Feldname, ein Eingriff, den der Speicher ablehnt); beides steht im jeweiligen grünen Commit.
Neu: `tests/tst_studentbook.cpp`, der Dienst gegen eine Nextcloud im Test (`theStudentsFolderWithTheTaskModel` in `tst_controllers`),
UI-Fälle `practice-student-days` und `reminders-many`, `uiSectionsPerLesson` in der Schüler-App.

## 4. Fünf Fälle vor dem Review

- **Leer/fehlt:** nicht gekoppelt, noch keine Stunde, Abschluss ohne Aufgaben, Aufgabe ohne Punkte, nur eine der beiden Dateien.
- **Abbruch mittendrin:** eine Datei geschrieben, die andere nicht: beide werden beim nächsten Mal neu geschrieben. Antwort ohne Netz: sie geht mit ihrer Runde später mit.
- **Fremdes:** Aufgabe eines anderen Schülers, unbekannte Runde, Werte außerhalb der Stufen, kein Datum, Datei mit fremdem Schlüssel.
- **Mehrere:** zwei Unterrichte, zwei Geräte des Schülers, alte und neue App nebeneinander, zwei Runden in einer Datei.
- **Jeder Zustand:** laufend, pausiert, geschafft, privat geworden, gelöscht; beendeter Unterricht; Übetage aus und wieder an.

## Vorprüfung durch einen frischen Agenten

Stand `0eb87a02`, nur gelesen. 2 Blocker, 1 fehlender Nachweis und 6 Befunde für später, alle am Code bestätigt. Bis auf einen (OP-90) repariert, mit Test:

| Befund | Einstufung | Erledigt | Nachweis |
|---|---|---|---|
| Nach Stunden ohne Aufgaben gekoppelt: gar kein Heft, die App meldet „beendet“ | Blocker | `Practice::stateIsKnown` | `coupledAfterLessonsWithoutTasks` |
| „Neu beginnen“ nannte einen gesunden Ordner beschädigt; ein vorhandener Test war rot | Blocker | eigener Text | `startingOverSaysWhereTheOldFolderIs`, `aFolderThatAppearsWhileSettingUp` |
| Sabotageliste ohne erwarteten Vergleich | Pflicht | je Fall eingetragen | `tools/dev/sabotage-phase-4.json` |
| Uhr am Handy zurückgestellt: Antworten galten als überholt (wie auf `main`) | Später | Name später als der letzte | `aClockPutBackLosesNoAnswer` |
| Alte App nahm „gar nicht“ zurück | Später | bleibt stehen | `anOldAppBesideTheNewOne` |
| Fenster zu Stundenbeginn ohne die neuen Antworten | Später | liest das Heft | `theSummaryBeforeTheLesson` |
| Rückfrage-Fenster öffnete gerollt; Zeitzone ungeprüft | Später | oben; Test | `practiceDays` |
| Verbundene Karten und schon gegebene Antworten | Später | Phase 7 | OP-90 |

## Review-Runde 1

ChatGPT und DeepSeek auf `95af9ca7` (Code `d6f6106e`): 4 und 2 Blocker (einer davon gleich), dazu 5 und 2 Punkte für später. Jeder am Code bestätigt, alle repariert. Rote Tests in
`c28c6c85` und zwei kleinen Commits danach, Reparatur `e274f35c`, Gegenproben „P4 R1 …“ in `tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Antwort von vor dem Update der App war weg (ChatGPT B1) | Blocker | Die neue App findet sie unter dem alten Namen; je Teil gilt das neueste Wort | `anAnswerFromBeforeTheUpdate` |
| Übetage ab der Runde statt ab der letzten Stunde (B2, DeepSeek 1) | Blocker | `Practice::lastLesson`, im Heft `last` | `aLessonWithoutANewRound`, `practiceDaysSinceTheLesson` |
| Zentraler Filter prüfte nicht, wem Aufgabe und Punkt gehören (B3, S4) | Blocker | Schüler, Karte und Aufgabe müssen passen | `onlyWhatBelongsToTheStudent` |
| Nicht lesbarer Abschluss galt als leerer Stand (B4, S5) | Blocker | `Practice::stateIsKnown` liest den Inhalt | `anUnreadableClosingLeavesTheFiles` |
| Alte App nahm weg, was sie nicht mitschickt (DeepSeek 2) | Blocker | Fehlende Teile sagen nichts (`src/shared/AnswerMerge.h`) | `whatADeviceDidNotSayStays`, `inboxKeepsWhatWasNotSaid` |
| Zu kurze Teile in `key.json` (W1, OP-85) | Später | Mindestlängen | `aFolderWithoutItsKeyFile` |
| Verkürzte Runde im alten Namen (W2) | Später | Ganze Runde in 22 Zeichen | `aNameForEveryRound` |
| Unmögliche Werte wurden „nichts gewählt“ (W3) | Später | Sie sind keine Antwort | `inboxAnswersAndDays`, `whatADeviceDidNotSayStays` |
| Tastatur und Vorlesefunktion in der Schüler-App (W4) | Später | `student/qml/components/TapArea.qml` für alles zum Antippen | `uiByKeyboard` |
| Gleicher Zeitpunkt, verschieden entschieden (W5) | Später | Dieselbe Funktion in beiden Apps | `theTeachersWordAtTheSameInstant`, `whatADeviceDidNotSayStays` |
| „offen seit“ zeigte die Runde (DeepSeek 3) | Später | Erste Stunde mit der Aufgabe | `openSinceTheFirstLesson` |
| Übetage über 120 Tage blieben ohne neue Tage liegen (DeepSeek 4) | Später | Beim Lesen weggelassen | `daysOfLongAgoAreGone` |
| Uhr zurückgestellt, bisheriges Heft (ChatGPT, Frage 4) | Hinweis | Zeit einer Antwort geht nie zurück | `aClockPutBackInTheOldBook` |

**Gleiche Ursache:** Runde und letzte Stunde waren eins, und über „was gilt“ entschieden vier Stellen. Beides hat jetzt je eine Stelle, für beide Apps. **Gegenprobe des Gegners:** alte neben neuer App,
Geräte nacheinander in beiden Reihenfolgen, dieselbe Datei bei jedem Nachsehen, bewusst zurückgenommen, gleicher Zeitpunkt.

**Dazu:** `.github/scripts/testflight-collect.py` startet einen Testlauf auf `main` am nächsten Abend neu, wenn er nur mangels freiem Mac fehlte (vorher galt er als gelaufen; Anlass OP-81).

**Gegenprüfung durch einen frischen Agenten nach der Reparatur** (nur gelesen): 1 Blocker und 4 Punkte für später, alle repariert (rot `073cc844`, grün `24ee692e`):

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Ein Tipp auf „Geübt“ schickte das alte „Klappt“ als neu mit und verdrängte das neuere vom anderen Gerät (auf `main` ebenso) | Blocker | Zeit je Teil; ein Gerät schickt nur, was es selbst gesagt hat | `eachPartOfAnAnswerHasItsTime`, `aWordIsSaidOnce` |
| Zurückgenommenes kam wieder, wenn eine Datei einmal nicht lesbar war | Später | „Zurückgenommen“ ist ein Wort mit Zeit und bleibt gespeichert | `eachPartOfAnAnswerHasItsTime` |
| Fokus ging beim zweiten Aufbau der Liste verloren oder sprang aus dem Fragefeld | Später | Fokus wird gemerkt, ein Eingabefeld behält ihn | `uiByKeyboard` |
| Kopfleiste, Lehrkräfte, Einstellungen und Knöpfe ohne Tastatur; Auswahl ohne Ansage | Später | `student/qml/components/TapArea.qml` überall | `uiByKeyboard` |
| Eine Gegenprobe griff nur manchmal | Später | entfällt mit der neuen Funktion, neue Fälle dafür | `tools/dev/sabotage-phase-4.json` |

**Zweiter Blick auf diese Reparatur:** 1 UI-Fall wäre rot gewesen (erfundene Antwort ohne Zeiten, die Spalte `at` gilt dann) und 4 Punkte für später, alle repariert: aktualisierte App neben „gar nicht“
(`theOldAppDidNotKnowNotAtAll`), Seite sprang beim Neuaufbau der Liste (`uiByKeyboard`), falsche Typen und unmögliche Zeiten (`inboxAnswersAndDays`), ein Satz in der Doku. Der Agent hat das
Zusammenführen mit 20.000 zufälligen Folgen in einem eigenen Modell nachgespielt: kein Auseinanderlaufen, keine wiederholte Meldung.

## 5. Läufe

Stand der Runde 2: Code-Commit `e65b0c91`. (Runde 1: `d6f6106e`, Phase 4 48 von 48, Phase 3 306 Fälle.)

- **Lokal:** `tools/dev/check-all.sh` grün: Regeln mit 97 Gegentests, 16 Testprogramme, 29 UI-Fälle je Handy (390 × 844) und breit (1280 × 800). Schüler-App
  (`tools/dev/student-test.sh`): `tst_booklet` 14, `tst_teacherside` 12, `tst_studentapp` 33, alle grün; Bild des Beispiels angesehen.
- **Sabotage Phase 4:** 79 von 79 erkannt (`.qupil-wissen/pruefberichte/2026-12-24-phase-4-sabotage.txt`).
- **Sabotage Phase 3:** 306 von 306 erkannt (`.qupil-wissen/pruefberichte/2026-12-24-phase-3-sabotage-phase-4.txt`).
- **CI:** auf `e65b0c91` alle Prüfungen mindestens einmal grün, auch macOS, iOS, der iOS-Upload-Bau, der iPhone-Simulator und der Android-Emulator der Schüler-App. Je ein zweiter Lauf von macOS und iOS wurde
  abgebrochen, weil GitHub keinen Mac frei hatte. Vor dem Merge müssen auf dem letzten Commit beide Läufe grün sein.

**Nicht geprüft:** echte Geräte, die echte Nextcloud der Musikschule, das Zusammenspiel beider Apps von Hand: im Testmodus schreibt Qupil mit Absicht nichts in
die Nextcloud (`BookletService::available`).

## 6. Fragen an die Reviewer

1. Bitte prüft den ganzen neuen Code in der Tiefe, nicht nur diese Fragen.
2. S4: Gibt es einen Weg, auf dem Privates, ein Unterrichtstitel oder Daten eines anderen Schülers in `heft.qupil` oder `heft2.qupil` kommen?
3. Kann eine Antwort in einer falschen Runde landen oder verloren gehen?
4. Verhält sich das bisherige Heft auf echten Daten irgendwo anders als auf `main`?
5. Sind die Übetage bei zwei Unterrichten richtig? Bei der Lehrkraft zählen sie je Unterricht ab dessen letzter Stunde (Entscheidung B vom 24.12.2026), die App fragt ab der älteren.

## Bewusst akzeptiert

- Nach mehr als zwei Wochen ohne Stunde fragt die App nur nach den letzten zwei Wochen; die Lehrkraft sieht alle gemeldeten Tage.
- Schüler-Apps von vor Format 2 kennen nur eine Zeit für die ganze Antwort. Dort bringt die neuere Antwort wie bisher alle Teile mit, bis die App aktualisiert ist.
- Das Beispiel in der Schüler-App zeigt schon Format 2, echte Schüler sehen es ab Phase 6. Steht im Testtext.

## Offene Punkte

- OP-10 | Stand: erledigt | Nachweis: `anUnreadableClosingLeavesTheFiles`, `aBrokenChainLeavesTheFiles`, `coupledAfterLessonsWithoutTasks`, `bothFilesOrNone`, `theStudentsFolderWithTheTaskModel`
- OP-11 | Stand: erledigt | Nachweis: `anAnswerFromBeforeTheUpdate`, `newBookBeforeTheOldOne`, `newBookOnAnOldNextcloud`, `theBookOfOldStudentApps`
- OP-12 | Stand: erledigt | Nachweis: `theTeacherSeesTheRunningRound`
- OP-13 | Stand: erledigt | Nachweis: `aWordIsSaidOnce`, `answersBelongToTheirRound`, `uiSectionsPerLesson`, UI `idea-demo`
- OP-57 | Stand: erledigt | Nachweis: `onlyWhatBelongsToTheStudent`, `whatBecamePrivateNoLongerGoesToTheStudent`, `nothingPrivateLeaves`
- OP-85 | Stand: erledigt | Nachweis: `aFolderWithoutItsKeyFile`, `aNewerKeyFileIsNotBroken`
- OP-86 | Stand: erledigt | Nachweis: `startingOverSaysWhereTheOldFolderIs`, `aFolderWithoutItsKeyFile`
- OP-87 | Stand: erledigt | Nachweis: `aWrittenLessonIsNoPreparation`
- OP-89 | Stand: erledigt | Nachweis: UI `reminders-many`

**Noch offen, Ziel Phase 4:** OP-81 (Nachtläufe auf `main`). Der Nachweis sind zwei grüne Nachtläufe nach dem Merge von PR #31; auf Wunsch des Nutzers
am 24.12. vorgezogen: Linux und Windows grün, macOS und der iPhone-Simulator ohne freien Mac abgebrochen. Vor dem Merge dieses PR müssen beide grün sein.

## Abgleich mit den Leitlinien

Vorlage für den Prüfauftrag: `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md`.

| Schlüssel | Regel | Wie erfüllt | Nachweis |
|---|---|---|---|
| `A-4.6.1` | Erst suchen, dann bauen | Format 1 aus Format 2 gemacht, gemeinsamer Rahmen `bookletFrame`; `src/shared/BookletInbox.cpp`, `BookletService`, `recordFeedback` und die Karten der Schüler-App erweitert statt neu | `src/app/DataServiceBooklet.cpp`, `student/qml/components/TaskCard.qml` |
| `A-4.6.2` | Datenpfade zuerst mit Test | Rot vor Grün je Paket (§3), Sabotageliste der Phase, auch für die Tests der Schüler-App | rot `f3fc9ad4`, `d3cfbfb9`, `84fb8695`, `b4da0efa`, `8bb3f674`, `80d03d47`, `57e71f2a`, `c28c6c85`, `073cc844`; `tools/dev/sabotage-phase-4.json` |
| `A-4.6.3` | Auswirkung in der PR-Beschreibung | PR nach Vorlage | `.github/pull_request_template.md` |
| `A-4.6.4` | Regelprüfung grün | Streng, mit Gegentests, in jedem Commit | `tools/dev/check-rules.py`, `tools/dev/test_check_rules.py` |
| `A-4.6.5` | Prüfschleife vor „fertig“ | §5 | `tools/dev/check-all.sh` |
| `A-UI` | Oberflächentest je neuer Funktion | Übetage und Schalter bei der Lehrkraft, viele Erinnerungen; in der Schüler-App Beispiel, Abschnitte, Übetage, Klappen | UI `practice-student-days`, `reminders-many`; `uiExampleAndFeedback`, `uiSectionsPerLesson` |
| `A-S1` | Kein Datensatz verloren | Antworten werden nur ergänzt, nie überschrieben, je Teil mit eigener Zeit; ein nicht lesbarer Stand schreibt nichts; „neu beginnen“ behält den Ordner und nennt ihn | `answersGoToTheirRound`, `aBrokenChainLeavesTheFiles`, `startingOverSaysWhereTheOldFolderIs` |
| `A-S2` | Schemaänderungen ergänzend | Zwei Felder nur in Schema 9 (Testmodus); Schema 8 unverändert | `v8SchemaHasNoV9Columns` |
| `A-S3` | Abgeschlossene Stunden unverändert | Abschlüsse werden nur gelesen; der Filter für den Schüler ändert sie nicht | `whatBecamePrivateNoLongerGoesToTheStudent` |
| `A-S4` | Nichts Privates nach außen | Eine Quelle für beide Dateien, gefiltert nach dem, was jetzt privat ist und wem es gehört; Titel des Unterrichts gehen nie hinaus | `nothingPrivateLeaves`, `onlyWhatBelongsToTheStudent`, `cardsOfTwoLessons` |
| `A-S5` | Fremde Dateien löschen nichts | Fremder Schlüssel und unsinnige Werte bleiben liegen oder zählen nicht; eine neuere Schlüsseldatei gilt nicht als kaputt | `inboxAnswersAndDays`, `aNewerKeyFileIsNotBroken` |
| `A-4.7-Code` | Prüfauftrag über den ganzen Code | §6 Punkt 1 und der Prüfauftrag nach Vorlage | `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md` |
| `A-4.7-OP` | Offene Punkte genannt | Abschnitt „Offene Punkte“; neu OP-90 (Phase 7) | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Zusagen` | Zusagen mit Absicherung | Jede Zusage hat Test oder Listeneintrag | `tools/dev/test_check_rules.py`; OP-81, OP-90 in `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Fälle` | Fünf Fälle vor dem Review | §4 | `answersGoToTheirRound`, `practiceDaysSinceTheLesson` |
| `A-4.7-Reparatur` | Zeitpunkt- und Gegner-Gegenprobe | Befunde der Vorprüfung und der Runde 1 mit Test vor der Reparatur und Sabotagefällen „P4 V“ und „P4 R1“ | `coupledAfterLessonsWithoutTasks`, `aClockPutBackLosesNoAnswer`, `whatADeviceDidNotSayStays`, `eachPartOfAnAnswerHasItsTime` |
| `A-4.7-Runden` | Review-Runden mit festem Ende | Runde 1 mit 5 verschiedenen Blockern, alle repariert (Abschnitt „Review-Runde 1“); Leitplanke B und Regel Y gelten; Merge nur mit Freigabe des Nutzers | `.qupil-wissen/themen/qupil2-entwicklungsleitlinien.md` |
