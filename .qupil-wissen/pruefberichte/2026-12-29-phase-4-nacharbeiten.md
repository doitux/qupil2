# Prüfbericht Phase 4, Nacharbeiten: nichts Verstecktes nach dem Löschen, Formulare, vergangene Programme

Datum: 29.12.2026 bis 01.01.2027. Branch `fix/archive-and-forms`, PR #33, Basis `main` (dort ist PR #32 gemergt). Auftrag: Entscheidungen des Nutzers vom 28.12. und 29.12.2026 (OP-103, OP-108, OP-110, OP-113), dazu OP-112 und OP-114. Stand: nach Prüfrunde 11 (ein Prüfer bestanden; der andere nannte einen Blocker im Zweifel, vom Nutzer als bekannte Grenze eingestuft), siehe „Prüfrunde 11“.

**Dieser PR ändert Wege auf echten Daten (Schema 8).** Das Schema und das Format des Abgleichs bleiben gleich.

## 1. Was sich ändert

- **Wieder da statt versteckt (OP-103):** Schreibt ein Gerät etwas zu einem Schüler, den ein anderes inzwischen gelöscht hat, steht der Schüler nach dem Abgleich wieder in der Schülerliste, ohne Unterrichtstermin. Qupil sagt es in einem Fenster. Es zählt alles, was im Archiv stehen würde und beim Löschen dort noch nicht bekannt war: Texte, Fragen und Rückmeldungen aus dem Übeheft, aber auch eine Telefonnummer, das Ende eines Werks oder eine Ausleihe. Das gilt auch, wenn der Schüler schon aus anderem Grund wieder da ist. Eine Erinnerung, die inzwischen jemand anderem gehört, bleibt ohne ihn stehen. Was bewusst gelöscht wurde, bleibt dann gelöscht.
- **Dasselbe für Veranstaltungen:** Hat ein anderes Gerät ein Stück ergänzt oder etwas am Programm geändert, das beim Archivieren und Löschen nicht bekannt war, steht die Veranstaltung mit ihrem ganzen Programm wieder in der Liste, mit Hinweis (Entscheidung vom 30.12.2026, Variante A).
- **Übernommene Planungen:** Wird aus einer Planung eine Notiz oder werden Aufgaben daraus, geht ein Punkt nicht mehr verloren, den ein anderes Gerät ergänzt hatte: Die Planung ist wieder da. Was von ihr übrig bleibt, ist eine eigene Planung für die nächste Stunde. Eine bewusst gelöschte Planung bleibt gelöscht.
- **Archivieren und löschen ist ein Schritt.** Kein Archiveintrag überschreibt mehr einen anderen, auch nicht der eines anderen Geräts. Zwei Schüler gleichen Namens haben je einen eigenen.
- **Formulare speichern nur, was der Nutzer geändert hat (OP-108, OP-110).** Das Aufgabenfenster löscht nur, was es gezeigt hat. Dasselbe gilt für Notizen, Planungen, die Reihenfolge der Aufgaben, vorgeschlagene Uhrzeiten und wieder geöffnete Entwürfe. Eine Planung, die inzwischen ergänzt wurde, wird nicht mit abgehakt. Scheitert das Schreiben in einem Formular oder im Aufgabenfenster, bleibt es mit dem Getippten offen. Lehnt die zentrale Prüfung für Privates und Gelöschtes ab, schließt das Fenster weiterhin mit einer Meldung (OP-54, eigener PR nach Entscheidung vom 19.12.2026).
- **Vergangene Programme bleiben vollständig (OP-113):** Stück und Name eines gelöschten Schülers bleiben stehen, auch im Archiv und auch, wenn der Schüler zwischendurch wieder da war. Aus Veranstaltungen, die beim Löschen noch nicht begonnen hatten, fällt sein Stück weg, auch später. Schülerarchiv und eingetragene Auftritte nennen dasselbe Stück wie das Programm. Bei Gruppenstücken steht die Veranstaltung jetzt im Übeheft aller Mitspieler, mit dem Titel der eigenen Kopie.
- **Tag und Uhrzeit gehören zusammen.** Ändern zwei Geräte nacheinander denselben Termin (Stunde, Veranstaltung, Aktivität), gilt die letzte Änderung als Ganzes; ebenso, für wen eine Erinnerung ist und an wen Noten verliehen sind. Haben beide Seiten den Termin oder die Zuordnung geändert, während das Fenster offen war, speichert es nichts und zeigt zuerst den neuen Stand.
- **Kein Link ohne Kopplung (OP-112), kein doppelter Archiveintrag für ein unverändertes Programm (OP-114).**
- **Punkte, die mit „<“ beginnen** („<f in Takt 8“), galten als HTML und wurden leer gespeichert (auch auf `main`). HTML ist nur noch, was einen bekannten Tag öffnet und wieder schließt, oder ein ganzes Dokument.

## 2. Wie es gebaut ist

- `Store::applyRemote` merkt sich, was nach dem Zusammenführen unsichtbar sein könnte (`mayBeHidden`, in `meta`, also auch über einen abgebrochenen Abgleich). Erst am Ende eines ganzen Abgleichs entscheidet `Store::bringBackHidden`, im Ordner- und im WLAN-Weg. Was ein neues Gerät beim ersten Abgleich bekommt, ist Vergangenheit und bleibt, wie es ist (`beginSync`).
- `Store::rememberGoneWith` hält beim Löschen eines Schülers fest, welche Zeitspanne dazugehört (`gone_with/…` in `meta`). So lässt sich später sagen, ob ein Eintrag mit dem Schüler ging oder bewusst gelöscht wurde.
- `Schema::archived` nennt die Felder, die das Archiv eines Schülers zeigt. `applyRemote` vergleicht vor und nach jeder fremden Änderung, was das Archiv zeigen würde (`Store::shownInArchive`); nur Neues zählt. Diese eine Tabelle ersetzt drei Einzellisten. Der Test `whatTheArchiveShowsIsInTheList` ändert jedes Feld und sieht nach, ob das Archiv es zeigt: Ein später ergänztes Feld fällt damit auf.
- `Schema::together` nennt Felder, die eine Änderung sind. `Store::update` schreibt dann alle mit derselben Zeit; am Zusammenführen und am Format ändert sich nichts. `Schema::saysToo` ist die einseitige Form: Eine neue Beschreibung eines Leihinstruments sagt, dass es geliehen ist.
- `Sheet.saveForm` und `DataService::saveForm` sind der eine Weg, auf dem Veranstaltung, Aktivität, Erinnerung, Bibliothek und Schülerformular speichern; `check_forms` lehnt `Data.update` in einem Formular ab. Der Unterricht behält seine eigene Prüfung, weil er Uhrzeiten vorschlägt.
- **Warum etwas gelöscht ist, steht dabei:** `deleted` = 1 heißt „für sich entfernt“, 2 (`Store::Whole`) heißt „als Ganzes“: eine Veranstaltung, deren Programm unsichtbar unter ihr stehen bleibt, oder ein Schüler mit den Stücken, die mit ihm gingen. Ein älteres Qupil schreibt überall 1 und liest alles außer 0 als gelöscht; Schema und Format bleiben gleich.
- Veranstaltungen: Kommt eine zurück, ist sie auf jedem Gerät ganz, in jeder Reihenfolge. Zuständig ist das Gerät, das gelöscht hat (`late/…` in `mayBeHidden`). Was ein älteres Qupil gelöscht hat, bleibt gelöscht (Entscheidung vom 31.12.2026, OP-119). `plays/…` steht für ein Stück eines hier gelöschten Schülers, das anderswo in ein Programm kam.
- `DataService::programmeRow` ist die eine Quelle dafür, was gespielt wurde.
- `Store::rememberTakenOver` merkt sich je Planung, dass sie übernommen und nicht gelöscht wurde, ohne Frist.
- `Store::beginSync`: Neu ist ein Gerät nur, wenn dort außer Einstellungen und Instrumenten nichts steht.
- Die Namen stehen in `meta`, bis sie gezeigt wurden (`takeBroughtBack`, `AppController::tellStudentsBack` nach jedem Abgleich und beim Start).
- **Laufende Nummer:** Damit schreibt der Abgleich erstmals eigene Änderungen dieses Geräts von seiner eigenen Verbindung aus. `Database::nextLocalSeq` liest die Nummer deshalb in der Transaktion aus dem Protokoll; eine doppelte wäre ein Fehler statt eines stillen Verlusts.
- `DocumentService::storeArchive` ist die eine Stelle für neue Archiveinträge; `ArchiveFormat::contentOnly` lässt Fußzeile und Archivierungstag außer Acht. Die Kennung entsteht aus Schüler (oder Veranstaltung) und Inhalt. Vor dem Löschen entsteht immer ein neuer Eintrag mit zufälliger Kennung, der den gleichen älteren ersetzt: Den alten könnte ein anderes Gerät schon aus dem Archiv genommen haben. Wiederverwendet oder ersetzt wird nur, was die Kennung dieses Schülers trägt; nach dem Namen sucht nichts mehr.
- **Formulare, gemeinsame Ursache:** Verglichen wird jetzt überall mit dem, was das Formular beim Öffnen selbst gesendet hätte (`loaded = fields()`), nicht mit dem Datensatz. Vorgaben und Kürzungen zählen damit nie als Änderung. `DataService::changedFields` vergleicht genau, `DataService::writeChanged` tut dasselbe für Notizen und Planungen, `finishPlan` lässt jede Planung stehen, deren Text nicht der geladene ist. Die Regelprüfung `check_forms` verlangt `fields()` und das Ansehen der Antwort von jedem Formular.
- `DataService::keepProgrammes` trägt ein vergangenes Programm beim Löschen des Schülers einmal fest ein: genau das, was es zeigte (`programmeRow` dient dem Anzeigen und dem Eintragen), als eigener Programmpunkt mit `external_piece`, beide mit fester Kennung aus dem alten Punkt, damit zwei Geräte es nur einmal eintragen und ein älteres Qupil, das länger offline war, ihn nicht kennt und nicht mitnimmt. Er nennt als `piece_id` das eigene, gelöschte Stück des Schülers: Er gilt deshalb nicht als „extern“, und auch ein älteres Qupil nimmt ihn mit keinem anderen Stück mit. Ob gespielt wurde, entscheidet der Zeitpunkt des Löschens gegen den Beginn, bei einer abgeschlossenen Veranstaltung ohne oder mit künftigem Datum gegen den Abschluss (`playedAt`). Aus einem kommenden Programm wird das Stück ausgeblendet und nicht gelöscht, oder es zeigt auf die Kopie eines anderen Mitspielers; nur ohne Datum wird der Punkt entfernt. Der erste Anlauf verglich Löschzeiten; nach dem zweiten Fund daran ist er ersetzt (Leitlinien §4.8, Punkt 2).

