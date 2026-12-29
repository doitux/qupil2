# Prüfbericht Phase 4, Nacharbeiten: nichts Verstecktes nach dem Löschen, Formulare, vergangene Programme

Datum: 29.12.2026. Branch `fix/archive-and-forms`, PR #33, Basis `main` (dort ist PR #32 gemergt). Auftrag: Entscheidungen des Nutzers vom 28.12. und 29.12.2026 (OP-103, OP-108, OP-110, OP-113), dazu OP-112 und OP-114. Stand: nach Prüfrunde 1 (zwei Prüfer, fünf Blocker), siehe „Prüfrunde 1“.

**Dieser PR ändert Wege auf echten Daten (Schema 8).** Das Schema und das Format des Abgleichs bleiben gleich.

## 1. Was sich ändert

- **Wieder da statt versteckt (OP-103):** Schreibt ein Gerät etwas zu einem Schüler, den ein anderes inzwischen gelöscht hat, steht der Schüler nach dem Abgleich wieder in der Schülerliste, ohne Unterrichtstermin. Qupil sagt es in einem Fenster. Das gilt für Notiz, Planung, Werk, Aufgabe, Aktivität, Erinnerung, eine Kopplung mit offenem Link und für einen Text, der auf dem anderen Gerät geändert wurde – auch, wenn der Schüler schon aus anderem Grund wieder da ist. Was bewusst gelöscht wurde, bleibt dann gelöscht.
- **Archivieren und löschen ist ein Schritt.** Kein Archiveintrag überschreibt mehr einen anderen, auch nicht der eines anderen Geräts. Zwei Schüler gleichen Namens haben je einen eigenen.
- **Formulare speichern nur, was der Nutzer geändert hat (OP-108, OP-110).** Das Aufgabenfenster löscht nur, was es gezeigt hat. Dasselbe gilt für Notizen, Planungen, die Reihenfolge der Aufgaben, vorgeschlagene Uhrzeiten und wieder geöffnete Entwürfe. Eine Planung, die inzwischen ergänzt wurde, wird nicht mit abgehakt. Scheitert das Schreiben in einem Formular oder im Aufgabenfenster, bleibt es mit dem Getippten offen. Lehnt die zentrale Prüfung für Privates und Gelöschtes ab, schließt das Fenster weiterhin mit einer Meldung (OP-54, eigener PR nach Entscheidung vom 19.12.2026).
- **Vergangene Programme bleiben vollständig (OP-113):** Stück und Name eines gelöschten Schülers bleiben stehen, auch im Archiv und auch, wenn der Schüler zwischendurch wieder da war. Aus Veranstaltungen, die beim Löschen noch nicht begonnen hatten, fällt sein Stück weg, auch später.
- **Kein Link ohne Kopplung (OP-112), kein doppelter Archiveintrag für ein unverändertes Programm (OP-114).**
- **Punkte, die mit „<“ beginnen** („<f in Takt 8“), galten als HTML und wurden leer gespeichert (auch auf `main`). Nur noch bekannte, geschlossene Tags sind HTML.

## 2. Wie es gebaut ist

