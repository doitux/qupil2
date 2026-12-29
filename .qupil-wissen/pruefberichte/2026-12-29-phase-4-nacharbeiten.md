# Prüfbericht Phase 4, Nacharbeiten: nichts Verstecktes nach dem Löschen, Formulare, vergangene Programme

Datum: 29.12.2026. Branch `fix/archive-and-forms`, PR #33, Basis `main` (dort ist PR #32 gemergt). Auftrag: Entscheidungen des Nutzers vom 28.12. und 29.12.2026 (OP-103, OP-108, OP-110, OP-113), dazu OP-112 und OP-114.

**Dieser PR ändert Wege auf echten Daten (Schema 8).** Das Schema und das Format des Abgleichs bleiben gleich.

## 1. Was sich ändert

- **Wieder da statt versteckt (OP-103):** Schreibt ein Gerät etwas zu einem Schüler, den ein anderes inzwischen gelöscht hat, steht der Schüler nach dem Abgleich wieder in der Schülerliste, ohne Unterrichtstermin. Qupil sagt es in einem Fenster. Das gilt für Notiz, Planung, Werk, Aufgabe, Aktivität, Erinnerung, eine Kopplung mit offenem Link und für einen Text, der auf dem anderen Gerät geändert wurde.
- **Archivieren und löschen ist ein Schritt.** Kein Archiveintrag überschreibt mehr einen anderen, auch nicht der eines anderen Geräts.
- **Formulare speichern nur, was der Nutzer geändert hat (OP-108, OP-110).** Das Aufgabenfenster löscht nur, was es gezeigt hat. Gelingt das Speichern nicht, bleibt das Fenster mit dem Getippten offen.
- **Vergangene Programme bleiben vollständig (OP-113):** Stück und Name eines gelöschten Schülers bleiben stehen, auch im Archiv und auch, wenn der Schüler zwischendurch wieder da war. Aus kommenden Veranstaltungen fällt sein Stück weg.
- **Kein Link ohne Kopplung (OP-112), kein doppelter Archiveintrag für ein unverändertes Programm (OP-114).**

## 2. Wie es gebaut ist

- `Store::applyRemote` merkt sich, was nach dem Zusammenführen unsichtbar sein könnte (`mayBeHidden`, in `meta`, also auch über einen abgebrochenen Abgleich). Erst am Ende eines ganzen Abgleichs entscheidet `Store::bringBackHidden`, im Ordner- und im WLAN-Weg. Was ein neues Gerät beim ersten Abgleich bekommt, ist Vergangenheit und bleibt, wie es ist (`beginSync`).
- Die Namen stehen in `meta`, bis sie gezeigt wurden (`takeBroughtBack`, `AppController::tellStudentsBack` nach jedem Abgleich und beim Start).
- **Laufende Nummer:** Damit schreibt der Abgleich erstmals eigene Änderungen dieses Geräts von seiner eigenen Verbindung aus. `Database::nextLocalSeq` liest die Nummer deshalb in der Transaktion aus dem Protokoll; eine doppelte wäre ein Fehler statt eines stillen Verlusts.
- `DocumentService::storeArchive` ist die eine Stelle für neue Archiveinträge; `ArchiveFormat::sameContent` lässt Fußzeile und Archivierungstag außer Acht.
- `DataService::changedFields` vergleicht mit dem Stand beim Öffnen; `Sheet.notSaved` hält das Fenster offen. Die Regelprüfung `check_forms` verlangt beides von jedem Formular.
- `DataService::keepProgrammes` trägt ein vergangenes Programm beim Löschen des Schülers einmal fest ein: genau das, was es zeigte (`programmeRow` dient dem Anzeigen und dem Eintragen), als `external_piece` mit fester Kennung aus dem Programmpunkt, damit zwei Geräte es nur einmal eintragen. Der Programmpunkt behält seine `piece_id` und gilt deshalb nicht als „extern“. Vergangen ist auch, was heute schon begonnen hat. Aus einem kommenden Programm wird das Stück ausgeblendet und nicht gelöscht, oder es zeigt auf die Kopie eines anderen Mitspielers; nur ohne Datum wird der Punkt entfernt. Der erste Anlauf verglich Löschzeiten; nach dem zweiten Fund daran ist er ersetzt (Leitlinien §4.8, Punkt 2).

## 3. Tests zuerst