## 3. Tests zuerst

Rot `5bfb5436`, `e14e3ff7`, `f66618eb`, `0de7acd6`, `a2ba7c94`, `16ac6083`, `3215692a`, nach Prüfrunde 1 `9d88afbd`, `81f588e1`, `a9a0f8ff`, `f4bbf2bc`, nach Prüfrunde 2 `b5915517`, `809ef885`, `f08c2179`, `b9c6fa69`, nach Prüfrunde 3 `98acf8e0`, `e24e7c04`, `5352d698`, nach Prüfrunde 4 `80fa0258`, `72a82990`, `ac10741b`, nach Prüfrunde 5 `be687d53`, `1d11ff5d`, `bbdcd7b4`, nach Prüfrunde 6 `f5ddcf40`, `44c4faa8`, `ef2e99b5`, `e140bdfb`, `2e0d6336`, nach Prüfrunde 7 `60d28511`, `8a9c3c80`, nach Prüfrunde 8 `51246f57`, `1f15d79e`, `e0ee3e30`, nach Prüfrunde 9 `5e124051`, `35858d8e`, `6d058c83`, nach Prüfrunde 10 `ac27502f`, `b507ee81`, `340788f9`; grün `a2c19ed0`, `eefbf52b`, `874e9ed4`, `5c7901a1`, `c0a14463`, `78c49839`, `8f6cd5d5`, `c00be592`, `7d7ea174`, `bdafcd91`, `de27b8ea`, `5e72035e`, `5c46ee6b`, `9f17cf6b`, `4bad3019`, `60d77b28`, `83a11632`, `ecc432c3`, `b374edbb`, `acd5f26b`, `595da7cb`, `036ada93`, `7d5a7fdc`, `437f9dd5`, `3fde73ca`, `4f23cb2a`, `104a5d83`, `fcf4a3e1`, `b3a91739`, `54b086b8`, `fa802b42`, `471b0202`, `481a14a2`, `9e79dd26`, `b483b8e9`, `bc29b17e`, nach Prüfrunde 8 `ba7c71f4`, `08b9f671`, `3f2e7c04`, nach Prüfrunde 9 `c8b235e7`, `94acf82e`, `a5ec4003`, nach Prüfrunde 10 `16df879a`, `642c7b55`. Gegenproben „P4 N …“ in `tools/dev/sabotage-phase-4.json`.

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

## Prüfrunde 2 (30.12.2026, Stand `7e8b2e7b`)

Beide Prüfer haben den Code gelesen, keiner hat gebaut; einer hat drei Abläufe in SQLite nachgebildet. Alle sechs Blocker stimmten (einer kam von beiden).

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Nach einer Namensänderung galt der Archiveintrag eines anderen Schülers als eigener und konnte ersetzt werden | Blocker im Zweifel (S1) | keine Suche nach Namen mehr, nur nach der Kennung | `aRenamedStudentKeepsTheirEntry` |
| Eine Frage oder Rückmeldung aus dem Übeheft, die beim Löschen noch nicht bekannt war, blieb unsichtbar | Blocker im Zweifel (S1) | gehört zu dem, was das Archiv zeigen würde (§2) | `aLateAnswerBringsTheStudentBack` |
| Anfang und Ende von zwei Geräten ergaben einen ungültigen Termin | Blocker (Regel Y) | das Fenster fragt nach; beim Abgleich ist der Termin eine Änderung | `aTimeChangedHereAndElsewhereIsNotMixed`, `whatBelongsTogetherIsChangedTogether`, UI `lesson-elsewhere` |
| Ein älteres Qupil, das länger offline war, konnte einen festgeschriebenen Programmpunkt mitnehmen | Blocker im Zweifel (S1) | der festgeschriebene Punkt ist ein eigener Datensatz | `whatWasShownIsWrittenIn` |
| Ein Entwurf von vor dem Update überschrieb die neuere Notiz oder Planung (beide Prüfer) | Blocker (S1) | gleicher Text gilt als unverändert, anderer wird eine eigene Notiz oder Planung | UI `tasks-note-elsewhere` |
| Text wie „<b> ab Takt 9“ galt als HTML und verlor das „<b>“ | Blocker (S1) | nur ein geschlossener Tag ist HTML | `plainText`, `aPointThatBeginsWithLessThan` |
| Ein Schreibfehler bei einer Notiz schloss das Fenster | Später, sofort behoben | es bleibt offen; nach einer Ablehnung der zentralen Prüfung schließt es weiter (OP-54) | UI `tasks-note-elsewhere` |
| Scheiterte das Abschließen einer mitgenommenen Aufgabe, schloss das Fenster | Später, sofort behoben | Antwort geprüft (gelesen, ohne eigenen Test) | `qml/editors/TaskEditor.qml` |
| Eine mitgenommene, erledigte Aufgabe galt als neue Reihenfolge | Später, sofort behoben | nur übernommene Aufgaben zählen | `theOrderOfTasksIsAChangeOnlyWhenItWasChanged` |
| Zwei Geräte archivieren und löschen denselben Schüler: zwei gleiche Einträge | Später | bewusst so (keiner kann fehlen), jetzt beschrieben | `docs/sync.md` |

Beim Nachbauen fiel auf: Die Meldung unten im Fenster lag über „Speichern“ und schluckte den Tipp. Sie liegt jetzt darüber (UI `lesson-elsewhere`).

## Prüfrunde 3 (30.12.2026, Stand `4bad3019`)

