# Prüfbericht Phase 4: Schüler-App „Das läuft“, Rückmeldung je Runde, Übetage (Prüfstelle 2)

**Abgeschlossen am 29.12.2026** nach 15 Review-Runden; Runde 15 (Code `9da48263`) war bei beiden Reviews ohne Blocker. Der Merge ist keine produktive Freigabe (Leitlinien §5.3).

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

**Alle, auch echte Daten:** OP-85, OP-86, OP-87 (nur Testmodus) und OP-89. Seit Runde 11 führt der Abgleich die Fragen eines Schülers (und die Übetage) von allen Geräten zusammen, statt dass das zuletzt schreibende gewinnt.

## 2. Wie es gebaut ist

- **Eine Quelle:** `Practice::studentState` (veröffentlichter Stand ohne das, was jetzt privat oder gelöscht ist) → `DataService::practiceBooklet` (Format 2)
  → `practiceBookletForOldApps` (Format 1, aus Format 2 gemacht). Es gibt keinen zweiten Weg vom Modell in eine Schüler-Datei.
- **Zwei Dateien:** `heft2.qupil` und `heft.qupil` (`DataService::bookletContents`, `BookletService::publish`). Die neue App sucht `heft2`, dann `heft`, dann beide am
  alten öffentlichen WebDAV; nur „nicht da“ führt weiter.
- **Runde:** Jede Antwort nennt Aufgabe und Runde. Jeder Teil („Geübt“, „Klappt“, Haken) hat seine eigene Zeit. `Practice::recordFeedback` lehnt Fremdes und Falsches ab und hebt jede Antwort auf, auch wenn sie gerade nichts ändert; was gilt, entscheidet in beiden Apps dieselbe Funktion `Booklet::mergeAnswers` (`src/shared/AnswerMerge.h`).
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

## Review-Runde 2

ChatGPT und DeepSeek auf `e23078ca` (Code `e65b0c91`): 7 und 2 Blocker, einer davon gleich, zusammen 8; dazu 2 und 2 Punkte für später (einer gleich). Jeder am Code bestätigt, alle repariert
bis auf OP-91 (Phase 6). Rot `b1d45efc`, `40dc7b22`, grün `7b13c526`, Gegenproben „P4 R2 …“ in `tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Ergebnis hing von der Reihenfolge des Empfangs ab (ChatGPT B1) | Blocker | Jede Antwort wird gespeichert, auch wenn sie gerade nichts ändert; gemeldet wird nur, was die Anzeige ändert | `everyOrderOfTheAnswersIsTheSame`, `anOlderWordIsNoNews` |
| Bisheriges Heft: getrennte Antworten von Handy und Tablet (B2, echte Daten, wie auf `main`) | Blocker | Je Teil aus allen Dateien; die App nennt die Zeit jedes Teils | `inboxOldBookPartByPart`, `eachPartInTheBookOfToday` |
| Neues Heft fehlt kurz: veraltete Antwort im alten (B3) | Blocker | Dieselbe Antwort wie im neuen; das alte Heft trägt `answers` mit | `withoutTheNewBookForAWhile`, `theBookOfOldStudentApps` |
| Neueste Datei beschädigt, ältere gute gelöscht (B4, DeepSeek 1, wie auf `main`) | Blocker | Alles Lesbare wird gelesen; gelöscht wird nur, was eine lesbare neuere Datei ersetzt und gespeichert ist | `inboxDeletesOnlyWhatIsReplaced`, `inboxReadsBeforeItDeletes`, `theStudentsFolderWithTheTaskModel` |
| Stunde ohne Aufgaben fehlte bei den Übetagen (B5) | Blocker | Sie steht mit ihrem Datum im Heft | `aLessonThatGaveNothing`, `practiceDaysSinceTheLesson` |
| Abschluss nur an der Oberfläche geprüft (B6) | Blocker | Bis zu Aufgaben und Punkten; `{}` und leere Listen gelten weiter | `anUnreadableClosingLeavesTheFiles` |
| Uhr zurückgestellt und App aktualisiert (B7) | Blocker | Erster Name nach allem, was die alte App notiert hat; dazu liest die Lehrer-App jede Datei vor dem Löschen | `updatedAfterTheClockWasPutBack`, `inboxReadsBeforeItDeletes` |
| Geplante Aufgaben und Entwürfe im zentralen Filter (DeepSeek 2, S4) | Blocker | `Practice::studentState` lässt sie weg, `Practice::correct` gibt nichts Geplantes | `nothingPlannedLeaves` |
| Unmögliche Übetage (ChatGPT W2, DeepSeek 3) | Später | Ja oder Nein mit brauchbarer Zeit, sonst kein Wort | `oddDaysAreNoWord`, `inboxAnswersAndDays` |
| Übetage zweier Geräte der Lehrkraft (W1) | Später | OP-91, Phase 6 | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| OP-90 stand nur im Bericht (DeepSeek 4) | Später | In der Liste; die Regelprüfung vergleicht jede genannte Nummer mit der Liste | `tools/dev/test_check_rules.py` |

**Gleiche Ursache:** Zusammengeführt wurde richtig, aber davor wurde verworfen, gelöscht oder nur die neueste Datei gelesen. Jetzt gilt für den ganzen Rückweg: alles lesen, alles
speichern, dann zusammenführen, zuletzt löschen. **Gegenprobe des Gegners:** alle Reihenfolgen, jede Datei nur einmal gelesen, beschädigt, nicht geladen, nicht speicherbar, Stunde noch unbekannt.

**Gegenprüfung durch einen frischen Agenten nach der Reparatur** (nur gelesen, mit eigenem Modell: 30.000 zufällige Folgen im bisherigen Heft samt Speichern und Löschen, alte und neue Apps,
zwei Geräte der Lehrkraft, verstellte Uhr, fehlende Dateien): kein Blocker, kein Auseinanderlaufen, keine wiederholte Meldung; 3.582 falsche Teile gegenüber 8.610 auf `main`. Vier Punkte für später:
zwei repariert (rot `6469abe4`, grün `7f9572bb`: `inboxWithAFileMissing`, `anAnswerForALessonNotHereYet`), zwei sind Grenzen des bisherigen Hefts mit nur einer Zeit
(Abschnitt „Bewusst akzeptiert“ und `docs/student-app.md`).

## Review-Runde 3

ChatGPT und DeepSeek auf `17fb4fbb` (Code `7f9572bb`): 4 und 2 Blocker, dazu 2 Punkte für später; „gar nicht“ im alten Heft meldeten beide, einmal als „Später“, einmal als Blocker. Jeder am Code
bestätigt, alle repariert. Rot `401252f7` und `c4ae8641`, grün `2e1edaaa` und `88708532`, Gegenproben „P4 R3 …“ und „P4 R4 …“ in `tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Zurückgestellte Antwort beim Aufräumen gelöscht (ChatGPT B1, echte Daten) | Blocker | Die einzige Datei mit dem neuesten Wort zu einem Teil bleibt; Antworten zu noch unbekannten Aufgaben und Stunden warten 120 Tage, Gelöschtes nicht | `anAnswerWaitsForTheOtherFile`, `inboxHoldsBackWhatIsNotTaken`, `anAnswerForALessonNotHereYet` |
| Neue Wahl nach „gar nicht“ verschwand, wenn die Uhr einer alten App vorgeht (B2) | Blocker | Die Zeit des nicht zählenden Worts geht mit (`seen`), die nächste Wahl kommt danach | `aWordAfterAnIgnoredOne` |
| Bei gekoppelten Schülern entschied der Schalter der Karte statt der Kopplung (B3, D-36) | Blocker | Die Kopplung zählt | `aLessonThatGaveNothing` |
| Geplante Aufgabe ging hinaus, wenn ein beschädigter Abschluss sie „aktiv“ nennt (B4, S4) | Blocker | Hinaus geht nur, was ein Abschluss nach seinem internen Stand gegeben hat | `nothingPlannedLeaves`, `givenStaysGiven`, `aClosingNotHereYet` |
| Übetage: eine ältere Stunde von vor mehr als zwei Wochen zählte neben einer jüngeren nicht (DeepSeek 2) | Blocker | Die App fragt immer ab der älteren, höchstens zwei Wochen | `practiceDaysSinceTheLesson` |
| „Gar nicht“ fehlte im alten Heft neben dem neuen (DeepSeek 1, ChatGPT W2) | Blocker / Später | Vier Stufen je Aufgabe, sobald ihr Name eine Runde trägt | `withoutTheNewBookForAWhile`, `uiSectionsPerLesson` |
| Geräteliste leer, wenn eine Datei gerade nicht lesbar ist (W1) | Später | Das Gerät bleibt stehen | `anAnswerWaitsForTheOtherFile` |