Rot `5bfb5436`, `e14e3ff7`, `f66618eb`, `0de7acd6`, `a2ba7c94`, `16ac6083`, `3215692a`; grün `a2c19ed0`, `eefbf52b`, `874e9ed4`, `5c7901a1`, `c0a14463`, `78c49839`, `8f6cd5d5`. Gegenproben „P4 N …“ in `tools/dev/sabotage-phase-4.json`.

## Vorprüfung durch einen frischen Agenten

Ein frischer Agent hat den Stand mehrmals geprüft, nach jeder Reparatur neu: 6 Blocker (einer sicher, fünf im Zweifel) und 11 kleinere Punkte, alle behoben. Bekannte Grenzen stehen in OP-115 und OP-116, ein Fund auf `main` in OP-117.

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Zwei Verbindungen vergaben dieselbe laufende Nummer; die nächsten Speicherungen nach einem Zurückholen erreichten kein anderes Gerät | Blocker (S1), in diesem Zweig entstanden | Nummer aus dem Protokoll, eigene Änderungen ohne `OR IGNORE` | `ownChangesFromTwoConnectionsAllCount` |
| Ein geänderter Text im Schülerformular, Aktivitäten, Erinnerungen und Kopplungen holten den Schüler nicht zurück | Blocker im Zweifel (S1) | gehören zur Suche | `whatBelongsToTheStudentBringsThemBack` |
| Kam der Schüler zurück, fehlten Stück und Name im alten Programm, nach dem zweiten Löschen der Name | Blocker im Zweifel (S1) | das vergangene Programm wird beim Löschen fest eingetragen | `aPastProgrammeWhenTheStudentComesBack` |
| Wer vor dem Tag gelöscht wurde, stand nach dem Tag doch im Programm | Blocker im Zweifel (gegen die Entscheidung vom 28.12.) | der Tag des Löschens entscheidet | `programmesPastAndToCome` |
| Eine Planung blieb versteckt, wenn der Schüler schon aus anderem Grund zurück war | Blocker im Zweifel (S1) | es zählt, wer zu Beginn gelöscht war; laufende Unterrichte enden | `whoComesBackComesWithEverything` |
| Am Tag der Veranstaltung gelöscht (abends nach dem Vorspiel): Stück und Name fehlten endgültig | Blocker im Zweifel (S1) | was heute begonnen hat, ist vergangen; ein kommender Punkt mit Datum wird nur ausgeblendet | `deletedOnTheDayOfTheEvent` |
| Eingetragen wurde die Kopie des Schülers statt des gezeigten Stücks; zwei Geräte trugen doppelt ein; das Entfernen einer anderen Kopie nahm den Eintrag mit | Später, sofort behoben | eine Funktion für Anzeigen und Eintragen, feste Kennung | `whatWasShownIsWrittenIn` |
| Die Veranstaltungsliste zählte ausgeblendete Stücke mit; ein Punkt ohne bekannte Veranstaltung wurde entfernt | Später, sofort behoben | Anzahl aus dem Gezeigten; Punkt bleibt | `theListCountsWhatTheProgrammeShows`, `anEventNotYetHereLosesNothing` |
| Fenster entfiel bei gescheitertem Abgleich; `first_sync` blieb nach dem Ersetzen stehen; falscher Name bei einem früher entfernten Gruppenstück; abgeschlossene Veranstaltung ohne Datum; Leerzeichen am Ende eines Felds; zweite Notiz beim zweiten Versuch | Später, sofort behoben | siehe Tests | `aDeviceReplacedByTheFolderLooksFromThenOn`, `aPastProgrammeNamesWhoPlayed`, `aFormSendsOnlyWhatItsUserChanged` |

**Letzte Prüfung (29.12., am Stand `78c49839`):** kein Blocker, nachgestellt mit zwei Geräten in drei Abläufen. Drei kleine Punkte: zwei sind in `8f6cd5d5` behoben (vorletzte Zeile der Tabelle), der dritte (die Uhr eines anderen Geräts geht um Tage vor) steht als Grenze in OP-116. `8f6cd5d5` selbst hat danach kein Agent mehr geprüft; abgedeckt ist er durch zwei Tests und ihre Gegenproben.

**Die fünf Fälle:** andere Daten im selben Lauf (drei Geräte, Ordner und WLAN), anderes Gerät mit älterem Stand, mehrere Einträge (Gruppenstück, zwei Unterrichte), Abbruch mittendrin (Abgleich bricht nach den Änderungen ab), jeder Zustand der Daten (leeres neues Gerät, ersetztes Gerät).

## 4. Läufe