- `Store::applyRemote` merkt sich, was nach dem Zusammenführen unsichtbar sein könnte (`mayBeHidden`, in `meta`, also auch über einen abgebrochenen Abgleich). Erst am Ende eines ganzen Abgleichs entscheidet `Store::bringBackHidden`, im Ordner- und im WLAN-Weg. Was ein neues Gerät beim ersten Abgleich bekommt, ist Vergangenheit und bleibt, wie es ist (`beginSync`).
- `Store::rememberGoneWith` hält beim Löschen eines Schülers fest, welche Zeitspanne dazugehört (`gone_with/…` in `meta`). So lässt sich später sagen, ob ein Eintrag mit dem Schüler ging oder bewusst gelöscht wurde.
- Die Namen stehen in `meta`, bis sie gezeigt wurden (`takeBroughtBack`, `AppController::tellStudentsBack` nach jedem Abgleich und beim Start).
- **Laufende Nummer:** Damit schreibt der Abgleich erstmals eigene Änderungen dieses Geräts von seiner eigenen Verbindung aus. `Database::nextLocalSeq` liest die Nummer deshalb in der Transaktion aus dem Protokoll; eine doppelte wäre ein Fehler statt eines stillen Verlusts.
- `DocumentService::storeArchive` ist die eine Stelle für neue Archiveinträge; `ArchiveFormat::contentOnly` lässt Fußzeile und Archivierungstag außer Acht. Die Kennung entsteht aus Schüler (oder Veranstaltung) und Inhalt. Vor dem Löschen entsteht immer ein neuer Eintrag mit zufälliger Kennung, der den gleichen älteren ersetzt: Den alten könnte ein anderes Gerät schon aus dem Archiv genommen haben.
- **Formulare, gemeinsame Ursache:** Verglichen wird jetzt überall mit dem, was das Formular beim Öffnen selbst gesendet hätte (`loaded = fields()`), nicht mit dem Datensatz. Vorgaben und Kürzungen zählen damit nie als Änderung. `DataService::changedFields` vergleicht genau, `DataService::writeChanged` tut dasselbe für Notizen und Planungen, `finishPlan` lässt jede Planung stehen, deren Text nicht der geladene ist. Die Regelprüfung `check_forms` verlangt `fields()` und das Ansehen der Antwort von jedem Formular.
- `DataService::keepProgrammes` trägt ein vergangenes Programm beim Löschen des Schülers einmal fest ein: genau das, was es zeigte (`programmeRow` dient dem Anzeigen und dem Eintragen), als `external_piece` mit fester Kennung aus dem Programmpunkt, damit zwei Geräte es nur einmal eintragen. Der Programmpunkt nennt als `piece_id` das eigene, gelöschte Stück des Schülers: Er gilt deshalb nicht als „extern“, und auch ein älteres Qupil nimmt ihn mit keinem anderen Stück mit. Ob gespielt wurde, entscheidet der Zeitpunkt des Löschens gegen den Beginn (`beginOf`, `Store::deletedAt`). Aus einem kommenden Programm wird das Stück ausgeblendet und nicht gelöscht, oder es zeigt auf die Kopie eines anderen Mitspielers; nur ohne Datum wird der Punkt entfernt. Der erste Anlauf verglich Löschzeiten; nach dem zweiten Fund daran ist er ersetzt (Leitlinien §4.8, Punkt 2).

## 3. Tests zuerst

Rot `5bfb5436`, `e14e3ff7`, `f66618eb`, `0de7acd6`, `a2ba7c94`, `16ac6083`, `3215692a`, nach Prüfrunde 1 `9d88afbd`, `81f588e1`, `a9a0f8ff`, `f4bbf2bc`; grün `a2c19ed0`, `eefbf52b`, `874e9ed4`, `5c7901a1`, `c0a14463`, `78c49839`, `8f6cd5d5`, `c00be592`, `7d7ea174`, `bdafcd91`, `de27b8ea`. Gegenproben „P4 N …“ in `tools/dev/sabotage-phase-4.json`.

## Prüfrunde 1 (29.12.2026, Stand `8f6cd5d5`)