**Gleiche Ursache:** Annahmen, die fast immer stimmen: „die neueste Datei hält den ganzen Stand“, „der Schalter der Karte entscheidet“, „eine alte Stunde ist nicht wichtig“. **Gegenprobe des
Gegners:** Heft auf demselben Gerät entfernt und neu gekoppelt, fehlende Datei, Kopplung nach „Aus“, beide Stände eines Abschlusses beschädigt, zwei Unterrichte mit jedem Abstand.

**Gegenprüfung durch einen frischen Agenten nach der Reparatur** (nur gelesen, eigenes Modell mit je 20.000 Folgen), Auftrag: falsche Annahmen suchen. 1 Blocker im Zweifel, 6 Punkte für später.
Rot `08721b59`, grün `11f30f55`:

| Befund | Einstufung | Erledigt | Nachweis |
|---|---|---|---|
| Bisheriges Heft: Auch wenn alle Dateien da sind, ging ein Wort verloren, wenn sein Gerät neu gekoppelt wurde oder zwei Geräte gleich heißen (iPhone aus der Sicherung eingerichtet); auf `main` häufiger | Blocker | Eine Regel statt des Sonderfalls: Das neueste Wort zu jedem Teil bleibt in einer Datei lesbar | `inboxKeepsTheOnlyFileOfAWord`, `inboxKeepsOneFileForAWord`, `anAnswerWaitsForTheOtherFile` |
| Antwort zu einer Aufgabe, deren Korrektur noch fehlt, wartete nicht | Später | Jede abgelehnte Antwort wartet, außer zu Gelöschtem oder Fremdem | `anAnswerForALessonNotHereYet` |
| Nicht Gesendetes ging verloren, wenn die Lehrkraft vor dem Senden entfernt und neu gekoppelt wurde (wie auf `main`) | Später | Der wartende Eintrag wird wieder übernommen | `goodbyeWaitsForTheCloud` |
| Antworten im neuen Format ohne Aufgabenmodell galten als gespeichert | Später | Sie warten | `feedback` |
| Übernahme ohne internen Stand; verbundene Karten; Rechenzeit bei 200 Stunden | Später | In der Liste | OP-84, OP-90, OP-92 |

**Zweiter Blick auf diese Reparatur** (kein Blocker, 5 Punkte für später; rot `24702c02`, grün `c8a40a87` und `a6ecf46e`): Ein ruhender Unterricht konnte einem jüngeren Übetage wegnehmen
(`practiceDaysSinceTheLesson`, alle sieben Wochentage); zweimal ohne Netz entfernt verlor Ungesendetes; ein Upload von vor dem Neukoppeln galt als „ich habe das Heft“ des neuen Eintrags (beide
`goodbyeWaitsForTheCloud`). Wartende Antworten halten alle Dateien auf: OP-93. Löschen zwei Geräte der Lehrkraft in denselben Sekunden, bleibt eine Lücke (`docs/student-app.md`).
**Dritter Blick:** kein Blocker, kein Fehler; ein Hinweis zur Überschrift der Übetage (OP-94).

## Review-Runde 4

ChatGPT und DeepSeek auf `179f9b3a` (Code `cd9b3976`): 3 und 2 Blocker, einer davon gleich, zusammen 4; dazu je 2 Punkte für später, einer gleich, zusammen 3. Jeder am Code bestätigt, alle
repariert. Rot `1478db40`, grün `0ec807f4`, Gegenproben „P4 R5 …“ in `tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Bisheriges Heft: Fehlt die maßgebliche Datei (von einem älteren Qupil gelöscht oder gerade beschädigt), fiel eine richtig gespeicherte Antwort auf eine ältere zurück (ChatGPT B1, echte Daten) | Blocker | Qupil merkt sich zu jeder Antwort selbst, wann jeder Teil gesagt wurde (`partTimes` in `task.feedback`, ohne Schemaänderung, geht nicht zum Schüler); welche Dateien da sind, entscheidet nichts mehr. Beschädigte ältere Dateien warten 120 Tage | `whatIsKnownKeepsItsAge`, `anAnswerWaitsForTheOtherFile`, `inboxDeletesOnlyWhatIsReplaced` |
| Zwei Geräte aus derselben Sicherung wählten denselben Dateinamen; der Abschied ging samt Ungesendetem verloren (ChatGPT B2) | Blocker | Ein vergebener Name (403) ist kein Ende der Kopplung: späterer Name, dreimal sofort, dann beim nächsten Aktualisieren | `twoDevicesFromOneBackup` |
| Nie gegebene, pausierte oder fertige Aufgabe ging bei beschädigtem öffentlichem Stand hinaus (ChatGPT B3, DeepSeek 2, S4) | Blocker | Gegeben ist, was ein Abschluss intern als laufend nennt; aus ruhenden Stunden Kopiertes ist gekennzeichnet. Eine Stelle: `Practice::givenTasks` | `pausedBeforeItWasGiven`, `givenStaysGiven`, `nothingPlannedLeaves` |
| Nicht lesbarer interner Stand gab ein leeres Heft (DeepSeek 1, durch die Reparatur der Runde 3) | Blocker | `Practice::stateIsKnown`: Dann bleibt das Heft, außer ein anderer Abschluss nennt die Aufgabe | `anUnreadableClosingLeavesTheFiles` |
| Dateien häufen sich nach oftem Neukoppeln (ChatGPT W1, DeepSeek 4) | Später | Worte von vor mehr als 120 Tagen halten keine Datei; gespeichert sind sie | `oldWordsKeepNoFile` |
| „Neue Antworten“ nur wegen `seen` (ChatGPT W2) | Später | Neu ist nur, was die Lehrkraft anders sieht | `anOlderWordIsNoNews`, `feedback` |
| „Letzte Rückmeldung“ ohne Antworten des Aufgabenmodells (DeepSeek 3) | Später | Beide Quellen zählen | `anOlderWordIsNoNews` |

**Gleiche Ursache:** Etwas wurde aus dem abgeleitet, was gerade da ist, statt es festzuhalten: das Alter eines Worts aus den Dateien, das Ende der Kopplung aus einer Ablehnung, „gegeben“ aus
„nicht geplant“. **Gegenprobe des Gegners:** Datei gelöscht, beschädigt, von einem älteren Qupil überschrieben; jeder Zustand einer Aufgabe vor der ersten Stunde; jeder Abschluss einzeln beschädigt.

**Gegenprüfung durch einen frischen Agenten nach der Reparatur** (nur gelesen, eigenes Modell): 1 Blocker, 1 Punkt für später. Ein älteres Qupil schreibt „nichts“ für jeden Teil, den eine Datei nicht
nennt; war die Datei weg, verdrängte es ein richtiges Wort. Rot `3c5be380`, grün `e098b7ee` (`nothingOfAQupilOfBeforeIsNoWord`). **Zweiter Blick:** kein Blocker. Im Modell (10.000 Folgen je Fall) mit
nur neuen Lehrer-Qupil 0 falsche Teile, neben einem älteren 18 bis 19 statt 3.633 bis 3.648 im Normalfall. Was neben einem älteren Qupil bleibt, steht in `docs/student-app.md`.

## Review-Runde 5

ChatGPT und DeepSeek auf `cba90da0` (Code `e098b7ee`): je 1 Blocker; 2 und 3 Punkte für später, einer gleich, zusammen 4. Jeder am Code bestätigt, alle repariert. Rot `6df0d8b9`, grün `119498cf`,
Gegenproben „P4 R6 …“ in `tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Bisheriges Heft: Das Alter der Teile ging auf dem Rückweg zum Schüler verloren. Tippte er einen Teil an, galt der andere als jünger, als er war, und verdrängte das spätere Wort eines anderen Geräts (ChatGPT B1) | Blocker | Das Heft nennt das Alter neben den Antworten (`feedbackTimes`), alte Apps sehen es nicht. Die App wiederholt einen nicht angetippten Teil mit seinem Alter; kennt es niemand, ohne Zeit | `aRepeatedWordKeepsItsAge`, `eachPartInTheBookOfToday`, `feedback` |
| Nach neuen Antworten wurde das Heft nicht gleich neu geschrieben; ein vom anderen Gerät schon überholtes Wort blieb unbekannt (DeepSeek 1) | Blocker | Hat sich etwas geändert, folgt nach 2 Sekunden eine Runde, auch wenn es für die Lehrkraft keine Neuigkeit ist; eine Runde während einer laufenden geht nicht mehr verloren | `theStudentsFolderWithTheTaskModel` |
| Ein Wiederholungszähler für alle Lehrkräfte (ChatGPT W1, DeepSeek 3) | Später | Je Kopplung | `refusedByOneTeacherOnly` |
| Zwei Unterrichte gleicher Art am selben Tag hießen gleich (ChatGPT W2) | Später | Dann mit Uhrzeit, nie mit dem Titel | `uiSectionsPerLesson` |
| Uhr erst nach dem ersten Start der neuen App zurückgestellt (DeepSeek 2) | Später | Die notierten Zeiten zählen vor jedem Upload | `theClockIsPutBackLater` |
| `resting` und `private` mit falschem Typ (DeepSeek 4) | Später | Der interne Stand gilt dann als nicht lesbar | `anUnreadableClosingLeavesTheFiles` |