Code-Commit `8f6cd5d5`, danach nur ein angepasster Sabotagefall (`c2da6fb2`) und Unterlagen.

- **`tools/dev/check-all.sh`** grün: Regeln mit 114 Gegentests, Build, alle Testprogramme, 34 UI-Fälle je Handy und breit.
- **Sabotage Phase 4:** 325 von 325 erkannt auf dem Code von `8f6cd5d5`: 324 im vollen Lauf. „P4 N a past programme is written in“ schlug dort nicht an: Bei einem Solostück zeigt `event()` den Punkt jetzt auch ohne Eintrag, der eingebaute Fehler hatte keine Wirkung. Gebraucht wird der Eintrag beim Gruppenstück; der Fall prüft es dort und wird einzeln wiederholt erkannt (`c2da6fb2`; beide Ausgaben in `.qupil-wissen/pruefberichte/2026-12-24-phase-4-sabotage.txt`).
- **Sabotage Phase 3:** 306 von 306 erkannt auf dem Code von `8f6cd5d5`: 305 im vollen Lauf. „R7 UI the old task editor asks the gate before writing“ blieb dort in Schritt 31 stehen, lange vor der eingebauten Störung, und wird einzeln wiederholt am richtigen Schritt erkannt. Der unveränderte Fall `practice-private-note` lief danach achtmal grün, zweimal davon unter Last (`.qupil-wissen/pruefberichte/2026-12-24-phase-3-sabotage-phase-4.txt`).
- **CI auf `8f6cd5d5`:** Regeln, Linux, Sanitizer, Windows, macOS, Android und Textlänge grün. „iOS (build check)“ bekam dort keinen freien Mac („not acquired by Runner“) und ist damit nicht gelaufen; es zählt der Lauf auf dem letzten Commit dieses PRs (gleicher Code).

**Nicht geprüft:** echte Geräte, eine echte Nextcloud, VoiceOver und TalkBack.

## 5. Fragen an die Prüfer

1. Bitte den ganzen neuen Code in der Tiefe prüfen, nicht nur die genannten Stellen.
2. Kann `bringBackHidden` jemanden zurückholen, der es nicht soll, etwas übersehen oder zwischen Geräten im Kreis laufen? Auch mit einem älteren Qupil unter den Geräten.
3. Kann eine Änderung, die der Nutzer in einem Formular gemacht hat, nicht gespeichert werden?
4. Kann noch ein Archiveintrag oder ein Programm unvollständig werden oder verloren gehen?
5. Schreibt noch ein Weg eigene Änderungen, ohne die Nummer in der Transaktion zu holen?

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
- OP-103 | Stand: erledigt | Nachweis: `whatCameAfterTheDeletionIsSeen`, `whatBelongsToTheStudentBringsThemBack`, `onlyWhatIsHiddenNowComesBack`, `aLessonTheDeleterDidNotKnowIsSeenHere`, `twoDevicesArchiveTheSameStudent`, `archivedAndDeletedIsOneStep`, UI `student-back`
- OP-108 | Stand: erledigt | Nachweis: `aFormSendsOnlyWhatItsUserChanged`, `theLessonFormTouchesOnlyWhatItsUserChanged`
- OP-110 | Stand: erledigt | Nachweis: `theTaskEditorTouchesOnlyWhatItsUserChanged`, `aTaskDeletedElsewhereWhileItWasChangedStays`, `aDeletedPlanIsNotPostponed`
- OP-112 | Stand: erledigt | Nachweis: `aCouplingThatIsNotSavedLeavesNoLink`
- OP-113 | Stand: erledigt | Nachweis: `aPastProgrammeKeepsADeletedStudent`, `aPastProgrammeWhenTheStudentComesBack`, `programmesPastAndToCome`, `deletedOnTheDayOfTheEvent`, `whatWasShownIsWrittenIn`, `theListCountsWhatTheProgrammeShows`, `aProgrammeAnOlderQupilLeftBehind`
- OP-114 | Stand: erledigt | Nachweis: `anUnchangedProgrammeAcrossNewYearAddsNoCopy`, `anUnchangedStudentOnAnotherDayAddsNoCopy`

Neu auf der Liste: OP-115 (Phase 6) und OP-116 (Phase 5), bekannte Grenzen ohne Verlust; OP-117 (S1, auch auf `main`): ein Gerät aus der Systemsicherung, nach Entscheidung des Nutzers vom 29.12.2026 ein eigener PR direkt nach diesem.