Beide Prüfer haben den Code gelesen, keiner hat gebaut; einer hat seine vier Blocker als SQLite-Modell nachgestellt. Alle Befunde stimmten; die reparierten Abläufe waren vor der Reparatur im roten Test zu sehen.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Ein Beitrag, der erst nach dem Archivieren und Löschen einer Veranstaltung ankam, war nirgends zu sehen | Blocker im Zweifel (S1), auch auf `main` | die Veranstaltung ist wieder da, mit ganzem Programm (Entscheidung vom 30.12.2026, Variante A) | `aLateProgrammeItemBringsTheEventBack`, `whatTheArchiveOfAnEventShowsIsInTheList`, UI `event-back` |
| Für wen eine Erinnerung ist, setzte sich aus zwei Änderungen zusammen | Blocker (Regel Y), auch auf `main` | die drei Felder sind eine Änderung | `whatBelongsTogetherIsChangedTogether`, `aFormShowsWhatWasChangedElsewhere`, UI `forms-elsewhere` |
| Offenes Fenster einer Veranstaltung oder Aktivität mischte Tag und Uhrzeit | Blocker (Regel Y) | ein gemeinsamer Weg zum Speichern, der nachfragt | `aFormShowsWhatWasChangedElsewhere`, UI `forms-elsewhere` |
| Ein neuer Unterricht ohne Notizen brachte den gelöschten Schüler nicht zurück | Blocker im Zweifel (S1) | der Beginn zählt wie alles, was das Archiv zeigt | `aNewLessonAloneBringsTheStudentBack` |
| Schülerarchiv und Auftritte nannten einen anderen Titel als das festgeschriebene Programm | Blocker im Zweifel (OP-113) | beide lesen `programmeRow` | `whatWasShownIsWrittenIn` |
| Zwei Schüler in einem Einzelunterricht, wenn zwei Geräte ihn verschieden ersetzen | Blocker im Zweifel (Regel Y), auch auf `main` | bleibt nach Entscheidung des Nutzers vom 30.12.2026 (Variante A): nichts geht verloren, beide sind zu sehen, ein Tipp im Unterricht löst es | OP-119 |
| Angaben zu einem Leihinstrument, das nicht geliehen ist, brachten den Schüler zurück | Später, sofort behoben | gezählt wird nur, was das Archiv zeigt | `nothingNewBringsNobodyBack` |
| Entwurf von vor dem Update, in dem nur das Datum geändert war | Später | bekannte Grenze | OP-119 |

## Prüfrunde 4 (30.12.2026, Stand `ecc432c3`)

Beide Prüfer haben den Code gelesen, keiner hat gebaut; einer hat zwei Blocker als SQLite-Modell nachgestellt. Alle Befunde stimmten. Drei von ihnen hatten dieselbe Ursache: Das Programm wurde mit der Veranstaltung gelöscht, und nur das löschende Gerät wusste, was dazugehörte. Deshalb ist hier der Aufbau geändert statt jede Stelle einzeln (Leitlinien §4.8).

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Ohne einen einzigen Schüler galt jedes Gerät als neu, nichts wurde zurückgeholt | Blocker (S1) | neu ist nur, wo außer Einstellungen nichts steht | `anEventWithoutStudentsIsNoFirstSync` |
| Bei drei Geräten kam die Veranstaltung je nach Reihenfolge nur mit dem neuen Stück zurück | Blocker im Zweifel (S1) | das Programm bleibt unter der gelöschten Veranstaltung | `anEventIsBackWholeInEveryOrder` |
| Auf dem Gerät, das nicht gelöscht hatte, kam sie ohne das alte Programm zurück | Blocker im Zweifel (S1) | ebenso | `anEventIsBackWholeInEveryOrder` |
| Ein Stück eines gelöschten Schülers, anderswo in ein Programm eingetragen, stand nirgends | Blocker im Zweifel (S1) | der Schüler ist wieder da (Entscheidung vom 29.12.2026) | `aProgrammeWithAPieceOfADeletedStudent` |
| Der Schutz übernommener Planungen endete nach einem Jahr | Blocker im Zweifel (S1) | keine Frist mehr | `aPlanTakenOverLongAgo` |
| Ein anderswo bewusst entferntes Stück kam mit zurück | Später, sofort behoben | ebenso durch den neuen Aufbau | `anEventIsBackWholeInEveryOrder` |
| Eine zurückgeholte Planung war nach einem abgebrochenen Abgleich nicht gleich zu sehen | Später, sofort behoben | die Ansichten laden neu, auch ohne Meldung | `aPlanTakenOverLongAgo`, `whoWasBroughtBackIsInTheListAtOnce` |
| Bei einem Schreibfehler stand der Text der Datenbank im Fenster | Später, sofort behoben | übersetzte Meldung | `aFormShowsWhatWasChangedElsewhere` |
| Eine Kopie einer Planung an einem anderen Tag ging in die falsche Stunde | Später, sofort behoben | ein Zieltag für alle Kopien | `aCopyOnAnotherDayGoesToTheSameLesson` |

Der Nutzer fragte dazu, ob solche Reste nie gelöscht werden. Gelöschtes wird in Qupil von Anfang an nur markiert, damit die anderen Geräte davon erfahren. Das endgültige Entfernen steht jetzt als OP-121 vor der Freigabe für echte Schülerdaten.

## Prüfrunde 5 (30.12.2026, Stand `036ada93`)

Beide Prüfer haben den Code gelesen, keiner hat gebaut. Alle Befunde stimmten; jeder, der nicht nur ein älteres Qupil betraf, war vor der Reparatur im roten Test zu sehen. Ihre gemeinsame Ursache nennt ein Prüfer selbst: Aus dem jetzigen Zustand wurde auf die Absicht geschlossen. Deshalb steht jetzt in den Daten, warum etwas gelöscht ist, und das Raten ist entfernt (Leitlinien §4.8).

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Eine mitgenommene Aufgabe, inzwischen anderswo in die heutige Stunde übernommen, wurde beim Abhaken gelöscht | Blocker (Regel Y, S1) | was der Editor aus einer früheren Stunde geladen hat, löscht er nie | `anEarlierTaskTakenAlongElsewhereIsNotDeleted` |
| „Als durchgeführt markieren“ bei einer anderswo gelöschten Veranstaltung legte Aktivitäten an und beendete Werke | Blocker (Regel Y) | abgelehnt; das Fenster schließt, wenn die Veranstaltung weg ist | `anEventDeletedElsewhereIsNotFinished`, UI `event-finish-elsewhere` |
| Ein bewusst herausgenommener Mitspieler stand nach dem Löschen des Schülers wieder im vergangenen Programm | Blocker im Zweifel (OP-113), auch mit einem Gerät | das Stück sagt, ob es mit dem Schüler ging | `aRemovedPlayerDoesNotReturn` |
| In abgeschlossenen Veranstaltungen ohne oder mit künftigem Datum, oder wenn niemand der Gruppe mehr da ist, fehlten Mitspieler | Blocker im Zweifel (OP-113, S1) | es zählt, wann abgeschlossen wurde; alle Kopien werden gefragt | `aFinishedProgrammeNamesWhoPlayed`, `whoLeftBeforeItWasFinishedDidNotPlay` |
| Löscht ein **älteres** Qupil eine Veranstaltung: Änderungen an Titel oder Beitrag bleiben unsichtbar (beide Prüfer), ein bewusst entferntes Stück kommt zurück, und ab 500 ms Pause fehlt ein Teil des Programms | drei Blocker im Zweifel (S1) | dem Nutzer vorgelegt; Entscheidung vom 31.12.2026, Variante A: Was ein älteres Qupil gelöscht hat, bleibt gelöscht, das Raten ist entfernt; der TestFlight-Text bittet, alle Geräte zu aktualisieren | `anEventAnOlderQupilDeletedStaysDeleted`, OP-119 |
| Ein zurückgeholter Unterricht war nicht gleich zu sehen | Später, sofort behoben | die Ansichten laden neu | `aLessonThatIsThereAgainIsShown` |
| Scheitert das Abhaken der Planung am Schreiben, sagt das Fenster „anderswo geändert“; noch einmal übernommen, gibt es die Aufgaben doppelt | Später | neu OP-122 | OP-122 in `.qupil-wissen/themen/qupil2-offene-punkte.md` |

## Prüfrunde 6 (31.12.2026, Stand `4f23cb2a`)