**Gleiche Ursache:** Was Qupil weiß, erreichte das andere Ende nicht oder zu spät. **Gegenprobe des Gegners:** der ganze Kreis Handy → Lehrkraft → Heft → Handy → Lehrkraft, mit und ohne mitgeschickte
Zeiten, mit eigenem und fremdem Wort.

**Gegenprüfung durch einen frischen Agenten nach der Reparatur** (nur gelesen, eigenes Modell jetzt mit dem Rückweg, je 20.000 Folgen in vier Fällen, auch mit verspäteten Dateien und Lesefehlern): kein Blocker.
Mit neuen Lehrer-Qupil und neuen Schüler-Apps 0 falsche Teile (vorher 3 bis 11 je Lauf, `main` 1.764 bis 2.021); mit älteren Versionen dazwischen nirgends insgesamt schlechter als `main`. Keine endlosen
Runden. Was neben älteren Versionen bleibt, steht in `docs/student-app.md`.

## Review-Runde 6

ChatGPT und DeepSeek auf `afd87ed8` (Code `119498cf`): DeepSeek ohne Blocker mit 2 Punkten für später, ChatGPT 2 Blocker und 1 Punkt für später, der einem von DeepSeek gleicht; zusammen 2 Blocker und
2 Punkte. Jeder am Code bestätigt, alle repariert. Rot `68ccfe5c`, grün `659a8ee0`, Gegenproben „P4 R7 …“ in `tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Zwei Kopplungen eines Schülers (auf zwei Geräten der Lehrkraft gekoppelt): Beide Ordner teilten sich eine Geräteliste. Sie wechselte in jeder Runde, und jede Runde löste die nächste aus; überholte Dateien wurden im falschen Ordner gesucht (ChatGPT 1) | Blocker | Geräte und Dateien gehören zu ihrer Kopplung und lösen keine weitere Runde aus | `twoCouplingsOfOneStudent` |
| Nach einer Stunde ohne Aufgaben ergänzt die Lehrkraft eine: Im bisherigen Heft fehlte sie, auf `main` stand sie dort (ChatGPT 2) | Blocker | Sie steht dort zum Lesen, ohne Frage; die aktualisierte App bietet keine Auswahl an | `addedAfterALessonWithoutTasks`, `onlyShownInTheOldBook` |
| Ein nicht lesbarer Abschluss war sein eigener Zeuge dafür, was gegeben ist (ChatGPT 3, DeepSeek 1) | Später | Er sagt gar nichts; die Dateien bleiben, wie sie sind | `anUnreadableClosingLeavesTheFiles` |
| Die späte Ablehnung eines schon ersetzten Eintrags zählte als Versuch des neuen (DeepSeek 2) | Später | Versuche zählen nur für den Eintrag, der sie auslöste | `theOldAnswerIsNotTheNewOnesTry` |

**Gleiche Ursache:** Zwei Dinge, die fast immer zusammenfallen, galten als eines: Schüler und Kopplung, gegeben und in einer Runde. **Gegenprobe des Gegners:** zwei Kopplungen mit verschiedenen Geräten,
Uploads, Fragen und Enden; Aufgaben mit und ohne Runde in beiden Heften.

**Gegenprüfung durch einen frischen Agenten nach der Reparatur** (nur gelesen, eigenes Modell mit 40.000 Zuständen): kein Blocker, keine endlosen Runden, 5 Punkte für später. Vier repariert (rot
`26e3b683`, grün `45608dff`): Fragen beider Kopplungen gelten zusammen und bleiben gelesen, ein Abschluss vor seiner Aufgabe hält die Dateien an, Uploads gehören zum Ordner, ebenso das Abmelden eines
Geräts. Der fünfte ist OP-95 (Sicherung mit Schema 8 nach der Umstellung). **Zweiter Blick:** kein Blocker, 3 Punkte, alle repariert (rot `690e1197`, grün `735b3b94`): Übetage zählen, gleich aus welchem Ordner
sie kommen, das Archiv nennt jede Frage einmal, in einer beendeten Kopplung Gelesenes bleibt gelesen (`practiceDays`, `archiveIsComplete`, `questionsAndRead`).

## Review-Runde 7

Beide Reviews auf `13fcd934` (Code `735b3b94`), hier nach dem Eingang genannt: die erste mit 2 Blockern und 1 Punkt für später, die zweite mit 2 Blockern. Zwei Befunde stehen in beiden; zusammen 3 Blocker.
Jeder am Code bestätigt und mit einem Test nachgestellt, alle repariert. Rot `18ac4972`, grün `931fae12`, Gegenproben „P4 R8 …“ in `tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Nach einer Stunde ohne eigene Runde trägt eine Korrektur eine Aufgabe nach: Die Antwort ging in die Runde einer früheren Stunde, in der es die Aufgabe nicht gab (erste, B1). Runde 6 hatte nur den Fall ohne jede frühere Runde repariert | Blocker | Abgefragt wird eine nachgetragene Aufgabe nur, wenn die korrigierte Stunde selbst eine Runde begonnen hat; auch nach einer ruhenden Stunde und bei mehreren Korrekturen | `addedAfterALessonWithoutARound`, `addedAfterARestingLesson` |
| Zwei Kopplungen: Nimmt die neuere nichts an, fehlten die Schalter, obwohl der Schüler über die ältere weiter sendet (beide: B2, 2). Eine zweite Kopplung mit den Vorgaben oder das Ende einer Kopplung schaltete Ausgeschaltetes wieder an (zweite, 2) | Blocker | Was eine Kopplung verbietet, ist verboten; die Schalter setzen alle; wer endet, gibt weiter; die Kopplung, die Antworten annimmt, steht auf der Seite | `whatBelongsToTheStudentNotToACoupling`, `oneOfTwoCouplingsEnds`, UI `booklet-devices` |
| Übetage zählten nur aus der neuesten Kopplung und fehlten nach deren Ende (erste: W1, später; zweite: 1, Blocker) | Blocker | Je Tag gilt das neueste Wort aller Kopplungen | `whatBelongsToTheStudentNotToACoupling`, `practiceDays` |

**Gleiche Ursache:** Die neueste Zeile galt als die richtige: die neueste Runde für die der Stunde, die neueste Kopplung für den Schüler. **An einer Stelle gelöst:** `DataService::coupling` legt zusammen, was
dem Schüler gehört; alle, die danach fragen, bekommen dasselbe. **Gegenprobe des Gegners:** zwei Kopplungen mit verschiedenen Schaltern, Tagen, Uploads und Enden, auch mit einem Link, der von hier nicht zu beenden ist.

