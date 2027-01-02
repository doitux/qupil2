# Prüfbericht: Gerät aus einer Systemsicherung, Restpunkte aus Prüfrunde 11, lokale Werkzeuge mit Qt 6.8

Datum: 02.01.2027. Branch `fix/device-from-a-backup`, Basis `main` (dort ist PR #33 gemergt). Auftrag: OP-117 (Entscheidung des Nutzers vom 29.12.2026, Variante A), OP-127 (Entscheidung vom 01.01.2027), dazu der Umstieg der lokalen Werkzeuge auf Qt 6.8.3 (Wunsch vom 29.12.2026). Stand: nach den Reparaturen aus Prüfrunde 1, vor Prüfrunde 2.

**Dieser PR ändert Wege auf echten Daten (Schema 8).** Das Schema und das Format des Abgleichs bleiben gleich; neu ist sind zwei Schlüssel in `meta`, die nicht abgeglichen werden (`device_mark`, `sent`).

## 1. Was sich ändert

- **Ein Gerät aus der Systemsicherung eines anderen ist ein eigenes Gerät (OP-117).** Bisher kam mit den Daten auch die Gerätekennung mit. Beide Geräte vergaben dann dieselben Nummern, und jedes hielt die Änderungen des anderen für bekannt: Was auf dem neuen vor dem ersten Abgleich geschrieben wurde, kam nirgends an, und was das alte nach der Sicherung schrieb, fehlte auf dem neuen. Jetzt merkt Qupil es beim Start und gibt den Daten eine neue Kennung. Der Nutzer sieht davon nichts.
- **Dasselbe für einen älteren Stand desselben Geräts**, auch wenn nur die Datendatei zurückgeholt wurde (Dateiversionsverlauf, Time Machine).
- **Einmal nach dem Update bekommt jedes Gerät eine neue Kennung.** Ein älteres Qupil hat nicht festgehalten, zu welchem Gerät die Daten gehören. Ob sie schon einmal umgezogen sind, lässt sich also nicht sagen. Die bisherige Kennung bleibt als eigene bekannt, noch nicht Abgeglichenes geht weiter an alle, und der alte Eintrag verschwindet aus der Geräteliste.
- **Solange nicht feststeht, dass die Kennung zu diesem Gerät gehört, wird nichts geschrieben und nichts abgeglichen.** Das kommt nur vor, wenn sich die Daten nicht beschreiben lassen, etwa bei vollem Speicher; jedes Speichern und jeder Abgleich versucht es neu.
- **OP-127, zwei Kleinigkeiten ohne Verlust:** Ein neues und ein schon vorhandenes Stück in einer anderswo gelöschten Veranstaltung: Die Reihenfolge der Auswahl spielt keine Rolle mehr. Eine Aufgabe, die auf einem anderen Gerät abgehakt wird, während das Fenster der nächsten Stunde offen ist, bleibt abgehakt in ihrer Stunde. Die Kopie eines anderen in einer anderen Stunde behält dort ihren Platz. Die beiden übrigen Teile von OP-127 bleiben bewusst, wie sie auf `main` sind: Im Zweifel kommt ein anderswo gelöschter Schüler einmal zu oft zurück, mit Meldung.
- **Mitgefunden:** Aufgaben, die aus einer früheren Stunde mitkommen, standen im Aufgabenfenster in umgekehrter Reihenfolge; jetzt so, wie sie gegeben wurden.

## 2. Wie es gebaut ist

- `DeviceMark` legt neben die Daten eine zufällige Marke (Datei `device-mark`), dazu einen Hash dessen, was nur dieses Gerät hat (`ThisDevice::id`: iOS `identifierForVendor`, Android `ANDROID_ID`, sonst die Kennung des Rechners). Auf iOS und macOS ist die Datei von Sicherungen ausgenommen; das wird bei jedem Start neu gesetzt. Fehlt die Datei oder nennt sie ein anderes Gerät, entsteht eine neue Marke. So greifen zwei Merkmale, falls eines versagt (Umzug direkt von Handy zu Handy).
- `Database::belongTo` ist die eine Stelle, die entscheidet: Die Datenbank hält fest, zu welcher Marke sie gehört. Passt es nicht, bekommt sie in derselben Transaktion eine neue Kennung (`Database::resetDeviceId`, der vorhandene Weg nach einer geladenen Sicherung).
- **Ein Versprechen an einer Stelle:** Nummeriert und gesendet wird nur unter einer Kennung, die zu diesem Gerät gehört. `Database::transaction` und der Abgleich fragen `Database::isSettled`; das gilt für jede Verbindung des Programms. Scheitert der Wechsel, versucht ihn `Database::settle` vor jedem Speichern und vor jedem Abgleich neu. Eine Verbindung, die noch die alte Kennung gelesen hat, schreibt und sendet nichts mehr.
- `AppController::belong` ordnet die Daten nach jedem Öffnen oder Ersetzen zu, bevor jemand schreiben kann; die Daten des Testmodus bleiben außen vor.
- **Eine Nummer, die das Gerät verlassen hat, wird nie neu vergeben.** `Store::changesOf` ist der eine Weg nach draußen. Bevor die Änderungen hinausgehen, hält er Nummer und Zeit der letzten in den Einstellungen fest, je Kennung (`DeviceMark::noteSent`). Kennen die Daten genau diese Änderung nicht, sind sie ein älterer Stand und bekommen eine neue Kennung.
- **Was noch nie gesendet wurde, geht mit der neuen Kennung** (`Database::giveNewDeviceId`, Schlüssel `sent` in `meta`). So bleibt unter der alten keine Nummer liegen, die ein anderes Gerät noch einmal vergeben könnte. Haben die Daten eines älteren Qupil nichts festgehalten, bleibt alles bei der alten.
- So kann dieselbe Änderung unter zwei Kennungen ankommen. Zusammengeführt wird wie immer (bei gleicher Zeit zählt überall die größere Kennung). Ist es eine Löschung dieses Geräts, hält es für sich fest, dass es selbst gelöscht hat (`Store::deletedHere`); nur wer gelöscht hat, holt zurück.
- Kann die Marke nicht geschrieben werden, bekommen die Daten die neue Kennung trotzdem. Sie gilt dann für diesen Lauf des Programms, danach nur, wenn sie nie benutzt wurde: Eine Sicherung könnte sie mitgenommen haben.
- Kommt die Kennung von einem anderen Gerät, bleibt dessen Eintrag in der Geräteliste; sonst geht der alte Eintrag.
- **Werkzeuge:** `tools/dev/qt68.sh` richtet einmal ein Ubuntu 25.04 mit Qt 6.8.3 ein und führt Befehle darin aus; `local-build.sh` baut den Stand unverändert. Ein Absturz ist jetzt ein Fehler und wird nicht wiederholt. Bau, Tests und Sabotage sperren sich gegenseitig.

## 3. Tests zuerst

Rot `2061409e` und `159e2e98`, nach der Vorprüfung `0b43d29b` und `64660be7`, nach Prüfrunde 1 `fe6a672e`, nach den Gegenprüfungen ihrer Reparatur `867377cb`, `75b73d0a` und `5a923c74`.

**Ein Test hing am Datum (`2abe4c99`):** `programmesPastAndToCome` stellte die Uhr auf den 29.12.2026, die Uhr der Daten lief aber schon mit dem echten Tag und geht nie zurück. Ab dem 02.01.2027, dem Tag seiner zweiten Veranstaltung, schlug er fehl, auch auf `main`. Die App ist richtig. Seine Tage zählen jetzt ab heute. Alle Datentests liefen zur Suche nach weiteren Fällen mit vorgestellter Uhr (05.01. und 15.06.2027), der Test selbst mit fünf Tagen bis 2028.

## Vorprüfung durch einen frischen Agenten

Ein frischer Agent hat den Stand mit `7667bb5d` gelesen, ohne zu bauen: 2 Blocker im Zweifel (S1, beide auch auf `main`), kein sicherer, dazu 6 kleinere Befunde.

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Nur die Datendatei wird aus einer älteren Sicherung zurückgeholt, die Marke bleibt liegen: wieder dieselben Nummern | im Zweifel S1, auch auf `main` | die letzte eigene Nummer steht außerhalb der Daten | `anOlderDataFileOfThisDevice` |
| Zwei Geräte haben vor dem Update schon unter gleicher Nummer geschrieben | im Zweifel S1, auch auf `main` | nicht nachträglich zu heilen; ab dem Update richtig | OP-128 in `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| Die Marke kann nicht geschrieben werden: Das neue Gerät behielt die fremde Kennung | Später, sofort behoben | neue Kennung auch ohne Marke, einmal | `noRoomForTheMark` |
| Eine Sicherung ist geladen, die Einrichtung noch offen: noch keinem Gerät zugeordnet | Später, sofort behoben | sofort nach dem Ersetzen | `aLoadedBackupBelongsToThisDeviceAtOnce` |
| Ein Bau während eines Sabotagelaufs konnte alten Code prüfen | Später, sofort behoben | Sperre für alle Werkzeuge | `tools/dev/local-build.sh`, `tools/dev/sabotage.py` |
| Die Umgebung mit `rm` zu löschen hätte den Arbeitsordner mitgenommen | Später, sofort behoben | `--remove` hängt erst aus | `tools/dev/qt68.sh` |
| Geräteliste nach dem Update, alte Angaben in Unterlagen | Später, sofort behoben | Text | `docs/sync.md` |
| Die WLAN-Kennung kommt mit der Sicherung mit | Später, kein Verlust | Entscheidung des Nutzers nötig | OP-128 in `.qupil-wissen/themen/qupil2-offene-punkte.md` |

Zweiter Durchgang über die Reparaturen, wieder nur gelesen: 1 Blocker im Zweifel (S1), 5 kleinere Befunde.

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Zweimal nacheinander eine ältere Datei zurückgeholt: Beim zweiten Mal wurde sie nicht bemerkt, weil nur die letzte Kennung einen Wert hatte | im Zweifel S1, in diesem Zweig entstanden | je Kennung ein Wert | `anOlderDataFileOfThisDevice` |
| Scheiterte der Wechsel einmal, war der Hinweis überschrieben | Später, sofort behoben | der Wert sinkt nie | `anOlderDataFileOfThisDevice` |
| Eine zurückgenommene Änderung führte zu einer unnötigen neuen Kennung | Später, sofort behoben | nur was im Protokoll steht, zählt | `anOlderDataFileOfThisDevice` |
| Daten eines älteren Qupil behielten ohne Platz für die Marke ihre Kennung | Später, sofort behoben | sie gelten immer als neu, einmal | `noRoomForTheMark` |
| `qt68.sh --remove` konnte bei doppelter Einhängung den Arbeitsordner löschen | Später, sofort behoben | Sperre, Schleife, Prüfung vor dem Löschen | `tools/dev/qt68.sh` |
| Angaben in Bericht und Liste ungenau | Später, sofort behoben | Text | `.qupil-wissen/themen/qupil2-offene-punkte.md` |

## Prüfrunde 1 (Stand `7fd53a15`): nicht bestanden

ChatGPT nannte 4 Blocker und 2 spätere Punkte, DeepSeek 2 Blocker (beide deckungsgleich mit ChatGPT) und 4 spätere. Alle wurden am Code nachgeprüft; einer trifft nicht zu. Die drei Blocker zur Kennung hatten eine gemeinsame Ursache: Ob sie zu diesem Gerät gehört, wurde einmal beim Start geklärt, aber nirgends verlangt. Repariert wurde deshalb diese eine Stelle (§2), nicht jeder Fall für sich.

| Fund | Von | Einstufung | Reparatur | Nachweis |
|---|---|---|---|---|
| Scheitert der Wechsel der Kennung, geht es unter der fremden weiter | beide | Blocker, S1 | kein Schreiben, kein Abgleich, neuer Versuch | `aFailedDeviceIdChangeDoesNotAllowWritingOrSyncing` |
| Eine Kennung ohne Marke galt als neu, auch wenn sie benutzt und mitgesichert war | ChatGPT | Blocker, S1 | neu nur in diesem Lauf oder unbenutzt | `aBackupMadeWithoutADeviceMarkGetsAnotherId` |
| Die letzte Nummer wurde nur vor und nach einem Abgleich festgehalten | beide | Blocker, S1 | festgehalten, bevor etwas hinausgeht | `aChangeSentDuringAnInterruptedSyncIsNeverNumberedAgain` |
| `isAsBefore` hielt einen Wert für bekannt, den das löschende Gerät nie gesehen hatte; nach dem Verdichten fehlte der Vergleich ganz | beide | Blocker, S1 | entfernt, wie auf `main` | `aValueNeverKnownToTheDeleterBringsTheStudentBack` |
| Ein Gerät ohne eigenes Merkmal vertraute einer fremden Marke | DeepSeek | Später, sofort behoben | zählt als anderes Gerät | `theMarkOfThisDevice` |
| `check-all` ohne Tests galt als bestanden | ChatGPT | Später, sofort behoben | Tests immer gebaut, keine Tests ist ein Fehler | `tools/dev/check-all.sh`, `tools/dev/local-build.sh` |
| Ein Sabotagelauf ohne Fälle oder mit schon rotem Test galt als Erfolg | DeepSeek | Später, sofort behoben | Abbruch; der Test muss vorher grün sein | `tools/dev/test_sabotage.py` |
| Ein ganz kopiertes System ist nicht zu unterscheiden | ChatGPT | Später | bekannte Grenze | OP-128 (5) in `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `addToProgramme` nehme ein gelöschtes Stück | DeepSeek | trifft nicht zu | `DataService::get` gibt für Gelöschtes nichts zurück | `aNewPieceAndAnOldOneInADeletedEvent` |

**Gegenprüfungen der Reparatur** durch den frischen Agenten, nur gelesen, je nach einem Schritt:

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Zwei Dateien derselben Kennung, die auseinandergelaufen sind: gleiche letzte Nummer, anderer Inhalt | im Zweifel S1 | Nummer und Zeit; nie Gesendetes geht mit der neuen Kennung | `twoFilesOfOneIdThatWentApart`, `whatWasNeverSentGoesWithTheNewId` |
| Ein laufender Abgleich hatte die alte Kennung schon gelesen | im Zweifel S1 | er schreibt und sendet nichts mehr | `aFailedDeviceIdChangeDoesNotAllowWritingOrSyncing` |
| Umstellung alter Notizen lief ohne Transaktion weiter; ein nicht gespeicherter neuer Schüler schloss das Fenster | Später, sofort behoben | Abbruch; Fenster bleibt offen | `src/app/AppController.cpp`, `qml/editors/NewStudent.qml` |
| Dieselbe Löschung unter zwei Kennungen: Das löschende Gerät wusste nicht mehr, dass es selbst gelöscht hat, und holte niemanden zurück | im Zweifel S1 | das Gerät hält die eigene Löschung fest | `theSameDeletionFromAnotherIdStaysOurs` |
| Eine nicht lesbare Kennung galt als fehlend, ein Fehler beim Vergeben blieb unbemerkt | im Zweifel S1 | die Daten werden nicht geöffnet, mit Meldung | `dataWithoutAnIdAreNotOpened` |
| Daten aus einer Sicherung, die nie abgeglichen waren, galten als fremde | Später, sofort behoben | frühere Kennungen zählen mit | `dataFromABackupAreNoForeignData` |
| Der erste Versuch zur doppelten Löschung (gleiche Zeit, gleicher Wert: der bekannte Schreiber bleibt) konnte Geräte mit verschiedenen Werten enden lassen, wenn eine dritte Änderung dieselbe Zeit trug | im Zweifel S1, nie gemergt | zusammengeführt wird wieder wie auf `main` | `threeChangesOfOneTimeEndAlikeInAnyOrder` |
| Übernahme einer Sicherung: ob die Frage vor dem Zusammenführen notiert war, wurde nicht geprüft | Später, auch auf `main`, sofort behoben | ohne sie keine Übernahme | `aBackupIsNotTakenOverHalfway` |
| Speichern ohne Platz wird abgelehnt, aber nicht überall mit Hinweis; nach „neu beginnen“ auf vollem Speicher bleibt eine leere Datei liegen (die alten Daten liegen gesichert daneben) | Später | Liste | OP-128 (7) in `.qupil-wissen/themen/qupil2-offene-punkte.md` |

Der letzte Durchgang über den Stand `b9e4b2e8` fand keinen Fehler mehr, nur einen fehlenden Test (`aLaterDeletionElsewhereIsNotOurs`, ergänzt) und eine Grenze, die bleibt (OP-128 (6)).

## 4. Läufe

Code-Commit `b9e4b2e8`.

- **`tools/dev/check-all.sh`** auf `a38ceb93` grün: Regeln mit Gegentests, Bau und alle 16 Testprogramme mit Qt 6.8.3.
- **UI-Fälle** auf `a38ceb93`: 44 je Handy und breit, alle grün.
- **Sabotage, nur die neuen und berührten Fälle** (Entscheidung des Nutzers vom 30.12.2026; beide Listen laufen einmal vollständig vor dem Merge): 42 von 42 erkannt, 41 auf `b9e4b2e8` und einer auf `a38ceb93` (dazwischen kam nur ein Test dazu). Ausgabe: `2027-01-02-sabotage-geraet-aus-sicherung.txt`.
- **Schüler-App:** ihre drei Testprogramme einmal mit Qt 6.8.3 grün, auf einem früheren Stand dieses Branches; an ihrem Code ändert dieser PR nichts.
- **CI:** Der Stand der Prüfrunde 1 (`7fd53a15`) war auf allen Systemen grün. Der Lauf des letzten Commits steht im PR.

**Nicht geprüft:** ein echtes iPhone, das aus einer iCloud-Sicherung oder direkt vom alten eingerichtet wird; ein echter Mac aus Time Machine; eine echte Nextcloud. Dass die Datei von Sicherungen ausgenommen ist, prüft der UI-Fall `reset` im iOS-Simulator und auf dem Mac (läuft abends, nicht im PR).

## 5. Fragen an die Prüfer

1. Bitte den ganzen neuen Code in der Tiefe prüfen, nicht nur die genannten Stellen.
2. Gibt es noch einen Weg, auf dem Daten mit der Kennung eines anderen Geräts beschrieben oder abgeglichen werden?
3. Kann ein Gerät ohne Grund eine neue Kennung bekommen, oder immer wieder?
4. Geht beim Wechsel der Kennung etwas verloren, das noch nicht abgeglichen war, auch mit einem älteren Qupil unter den Geräten?
5. Kann ein Gerät dauerhaft am Speichern gehindert sein, obwohl sich seine Daten beschreiben lassen?
6. Kann mit den neuen Werkzeugen ein alter Bau als Prüfung des neuen Codes durchgehen?

## Offene Punkte

- OP-117 | Stand: erledigt | Nachweis: `aDeviceSetUpFromABackupIsAnotherOne`, `theMarkOfThisDevice`, `dataWithoutAMarkGetAnIdOfTheirOwnOnce`, `anOlderDataFileOfThisDevice`, `aFailedDeviceIdChangeDoesNotAllowWritingOrSyncing`, `aChangeSentDuringAnInterruptedSyncIsNeverNumberedAgain`, `twoFilesOfOneIdThatWentApart`, `noRoomForTheMark`, `aLoadedBackupBelongsToThisDeviceAtOnce`, `aMarkThatIsNotNotedChangesNothing`, UI `reset`
- OP-127 | Stand: erledigt | Nachweis: (3) und (4) `aNewPieceAndAnOldOneInADeletedEvent`, `aTaskClosedElsewhereStaysInItsLesson`, `aCopyInALaterLessonKeepsItsPlace`; (1) und (2) bleiben bewusst wie auf `main`, siehe Liste: `aValueNeverKnownToTheDeleterBringsTheStudentBack`

Schon mit PR #32 und PR #33 erledigt, unverändert:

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
- OP-103 | Stand: erledigt | Nachweis: `anEventIsBackWholeInEveryOrder`, `anEventWithoutStudentsIsNoFirstSync`, `aProgrammeWithAPieceOfADeletedStudent`, `aPlanTakenOverLongAgo`, `aLateProgrammeItemBringsTheEventBack`, `aNewLessonAloneBringsTheStudentBack`, `aPointAddedToAPlanThatWasTakenOver`, UI `event-back`, `whatTheArchiveShowsBringsTheStudentBack`, `aLateAnswerBringsTheStudentBack`, `aReminderGivenElsewhereStaysWithoutTheStudent`, `aRenamedStudentKeepsTheirEntry`, `anEditOfWhatWasDeletedComesBack`, `anotherEditComesAfterTheStudentIsBack`, `differentStudentsHaveTheirOwnEntries`, `theEntryOfADeletedStudentIsItsOwn`, `whatCameAfterTheDeletionIsSeen`, `whatBelongsToTheStudentBringsThemBack`, `onlyWhatIsHiddenNowComesBack`, `aLessonTheDeleterDidNotKnowIsSeenHere`, `twoDevicesArchiveTheSameStudent`, `archivedAndDeletedIsOneStep`, UI `student-back`
- OP-108 | Stand: erledigt | Nachweis: `aFormShowsWhatWasChangedElsewhere`, `anInstrumentRentedAnewIsRented`, UI `forms-elsewhere`, `aTimeChangedHereAndElsewhereIsNotMixed`, UI `lesson-elsewhere`, `timesTheLessonFormProposesAreNoChange`, `anUnchangedNoteOrPlanIsNotWritten`, `aFormSendsOnlyWhatItsUserChanged`, `theLessonFormTouchesOnlyWhatItsUserChanged`
- OP-110 | Stand: erledigt | Nachweis: UI `tasks-note-elsewhere`, `theOrderOfTasksIsAChangeOnlyWhenItWasChanged`, `theTaskEditorTouchesOnlyWhatItsUserChanged`, `aTaskDeletedElsewhereWhileItWasChangedStays`, `aDeletedPlanIsNotPostponed`
- OP-112 | Stand: erledigt | Nachweis: `aCouplingThatIsNotSavedLeavesNoLink`
- OP-113 | Stand: erledigt | Nachweis: `whoPlayedIsNamedWhenTheEventIsBack`, `aPastProgrammeKeepsADeletedStudent`, `aPastProgrammeWhenTheStudentComesBack`, `programmesPastAndToCome`, `deletedOnTheDayOfTheEvent`, `whatWasShownIsWrittenIn`, `theListCountsWhatTheProgrammeShows`, `aProgrammeAnOlderQupilLeftBehind`
- OP-114 | Stand: erledigt | Nachweis: `anUnchangedProgrammeAcrossNewYearAddsNoCopy`, `anUnchangedStudentOnAnotherDayAddsNoCopy`

Neu auf der Liste: OP-128 (Phase 6), was bei einem Gerät aus einer Systemsicherung bleibt: die WLAN-Kennung, die Kennung der Schüler-App, früher schon doppelt Nummeriertes, ein Datenordner an zwei Rechnern und ein ganz kopiertes System. OP-100 (Abstürze im lokalen UI-Lauf) bleibt wie geplant bis Phase 6 offen; die lokalen Läufe nutzen jetzt Qt 6.8.3.

## Abgleich mit den Leitlinien

| Schlüssel | Regel | Wie erfüllt | Nachweis |
|---|---|---|---|
| `A-4.6.1` | Erst suchen, dann bauen | Der vorhandene Weg nach einer geladenen Sicherung wird benutzt, kein zweiter gebaut | `src/core/Database.cpp` |
| `A-4.6.2` | Datenpfade zuerst mit Test | Rot vor Grün je Paket (§3), Sabotageliste | rot `2061409e`, `159e2e98`, `0b43d29b`, `64660be7`, `fe6a672e`, `867377cb`, `75b73d0a`, `5a923c74`; `tools/dev/sabotage-phase-4.json` |
| `A-4.6.3` | Auswirkung in der PR-Beschreibung | PR nach Vorlage | `.github/pull_request_template.md` |
| `A-4.6.4` | Regelprüfung grün | Streng, mit Gegentests, in jedem Commit | `tools/dev/check-rules.py`, `tools/dev/test_check_rules.py` |
| `A-4.6.5` | Prüfschleife vor „fertig“ | §4 | `tools/dev/check-all.sh` |
| `A-UI` | Oberflächentest je neuer Funktion | Keine neue Oberfläche; der Fall zum Zurücksetzen prüft Marke und Ausnahme von Sicherungen | UI `reset` |
| `A-S1` | Kein Datensatz verloren | Der Zweck dieses PRs; Kennung und Marke in einer Transaktion, das bisher Geschriebene behält seine Herkunft | `aDeviceSetUpFromABackupIsAnotherOne`, `aFailedDeviceIdChangeDoesNotAllowWritingOrSyncing`, `dataWithoutAMarkGetAnIdOfTheirOwnOnce` |
| `A-S2` | Schemaänderungen ergänzend | nicht anwendbar: Schema 8 und 9 unverändert, nur zwei neue Schlüssel in `meta`, die nicht abgeglichen werden | `v8SchemaHasNoV9Columns` |
| `A-S3` | Abgeschlossene Stunden unverändert | nicht anwendbar: Abschlüsse werden nicht berührt | `whatBecamePrivateNoLongerGoesToTheStudent` |
| `A-S4` | Nichts Privates nach außen | Die Kennung des Geräts wird nie gespeichert oder gesendet, nur ein Hash neben den Daten | `theMarkOfThisDevice` |
| `A-S5` | Fremde Dateien löschen nichts | In der Nextcloud wird nur ein alter Geräteeintrag entfernt, nie eine Änderung; kommt die Kennung erkennbar von einem anderen Gerät, bleibt auch der. Beim ersten Start nach dem Update ist das nicht zu erkennen: Nutzt ein anderes Gerät die Kennung noch, steht sein Eintrag nach dessen nächstem Abgleich wieder da | `dataWithoutAMarkGetAnIdOfTheirOwnOnce` |
| `A-4.7-Code` | Prüfauftrag über den ganzen Code | §5 Punkt 1 und der Prüfauftrag nach Vorlage | `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md` |
| `A-4.7-OP` | Offene Punkte genannt | Abschnitt „Offene Punkte“; neu OP-128 | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Zusagen` | Zusagen mit Absicherung | Jede Zusage hat Test oder Listeneintrag | OP-128 in `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Fälle` | Fünf Fälle vor dem Review | Abschnitte „Vorprüfung durch einen frischen Agenten“ und „Prüfrunde 1“ | `aDeviceSetUpFromABackupIsAnotherOne`, `noRoomForTheMark` |
| `A-4.7-Reparatur` | Zeitpunkt- und Gegner-Gegenprobe | Das alte Gerät läuft weiter oder nicht; vor und nach dem ersten Abgleich; mit und ohne Marke; Sabotagefälle „OP-117“ und „OP-127“ | `aDeviceSetUpFromABackupIsAnotherOne`, `anOlderDataFileOfThisDevice` |
| `A-4.7-Runden` | Review-Runden mit festem Ende | Stand für Runde 2; Leitplanke B und Regel Y gelten; Merge nur nach einer Runde ohne Blocker und mit dem Ja des Nutzers | `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md` |
| `A-4.8` | Grundriss geprüft | Beim zweiten Fehler derselben Art zuerst die gemeinsame Ursache: Eine Stelle entscheidet, zu welchem Gerät die Daten gehören, und alles Schreiben und Senden hängt an ihr; der alte Umbau des Quelltexts für Qt 6.4 ist weg | `src/core/DeviceMark.cpp`, `tools/dev/local-build.sh` |