Ein Prüfer hatte keinen Befund, der andere vier Blocker. Beide haben gelesen, nicht gebaut. Alle vier stimmten und waren vor der Reparatur im roten Test zu sehen (`f5ddcf40`).

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Eine Aufgabe einer früheren Stunde, geändert und im selben Fenster abgehakt, verlor die Änderung | Blocker (Regel Y); ein Gerät genügt, auch auf `main` | das Fenster sagt ausdrücklich „bleibt in ihrer Stunde“ (`stays`); Text und Abschluss werden in einem Schritt gespeichert | `anEarlierTaskEditedAndDoneKeepsBoth`, `anEarlierGroupTaskDoneByOneStaysOpenForTheOthers`, UI `tasks-done-edited` |
| Anderswo nur umgestelltes Programm einer hier gelöschten Veranstaltung blieb unsichtbar; ein Test hatte das sogar festgeschrieben | Blocker (S1, Entscheidung vom 30.12.2026) | die Reihenfolge gehört zum Programm; verglichen wird sie selbst, nicht die Nummer | `aLateProgrammeItemBringsTheEventBack`, `whatTheArchiveOfAnEventShowsIsInTheList` |
| Etwas anderswo geändert und danach bewusst gelöscht kam mit dem Schüler zurück | Blocker im Zweifel (Regel Y) | jeder Grund fragt am Ende noch einmal, ob die Löschung noch von diesem Gerät ist; so auch für Unterricht und Schüler | `whatWasDeletedThereAfterwardsStaysDeleted` |
| Gruppenstück, dessen genannte Kopie gelöscht ist: Der Mitspieler steht im Programm, im Übeheft fehlte der Auftritt | Blocker im Zweifel (OP-103, OP-113) | es zählt die eigene Kopie, gelesen wird weiter nur der eigene Titel (S4) | `aRestoredGroupEventIsInTheRemainingPlayersBooklet` |
| Dieselbe Frage „wer spielt mit?“ an zwei weiteren Stellen (selbst gefunden): Wessen Kopie herausgenommen war, wurde nicht mehr zum Vorspiel vorgeschlagen, und das Schülerarchiv nannte die Veranstaltung | Später, sofort behoben | herausgenommene Kopien zählen nicht | `aRemovedPlayerIsAskedForAnotherRecital` |
| Scheitert das Zurückholen am Schreiben, gilt der Abgleich trotzdem als gelungen; die Vormerkung bleibt | Später | neu OP-123 | OP-123 in `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| App und Abgleich führen je eine eigene Uhr | Später; kein Verlust nachgewiesen | neu OP-124 | OP-124 ebenda |
| Veranstaltung ohne Datum wieder geöffnet und noch einmal abgeschlossen: der frühere Zeitpunkt gilt nicht mehr | Später | OP-116 ergänzt | OP-116 ebenda |

**Durchgang durch den ganzen PR (frischer Agent, 31.12.2026)** mit nur einer Frage: Wo wird aus einem Zustand auf eine Absicht geschlossen? Bis auf die Zeile zum Testmodus gibt es alles Folgende auch auf `main`.

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Bei einem Gruppenstück nur eine Kopie gelöscht: War es die, die der Programmpunkt nennt, verschwand das ganze Stück aus dem Programm, auch aus vergangenen | Blocker im Zweifel (S1), ein Gerät | eine andere Kopie tritt an ihre Stelle | `aGroupsPieceStaysInTheProgramme`, `aPieceDeletedForAllLeavesTheProgrammesToCome`, `aPieceOfWhoLeftDoesNotKeepAProgrammeToCome` |
| „Für alle“ änderte und löschte auch, was bei Ehemaligen steht, obwohl das Fenster nur die jetzigen Schüler zählt | Blocker im Zweifel (S1), ein Gerät | dem Nutzer vorgelegt; Entscheidung vom 31.12.2026, Variante A: „für alle“ heißt, wer jetzt in der Gruppe ist, auch wer zurückgekommen ist | `forAllMeansWhoIsInTheGroupNow`, `whoCameBackIsInTheGroup` |
| Dazu im Testmodus: Eine Stelle, die „für alle“ nachträglich „Nur für mich“ wird, blieb beim Ehemaligen offen lesbar | Blocker im Zweifel (S4), durch die Reparatur davor entstanden | wird etwas Neues privat, wird der eigene Text des Ehemaligen ganz privat, gleich mit welchen Worten; überschrieben wird er nie. (Test und Code der letzten Vereinfachung stehen zusammen in `471b0202`, der rote Test davor ist `2e0d6336`) | `whatIsMadePrivateIsPrivateAtWhoLeftToo` |
| Neue Planung „für alle“ (oder privater Teil einer Planung in die Notiz): Hatte einer an dem Tag schon etwas Eigenes, bekam nur er den Text | Blocker im Zweifel, ein Gerät | für jeden einzeln: anhängen oder neu anlegen | `aPlanForAllReachesEverybody` |
| „Stücke beenden“ gab schon beendeten Stücken ein neues Enddatum | Später, sofort behoben | beendete behalten ihren Tag | `aPieceFinishedBeforeKeepsItsEnd` |
| Hin- und zurückgetauschte Reihenfolge holt die Veranstaltung zurück; begrenzte Notizliste übersieht im Aufgabenfenster die Notiz eines alten Tages; „erledigt“, geändert und anderswo gelöscht, mit „für alle“ | Später, nichts geht verloren | aufgeschrieben | OP-116 |

## Prüfrunde 7 (31.12.2026, Stand `471b0202`)

Zwei Prüfer, je zwei Blocker. Alle vier stimmten, nachgewiesen im roten Test (`60d28511`) oder im Code. Zwei davon wurden dem Nutzer vorgelegt.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Eine Aufgabe nur bei einer Schülerin anderswo gelöscht: Speichern „für alle“ im noch offenen Fenster löschte sie auch beim Mitschüler | Blocker (S1) | das Fenster zeigt sie noch, also behalten die anderen ihre; herausgenommen heißt nur, was im Fenster fehlt | `aTaskDeletedForOneStaysForTheOthers` |
| „Für alle 3 Schüler speichern“, geändert wurden nur die zwei, die den Eintrag haben | Blocker im Zweifel, ein Gerät | dem Nutzer vorgelegt; Entscheidung vom 31.12.2026, Variante A: Bei Vorhandenem zählt das Fenster, wer es hat, und sagt „Bei allen 2 Schülern mit diesem Eintrag ändern“; Neues geht an alle (`DataService::reached`) | `whoIsNewGetsNothingOld`, UI `group-who-has-it` |
| Korrekturen am vergangenen Programm (Reihenfolge, herausgenommen) von einem anderen Gerät gingen verloren, wenn der Schüler hier gelöscht worden war | Blocker (Entscheidung vom 28.12.2026) | dem Nutzer vorgelegt; Entscheidung vom 31.12.2026, Variante A: Der Programmpunkt bleibt derselbe Datensatz und bekommt nur den festgeschriebenen Text dazu | `whatIsChangedInAPastProgrammeArrives` |
| Ein Mitspieler, auf zwei Geräten herausgenommen, stand wieder im Programm | Blocker im Zweifel | genannt wird nur, wer mit dem Schüler gelöscht wurde, nicht wer herausgenommen war | `aPieceTakenOutOnTwoDevicesIsOut` |
| Eine beim Mitschüler schon erledigte Kopie wanderte mit in die nächste Stunde | Später, sofort behoben | sie bleibt in ihrer Stunde | `aClosedCopyStaysInItsLesson` |
| Eine verschobene Veranstaltung nannte im kommenden Programm noch den gelöschten Schüler | Später, sofort behoben | Festgeschriebenes gilt nur für das, was damals vorbei war | `aPostponedEventIsStillToCome` |
| OP-116 nennt Tests, die es noch nicht gibt | Später | in OP-116, OP-123 und OP-124 steht jetzt „noch zu schreiben“ | `.qupil-wissen/themen/qupil2-offene-punkte.md` |

**Gegenprüfung vor Runde 8 (frischer Agent, 31.12.2026)**, rote Tests in `8a9c3c80`:

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Dieselbe Notiz oder dasselbe Stück noch einmal geöffnet: Die Zahl im Fenster war die vom ersten Mal | Blocker (Regel Y), durch die Reparatur davor entstanden | die Zahl folgt jeder Änderung, auch bei offenem Fenster. (Der UI-Fall kam mit der Reparatur, nicht davor) | UI `group-who-has-it` |
| Notiz aus der Planung einer einzelnen Schülerin, „für alle 3“ eingeschaltet: Nur sie bekam die Notiz | Blocker (Regel Y), auch auf `main` | der Schalter gilt so, wie er dasteht | `aNoteFromOnesPlanIsForAllWhenSaid` |
| Aufgabe anderswo bei einer gelöscht und hier geändert: Beim Mitschüler entstand sie neu, seine Rückmeldung war weg | Blocker im Zweifel (S1) | wer sie noch hat, behält dieselbe Aufgabe mit dem neuen Text; neu entsteht sie nur, wo sie fehlt | `whatWasTypedReachesWhoStillHasTheTask` |
| Schülerin hier gelöscht, das Gruppenstück auf einem nicht abgeglichenen Gerät für alle gelöscht: Das vergangene Programm war leer, nach einem Abgleich dazwischen nicht | Blocker (Entscheidung vom 28.12.2026), durch die Reparatur davor entstanden | der Punkt eines vergangenen Programms wird nicht mehr gelöscht, nur nicht gezeigt | `aPieceDeletedElsewhereStaysInAPastProgramme`, `aGroupsPieceStaysInTheProgramme` |
| Kleineres, ohne Verlust gespeicherter Inhalte | Später | aufgeschrieben | OP-116, OP-119 |

## Prüfrunde 8 (31.12.2026, Stand `bc29b17e`)

Zwei Prüfer, sechs Befunde, vier davon als Blocker. Alle sechs stimmten beim Lesen; zwei sind im roten Test nachgewiesen (`51246f57`).

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Neues Gerät, der erste Abgleich bricht ab, dort wird ein Schüler gelöscht: Was der Rest noch zu ihm brachte, blieb verborgen | Blocker (S1, OP-103) | zurück kommt auch nach dem ersten Abgleich, wer hier gelöscht oder beschrieben wurde; der übrige Verlauf bleibt Verlauf | `aDeletionAfterABrokenOffFirstSync`, `oneWritesUnderWhomTheOthersDeletedInTheFirstSync` |
| Eigene Aufgabe anderswo gelöscht, hier nur die Art geändert: Die Änderung erreichte die anderen nicht | Später, sofort behoben | die Art zählt als Änderung wie der Text | `aKindChangedReachesWhoStillHasTheTask` |
| Neue Planung einer Gruppe: Der Schalter sprach von Aufgaben | Später, sofort behoben | „Für alle 3 Schüler speichern“ | UI `group-who-has-it` |
| Festgeschriebener Auftritt fehlt im Archiv eines Mitspielers, der das Stück danach abgegeben hat | Blocker im Zweifel (OP-113) | nicht einzeln repariert, siehe unten | OP-125 (1) |
| Festgeschriebener Punkt einer danach verschobenen Veranstaltung bleibt im kommenden Programm, wenn das Stück gelöscht wird | Blocker (OP-113) | ebenso | OP-125 (2) |
| Veranstaltung ohne Datum wieder geöffnet und noch einmal abgeschlossen: Der gelöschte Mitspieler steht noch da | Blocker im Zweifel (OP-113) | ebenso | OP-125 (3) |

**Vergangene Programme:** In OP-125 war festgelegt, dass bei einem weiteren Blocker hier zuerst der Umbau vorgeschlagen wird. Das ist geschehen. Entscheidung des Nutzers vom 31.12.2026 (Variante A): Dieser PR wird ohne den Umbau fertig, die drei Fälle sind bekannte Grenzen (OP-125), und der Umbau kommt in Phase 6, vor der Freigabe. Bis dahin ist bei vergangenen Programmen nur Blocker, was Gespeichertes verliert.

**Gegenprüfung vor Runde 9 (frischer Agent, 31.12.2026)**, rote Tests in `1f15d79e` und `e0ee3e30`. Gemeinsame Ursache der drei Funde: Es gab keine Stelle, die sagt, was von diesem Gerät ist. Jetzt sagt es `Store::isFromHere`.

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Nach abgebrochenem erstem Abgleich hier etwas geschrieben, der Rest bringt die alte Löschung des Schülers: Beides war unsichtbar | Blocker im Zweifel (S1), schon vorher so | wie oben, auch für Geschriebenes | `whatWasWrittenAfterABrokenOffFirstSync` |
| Nach dem Laden einer Sicherung galten die eigenen Löschungen nicht mehr als eigene; eine anderswo geänderte Notiz kam nicht zurück | Blocker im Zweifel (S1), schon vorher so | das Gerät merkt sich seine frühere Kennung | `aLoadedBackupKnowsWhatWasDeletedHere` |
| Danach zählte auch, was das andere Gerät erst nach der Sicherung gelöscht hatte: Richtig Gelöschtes kam zurück | Blocker (Regel Y), durch die Reparatur davor entstanden | die frühere Kennung zählt nur bis zur Sicherung | `aBackupIsNotAskedForWhatCameAfterIt` |

Bekannte Grenze: Eine anderswo **geänderte** Notiz kann nur das Gerät zurückholen, das gelöscht hat. Gibt es dieses Gerät nicht mehr, bleibt sie gelöscht (OP-119 (12)). Neue Notizen rettet jedes aktuelle Gerät.

## Prüfrunde 9 (01.01.2027, Stand `3f2e7c04`)

Zwei Prüfer, vier Befunde, drei davon als Blocker. Alle vier stimmten und sind im roten Test nachgewiesen (`5e124051`). Gemeinsame Ursache: Ob das, was hier gespeichert wird, danach jemand sieht, war nirgends geprüft; das Zurückholen sah nur auf das, was der Abgleich bringt.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Eine neue Notiz wird gespeichert, nachdem der Abgleich die Löschung des Schülers gebracht hat: gespeichert, aber unsichtbar (auch auf `main`) | Blocker (S1, OP-103) | `Store::showWritten`, in der Transaktion jedes Speicherns: Gehört Neues zu einem gelöschten Schüler, Unterricht oder einer gelöschten Veranstaltung, ist er wieder da, und Qupil sagt es (Entscheidung vom 29.12.2026, Variante A). Eine Stelle für Notiz, Stück, Planung, Aufgabe, Aktivität, Erinnerung, Ausleihe, Unterricht und Programm | `whatIsSavedForADeletedStudentIsSeen`, `aContributionToADeletedEventIsSeen`, UI `student-gone-while-writing` |
| Der erste Abgleich fragte vor der Schreibsperre, ob hier etwas geschrieben wurde; eine Notiz, auf deren Speichern er wartete, zählte nicht | Blocker im Zweifel (S1) | die Frage steht in der Transaktion | `aSaveTheFirstSyncWaitsForIsNotHistory` (zwei Verbindungen) |
| Nach abgebrochenem erstem Abgleich hier in einen Unterricht eingetragen oder die Telefonnummer geändert: Der Rest brachte die alte Löschung, beides war unsichtbar | Blocker im Zweifel (S1) | ein hier angelegter Unterricht zählt, und was hier nach der Löschung geändert wurde | `whatWasWrittenAfterABrokenOffFirstSync` |
| Zwei Zurückgekehrte mit gleichem Namen: nur eine Meldung | Später, sofort behoben | gemerkt wird mit der Kennung | `twoOfOneNameAreBothTold` |

**Gegenprüfung vor Runde 10 (frischer Agent, 01.01.2027)**, rote Tests in `35858d8e` und `6d058c83`. Er hat alle Wege durchgesehen, die Vorhandenes ändern:

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Ein vorhandenes Stück geändert, das inzwischen anderswo gelöscht ist: „gespeichert“, aber weg (auch auf `main`) | Blocker im Zweifel (S1) | wird abgelehnt, der Text bleibt im Fenster | `aPieceDeletedElsewhereIsNotSavedUnseen` |
| Dasselbe bei einem Unterricht mit Vorgeschichte | Später, sofort behoben | ebenso | `aLessonDeletedElsewhereIsNotSavedUnseen` |
| Der Entwurf einer Notiz wurde verworfen, wenn der Schüler inzwischen anderswo gelöscht war | Später, sofort behoben (kein Test davor) | er öffnet sich wieder; gespeichert ist der Schüler mit ihm da. War es eine Gruppennotiz, gilt er nur noch für diesen Schüler (nur gelesen) | UI `student-gone-while-writing` |
| Kleineres ohne Verlust von Getipptem | Später | aufgeschrieben | OP-116 |

## Prüfrunde 10 (01.01.2027, Stand `a5ec4003`)

Zwei Prüfer, zusammen vier verschiedene Befunde. Alle stimmten und sind im roten Test nachgewiesen (`ac27502f`, `b507ee81`). Gemeinsame Ursache der ersten und dritten Zeile: `showWritten` fragte nach der Art des Schreibens (neu, anders zugeordnet), nicht danach, ob das Gespeicherte zu sehen ist.

| Befund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Eine vorhandene Planung, deren Unterricht anderswo gelöscht wurde, im offenen Fenster oder aus einem Entwurf geändert: gespeichert, aber unsichtbar (beide Prüfer) | Blocker im Zweifel (S1) | jede wirkliche Änderung an etwas, das zu einem Unterricht gehört, fragt `showWritten`; unverändert Gespeichertes holt niemanden zurück | `anOldPlanChangedForADeletedLessonIsSeen` (geändert, ergänzt, unverändert) |
| Nach der Löschung anderswo hier nur etwas geändert, was kein Archiv zeigt (Vorspielabstand, geleertes Feld): Der Schüler kam zu Unrecht zurück | Blocker im Zweifel (Regel Y), durch die Reparatur aus Runde 9 entstanden | es zählt nur, was das Archiv zeigen würde, mit derselben Funktion wie auf dem löschenden Gerät | `whatNoArchiveShowsBringsNobodyBack` |
| Ein Stück fürs Programm ausgewählt, das währenddessen anderswo gelöscht oder schon aufgenommen wurde: „hinzugefügt“, aber nicht zu sehen oder doppelt | Blocker im Zweifel (ein Prüfer), Später (der andere) | die Auswahl lässt Verschwundenes weg, beim Speichern wird noch einmal geprüft | `aPieceDeletedElsewhereIsNotPutInAProgrammeUnseen`, UI `event-piece-gone` |
| Eine beim Mitschüler erledigte Aufgabe bekam in ihrer alten Stunde den Platz der mitgenommenen | Später, sofort behoben | was in einer früheren Stunde bleibt, behält dort seinen Platz | `aClosedCopyKeepsItsPlaceInItsLesson` |

Dabei aufgefallen: Die Zeilen der Stückauswahl hatten keinen Namen für die Bedienungshilfen; jetzt werden Titel und Mitspieler vorgelesen.

**Gegenprüfung vor Runde 11 (frischer Agent, 01.01.2027)**, roter Test in `340788f9`. Er ist jede Art von Eintrag durchgegangen: neu, geändert, unverändert gespeichert, selbst gelöscht, mit Schüler, Unterricht oder Veranstaltung gelöscht, und was Qupil selbst schreibt (das meiste nachgestellt, der Rest gelesen). Kein Blocker. Im gewöhnlichen Betrieb holt nichts, was Qupil selbst schreibt, einen absichtlich Gelöschten zurück. Zwei Funde: Ein Stück, das schon im Programm einer inzwischen gelöschten Veranstaltung steht, meldete Erfolg (durch die Reparatur davor entstanden, behoben, `aPieceDeletedElsewhereIsNotPutInAProgrammeUnseen`); und ein Fall mit Resten auf einem neuen Gerät (OP-119 (14)).

## Prüfrunde 11 (01.01.2027, Stand `642c7b55`)

Ein Prüfer: bestanden, kein Blocker, eine Kleinigkeit. Der andere: ein Blocker im Zweifel, zwei Kleinigkeiten. Der Blocker im Zweifel und die zweite Zeile sind nachgestellt, die beiden anderen gelesen; alle stimmen. In keinem Fall geht Gespeichertes verloren. Am Code wurde danach nichts mehr geändert.

| Befund | Einstufung | Wohin |
|---|---|---|
| Nach der Löschung eines Schülers auf einem anderen Gerät hier, noch vor dem Abgleich, die Beschreibung oder das Datum seines Leihinstruments geleert, „geliehen“ bleibt an: Er kommt zu Unrecht zurück, mit Meldung | Blocker im Zweifel (Regel Y); Entscheidung des Nutzers vom 01.01.2027 (Variante A): bekannte Grenze | OP-127 (1) |
| Ebenso, wenn ein Feld geändert und wieder zurückgeändert wurde | Später | OP-127 (2) |
| Zwei Stücke auf einmal in eine anderswo gelöschte Veranstaltung, eines stand dort schon: Je nach Reihenfolge wird beides abgelehnt oder die Veranstaltung ist zurück | Später | OP-127 (3) |
| Eine mitgeführte Aufgabe wird anderswo abgeschlossen, während das Aufgabenfenster offen ist: Beim Speichern wandert sie trotzdem in die nächste Stunde | Später | OP-127 (4) |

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

Nach den Reparaturen zu Prüfrunde 2:

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Tag und Uhrzeit mischten sich weiter, wenn zwei Geräte nacheinander änderten: Die erste Reparatur galt nur im Fenster | Blocker, auch auf `main` | Felder, die zusammengehören, gelten beim Abgleich als eine Änderung | `whatBelongsTogetherIsChangedTogether`, `theEndOfAnActivityIsAChangeOfItsOwn` |
| Ausleihe, Kontaktdaten, Daten eines Werks oder einer Aktivität brachten den Schüler nicht zurück | Blocker im Zweifel (S1), auch auf `main` | eine Tabelle der archivierten Felder statt Einzellisten | `whatTheArchiveShowsBringsTheStudentBack`, `whatTheArchiveShowsIsInTheList`, `lentMusicIsSeenWhereItWasLent` |
| Eine Erinnerung, die anderswo jemand anderem gegeben wurde, ging mit dem gelöschten Schüler verloren; ebenso der neue Text einer Erinnerung zu einem gelöschten Unterricht | Blocker im Zweifel (S1), auch auf `main` | die Erinnerung bleibt, der Schüler nicht | `aReminderGivenElsewhereStaysWithoutTheStudent`, `aReminderWithANewTextStaysWithoutItsLesson` |
| Fehlalarme: Aufgabe rückt nur in die nächste Stunde, Ausleihe schon zurückgegeben | Später, sofort behoben | verglichen wird, was das Archiv zeigt | `nothingNewBringsNobodyBack` |

**Letzte Prüfung (30.12., am Stand `9f17cf6b`):** Die Reparaturen halten. Zwei kleine Reste (neuer Text einer Unterrichts-Erinnerung, Erinnerung hin und zurück) sind in `4bad3019` behoben; diesen Commit hat danach kein Agent mehr geprüft.

Nach den Reparaturen zu Prüfrunde 3 hat der Agent zusätzlich fünf Listen ganz durchgesehen: jede Funktion, die mehrere Datensätze löscht oder beendet; zusammengehörende Felder je Tabelle; jedes Formular über einen Abgleich; alle Leser von Programmen, Stücken und Unterricht; Annahmen über mehrere Datensätze.

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Aus einer Planung wird hier eine Notiz oder Aufgabe, dort war ein Punkt ergänzt: Der Punkt ging verloren, auch wenn ein Rest geplant blieb | Blocker (S1), auch auf `main` | übernommen ist nicht gelöscht; der Rest ist eine eigene Planung | `aPointAddedToAPlanThatWasTakenOver`, `aPlanOnlyMovedElsewhereStaysTakenOver` |
| Leihinstrument: Rückgabe dort, neues Instrument hier ergab „nicht geliehen“ | Blocker im Zweifel (S1), auch auf `main` | die neue Beschreibung sagt „geliehen“ mit | `anInstrumentRentedAnewIsRented`, `whatBelongsTogetherIsChangedTogether` |
| Ein Gruppenstück stand nur im Übeheft eines Mitspielers; die erste Reparatur zeigte dort den Titel der fremden Kopie | Später, sofort behoben; die Reparatur im Zweifel S4 | jeder liest den Titel seiner eigenen Kopie | `aGroupsPieceIsInEveryBooklet` |
| Hängt Qupil etwas an eine vorhandene Planung oder Notiz an, die ein anderes Gerät vor dem Abgleich auch geändert hat, gewinnt eine Fassung ganz | im Zweifel (S1), auch auf `main` | dem Nutzer vorgelegt; Entscheidung vom 30.12.2026, Variante A: bekannte Grenze, gelöst im Aufräumschritt vor Phase 5 | OP-120 |
| Sechs weitere Grenzen ohne Verlust von Notizen | Später | aufgeschrieben | OP-119 |

**Letzte Prüfung (30.12., am Stand `ecc432c3`):** Die Reparaturen halten; der eine offene Befund ist OP-120.

Nach dem neuen Aufbau zu Prüfrunde 4:

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Wurde der Schüler gelöscht, während die Veranstaltung gelöscht war, fehlte sein Name bei einem Gruppenstück | im Zweifel (S1) | ein vergangenes Programm nennt auch, wer danach mit seinem Stück gelöscht wurde | `whoPlayedIsNamedWhenTheEventIsBack` |
| Die erste Fassung davon nannte auch, wen man bewusst herausgenommen hatte | Blocker (Regel Y), nur im Zwischenstand | nur, wer mit dem Schüler oder Unterricht gelöscht wurde | `whoPlayedIsNamedWhenTheEventIsBack` |
| Ein älteres Qupil wurde an der Zeit erkannt: falsch, wenn eine Uhr vorgeht oder das Gerät langsam ist | Später, sofort behoben | am Änderungsprotokoll; seit Prüfrunde 5 wird gar nicht mehr geraten | `anEventAnOlderQupilDeletedStaysDeleted` |
| Fehlalarme bei Stücken gelöschter Schüler | Später, sofort behoben | nur neu eingetragene Stücke in einer vorhandenen Veranstaltung | `aProgrammeWithAPieceOfADeletedStudent`, `aGroupsPieceWhosePlayersAreDeletedOnTwoDevices` |
| Komponisten gelöschter Veranstaltungen wurden weiter vorgeschlagen | Kleinigkeit, sofort behoben | nur aus vorhandenen | `composersOfADeletedEventAreNotOffered` |
| Das erste Zeichen schrieb ein Feld der Veranstaltung mit: Abgeschlossen wurde wieder „geplant“ | Später, nur im Zwischenstand | eine eigene Einstellung als Zeichen | `aLateProgrammeItemBringsTheEventBack` |

**Letzte Prüfung (30.12., am Stand `595da7cb`):** kein Blocker. Der letzte Fund der Tabelle ist danach in `036ada93` behoben.

Nach den Reparaturen zu Prüfrunde 5:

| Fund | Einstufung | Reparatur | Nachweis |
|---|---|---|---|
| Etwas schon Gelöschtes noch einmal gelöscht: Der Grund (1 oder 2) wurde überschrieben, ein Name fehlte dann | Später, sofort behoben | Gelöschtes bleibt, wie es ist | `deletedAgainItStaysAsItWas` |
| Zwei Geräte schließen dieselbe Veranstaltung ab: Auftritte doppelt | Später, auch auf `main`; nichts geht verloren | eine feste Kennung überschrieb eine Korrektur und ist wieder zurückgenommen; bekannte Grenze | OP-116 |
| Drei Fälle nur bei offenem Fenster oder zwei Geräten vor dem Abgleich | Später | aufgeschrieben | OP-116 |

**Prüfung am Stand `4f23cb2a`:** kein Blocker, nichts Falsches gefunden (gelesen).

**Nach den Reparaturen zu Prüfrunde 6** hat derselbe Agent jede Änderung geprüft und den ganzen PR noch einmal durchsucht. Was er fand und wie es behoben ist, steht oben unter „Durchgang durch den ganzen PR“.

**Prüfung am Stand `471b0202`:** kein Blocker (gelesen).

**Nach den Reparaturen zu Prüfrunde 7** fand derselbe Agent die vier Blocker, die oben unter „Gegenprüfung vor Runde 8“ stehen. **Nach Prüfrunde 10:** siehe „Gegenprüfung vor Runde 11“; am Stand `16df879a` kein Blocker, die Zeile danach (`642c7b55`) hat kein Agent mehr geprüft. **Nach Prüfrunde 9:** siehe „Gegenprüfung vor Runde 10“; am Stand `94acf82e` kein Blocker, die zwei Reparaturen danach (`a5ec4003`) hat kein Agent mehr geprüft. **Nach Prüfrunde 8:** drei Funde, siehe „Gegenprüfung vor Runde 9“; am Stand `3f2e7c04` (nur diese Reparaturen) kein Blocker. **Prüfung am Stand `bc29b17e` (nur die Reparaturen davor):** kein Blocker (teils nachgestellt, teils gelesen, Oberfläche nur gelesen).

**Bewusst auf der sicheren Seite:** Endet der Unterricht auf dem einen Gerät und löscht das andere den Schüler vor dem Abgleich, kommt er mit Hinweis zurück, weil das Ende im Archiv fehlt. Dem Nutzer gesagt am 30.12.2026.

**Die fünf Fälle:** andere Daten im selben Lauf (drei Geräte, Ordner und WLAN), anderes Gerät mit älterem Stand, mehrere Einträge (Gruppenstück, zwei Unterrichte), Abbruch mittendrin (Abgleich bricht nach den Änderungen ab), jeder Zustand der Daten (leeres neues Gerät, ersetztes Gerät).

## 4. Läufe

Code-Commit `642c7b55`, danach nur ein geschärfter Test (`3eb9457c`), ein Fall der Sabotageliste (`08c1870e`) und Unterlagen.

- **`tools/dev/check-all.sh`** grün: Regeln mit Gegentests, Build, alle Testprogramme. Die 43 UI-Fälle je Handy und breit liefen danach in vier kürzeren Reihen (lange Reihen stürzen in Qt 6.4 ab, OP-100), alle grün.
- **Sabotage, nur die betroffenen Fälle** (Entscheidung des Nutzers vom 30.12.2026 für Runde 3, hier ebenso angewendet): die Fälle, deren Stelle oder Test sich seit Runde 10 (`3d7f67d6`) geändert hat; beide Listen laufen einmal vollständig vor dem Merge. Phase 4: 29 von 29 erkannt, von 502 in der Liste. Phase 3: kein Fall betroffen (306 in der Liste). Ein Fall blieb beim ersten Mal unerkannt, weil zwei Stellen dasselbe verhindern; er schaltet jetzt beide aus und wurde erkannt (`08c1870e`). Ausgaben: `.qupil-wissen/pruefberichte/2027-01-01-sabotage-runde-11.txt`.
- **CI auf `642c7b55`:** jede Prüfung mindestens einmal grün: Regeln, Sanitizer, Linux, Windows, macOS, iOS (build check), Textlänge und Android. Danach ändern sich nur ein Test, die Sabotageliste und Unterlagen; der Lauf des letzten Commits steht im PR.

**Vollständiger Sabotagelauf vor dem Merge** (beide Listen, 502 und 306 Fälle, auf `9e143ee9`, dem Code aus Runde 11): 807 von 808 Fällen erkannt: Liste 3 alle 306, Liste 4 501 von 502. Nicht erkannt war „P4 N back: only where the student was deleted“. Geprüft: Die App fragt an zwei Stellen, ob dieses Gerät den Schüler gelöscht hat (`mayBeHidden` und `bringBack`), der Fall nahm nur eine davon heraus, die andere fing es auf. Der App-Code ist richtig und blieb unverändert. Der Fall nimmt jetzt beide Stellen heraus (`cafb4ad9`) und wird erkannt. Ausgabe: `2027-01-01-sabotage-vollstaendig.txt`.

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
- OP-103 | Stand: erledigt | Nachweis: `anEventIsBackWholeInEveryOrder`, `anEventWithoutStudentsIsNoFirstSync`, `aProgrammeWithAPieceOfADeletedStudent`, `aPlanTakenOverLongAgo`, `aLateProgrammeItemBringsTheEventBack`, `aNewLessonAloneBringsTheStudentBack`, `aPointAddedToAPlanThatWasTakenOver`, UI `event-back`, `whatTheArchiveShowsBringsTheStudentBack`, `aLateAnswerBringsTheStudentBack`, `aReminderGivenElsewhereStaysWithoutTheStudent`, `aRenamedStudentKeepsTheirEntry`, `anEditOfWhatWasDeletedComesBack`, `anotherEditComesAfterTheStudentIsBack`, `differentStudentsHaveTheirOwnEntries`, `theEntryOfADeletedStudentIsItsOwn`, `whatCameAfterTheDeletionIsSeen`, `whatBelongsToTheStudentBringsThemBack`, `onlyWhatIsHiddenNowComesBack`, `aLessonTheDeleterDidNotKnowIsSeenHere`, `twoDevicesArchiveTheSameStudent`, `archivedAndDeletedIsOneStep`, UI `student-back`
- OP-108 | Stand: erledigt | Nachweis: `aFormShowsWhatWasChangedElsewhere`, `anInstrumentRentedAnewIsRented`, UI `forms-elsewhere`, `aTimeChangedHereAndElsewhereIsNotMixed`, UI `lesson-elsewhere`, `timesTheLessonFormProposesAreNoChange`, `anUnchangedNoteOrPlanIsNotWritten`, `aFormSendsOnlyWhatItsUserChanged`, `theLessonFormTouchesOnlyWhatItsUserChanged`
- OP-110 | Stand: erledigt | Nachweis: UI `tasks-note-elsewhere`, `theOrderOfTasksIsAChangeOnlyWhenItWasChanged`, `theTaskEditorTouchesOnlyWhatItsUserChanged`, `aTaskDeletedElsewhereWhileItWasChangedStays`, `aDeletedPlanIsNotPostponed`
- OP-112 | Stand: erledigt | Nachweis: `aCouplingThatIsNotSavedLeavesNoLink`
- OP-113 | Stand: erledigt | Nachweis: `whoPlayedIsNamedWhenTheEventIsBack`, `aPastProgrammeKeepsADeletedStudent`, `aPastProgrammeWhenTheStudentComesBack`, `programmesPastAndToCome`, `deletedOnTheDayOfTheEvent`, `whatWasShownIsWrittenIn`, `theListCountsWhatTheProgrammeShows`, `aProgrammeAnOlderQupilLeftBehind`
- OP-114 | Stand: erledigt | Nachweis: `anUnchangedProgrammeAcrossNewYearAddsNoCopy`, `anUnchangedStudentOnAnotherDayAddsNoCopy`

Neu auf der Liste: OP-115 (Phase 6) und OP-116 (Phase 5), bekannte Grenzen ohne Verlust; OP-119 (Phase 5), bekannte Grenzen aus Prüfrunde 3; OP-120 (S1, auch auf `main`), eine Planung oder Notiz, an die Qupil etwas anhängt und die ein anderes Gerät auch geändert hat, nach Entscheidung des Nutzers vom 30.12.2026 im Aufräumschritt vor Phase 5; OP-121 (Phase 6), Gelöschtes endgültig entfernen; OP-118 (Phase 6), das Aufräumen nach einer gescheiterten Kopplung; OP-117 (S1, auch auf `main`): ein Gerät aus der Systemsicherung, nach Entscheidung des Nutzers vom 29.12.2026 ein eigener PR direkt nach diesem.

## Abgleich mit den Leitlinien

| Schlüssel | Regel | Wie erfüllt | Nachweis |
|---|---|---|---|
| `A-4.6.1` | Erst suchen, dann bauen | Vorhandener Abgleich, vorhandenes Fenster und vorhandene Texte erweitert | `src/core/Store.cpp`, `qml/AppDialog.qml` |
| `A-4.6.2` | Datenpfade zuerst mit Test | Rot vor Grün je Paket (§3), Sabotageliste | rot `5bfb5436`, `e14e3ff7`, `f66618eb`, `0de7acd6`, `a2ba7c94`, `16ac6083`, `3215692a`, `9d88afbd`, `81f588e1`, `a9a0f8ff`, `f4bbf2bc`, `b5915517`, `809ef885`, `f08c2179`, `b9c6fa69`, `98acf8e0`, `e24e7c04`, `5352d698`, `80fa0258`, `72a82990`, `ac10741b`; `tools/dev/sabotage-phase-4.json` |
| `A-4.6.3` | Auswirkung in der PR-Beschreibung | PR nach Vorlage | `.github/pull_request_template.md` |
| `A-4.6.4` | Regelprüfung grün | Streng, mit Gegentests, in jedem Commit | `tools/dev/check-rules.py`, `tools/dev/test_check_rules.py` |
| `A-4.6.5` | Prüfschleife vor „fertig“ | §4 | `tools/dev/check-all.sh` |
| `A-UI` | Oberflächentest je neuer Funktion | Das neue Fenster und die Schülerseite danach; die Fenster mit einer anderswo geänderten Notiz | UI `student-back`, UI `tasks-note-elsewhere`, UI `lesson-elsewhere`, UI `forms-elsewhere`, UI `event-back` |
| `A-S1` | Kein Datensatz verloren | Der Zweck dieses PRs: nichts Verstecktes, kein überschriebenes Archiv, kein zurückgeschriebener alter Wert, jede eigene Änderung mit eigener Nummer | `whatCameAfterTheDeletionIsSeen`, `ownChangesFromTwoConnectionsAllCount`, `archivedAndDeletedIsOneStep` |
| `A-S2` | Schemaänderungen ergänzend | nicht anwendbar: Schema 8 und 9 unverändert, nur neue Schlüssel in `meta`, die nicht abgeglichen werden | `v8SchemaHasNoV9Columns` |
| `A-S3` | Abgeschlossene Stunden unverändert | nicht anwendbar: Abschlüsse werden nicht berührt; die Tabellen des Aufgabenmodells kommen mit OP-115 dazu | `whatBecamePrivateNoLongerGoesToTheStudent` |
| `A-S4` | Nichts Privates nach außen | Ein Link ohne Kopplung wird wieder entfernt; ein gelöschter Schüler mit offenem Link kommt zurück, damit man ihn beenden kann; im Übeheft steht der Titel der eigenen Kopie eines Gruppenstücks | `aGroupsPieceIsInEveryBooklet`, `aCouplingThatIsNotSavedLeavesNoLink`, `whatBelongsToTheStudentBringsThemBack` |
| `A-S5` | Fremde Dateien löschen nichts | Zurückgeholt wird nur ergänzend, gelöscht nichts; ein neues Gerät deutet Vergangenes nicht um | `onlyWhatIsHiddenNowComesBack`, `cloudFaultsDeleteNothing` |
| `A-4.7-Code` | Prüfauftrag über den ganzen Code | §5 Punkt 1 und der Prüfauftrag nach Vorlage | `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md` |
| `A-4.7-OP` | Offene Punkte genannt | Abschnitt „Offene Punkte“; neu OP-115, OP-116, OP-117, OP-118, OP-119, OP-120, OP-121, OP-122, OP-123, OP-124, OP-125, OP-126, OP-127 | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Zusagen` | Zusagen mit Absicherung | Jede Zusage hat Test oder Listeneintrag | OP-115, OP-116, OP-117, OP-118, OP-119, OP-120, OP-121, OP-122, OP-123, OP-124, OP-125, OP-126, OP-127 in `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Fälle` | Fünf Fälle vor dem Review | Abschnitt „Vorprüfung durch einen frischen Agenten“ | `onlyWhatIsHiddenNowComesBack`, `whatCameAfterTheDeletionIsSeen` |
| `A-4.7-Reparatur` | Zeitpunkt- und Gegner-Gegenprobe | Befunde der Prüfrunden 1 bis 4 und der Vorprüfungen mit Test vor der Reparatur und Sabotagefällen „P4 N“; beide Reihenfolgen der Geräte | `whatCameAfterTheDeletionIsSeen`, `aPastProgrammeWhenTheStudentComesBack` |
| `A-4.7-Runden` | Review-Runden mit festem Ende | Dies ist der Stand für Runde 5; Leitplanke B und Regel Y gelten; Merge nur nach einer Runde ohne Blocker | `.qupil-wissen/pruefauftraege/phase-4-nacharbeiten-runde-5.md` |
| `A-4.8` | Grundriss geprüft | Formulare und Archiv haben je eine zentrale Stelle bekommen, statt jede Stelle einzeln zu flicken; beim zweiten Fehler derselben Art (Runde 1, Befund 2) ist die gemeinsame Ursache behoben, dazu eine Regelprüfung für alle Formulare; in Runde 2 sind drei Einzellisten beim Zurückholen durch eine Tabelle im Schema ersetzt, die ein Test mit dem Archiv vergleicht; in Runde 3 speichern fünf Formulare auf einem gemeinsamen Weg, das Programm hat eine Quelle für alle Leser, und die Suche ging über ganze Listen statt über Fundstellen; in Runde 4 bleibt das Programm unter seiner gelöschten Veranstaltung, statt sich zu merken, was mit ihr ging; nach Runde 7 nutzen Zahl, Speichern und Löschen „für alle“ bei Vorhandenem dieselbe Stelle. Nach Runde 8 sagt eine Stelle, was von diesem Gerät ist (`Store::isFromHere`), nach Runde 9 eine, dass Gespeichertes zu sehen bleibt (`Store::showWritten`). Noch nicht an der Wurzel: vergangene Programme werden immer neu ausgerechnet (OP-125) und Gruppeneinträge sind einzelne Kopien (OP-126); der größere Umbau bleibt der Aufräumschritt vor Phase 5 | `src/app/DocumentService.cpp`, `src/core/Schema.cpp`, `tools/dev/check-rules.py` |