**Gegenprüfung durch einen frischen Agenten nach der Reparatur** (nur gelesen, eigenes Modell mit 50.000 Folgen): kein Blocker, 3 Punkte für später. Zwei repariert (rot `355c86ca`, grün `8d4fd6ac`): Die
Schüler-App nannte eine nachgetragene Aufgabe „offen seit“, und ein Ende, das sich nicht speichern ließ, wurde als beendet gemeldet. Der dritte ist OP-96 (Korrektur ohne ihren Vorgänger bei unvollständigem Abgleich, Phase 6).

## Review-Runde 8

Beide Reviews auf `a42ed027` (Code `8d4fd6ac`), nach dem Eingang genannt: die erste mit 3 Blockern und 1 Punkt für später, die zweite mit 1 Blocker und 1 Punkt für später. Ein Blocker steht in beiden; zusammen
3 Blocker und 2 Punkte. Jeder am Code bestätigt, die Blocker mit einem Test nachgestellt, alle repariert. Rot `e20de17e`, grün `f1e29d97`, Gegenproben „P4 R9 …“ in `tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Die einzige Datei mit einer Schülerfrage wurde aufgeräumt, sobald ein Gerät sie gelesen hatte; das Feld gleicht sich als Ganzes ab, und die Frage konnte fehlen (erste, B1; auch auf `main`) | Blocker | Fragen halten ihre einzige Datei wie Antworten, höchstens 120 Tage | `inboxKeepsTheOnlyFileOfAQuestion` |
| Endet eine Kopplung auf einem Gerät, das die andere (zweite, 1) oder den neuesten Schalter (erste, B2) nicht kennt, ging nach dem Abgleich Ausgeschaltetes wieder an, und Übetage und Fragen fehlten | Blocker | Was zugleich da war, zählt zusammen, auch nach dem Ende. Das sagen die Uhren der Datensätze, auf jedem Gerät gleich; weitergegeben wird nichts mehr. Neu gekoppelt nach dem Ende ist ein neuer Anfang | `theEndOfACouplingArrivesLater` (zwei Datenbanken, beide Reihenfolgen) |
| Nextcloud vor Version 29: ohne Netz gestartet, geantwortet, Lehrkraft entfernt; der Abschied ging an die falsche Adresse, und 404 galt als „Link beendet“ (erste, B3; auch auf `main`) | Blocker | Die Adresse wird gemerkt, und der Abschied versucht beide, bevor der Link als beendet gilt | `goodbyeToAnOldNextcloud` |
| Übetage: ihre einzige Datei konnte gehen (erste, W1) | Später | Gleich mit den Fragen gelöst; OP-91 ergänzt | `inboxKeepsTheOnlyFileOfAQuestion` |
| Beim Löschen eines Schülers hieß ein Speicherfehler „kein Internet“ (zweite, 2) | Später | Eigener Text | UI `practice-private-note`, „that is said“ |

**Gleiche Ursache:** Jeder Schritt war für sich richtig, aber einer nahm an, dass der vorige überall angekommen ist: gelesen heißt gespeichert, beendet heißt bekannt, geladen heißt Adresse bekannt.
**Gegenprobe des Gegners:** zwei Datenbanken mit Abgleich in beiden Reihenfolgen, Neustart ohne Netz, eine Nextcloud, die ihre Adresse wechselt.

**Gegenprüfung durch einen frischen Agenten nach der Reparatur** (nur gelesen): kein Blocker, 3 Punkte für später. Einer repariert (rot `998bc300`, grün `708d1891`, Test `c56424c2`): Eine ohne Netz gegebene Antwort geht
jetzt sofort hinaus, wenn das Laden die Adresse findet (`answeredBeforeTheAddressWasKnown`). Zwei sind Grenzen und stehen in `docs/student-app.md`: eine Kopplung, die ein zweites Gerät noch einmal beendet, und ein
Handy, das über eine dritte Kopplung mitzählt.

## Review-Runde 9

Beide Reviews auf `5a52b587` (Code `c56424c2`), nach dem Eingang genannt: die erste mit 1 Blocker und 3 Punkten für später, die zweite mit demselben Blocker und 1 Punkt für später; zusammen 1 Blocker und
4 Punkte. Jeder am Code bestätigt und mit einem Test nachgestellt, alle repariert. Rot `cc6db81e` und `c9ee7500`, grün `efc70046`, Gegenproben „P4 R10 …“ in `tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Ob zwei Kopplungen zugleich bestanden, sagten die Uhren der Datensätze. Die Uhren zweier Geräte hat vor dem Abgleich niemand verglichen; Ausgeschaltetes konnte wieder angehen, Altes in einen Neuanfang geraten (beide: B1, 1) | Blocker | Eine neue Kopplung notiert, welche beendeten das Gerät beim Koppeln kannte und was dort gesagt war (`startCoupling`, bisher unbenutztes Feld `written`, Schema 8 unverändert). Nur danach ist sie ein Neuanfang. Uhren nur noch bei Kopplungen früherer Versionen, die nichts notiert haben | `coupledAnewIsWhatWasKnown` (sieben Abläufe, je drei Uhrenstände), `coupledAnewNotesWhatHadEnded` |
| Eine verspätete Antwort des Servers ersetzte ein später geladenes Heft (erste, W1; auch auf `main`) | Später | Jede Anfrage hat eine Nummer; ein älteres Heft ersetzt kein neueres | `anOlderAnswerDoesNotReplaceTheNewerBooklet` |
| Übetage mit gleicher Zeit: vier Stellen, zwei Regeln (erste, W2) | Später | Eine Regel für alle, `Booklet::dayCounts`: „geübt“ zählt | `equalTimesOfADay`, `equalTimesOfPracticeDaysGiveTheSameResult` |
| Eine erst teilweise angekommene Aufgabe galt als fremd (erste, W3) | Später | Ohne Angabe, wem sie gehört, wartet die Antwort; auch bei Aufgaben des heutigen Hefts (echte Daten) | `anAnswerWaitsForAPartlyReceivedTask`, `feedback` |
| Der Abschied blieb hängen, wenn die zweite Adresse 405 oder 501 meldet (zweite, 2) | Später | Es genügt, dass eine der beiden sagt, dass der Link weg ist | `goodbyeWhereNobodyKnowsTheLink` |

**Gleiche Ursache:** Eine Reihenfolge wurde aus Zeiten geschlossen, die niemand verglichen hat. Jetzt steht da, was bekannt war. **Gegenprobe des Gegners:** Uhren zehn Minuten vor und nach, zweimal beendet, falsches Handy,
Änderungen an der alten Kopplung nach dem Neuanfang; Modell des Agenten mit 200.000 Folgen: Beide Geräte sagen nach dem Abgleich immer dasselbe.

**Gegenprüfung durch einen frischen Agenten nach der Reparatur** (nur gelesen): kein Blocker, 2 Punkte für später, beide repariert (rot `d3d69e18`, grün `6eed94c9`): Was ein Gerät, das die neue Kopplung noch nicht kannte, danach
an der alten ändert, zählt; eine gute Antwort zählt auch, wenn eine spätere Anfrage scheitert (`aGoodAnswerCountsWhenTheLaterOneFails`). Zweiter Blick: kein Fehler, eine Grenze (auf beiden Geräten getrennt ausgeschaltet),
sie steht in `docs/student-app.md`. Danach nur noch ein schärferer Test (`d3036764`, `6c90c081`).

## Review-Runde 10