Beide Prüfer haben den Code gelesen, keiner hat gebaut. Jeder Befund ist am Code geprüft; alle fünf Blocker stimmten.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Geänderte Aktivität oder Erinnerung eines gelöschten Schülers blieb unsichtbar (beide Prüfer); ebenso eine Notiz, wenn der Schüler schon zurück war | Blocker (S1) | der einzelne Eintrag zählt, nicht der sichtbare Schüler; `gone_with` trennt bewusst Gelöschtes | `anEditOfWhatWasDeletedComesBack`, `anotherEditComesAfterTheStudentIsBack` |
| Das Aufgabenfenster schrieb eine unveränderte Notiz zurück; das Unterrichtsformular seine vorgeschlagenen Uhrzeiten; ein Hinweis auf die Reihenfolge der Aufgaben | Blocker (S1) | gemeinsame Ursache behoben: ein Vergleich für alle Formulare (§2) | `anUnchangedNoteOrPlanIsNotWritten`, `timesTheLessonFormProposesAreNoChange`, `theOrderOfTasksIsAChangeOnlyWhenItWasChanged`, UI `tasks-note-elsewhere` |
| Um 20 Uhr gelöscht, Beginn um 21 Uhr: am nächsten Tag stand das Stück im Programm; der eigene Test erwartete das falsch | Blocker (gegen die Entscheidung vom 28.12.) | Zeitpunkt statt Tag; Test berichtigt, Archiv mitgeprüft | `deletedOnTheDayOfTheEvent` |
| Ein älteres Qupil konnte ein festgeschriebenes Gruppenstück aus dem Programm nehmen | Blocker (S1) | der Punkt nennt das Stück des gelöschten Schülers | `whatWasShownIsWrittenIn` |
| Zwei Schüler mit gleichem Namen und Inhalt teilten sich einen Archiveintrag | Blocker im Zweifel (S1) | Kennung aus Schüler und Inhalt | `differentStudentsHaveTheirOwnEntries` |
| Nach dem Zurückholen fehlte das Neuladen der Listen | Später, sofort behoben | `notifyReset` mit dem Fenster | `whoWasBroughtBackIsInTheListAtOnce` |
| Reine Leerzeichen-Änderungen wurden verworfen | Später, sofort behoben | genauer Vergleich | `aFormSendsOnlyWhatItsUserChanged` |
| Nach einer Ablehnung der zentralen Prüfung schließt das Fenster (beide Prüfer) | Später | bleibt OP-54, eigener PR nach Entscheidung vom 19.12.2026; der Satz in §1 ist berichtigt | OP-54 in `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| Scheitert auch das Aufräumen nach einer nicht gespeicherten Kopplung, versucht es niemand noch einmal | Später | neu OP-118 | OP-118 in `.qupil-wissen/themen/qupil2-offene-punkte.md` |

## Vorprüfung durch einen frischen Agenten

Ein frischer Agent hat den Stand mehrmals geprüft, nach jeder Reparatur neu: vor Runde 1 6 Blocker (einer sicher, fünf im Zweifel) und 11 kleinere Punkte, nach den Reparaturen zu Runde 1 noch 6 Blocker (einer sicher, fünf im Zweifel), davon vier auch auf `main`; alle behoben. Bekannte Grenzen stehen in OP-115 und OP-116, ein Fund auf `main` in OP-117.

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

Nach den Reparaturen zu Prüfrunde 1:

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Ein wieder geöffneter, unberührter Entwurf überschrieb die neuere Fassung | Blocker (S1), auch auf `main` | der Entwurf merkt sich den geladenen Stand | UI `tasks-note-elsewhere` |
| „Notiz aus Planung“ nahm Punkte mit, die das Fenster nie gezeigt hatte | Blocker im Zweifel (S1), auch auf `main` | eine ergänzte Planung bleibt stehen | `whatThePlanGotMeanwhileIsNotTakenOff` |
| Ein wiederverwendeter Archiveintrag konnte nach dem Löschen des Schülers fehlen | Blocker im Zweifel (S1), auch auf `main` | eigener Eintrag vor dem Löschen | `theEntryOfADeletedStudentIsItsOwn` |
| Dieser Eintrag hatte eine Kennung, die ein anderes Gerät auch erzeugt; und das Ersetzen konnte den Eintrag eines älteren Qupil 2 mitnehmen | zwei Blocker im Zweifel (S1), in diesem Zweig entstanden | zufällige Kennung; Einträge mit der Kennung des Schülers bleiben | `theEntryOfADeletedOneIsNobodyElses` |
| „ < 60 bpm“ und Punkte wie „<f in Takt 8“ wurden als HTML gelesen: leer gespeichert, private Stellen darin nicht erkannt (Testmodus) | Blocker im Zweifel (S1, S4), auch auf `main` | nur bekannte Tags sind HTML, „<“ am Zeilenanfang wird markiert | `aPointThatBeginsWithLessThan`, `plainText`, `roundTrip` |
| Neue Notiz nicht gespeichert, das Fenster schloss; doppelte Positionsnummer | Später, sofort behoben | Antwort geprüft; nächste Nummer | `theOrderOfTasksIsAChangeOnlyWhenItWasChanged`, `tools/dev/check-all.sh` |

**Letzte Prüfung (29.12., am Stand `de27b8ea`):** kein Blocker. Zwei kleine Punkte sind in `7e8b2e7b` behoben (weitere alte Tags, eine Überschrift als reiner Text); diesen Commit hat danach kein Agent mehr geprüft.

**Die fünf Fälle:** andere Daten im selben Lauf (drei Geräte, Ordner und WLAN), anderes Gerät mit älterem Stand, mehrere Einträge (Gruppenstück, zwei Unterrichte), Abbruch mittendrin (Abgleich bricht nach den Änderungen ab), jeder Zustand der Daten (leeres neues Gerät, ersetztes Gerät).

## 4. Läufe

Code-Commit `7e8b2e7b`, danach nur Tests, Sabotagefälle und Unterlagen.

- **`tools/dev/check-all.sh`** grün: Regeln mit 115 Gegentests, Build, alle Testprogramme. Die 35 UI-Fälle je Handy und breit liefen danach in vier kürzeren Reihen, alle grün: In einer langen Reihe stürzte Qt 6.4 viermal ab, mit demselben Stapel ganz in Qt wie in OP-100. Mit Qt 6.8.3 (der Version der CI, hier neu eingerichtet) liefen alle 35 in einer Reihe ohne Absturz.
- **Sabotage Phase 4:** 351 von 351 erkannt auf dem Code von `7e8b2e7b`: 346 im vollen Lauf. Fünf schlugen dort nicht richtig an und werden nach geschärften Tests einzeln wiederholt erkannt (`54250002`, `8c64e296`): Eine Störung passte nicht mehr zum neuen Code. „Vor Beginn gelöscht“ lag mit zwei Stunden Abstand spät am Abend am nächsten Tag und bewies nichts, jetzt sind es Minuten. Bei drei Störungen fing eine zweite Absicherung den Fehler auf; die Tests zeigen jetzt den Fall, für den es die Stelle braucht (`.qupil-wissen/pruefberichte/2026-12-24-phase-4-sabotage.txt`).
- **Sabotage Phase 3:** 306 von 306 erkannt auf `7e8b2e7b`, alle im vollen Lauf (`.qupil-wissen/pruefberichte/2026-12-24-phase-3-sabotage-phase-4.txt`).
- **CI auf `7e8b2e7b`:** Regeln, Linux, Sanitizer, Windows, Android, iOS (build check) und Textlänge grün. macOS bekam dort keinen freien Mac und ist nicht gelaufen; es zählt der Lauf auf dem letzten Commit dieses PRs (gleicher App-Code).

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
- OP-103 | Stand: erledigt | Nachweis: `anEditOfWhatWasDeletedComesBack`, `anotherEditComesAfterTheStudentIsBack`, `differentStudentsHaveTheirOwnEntries`, `theEntryOfADeletedStudentIsItsOwn`, `whatCameAfterTheDeletionIsSeen`, `whatBelongsToTheStudentBringsThemBack`, `onlyWhatIsHiddenNowComesBack`, `aLessonTheDeleterDidNotKnowIsSeenHere`, `twoDevicesArchiveTheSameStudent`, `archivedAndDeletedIsOneStep`, UI `student-back`
- OP-108 | Stand: erledigt | Nachweis: `timesTheLessonFormProposesAreNoChange`, `anUnchangedNoteOrPlanIsNotWritten`, `aFormSendsOnlyWhatItsUserChanged`, `theLessonFormTouchesOnlyWhatItsUserChanged`
- OP-110 | Stand: erledigt | Nachweis: UI `tasks-note-elsewhere`, `theOrderOfTasksIsAChangeOnlyWhenItWasChanged`, `theTaskEditorTouchesOnlyWhatItsUserChanged`, `aTaskDeletedElsewhereWhileItWasChangedStays`, `aDeletedPlanIsNotPostponed`
- OP-112 | Stand: erledigt | Nachweis: `aCouplingThatIsNotSavedLeavesNoLink`
- OP-113 | Stand: erledigt | Nachweis: `aPastProgrammeKeepsADeletedStudent`, `aPastProgrammeWhenTheStudentComesBack`, `programmesPastAndToCome`, `deletedOnTheDayOfTheEvent`, `whatWasShownIsWrittenIn`, `theListCountsWhatTheProgrammeShows`, `aProgrammeAnOlderQupilLeftBehind`
- OP-114 | Stand: erledigt | Nachweis: `anUnchangedProgrammeAcrossNewYearAddsNoCopy`, `anUnchangedStudentOnAnotherDayAddsNoCopy`

Neu auf der Liste: OP-115 (Phase 6) und OP-116 (Phase 5), bekannte Grenzen ohne Verlust; OP-118 (Phase 6), das Aufräumen nach einer gescheiterten Kopplung; OP-117 (S1, auch auf `main`): ein Gerät aus der Systemsicherung, nach Entscheidung des Nutzers vom 29.12.2026 ein eigener PR direkt nach diesem.

## Abgleich mit den Leitlinien

| Schlüssel | Regel | Wie erfüllt | Nachweis |
|---|---|---|---|
| `A-4.6.1` | Erst suchen, dann bauen | Vorhandener Abgleich, vorhandenes Fenster und vorhandene Texte erweitert | `src/core/Store.cpp`, `qml/AppDialog.qml` |
| `A-4.6.2` | Datenpfade zuerst mit Test | Rot vor Grün je Paket (§3), Sabotageliste | rot `5bfb5436`, `e14e3ff7`, `f66618eb`, `0de7acd6`, `a2ba7c94`, `16ac6083`, `3215692a`, `9d88afbd`, `81f588e1`, `a9a0f8ff`, `f4bbf2bc`; `tools/dev/sabotage-phase-4.json` |
| `A-4.6.3` | Auswirkung in der PR-Beschreibung | PR nach Vorlage | `.github/pull_request_template.md` |
| `A-4.6.4` | Regelprüfung grün | Streng, mit Gegentests, in jedem Commit | `tools/dev/check-rules.py`, `tools/dev/test_check_rules.py` |
| `A-4.6.5` | Prüfschleife vor „fertig“ | §4 | `tools/dev/check-all.sh` |
| `A-UI` | Oberflächentest je neuer Funktion | Das neue Fenster und die Schülerseite danach; die Fenster mit einer anderswo geänderten Notiz | UI `student-back`, UI `tasks-note-elsewhere` |
| `A-S1` | Kein Datensatz verloren | Der Zweck dieses PRs: nichts Verstecktes, kein überschriebenes Archiv, kein zurückgeschriebener alter Wert, jede eigene Änderung mit eigener Nummer | `whatCameAfterTheDeletionIsSeen`, `ownChangesFromTwoConnectionsAllCount`, `archivedAndDeletedIsOneStep` |
| `A-S2` | Schemaänderungen ergänzend | nicht anwendbar: Schema 8 und 9 unverändert, nur neue Schlüssel in `meta`, die nicht abgeglichen werden | `v8SchemaHasNoV9Columns` |
| `A-S3` | Abgeschlossene Stunden unverändert | nicht anwendbar: Abschlüsse werden nicht berührt; die Tabellen des Aufgabenmodells kommen mit OP-115 dazu | `whatBecamePrivateNoLongerGoesToTheStudent` |
| `A-S4` | Nichts Privates nach außen | Ein Link ohne Kopplung wird wieder entfernt; ein gelöschter Schüler mit offenem Link kommt zurück, damit man ihn beenden kann | `aCouplingThatIsNotSavedLeavesNoLink`, `whatBelongsToTheStudentBringsThemBack` |
| `A-S5` | Fremde Dateien löschen nichts | Zurückgeholt wird nur ergänzend, gelöscht nichts; ein neues Gerät deutet Vergangenes nicht um | `onlyWhatIsHiddenNowComesBack`, `cloudFaultsDeleteNothing` |
| `A-4.7-Code` | Prüfauftrag über den ganzen Code | §5 Punkt 1 und der Prüfauftrag nach Vorlage | `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md` |
| `A-4.7-OP` | Offene Punkte genannt | Abschnitt „Offene Punkte“; neu OP-115, OP-116, OP-117, OP-118 | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Zusagen` | Zusagen mit Absicherung | Jede Zusage hat Test oder Listeneintrag | OP-115, OP-116, OP-117, OP-118 in `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Fälle` | Fünf Fälle vor dem Review | Abschnitt „Vorprüfung durch einen frischen Agenten“ | `onlyWhatIsHiddenNowComesBack`, `whatCameAfterTheDeletionIsSeen` |
| `A-4.7-Reparatur` | Zeitpunkt- und Gegner-Gegenprobe | Befunde der Prüfrunde 1 und der Vorprüfungen mit Test vor der Reparatur und Sabotagefällen „P4 N“; beide Reihenfolgen der Geräte | `whatCameAfterTheDeletionIsSeen`, `aPastProgrammeWhenTheStudentComesBack` |
| `A-4.7-Runden` | Review-Runden mit festem Ende | Dies ist der Stand für Runde 2; Leitplanke B und Regel Y gelten; Merge nur nach einer Runde ohne Blocker | `.qupil-wissen/pruefauftraege/phase-4-nacharbeiten-runde-2.md` |
| `A-4.8` | Grundriss geprüft | Formulare und Archiv haben je eine zentrale Stelle bekommen, statt jede Stelle einzeln zu flicken; beim zweiten Fehler derselben Art (Runde 1, Befund 2) ist die gemeinsame Ursache behoben, dazu eine Regelprüfung für alle Formulare; der größere Umbau bleibt der Aufräumschritt vor Phase 5 | `src/app/DocumentService.cpp`, `tools/dev/check-rules.py` |