## Abgleich mit den Leitlinien

| Schlüssel | Regel | Wie erfüllt | Nachweis |
|---|---|---|---|
| `A-4.6.1` | Erst suchen, dann bauen | Vorhandener Abgleich, vorhandenes Fenster und vorhandene Texte erweitert | `src/core/Store.cpp`, `qml/AppDialog.qml` |
| `A-4.6.2` | Datenpfade zuerst mit Test | Rot vor Grün je Paket (§3), Sabotageliste | rot `5bfb5436`, `e14e3ff7`, `f66618eb`, `0de7acd6`, `a2ba7c94`, `16ac6083`, `3215692a`; `tools/dev/sabotage-phase-4.json` |
| `A-4.6.3` | Auswirkung in der PR-Beschreibung | PR nach Vorlage | `.github/pull_request_template.md` |
| `A-4.6.4` | Regelprüfung grün | Streng, mit Gegentests, in jedem Commit | `tools/dev/check-rules.py`, `tools/dev/test_check_rules.py` |
| `A-4.6.5` | Prüfschleife vor „fertig“ | §4 | `tools/dev/check-all.sh` |
| `A-UI` | Oberflächentest je neuer Funktion | Das neue Fenster und die Schülerseite danach | UI `student-back` |
| `A-S1` | Kein Datensatz verloren | Der Zweck dieses PRs: nichts Verstecktes, kein überschriebenes Archiv, kein zurückgeschriebener alter Wert, jede eigene Änderung mit eigener Nummer | `whatCameAfterTheDeletionIsSeen`, `ownChangesFromTwoConnectionsAllCount`, `archivedAndDeletedIsOneStep` |
| `A-S2` | Schemaänderungen ergänzend | nicht anwendbar: Schema 8 und 9 unverändert, nur neue Schlüssel in `meta`, die nicht abgeglichen werden | `v8SchemaHasNoV9Columns` |
| `A-S3` | Abgeschlossene Stunden unverändert | nicht anwendbar: Abschlüsse werden nicht berührt; die Tabellen des Aufgabenmodells kommen mit OP-115 dazu | `whatBecamePrivateNoLongerGoesToTheStudent` |
| `A-S4` | Nichts Privates nach außen | Ein Link ohne Kopplung wird wieder entfernt; ein gelöschter Schüler mit offenem Link kommt zurück, damit man ihn beenden kann | `aCouplingThatIsNotSavedLeavesNoLink`, `whatBelongsToTheStudentBringsThemBack` |
| `A-S5` | Fremde Dateien löschen nichts | Zurückgeholt wird nur ergänzend, gelöscht nichts; ein neues Gerät deutet Vergangenes nicht um | `onlyWhatIsHiddenNowComesBack`, `cloudFaultsDeleteNothing` |
| `A-4.7-Code` | Prüfauftrag über den ganzen Code | §5 Punkt 1 und der Prüfauftrag nach Vorlage | `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md` |
| `A-4.7-OP` | Offene Punkte genannt | Abschnitt „Offene Punkte“; neu OP-115, OP-116, OP-117 | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Zusagen` | Zusagen mit Absicherung | Jede Zusage hat Test oder Listeneintrag | OP-115, OP-116, OP-117 in `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Fälle` | Fünf Fälle vor dem Review | Abschnitt „Vorprüfung durch einen frischen Agenten“ | `onlyWhatIsHiddenNowComesBack`, `whatCameAfterTheDeletionIsSeen` |
| `A-4.7-Reparatur` | Zeitpunkt- und Gegner-Gegenprobe | Befunde der Vorprüfungen mit Test vor der Reparatur und Sabotagefällen „P4 N“; beide Reihenfolgen der Geräte | `whatCameAfterTheDeletionIsSeen`, `aPastProgrammeWhenTheStudentComesBack` |
| `A-4.7-Runden` | Review-Runden mit festem Ende | Dies ist der Stand für Runde 1; Leitplanke B und Regel Y gelten; Merge nur nach einer Runde ohne Blocker | `.qupil-wissen/pruefauftraege/phase-4-nacharbeiten-runde-1.md` |
| `A-4.8` | Grundriss geprüft | Formulare und Archiv haben je eine zentrale Stelle bekommen, statt jede Stelle einzeln zu flicken, dazu eine Regelprüfung für alle Formulare; der größere Umbau bleibt der Aufräumschritt vor Phase 5 | `src/app/DocumentService.cpp`, `tools/dev/check-rules.py` |