Beide Reviews auf `9fb3850b` (Code `6c90c081`), nach dem Eingang genannt: die erste mit 1 Blocker und 1 Punkt für später, die zweite ohne Blocker mit 1 Punkt für später; zusammen 1 Blocker und 2 Punkte. Jeder am
Code bestätigt und mit einem Test nachgestellt, alle repariert. Rot `6a578124`, grün `d2c31908`, Gegenproben „P4 R11 …“ in `tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Fragen wandern beim Lesen von einer alten Kopplung in die andere. Die Notiz des Neuanfangs galt je Kopplung, also erschien eine bekannte Frage wieder, auch als ungelesen (erste, B1) | Blocker | Fragen und Übetage, die beim Neuanfang bekannt waren, sind es für den Schüler, in welcher beendeten Kopplung sie auch stehen (`knownTo`) | `coupledAnewIsWhatWasKnown`, „copied to another one“ |
| Zwei Neuanfänge ohne Kenntnis voneinander: Die Notizen filterten nacheinander, was nur einer kannte, ging verloren (zweite, 1) | Später | Von früher ist nur, was beide kannten (`knownToBoth`) | ebenda, „two new starts“ |
| Ein Unterricht, dessen Karte noch nicht angekommen ist, galt als einer ohne Karte (erste, W1) | Später | Das Heft wartet (`Practice::cardIsHere`) | `aMembershipBeforeItsCardLeavesTheBookletAlone` |

**Gleiche Ursache:** Wo etwas gespeichert ist, galt als das, was es ist; „nicht da“ galt als „keine“. **Gegenprobe des Gegners:** Modell des Agenten mit drei Lehrergeräten, Schaltern, Fragen, Übetagen und Kopieren,
150.000 Folgen gegen die einfache Regel „was jede aktive Kopplung beim Koppeln kannte, ist von früher, alles andere zählt, aus gewinnt“: nichts verloren, alle Geräte sagen dasselbe; zu viel zählt nur der bekannte Fall
der dritten Kopplung.

**Gegenprüfung durch einen frischen Agenten nach der Reparatur** (nur gelesen): kein Blocker, 3 Punkte für später, alle erst nach der Umstellung echter Daten oder wie auf `main`: OP-97 (Heft mitten im Abgleich), OP-98 (Karte
neu angelegt, bevor sie ankommt) und ein Zusatz zu OP-90 (Karten im Kreis verbunden). Danach nur noch schärfere Tests und Sabotagefälle (`89219eb3`, `86f6c166`).

**Nachtrag Windows:** Auf `86f6c166` fiel `coupledAnewIsWhatWasKnown` („copied to another one“) unter Windows durch. Zwei Kopplungen desselben Tages ordnet die Kennung, und die Uhr steht dort einige Millisekunden still; der Test
sah in die falsche. Mit umgekehrter Reihenfolge hier nachgestellt: derselbe Fehler im Test, die App sagt in beiden Reihenfolgen dasselbe. Der Test legt die Reihenfolge jetzt fest (`f2d4f2c3`).

## Review-Runde 11

Beide Reviews auf `3f1c32bf` (Code `f2d4f2c3`), nach dem Eingang genannt: die erste mit 1 Blocker und 1 Punkt für später, die zweite ohne Befund. Beide Befunde am Code bestätigt. Rot `a4e32ebd`, grün `f726cc03`, Gegenproben
„P4 R12 …“ in `tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Endet einer von zwei Neuanfängen, wurde nur noch die Notiz der aktiven Kopplung gefragt: Ausgeschaltetes ging wieder an, eine offene Frage verschwand (erste, B1) | Blocker | Was früher bekannt war, sagen alle Kopplungen, die zusammengehören, auch beendete (`couplingsTogether`) | `coupledAnewIsWhatWasKnown`, drei Abläufe „… ends“; `theEndOfOneOfSeveralChangesNothing` |
| „Gar nicht“ neben einer alten Schüler-App: Zusammengeführtes noch einmal zusammengeführt gibt kurz etwas anderes (erste, W1) | Später | OP-99, Phase 6 | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| Die Wiederholung der 13 Fälle stand nicht im Protokoll (erste) | Nachweis | Was nach dem vollen Lauf wiederholt wurde, steht jetzt mit im Protokoll | §5 |

**Ursache, und warum viermal an derselben Stelle:** Jede Runde hat einen Ablauf nachgestellt, und auch das Modell der Gegenprüfung ging von „jeder aktiven Kopplung“ aus. Jetzt prüft `theEndOfOneOfSeveralChangesNothing` die
Regel selbst, wie von der ersten Prüfstelle vorgeschlagen: Solange der Schüler gekoppelt ist, ändert weder das Ende einer Kopplung noch der Beginn einer weiteren etwas; nach dem Ende aller beginnt es neu; Geräte, die sich
getroffen haben, sagen dasselbe. 40 zufällige Abläufe mit drei Geräten im Test, von Hand 4.000 (vor dem zweiten Teil der Reparatur) und 2.500 (danach). Schon der erste Ablauf zeigte den Fehler ohne die Reparatur.

**Gegenprüfung durch einen frischen Agenten** (nur gelesen, neues Modell aus Ereignissen und wer von ihnen wusste, je 60.000 Folgen): Die Reparatur hält. Dazu zwei Befunde, die es auf `main` genauso gibt:

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Fragen und Übetage sind je ein Feld, beim Abgleich gewann das spätere ganz: Gelesenes wieder ungelesen, eine nur auf einem Gerät eingelesene Frage nach dem Ende der Kopplung verloren | Im Zweifel Blocker | Der Abgleich führt beide Felder zusammen, ebenso jedes Schreiben auf dem Gerät (`Schema::joined`, `Store::merge`, `Store::update`); OP-91 damit umgesetzt | `whatTwoDevicesHeardComesTogether`, `whatSeveralHeardIsPutTogether` (jede Reihenfolge, Schema 8), `aQuestionThatCameDuringTheFetchStays` |
| Beim Beenden einer Kopplung wird der Ordner gelöscht, ohne ihn vorher zu lesen | Später | OP-101, Phase 6 | Liste der offenen Punkte |

Rot `9ecfc426`, `f537cc18`, grün `ba2c3a61`. Ein letzter Blick auf diesen Teil fand keinen Blocker: Die Übetage wuchsen ohne Ende (rot `c8e42786`, grün `a224df5e`), und was zwei Geräte vor diesem Stand verschieden hatten,
steht als OP-102 auf der Liste. `3e25ed1e` ändert nur die Zeitgrenze von `student-test.sh`, `b0beb1a7` nur die
Sabotageliste: Zwei Fälle werden jetzt an anderer Stelle erkannt, einer (`P4 R7 known are the questions of all couplings`) ändert nichts mehr, weil neue Fragen direkt verglichen werden, und entfällt.

## Review-Runde 12

Beide Reviews auf `17fd2e29` (Code `b0beb1a7`), nach dem Eingang genannt: die erste mit 1 Blocker, die zweite ohne Befund. Am Code bestätigt. Rot `3b6f7b18`, grün `37f05e23`, Gegenproben „P4 R13 …“ in
`tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Wird das Änderungsprotokoll verdichtet (alte Abgleichdateien im Ordner), gewann auch bei Fragen und Übetagen die spätere Zeile: Ein Gerät, das aus diesem Protokoll entsteht, kannte eine Frage nicht (erste, B1) | Blocker | `Database::compactChangeLog` führt zusammen, was auch der Abgleich zusammenführt (`Schema::isJoined`, `Schema::joined`) | `compactingTheLogKeepsWhatSeveralHeard`: der Ablauf, 60 zufällige Protokolle, der Weg über zwei Ordner |
| OP-102 beschreibt nicht, was frühere Versionen schon verdichtet haben (erste, Ergänzung) | Dokument | OP-102 und `docs/sync.md` ergänzt | Liste der offenen Punkte |
| Auch nicht bestandene lokale Läufe aufbewahren (erste, Empfehlung) | Werkzeug | `local-test.sh` hebt sie in `crashes` auf | OP-100 |

**Ursache:** Die neue Regel aus Runde 11 galt an zwei von drei Stellen. Ich hatte der Gegenprüfung gesagt, das Protokoll werde nie verdichtet; das war falsch und ungeprüft. **Gegenprobe des Gegners:** Der Test verlangt die Regel
selbst, wie von der ersten Prüfstelle vorgeschlagen: Ein neues Gerät weiß aus dem verdichteten Protokoll dasselbe wie aus allen Zeilen.

**Gegenprüfung durch einen frischen Agenten** (nur gelesen; alle Stellen, die Datensätze, Protokollzeilen oder Uhren anfassen, einzeln beurteilt; eigenes Modell des Verdichtens mit je 30.000 Folgen): Die Reparatur hält, kein
Blocker im Code dieses PRs. Vier Befunde, die es auf `main` genauso gibt oder die erst mit Schema 9 gelten: OP-103 (S1, hier nachgestellt, dem Nutzer mit Varianten vorgelegt; Entscheidung: eigener PR direkt nach dem Merge), OP-104, OP-105 und OP-106. Zwei zu grobe Sätze in
`docs/student-app.md` und `docs/sync.md` sind berichtigt.

## Review-Runde 13

Beide Reviews auf `3daa4cdc` (Code `37f05e23`), nach dem Eingang genannt: die erste mit 1 Blocker, die zweite ohne Befund. Am Code bestätigt. Rot `58e599ce`, grün `1a1628ac`, Gegenproben „P4 R14 …“ in
`tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| `Store::update` las und führte zusammen, bevor die Transaktion begann; der Abgleich schreibt über eine eigene Verbindung, eine gerade angekommene Frage ging auf diesem Gerät verloren (erste, B1) | Blocker | Jede Transaktion beginnt mit der Schreibsperre (`BEGIN IMMEDIATE`), gelesen und zusammengeführt wird darin | `aSaveWhileTheSyncWritesWaitsAndKeepsWhatCame` |

Beim Nachstellen zeigte sich mehr: Jedes Speichern, während der Abgleich schrieb, wurde sofort abgelehnt („database is locked“, auch auf `main`). Jetzt wartet es (bis 10 Sekunden). Damit musste auch alles in die Transaktion, was vor dem
Warten gelesen wurde und danach entscheidet. Gefunden mit einem frischen Agenten, der `main` und den Zweig in einer eigenen Kopie laufen ließ; jeder Fall hier rot nachgestellt (`c5458ccc`, `70d16368`), grün `5fd7b0e1`:

| Fall | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Der Türsteher prüfte vor der Transaktion: Inzwischen Gelöschtes oder „Nur für mich“ wurde überschrieben | Blocker (S1, S4; OP-62) | `Store::Transaction` vor dem Türsteher in allen Schreibwegen, von der Regelprüfung erzwungen (zwei neue Gegenproben) | `theGateHoldsWhileTheSyncWrites`, zwölf Fälle |
| Ein Zusatz zu Planung oder Notiz des Tages ersetzte, was gerade ankam | Blocker (S1) | Lesen in der Transaktion (`savePlan`, `appendToNote`) | `anAdditionGoesToWhatIsThereNow` |
| Ein Formular mit unverändertem Feld schrieb den alten Wert zurück | Blocker (S1) | Geschrieben wird nur, was der Aufrufer geändert hat | `aFormWithAnUnchangedFieldKeepsWhatCame` |
| Geht die Uhr eines anderen Geräts vor, zählte eine spätere Änderung hier nur auf diesem Gerät (auch auf `main`) | Im Zweifel Blocker | `writeLocal` übernimmt zuerst die Zeit dessen, was es ersetzt | `aWriteOnThisDeviceIsTheNewest`, auch nach Neustart |

Ein bestehender Test sagt jetzt etwas Stärkeres: Eine Umstellung auf Schema 9 mitten im Verdichten lässt es nicht mehr abbrechen, sie kommt gar nicht erst hinein (`compactionKeepsASchemaChangeOut`).

**Ursache:** „Was ich gelesen habe, gilt noch, wenn ich schreibe.“ Mit zwei Verbindungen stimmt das nur in der Transaktion. **Letzte Gegenprüfung** durch denselben Agenten auf `5fd7b0e1`: kein Blocker. Seine übrigen Punkte stehen als
OP-107 bis OP-110 auf der Liste, der dritte Weg zu OP-103 dort; OP-103, OP-108 und OP-110 sind für den eigenen PR direkt nach dem Merge vorgeschlagen.

## Review-Runde 14

Beide Reviews auf `99b69a17` (Code `5fd7b0e1`), nach dem Eingang genannt: die erste ohne Blocker mit 1 Punkt für später, die zweite mit 1 Blocker und 3 Punkten für später. Am Code bestätigt. Rot `0c2f0731`, grün `d043061c`, Gegenproben
„P4 R15 …“ in `tools/dev/sabotage-phase-4.json`.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| `archiveStudent` und `archiveEvent` lasen vor ihrer Transaktion; eine Notiz, die der Abgleich in der Wartezeit brachte, fehlte im Archiv und wurde danach mitgelöscht (zweite) | Blocker (S1) | Lesen, Bauen und Schreiben des Archivs sind ein Schritt; eine Veranstaltung wird nur gelöscht, wenn ihr Archiv geschrieben ist | `theArchiveHasWhatTheSyncJustBrought` |
| `allowInBooklet` suchte die Kopplungen vor der Transaktion (erste, W1) | Später, sofort behoben | derselbe Umbau | `switchingOnReachesACouplingThatJustCame` |
| Der Satz in `docs/sync.md` über unveränderte Formularfelder war zu weit gefasst; die Bedingung für OP-102 fehlte; Wartezeit der Oberfläche während des Abgleichs | Später | `docs/sync.md` berichtigt, OP-102 ergänzt, OP-111 neu | OP-102, OP-108, OP-111 |

**Ursache:** Die Klasse „vor der Transaktion gelesen“ hatte ich nach Runde 13 nur dort geschlossen, wo ich sie fand. Jetzt beginnen alle Funktionen von `DataService`, `DocumentService` und `Practice`, die lesen und dann schreiben, ihre
Transaktion vor dem ersten von beidem (rund 75 Funktionen), und die neue Regelprüfung `check_one_step` lehnt eine ohne ab (acht Gegentests). Was sie nicht sieht, steht in `tools/dev/check-rules.py`. Dabei fiel auch auf: Abhaken eines
gerade gelöschten Punkts meldete Erfolg (`aPointDeletedJustNowIsNotTicked`). Wer früh zurückkehrt, ohne geschrieben zu haben, lässt den äußeren Schritt unberührt (`anEarlyReturnLeavesTheBatchAroundItAsItWas`).

**Frische Gegenprüfung** durch denselben Agenten auf `e7bed280`: im Umbau kein Blocker. Zwei Verluste bei Veranstaltungen, beide auch auf `main`:

| Fall | Einstufung | Stand | Nachweis |
|---|---|---|---|
| Zwei Veranstaltungen mit gleichem Datum, gleicher Zeit und gleichem Titel teilten sich einen Archiveintrag, das erste Programm war weg; ebenso beim erneuten Archivieren nach einer Änderung | Im Zweifel Blocker (S1) | behoben: rot `ad8f5083`, grün `9da48263` | `noProgrammeReplacesAnotherInTheArchive` |
| Wird ein Schüler gelöscht, fehlen seine Stücke in vergangenen Programmen und in einem späteren Archiv der Veranstaltung | S1, wie auf `main` | Nutzerentscheidung 28.12.2026: In vergangenen Programmen bleiben Stück und Name stehen; kommt in den eigenen PR nach dem Merge | OP-113 |

Außerdem behoben: Ein einzelner nicht lesbarer Datensatz bricht das Archivieren ab (`aSingleRecordThatCannotBeReadStopsArchiving`, `anEventIsNotArchivedWithAFailedRead`), ein gescheiterter Abschluss hat einen Fehlertext
(`failedBatchCommitRollsBack`), ein inzwischen gelöschter Schüler wird nicht gekoppelt (`aStudentDeletedMeanwhileIsNotCoupled`), und die Veranstaltungsseite sagt, was nicht geklappt hat. OP-112 ist neu auf der Liste.

## Review-Runde 15

Beide Reviews auf `8a0dff1a` (Code `9da48263`): **kein Blocker**, ein gemeinsamer Punkt für später. Am Code bestätigt.

| Befund | Einstufung | Stand |
|---|---|---|
| Wird dieselbe, unveränderte Veranstaltung nach einem Jahreswechsel, einem Update oder in einer anderen Sprache noch einmal archiviert, entsteht ein zweiter gleicher Eintrag: Der Vergleich nimmt die ganze Seite samt Fußzeile und Beschriftungen. Es geht nichts verloren. Dazu: Ein Lesefehler bei einem vorhandenen Eintrag führt zu einem weiteren statt zum Abbruch (beide) | Später | OP-114, eigener PR nach dem Merge |

## 5. Läufe

Stand der Runde 15: Code-Commit `9da48263`; danach nur Prüfunterlagen, Dokumente und ein angepasster Sabotagefall. Die Tests der Schüler-App liefen auf `3e25ed1e`, ihr Code ist seitdem unverändert. (Runde 1: `d6f6106e`, Runde 2: `e65b0c91` mit 79 und 306, Runde 3: `7f9572bb` mit 110 und 306,
Runde 4: `cd9b3976` mit 136 und 306, Runde 5: `e098b7ee` mit 153 und 306, Runde 6: `119498cf` mit 163 und 306, Runde 7: `735b3b94` mit 187 und 306, Runde 8: `8d4fd6ac` mit 201 und 306, Runde 9: `c56424c2` mit 214 und 306, Runde 10: `6c90c081` mit 236 und 306, Runde 11: `f2d4f2c3` mit 245 und 306, Runde 12: `b0beb1a7` mit 256 und 306, Runde 13: `37f05e23` mit 258 und 306, Runde 14: `5fd7b0e1` mit 267 und 306 erkannten Gegenproben, jeweils alle.)

- **Lokal:** `tools/dev/check-all.sh` grün: Regeln mit 110 Gegentests, 16 Testprogramme, 29 UI-Fälle je Handy (390 × 844) und breit (1280 × 800). Schüler-App (`tools/dev/student-test.sh`):
  `tst_booklet` 14, `tst_teacherside` 26, `tst_studentapp` 58, alle grün.
  Das lokale Programm (Qt 6.4 ohne Bildschirm) stürzte in dieser Runde nicht ab. Die zwei am 27.12. gefangenen Abstürze haben denselben Stapel, ganz in Qt, beim Zeichnen von Formen ohne Grafikkarte, nicht in Qupil (OP-100).
- **Sabotage Phase 4:** 278 von 278 erkannt, in einem Lauf auf `9da48263` (`.qupil-wissen/pruefberichte/2026-12-24-phase-4-sabotage.txt`).
- **Sabotage Phase 3:** 306 von 306 erkannt auf dem Code von `9da48263`: 305 im vollen Lauf. „R3 refused preparation leaves no card“ schlug dort nicht mehr an, weil der eingebaute Fehler nach dem Umbau keine Wirkung mehr hat (der ganze Ablauf ist ein Schritt); der Fall legt die Karte jetzt vor diesem Schritt an und wird einzeln wiederholt erkannt (`7b056cb5`; beide Ausgaben in `.qupil-wissen/pruefberichte/2026-12-24-phase-3-sabotage-phase-4.txt`).
- **CI:** auf `9da48263` Linux, Windows, macOS, Sanitizer und Android der Lehrer-App grün; auf `8a0dff1a` (derselbe Code, danach nur Unterlagen) auch iOS, damit alle Plattformen.
  Die Schüler-App auf `a224df5e`, ihr Code ist seitdem unverändert: Linux, Android-Emulator, iOS-Archiv und der iPhone-Simulator.

**Nicht geprüft:** echte Geräte, die echte Nextcloud der Musikschule, das Zusammenspiel beider Apps von Hand: im Testmodus schreibt Qupil mit Absicht nichts in
die Nextcloud (`BookletService::available`).

## 6. Fragen an die Reviewer

1. Bitte prüft den ganzen neuen Code in der Tiefe, nicht nur diese Fragen.
2. S4: Gibt es einen Weg, auf dem Privates, ein Unterrichtstitel oder Daten eines anderen Schülers in `heft.qupil` oder `heft2.qupil` kommen?
3. Kann eine Antwort in einer falschen Runde landen oder verloren gehen, auch wenn Dateien in anderer Reihenfolge, nur einmal oder gar nicht lesbar ankommen?
4. Verhält sich das bisherige Heft auf echten Daten irgendwo anders als auf `main`?
5. Sind die Übetage bei zwei Unterrichten richtig? Bei der Lehrkraft zählen sie je Unterricht ab dessen letzter Stunde (Entscheidung B vom 24.12.2026), die App fragt ab der älteren, auch wenn die mehr als zwei Wochen zurückliegt.

## Bewusst akzeptiert

- Liegt die Stunde länger zurück, zeigt die App zwei Wochenzeilen: die laufende Woche und die davor (Wochen ab dem Tag der Stunde), also 8 bis 14 Tage rückwärts; die Lehrkraft sieht alle gemeldeten Tage.
- Schüler-Apps von vor Format 2 kennen nur eine Zeit für die ganze Antwort. Dort bringt die neuere Antwort wie bisher alle Teile mit, bis die App aktualisiert ist.
- Neben einem älteren Qupil der Lehrkraft bleiben im bisherigen Heft seltene Fälle, in denen ein Teil zu jung eingeschätzt wird oder Zurückgenommenes wieder erscheint; sie enden mit der Aktualisierung.
- Eine Aufgabe, nach der keine Runde fragt, steht im bisherigen Heft nur zum Lesen. Nicht aktualisierte Schüler-Apps bieten dort trotzdem eine Auswahl an; Qupil nimmt sie nicht an.
- Das bisherige Heft (echte Daten bis Phase 6) trägt eine Zeit je Antwort: Eine offline gegebene Antwort kann bis zum Senden hinter einem neueren Heft verschwinden, wie auf `main`.
- Das Beispiel in der Schüler-App zeigt schon Format 2, echte Schüler sehen es ab Phase 6. Steht im Testtext.

## Offene Punkte

- OP-10 | Stand: erledigt | Nachweis: `anUnreadableClosingLeavesTheFiles`, `aBrokenChainLeavesTheFiles`, `coupledAfterLessonsWithoutTasks`, `bothFilesOrNone`, `theStudentsFolderWithTheTaskModel`
- OP-11 | Stand: erledigt | Nachweis: `withoutTheNewBookForAWhile`, `goodbyeWaitsForTheCloud`, `anAnswerFromBeforeTheUpdate`, `newBookBeforeTheOldOne`, `newBookOnAnOldNextcloud`, `theBookOfOldStudentApps`, `addedAfterALessonWithoutTasks`
- OP-12 | Stand: erledigt | Nachweis: `theTeacherSeesTheRunningRound`
- OP-13 | Stand: erledigt | Nachweis: `everyOrderOfTheAnswersIsTheSame`, `whatIsKnownKeepsItsAge`, `aRepeatedWordKeepsItsAge`, `aWordIsSaidOnce`, `answersBelongToTheirRound`, `uiSectionsPerLesson`, UI `idea-demo`
- OP-57 | Stand: erledigt | Nachweis: `onlyWhatBelongsToTheStudent`, `nothingPlannedLeaves`, `pausedBeforeItWasGiven`, `givenStaysGiven`, `whatBecamePrivateNoLongerGoesToTheStudent`, `nothingPrivateLeaves`
- OP-85 | Stand: erledigt | Nachweis: `aFolderWithoutItsKeyFile`, `aNewerKeyFileIsNotBroken`
- OP-86 | Stand: erledigt | Nachweis: `startingOverSaysWhereTheOldFolderIs`, `aFolderWithoutItsKeyFile`
- OP-87 | Stand: erledigt | Nachweis: `aWrittenLessonIsNoPreparation`
- OP-89 | Stand: erledigt | Nachweis: UI `reminders-many`
- OP-81 | Stand: erledigt | Nachweis: ohne eigenen Test, es geht um die Läufe selbst (siehe unten), Commit `e1525c7d`
- OP-103 | Stand: verschoben | Grund: Entscheidung des Nutzers vom 28.12.2026, eigener PR direkt nach dem Merge
- OP-108 | Stand: verschoben | Grund: Entscheidung des Nutzers vom 28.12.2026, derselbe PR
- OP-110 | Stand: verschoben | Grund: Entscheidung des Nutzers vom 28.12.2026, derselbe PR
- OP-112 | Stand: verschoben | Grund: dem Nutzer am 29.12.2026 mit der Merge-Frage für denselben PR vorgelegt
- OP-113 | Stand: verschoben | Grund: Entscheidung des Nutzers vom 28.12.2026 (Variante A), derselbe PR
- OP-114 | Stand: verschoben | Grund: dem Nutzer am 29.12.2026 mit der Merge-Frage für denselben PR vorgelegt

**OP-81 (Testläufe auf `main`):** Auf Wunsch des Nutzers am 25.12. neu gestartet, beide auf `76bb3820`: Oberflächentest unter Linux, Windows und macOS grün (Lauf 51630724347; rot ist dort nur der
Hilfsjob für den Bildvergleich wegen einer veralteten Paketliste, mit `e1525c7d` behoben), iPhone-Simulator grün (Lauf 51630727529). Damit ist der Nachweis da.

## Abgleich mit den Leitlinien

Vorlage für den Prüfauftrag: `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md`.

| Schlüssel | Regel | Wie erfüllt | Nachweis |
|---|---|---|---|
| `A-4.6.1` | Erst suchen, dann bauen | Format 1 aus Format 2 gemacht, gemeinsamer Rahmen `bookletFrame`; `src/shared/BookletInbox.cpp`, `BookletService`, `recordFeedback` und die Karten der Schüler-App erweitert statt neu | `src/app/DataServiceBooklet.cpp`, `student/qml/components/TaskCard.qml` |
| `A-4.6.2` | Datenpfade zuerst mit Test | Rot vor Grün je Paket (§3), Sabotageliste der Phase, auch für die Tests der Schüler-App | rot `f3fc9ad4`, `d3cfbfb9`, `84fb8695`, `b4da0efa`, `8bb3f674`, `80d03d47`, `57e71f2a`, `c28c6c85`, `073cc844`, `b1d45efc`, `40dc7b22`, `6469abe4`, `401252f7`, `08721b59`, `c4ae8641`, `24702c02`, `1478db40`, `3c5be380`, `6df0d8b9`, `68ccfe5c`, `26e3b683`, `690e1197`, `18ac4972`, `355c86ca`, `e20de17e`, `998bc300`, `cc6db81e`, `c9ee7500`, `d3d69e18`, `6a578124`, `a4e32ebd`, `9ecfc426`, `f537cc18`, `c8e42786`, `3b6f7b18`, `58e599ce`, `c5458ccc`, `70d16368`, `0c2f0731`, `ad8f5083`; `tools/dev/sabotage-phase-4.json` |
| `A-4.6.3` | Auswirkung in der PR-Beschreibung | PR nach Vorlage | `.github/pull_request_template.md` |
| `A-4.6.4` | Regelprüfung grün | Streng, mit Gegentests, in jedem Commit | `tools/dev/check-rules.py`, `tools/dev/test_check_rules.py` |
| `A-4.6.5` | Prüfschleife vor „fertig“ | §5 | `tools/dev/check-all.sh` |
| `A-UI` | Oberflächentest je neuer Funktion | Übetage und Schalter bei der Lehrkraft, viele Erinnerungen; in der Schüler-App Beispiel, Abschnitte, Übetage, Klappen | UI `practice-student-days`, `reminders-many`; `uiExampleAndFeedback`, `uiSectionsPerLesson` |
| `A-S1` | Kein Datensatz verloren | Antworten werden nur ergänzt, nie überschrieben, je Teil mit eigener Zeit; Dateien des Schülers gehen erst, wenn alles gespeichert ist und nichts nur in ihnen steht; ein nicht lesbarer Stand schreibt nichts; „neu beginnen“ behält den Ordner und nennt ihn | `everyOrderOfTheAnswersIsTheSame`, `inboxDeletesOnlyWhatIsReplaced`, `inboxKeepsTheOnlyFileOfAWord`, `whatIsKnownKeepsItsAge`, `answersGoToTheirRound`, `aBrokenChainLeavesTheFiles`, `startingOverSaysWhereTheOldFolderIs` |
| `A-S2` | Schemaänderungen ergänzend | Drei Felder nur in Schema 9 (Testmodus); Schema 8 unverändert. Im Textfeld task.feedback steht zusätzlich partTimes; ein älteres Qupil liest es nicht und kommt damit zurecht. Das Heft von heute bekommt feedbackTimes dazu, eine ältere Schüler-App sieht es nicht | `v8SchemaHasNoV9Columns`, `feedback`, `nothingOfAQupilOfBeforeIsNoWord` |
| `A-S3` | Abgeschlossene Stunden unverändert | Abschlüsse werden nur gelesen; der Filter für den Schüler ändert sie nicht | `whatBecamePrivateNoLongerGoesToTheStudent` |
| `A-S4` | Nichts Privates nach außen | Eine Quelle für beide Dateien, gefiltert nach dem, was jetzt privat, geplant oder Entwurf ist und wem es gehört; Titel des Unterrichts gehen nie hinaus | `nothingPrivateLeaves`, `onlyWhatBelongsToTheStudent`, `nothingPlannedLeaves`, `pausedBeforeItWasGiven`, `cardsOfTwoLessons` |
| `A-S5` | Fremde Dateien löschen nichts | Fremder Schlüssel und unsinnige Werte bleiben liegen oder zählen nicht; eine beschädigte Datei ersetzt keine gute; eine neuere Schlüsseldatei gilt nicht als kaputt | `inboxDeletesOnlyWhatIsReplaced`, `inboxAnswersAndDays`, `aNewerKeyFileIsNotBroken` |
| `A-4.7-Code` | Prüfauftrag über den ganzen Code | §6 Punkt 1 und der Prüfauftrag nach Vorlage | `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md` |
| `A-4.7-OP` | Offene Punkte genannt | Abschnitt „Offene Punkte“; neu OP-90 (Phase 7) und OP-91 bis OP-102, OP-104 bis OP-107 und OP-109 (Phase 6), OP-111 (Phase 6), OP-103, OP-108, OP-110, OP-112, OP-113 und OP-114 (eigener PR) | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Zusagen` | Zusagen mit Absicherung | Jede Zusage hat Test oder Listeneintrag | `tools/dev/test_check_rules.py`; OP-81, OP-90, OP-91, OP-92, OP-93, OP-94, OP-95, OP-96, OP-97, OP-98, OP-99, OP-100, OP-101, OP-102, OP-103, OP-104, OP-105, OP-106, OP-107, OP-108, OP-109, OP-110, OP-111, OP-112, OP-113, OP-114 in `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Fälle` | Fünf Fälle vor dem Review | §4 | `answersGoToTheirRound`, `practiceDaysSinceTheLesson` |
| `A-4.7-Reparatur` | Zeitpunkt- und Gegner-Gegenprobe | Befunde der Vorprüfung und der Runden 1 bis 14 mit Test vor der Reparatur und Sabotagefällen „P4 V“ und „P4 R1“ bis „P4 R15“ | `coupledAfterLessonsWithoutTasks`, `aClockPutBackLosesNoAnswer`, `whatADeviceDidNotSayStays`, `eachPartOfAnAnswerHasItsTime`, `everyOrderOfTheAnswersIsTheSame`, `inboxKeepsTheOnlyFileOfAWord` |
| `A-4.7-Runden` | Review-Runden mit festem Ende | Runde 1 mit 5 verschiedenen Blockern, Runde 2 mit 8, Runde 3 mit 6, Runde 4 mit 4, Runde 5 mit 2, Runde 6 mit 2, Runde 7 mit 3, Runde 8 mit 3, Runde 9 mit 1, Runde 10 mit 1, Runde 11 mit 1, Runde 12 mit 1, Runde 13 mit 1, Runde 14 mit 1, Runde 15 ohne, alle repariert (Abschnitte „Review-Runde 1“ bis „Review-Runde 14“); Leitplanke B und Regel Y gelten; Merge nur mit Freigabe des Nutzers | `.qupil-wissen/themen/qupil2-entwicklungsleitlinien.md` |
| `A-4.8` | Grundriss geprüft | Der zweite Fehler derselben Art („vor der Transaktion gelesen“) ist an der Ursache behoben, nicht an der Stelle; der größere Umbau (`DataService`, `StudentDetail.qml`) steht als eigener Aufräumschritt vor Phase 5 im Arbeitsplan (Nutzerentscheidung 28.12.2026) | `tools/dev/check-rules.py`, `.qupil-wissen/themen/qupil2-roadmap-aufgaben.md` |
