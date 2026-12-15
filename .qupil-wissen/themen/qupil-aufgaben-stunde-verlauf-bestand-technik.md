# Qupil 2 – Technischer Bestand „Aufgaben, Stunde, Verlauf“

> **Technischer Ist-Zustand – keine fachliche Anforderung. Kann veralten. Vor Architekturentscheidungen am aktuellen Code erneut prüfen.**

**Prüfdatum:** 05.12.2026; gezielte Ergänzungsprüfungen 06.12.2026 (D-36: Einstellung „Aufgaben verwenden“ im Probierstand)  
**Branch:** `test/feedback-assignment`  
**Tatsächlich geprüfter Commit:** `ca6355aa90e3c94e76cd9d4225c6f98ab8b498f4` (`ca6355a`, „Practice book: feedback belongs to the task's assignment“)  
**Elterncommit:** `6cdb034ed8b5cd91457e6a92b68765ce41c5fe3c`  
**Fachliche Zielquelle:** `qupil-aufgaben-stunde-verlauf-gesamtkonzept.md`; Abweichungen in diesem Dokument sind keine Gegenanforderungen.

## 0. Prüfrahmen und Aussagegrenzen

Der Arbeitsbaum war zu Beginn sauber. Geprüft wurden lokale C++-/QML-Quellen, vorhandene Testquellen und Dokumentation sowie lesend `git show ca6355a`. Zeilenangaben beziehen sich auf den oben genannten Commit. Der frühere Bericht, BUG-003 liege uncommitted vor, ist für diesen Checkout überholt: Die Änderung ist hier der aktuelle Commit. Der ebenfalls früher geprüfte `main`-Stand `6cdb034` ist dessen Elterncommit, nicht der aktuelle Checkout. Am 06.12.2026 wurden für die neuen fachlichen Regeln gezielt die Abschnitte zu Unterrichtsbereichen und Unterrichtskarten, Notizen und Notizmarkierung, PDF-Ausgabe und -Filterung, Fragen/Gelesen-Status, Archiv-/Entkopplungsablauf sowie die Einstellung „Aufgaben verwenden“ im Probierstand am selben Commit nachgelesen; es gab keinen neuen Build und keinen neuen Testlauf.

**Nicht ausgeführt:** Build, automatisierte Tests, Emulator-/Simulator- oder Gerätetests, echte Nextcloud-Synchronisation und Laufzeittests mit alten App-Versionen. Die Commit-Nachricht von `ca6355a` berichtet eigene Testläufe; diese wurden hier nicht wiederholt und gelten nicht als neue Prüfung. Aus Code und Diff abgeleitete Risiken sind entsprechend gekennzeichnet.

## 1. Persistentes Datenmodell und relevante Dateien

Das Datenbankschema ist **Version 8** (`src/core/Schema.h`, Z. 34–44). Es gibt keine eigenständigen persistenten Entitäten für konkrete Unterrichtstermine, Aufgabenvergaben, einzelne Hinweise, Schüler-Feedback oder Feedback-Historie. Zentrale Definitionen stehen in `src/core/Schema.cpp`, `buildEntities()`, Z. 39–159.

| Bereich | Nachgewiesener Ist-Zustand | Codebeleg |
|---|---|---|
| **`lesson`** | Wiederkehrender oder unregelmäßiger Unterrichtskontext mit `active`, `kind` (1 Einzel, 2 Gruppe, 3 Ensemble), Name, `irregular`, Wochentag, Zeiten und Ort. Kein Datum und keine Identität einer einzelnen tatsächlich stattfindenden Stunde. | `src/core/Schema.cpp`, Z. 60–64 |
| **`membership`** | Verbindet Lesson und Schüler über einen Zeitraum; `shared_key` verbindet gemeinsam geführte Einzelunterrichtstage. | `src/core/Schema.cpp`, Z. 66–70 |
| **`task`** | `membership_id`, `group_key`, `date`, `since`, `title`, `hints`, `kind`, `position`, `closed`, `feedback`. | `src/core/Schema.cpp`, Z. 91–100 |
| **`note`** | Membership, optionaler Gruppen-`group_key`, Datum und Rich-Text-Inhalt; private Lehrernotiz. | `src/core/Schema.cpp`, Z. 79–82; `src/app/DataService.cpp`, Z. 1006–1064 |
| **`plan`** | Membership, Gruppenkopie, Datum und Inhalt; keine eigenen Aufgaben- oder Punkt-IDs. | `src/core/Schema.cpp`, Z. 84–89 |
| **`piece`** | Komponist, Titel, Genre, Dauer, Zeitraum und ein exklusiver `state`; Membership und Gruppenkopie. | `src/core/Schema.cpp`, Z. 72–77 |
| **`event` / `event_item`** | Vorspiel mit Datum/Ort/Zustand; Programm verweist optional auf `piece_id` oder externen Beitrag. | `src/core/Schema.cpp`, Z. 123–140 |
| **`reminder`** | Text, Modus, Schüler, Ton und Lesson. Modi: Appstart, jeder Unterricht, alle Lessons eines Schülers oder eine bestimmte Lesson. | `src/core/Schema.cpp`, Z. 142–147; `src/app/DataService.cpp`, Z. 1732–1795 |
| **`coupling`** | Nextcloud-/Share-/Schlüsseldaten, Zeitraum, Feedback- und Fragenschalter sowie Fragen als JSON. | `src/core/Schema.cpp`, Z. 102–110 |
| **`setting`** | Allgemeine, geräteübergreifende Einstellungen als Schlüssel/Wert (`id` = Schlüssel, `value` als Text); `DataService::setting()`/`setSetting()` lesen und schreiben, boolesche Werte als `0`/`1`. Der Probierstand nutzt diese Tabelle nicht. | `src/core/Schema.cpp`, Z. 154–157; `src/app/DataService.cpp`, Z. 251–274 |

Normale Datensätze verwenden UUIDv7-Text-IDs (`src/core/Ids.cpp`, `newId()`, Z. 10–32); `Store::create()` akzeptiert auch vorgegebene IDs (`src/core/Store.cpp`, Z. 247–278). `group_key` und `shared_key` sind UUID-Werte, aber keine eigenen Datensätze. `assigned` ist dagegen ein ISO-Datum und keine UUID.

Die Tabellen besitzen keine erzwungenen Foreign Keys; SQLite wird mit `PRAGMA foreign_keys = OFF` geöffnet (`src/core/Database.cpp`, Z. 74–77). Beziehungen und Gültigkeit liegen daher wesentlich in `DataService`. Normales Löschen erzeugt synchronisierte Tombstones (`deleted = 1`), nicht sofortiges physisches Entfernen (`src/core/Store.cpp`, Z. 311–314).

## 2. Notizen, Planung, Erinnerungen und fehlende Einzelstunde

### 2.1 Notizen und Notizblöcke

Notizen sind membership- und datumsbezogene freie Unterrichtsnotizen. Gruppenkopien verwenden `group_key`. Der Inhalt wird über `NoteFormat` normalisiert; die vorhandenen Blöcke werden aus diesem Inhalt gelesen (`src/app/DataService.cpp`, Z. 1006–1137). Eine Korrektur verändert denselben Notizdatensatz. Bei verbundenen Unterrichtstagen kann `membershipOn()` eine Notiz oder einen Plan beim Datumswechsel der zum Wochentag passenden Membership zuordnen (`src/app/DataService.cpp`, Z. 915–925 und Z. 1041–1054). Ein Kennzeichen „Nur für mich“ oder eine PDF-Filterung wurde nicht gefunden; Notizen werden nach §6.1 nicht ins Schülerheft übernommen. Der heutige Archiv-PDF enthält sie.

### 2.2 Bestehende Planung

- `savePlan()` führt einen weiteren Plan desselben Membership-/Datumskontexts mit einem vorhandenen zusammen; diese Regel ist Anwendungslogik, keine DB-Eindeutigkeit (`src/app/DataService.cpp`, Z. 1188–1228).
- `postponePlan()` verschiebt oder verschmilzt den Rest mit dem Plan der nächsten errechneten Unterrichtsstunde (`src/app/DataService.cpp`, Z. 1239–1269).
- `planToNote()` macht aus dem behandelten Teil eine private Notiz (`src/app/DataService.cpp`, Z. 1272–1291).
- `planToTasks()` macht aus Blöcken neue Aufgaben und aus dem ausdrücklich privaten Teil eine Notiz (`src/app/DataServiceTasks.cpp`, Z. 559–649).

Dabei entstehen neue Task-IDs. Es bleibt keine dauerhafte Beziehung zwischen Planpunkt und Aufgabe oder zwischen einzelnen Planzeilen und Hinweisen. Die Planung besitzt weder das neue „dran“-Modell noch Referenzen auf dauerhafte Aufgaben/Punkte.

### 2.3 Erinnerungen

Die bestehende `reminder`-Funktion ist unabhängig vom Probierstand persistent vorhanden. Sie unterstützt die oben genannten vier Modi und Lesson-Bezug (`src/core/Schema.cpp`, Z. 142–147; `src/app/DataService.cpp`, Z. 1732–1795). Eine separate Aufgaben-Erinnerungsstruktur existiert im realen Schema nicht.

### 2.4 Kein persistentes konkretes Stundenereignis

Eine konkrete Stunde wird derzeit implizit durch `date` auf Notiz, Plan oder Task sowie die Membership bestimmt. Nicht persistent vorhanden sind:

- eine von Datumskorrekturen unabhängige Einzelstunden-ID;
- Abgehalten-, Ausfall-, Begonnen- oder Abgeschlossen-Status;
- ein eigenständiger Veröffentlichungs-/Vergabezeitpunkt;
- Snapshots oder fachliche Änderungslisten „neu / weiter / pausiert / wieder aufgenommen / geschafft“;
- damalige Aufgaben-, Hinweis- und Reihenfolgefassungen.

Für das Schülerheft werden die nächsten Termine nur aus regelmäßigen Lessons berechnet; unregelmäßiger Unterricht wird ausgelassen und `cancelled` fest auf `false` gesetzt (`src/app/DataServiceTasks.cpp`, Z. 438–460).

Der Sync-`change_log` ist kein gleichwertiger Fachverlauf: Er dient der Replikation und kann schnelle Folgeänderungen desselben Datensatzes kompaktieren (`src/core/Schema.cpp`, Z. 239–245; `src/core/Database.cpp`, `compactChangeLog()`, Z. 508–585).

## 3. Aufgaben, Hinweise, `assigned` und BUG-003

### 3.1 Aufgabenidentität und Textbearbeitung

`DataService::saveTasks()` verwendet mitgegebene Task-IDs weiter. Beim erneuten Speichern desselben Datums werden Titel, Hinweise, Art und Position aktualisiert; Feedback bleibt erhalten. Umordnen ändert `position`. Nicht mehr im Editor vorhandene Aufgaben des Datums werden tombstoned. Titel und Hinweiszeilen werden mit `simplified()` normalisiert; leere Hinweise fallen weg (`src/app/DataServiceTasks.cpp`, Z. 29–41 und Z. 156–233; `tests/tst_tasks.cpp`, `saveAndEdit()`, Z. 69–100).

**Hinweise sind nur durch Zeilenumbrüche getrennter Text in `task.hints`.** Sie besitzen weder stabile IDs noch Erledigt-, Privat-, Sichtbarkeits- oder eigene Historienzustände. Frühere Titel, Hinweisfassungen und Reihenfolgen werden nicht als Fachhistorie gespeichert.

Zwei „Erledigt“-Zustände sind zu unterscheiden:

- `task.closed`: vom Lehrer gesetztes Abschlussdatum; leer bedeutet offen;
- `feedback.done`: Schülerhaken, insbesondere für `kind = 1` (`todo`).

`kind = 0` ist Übeaufgabe, `kind = 1` Erledigungsaufgabe. Geschlossene Aufgaben bleiben beim Lehrer sichtbar, werden aber nicht ins Schülerheft geschrieben (`src/app/DataServiceTasks.cpp`, Z. 236–239 und Z. 462–487). Persistente Zustände „geplant“ oder „pausiert“ sowie „pausiert bis“ existieren im regulären Aufgabenmodell nicht.

### 3.2 Aktuelle `assigned`-Semantik

Seit `ca6355a` ist die aktuelle Vergabe schlicht **`task.date`**:

- Heftaufgabe: `assigned = task.date`;
- gespeichertes Feedback: `assigned = <Datum der aktuellen Aufgabenrunde>`;
- eingehende Antworten müssen zu diesem Datum passen.

Belege: `src/app/DataServiceTasks.cpp`, Z. 106–124, Z. 355–388 und Z. 474–483; `src/shared/Booklet.cpp`, Z. 148–176. Es gibt weiterhin keinen Assignment-Datensatz und keine vom Datum unabhängige Vergabe-ID.

### 3.3 Weiterführen und Rückmeldungsreset

Beim Speichern mit `existing.date < date` geschieht Folgendes (`src/app/DataServiceTasks.cpp`, Z. 180–206):

1. Dieselbe Task-ID bleibt erhalten.
2. `date` wird auf das neue Datum gesetzt.
3. `since` wird einmalig auf das ursprüngliche Datum gesetzt und danach nicht mehr verändert.
4. Bei verbundenen Unterrichtstagen kann auch die Membership wechseln.
5. `nextAssignmentFeedback()` setzt `practiced` und `works` auf 0, behält `done`, setzt `at` auf den Lehrer-Reset und `assigned` auf das neue Datum; eine vorhandene alte Runde wird gegebenenfalls an `history` angehängt (`src/app/DataServiceTasks.cpp`, Z. 48–67).

Erneutes Speichern, Umordnen oder Korrigieren innerhalb desselben Datums löst diesen Reset nicht aus. Der BUG-003-Test deckt Textkorrektur, Weiterführen, Schülerhaken, veraltete Antworten und zwei Lehrergeräte ab (`tests/tst_tasks.cpp`, Z. 188–326).

### 3.4 Begrenzte `history`

`history` ist ein JSON-Array innerhalb von `task.feedback`. Ein alter Eintrag enthält die alte Feedback-Map einschließlich `assigned` und `at`, aber **keine Aufgabenstellung**. Nicht enthalten sind damaliger Titel, Hinweise, `kind`, `position`, `closed`, Membership/Gruppenzusammensetzung, eine eigene History-ID oder ein vollständiger Vergabe-/Stunden-Snapshot.

Eine alte Runde wird nur angehängt, wenn `practiced != 0`, `works != 0` oder `done == true` gilt. Eine komplett Null/false lautende Runde wird nicht neu archiviert; bereits vorhandene ältere History bleibt erhalten (`src/app/DataServiceTasks.cpp`, Z. 48–66). In der regulären Oberfläche und im PDF-Generator wurde kein Konsument dieser History gefunden. Sie ist über `tasks()` technisch sichtbar, aber kein dargestellter Verlauf.

Offene Aufgaben werden nicht kopiert: Ihr Datensatz wird auf das neue Datum **umgeschrieben**. Unter dem alten Datum bleibt keine Aufgabenfassung bestehen. Geschlossene Aufgaben werden vom normalen Editor nicht mitgenommen und bleiben beim alten Datum. Frühere tatsächliche Aufgabenstellungen sind nach späteren Textänderungen daher nicht zuverlässig rekonstruierbar.

### 3.5 Datums- und Zeitgrenzen

- Zwei verschiedene Vergaben am selben Kalenderdatum besitzen dieselbe `assigned`-Identität.
- Eine Datumskorrektur auf ein späteres Datum ist für `saveTasks()` nicht von einer neuen Vergabe unterscheidbar und löst den Reset aus.
- Ein früheres Ziel-Datum wird im bestehende-ID-Zweig nicht geschrieben; die Datumsaktualisierung erfolgt nur bei `oldDate < newDate` (`src/app/DataServiceTasks.cpp`, Z. 187–202).
- Der Reset-Zeitpunkt wird in `feedback.at` gespeichert. `couplingDevices()` verwendet dieses Feld auch für „letzte Rückmeldung“, wodurch ein Lehrer-Reset als letzte Antwort erscheinen kann (`src/app/DataServiceTasks.cpp`, Z. 331–338).

## 4. Werke, Werkzustände und Vorspiel

`piece.state` ist ein einzelner exklusiver Integer (`src/core/Schema.cpp`, Z. 72–77):

| Wert | Heutiger Zustand |
|---|---|
| 0 | geplant |
| 1 | in Arbeit |
| 2 | pausiert |
| 3 | vorspielreif |
| 4 | abgeschlossen |

„Vorspielreif“ ist daher derzeit kein zusätzliches Merkmal neben „in Arbeit“, sondern ersetzt diesen Zustand. Eine Verknüpfung zwischen `task` und `piece` existiert nicht.

Beim Setzen auf Zustand 4 wird ein fehlendes `end_date` auf heute gesetzt (`src/app/DataService.cpp`, Z. 1335–1370). Das Beenden eines Vorspiels kann optional Aktivitäten erzeugen und aufgeführte Werke auf 4 setzen (`src/app/DataService.cpp`, `setEventState()`, Z. 1603–1634). Ins Schülerheft kommen nur Werke mit Zustand 1 oder 3; `ready` wird aus `state == 3` abgeleitet. Geplante, pausierte und abgeschlossene Werke fehlen dort (`src/app/DataServiceTasks.cpp`, Z. 489–501).

## 5. Gruppen und mehrere Unterrichtstage

### 5.1 Gruppenunterricht

Notizen, Pläne, Werke und Aufgaben existieren pro Schüler als eigene Datensätze. „Für alle“ erzeugte Kopien teilen einen `group_key`; Aufgaben besitzen dabei bewusst unterschiedliche IDs und getrenntes Feedback. Änderungen mit `forAll` laufen über alle nicht gelöschten Kopien mit demselben Schlüssel. Gewöhnliche Textkorrekturen ändern das Feedback anderer Kopien nicht; beim Weiterführen wird jede Kopie einzeln zurückgesetzt (`src/app/DataService.cpp`, Z. 979–1004; `src/app/DataServiceTasks.cpp`, Z. 184–220; `tests/tst_tasks.cpp`, `groupCopies()`, Z. 134–151).

**Zeitliche Einschränkung:** Die Ziel-Memberships für „für alle“ kommen aus `activeMembers()` und damit aus der heute aktiven Gruppenzusammensetzung, nicht aus der Zusammensetzung am Datum der bearbeiteten Stunde (`src/app/DataService.cpp`, Z. 407–426 und Z. 979–987). Ein dedizierter Anwesenheits- oder Ausfallstatus pro Gruppenstunde wurde nicht gefunden.

### 5.2 Verbinden und Trennen mehrerer Einzelunterrichtstage

`membership.shared_key` verbindet regelmäßige Einzelunterrichte eines Schülers:

- `together()` liefert alle Memberships mit gleichem Schüler und Schlüssel.
- `membershipOn(date)` wählt anhand des Wochentags die physische Membership für neue oder verschobene Inhalte.
- `keepTogether()` verwendet einen vorhandenen Schlüssel weiter oder erzeugt einen neuen; beim Trennen wird der Schlüssel der gesamten Verbindungsgruppe geleert, ohne Inhalte zu kopieren oder zu verschieben.
- `keepSeparate()` unterdrückt nur das erneute Angebot über eine Setting und verändert keine Datenverbindung.
- Beim Umwandeln in Gruppen- oder unregelmäßigen Unterricht werden die Schlüssel aufgelöst.

Belege: `src/app/DataService.cpp`, Z. 900–975 und Z. 630–634.

Auch `tasks()` verwendet `together()`. Aufgaben gemeinsam geführter Unterrichtstage erscheinen daher gemeinsam; `bookletContent()` dedupliziert sie über die Task-ID (`src/app/DataServiceTasks.cpp`, Z. 106–112 und Z. 465–473). Dies ist keine eigenständige Einzelstunden- oder Vergabeidentität.

### 5.3 Unterrichtsbereiche, Lehrkräfte und Karten

Das Schema besitzt im geprüften Commit **kein eigenes Feld für Lehrkraft oder Unterrichtsbereich**. Der Unterrichtskontext ist `lesson` mit `name`, `kind` (Einzel/Gruppe/Ensemble), Wochentag, Zeiten und Ort (`src/core/Schema.cpp`, Z. 60–64). Der Schüler besitzt ein Instrumentenfeld (`src/core/Schema.cpp`, Z. 48–52). Aufgaben, Notizen, Pläne und Werke hängen über `membership_id` an der Lesson-Mitgliedschaft; Gruppenkopien teilen `group_key`, verbundene Einzelunterrichtstage `shared_key`. Eine technische Trennung nach Lehrkraft, Fach/Instrument und konkreter Gruppe im Sinne von D-30 ist damit nicht abgebildet; auch eine eigenständige Kartenbildung aus einem oder mehreren bewusst verbundenen Terminen fehlt. Die heutige Schülerseite gruppiert Aufgaben nach `task.date` (`qml/pages/StudentDetail.qml`, Z. 61–78), nicht nach Unterrichtskarten. Die technische Zuordnung bleibt `O-04`.

## 6. Schülerheft, Synchronisation und private Filterung

### 6.1 Positive Auswahl für das Schülerheft

`bookletContent()` schreibt eine positive Auswahl (`src/app/DataServiceTasks.cpp`, Z. 409–520):

- Vorname und Instrument des Schülers, optional Lehrername;
- nächste regelmäßige Unterrichtstermine;
- offene Aufgaben samt Hinweisen und aktuellem Feedback;
- Werke in Arbeit oder vorspielreif;
- künftige Vorspiele mit Beitrag;
- Upload- und Feedbackberechtigungen.

Nicht enthalten sind Notizen, Pläne, Kontaktdaten, andere Schüler, Erinnerungen, Lehrerfragen oder Feedback-`history`. Der Datenschutztest steht in `tests/tst_tasks.cpp`, Z. 476–518. Da das reale Hinweismodell keine Privatheit je Punkt kennt, gibt es dafür noch keine zu prüfende Filterdimension. `history` wird vor der Heftausgabe ausdrücklich entfernt (`src/app/DataServiceTasks.cpp`, Z. 480–483).

Die Nextcloud-Hefte liegen neben dem normalen Sync-Ordner unter `Qupil Übeheft/<zufällig>` (`src/app/BookletService.cpp`, Z. 30–32 und Z. 164–190).

### 6.2 Abwehr veralteter Antworten

- `DataService::tasks()` blendet nicht mehr zur aktuellen Aufgabe gehörendes Feedback aus, ohne den gespeicherten JSON-Text dabei zu löschen.
- `DataService::applyFeedback()` ignoriert Antworten fremder Schüler und anderer Assignments; nur die neuere Antwort derselben Runde gewinnt. Vom Schüler mitgeschickte History wird verworfen, lokale Lehrer-History wieder angefügt (`src/app/DataServiceTasks.cpp`, Z. 355–388).
- Die Nextcloud-Inbox filtert ebenfalls nach der aktuellen Assignment-Map und begrenzt Werte (`src/shared/BookletInbox.cpp`, Z. 75–103).
- `StudentApp::feedbackFor()` berücksichtigt nur lokale oder vom Lehrer zurückgespiegelte Antworten der aktuellen Runde (`student/src/StudentApp.cpp`, Z. 266–287 und Z. 561–602).

### 6.3 Rückweg vom Schüler

Jede Schüler-App lädt ihren aktuellen Feedback- und Fragenstand als versiegelte `fb-<device>-<ms>.qupil` hoch. Pro Gerät zählt nur die neueste Datei anhand des Dateinamen-Zeitstempels. Zwischen Geräten gewinnt pro Task die neuere Antwort derselben Assignment-Runde. `applyFeedback()` akzeptiert nur Aufgaben-IDs desselben Schülers und verwirft eingehende History. Gelesen-Markierungen von Fragen bleiben erhalten. Gerätezahlen und `since`/`left` liegen lokal in `meta`, nicht in der synchronisierten Kopplung (`src/shared/BookletInbox.cpp`, Z. 35–129; `src/app/BookletService.cpp`, Z. 268–377; `student/src/StudentApp.cpp`, Z. 631–699).

### 6.4 Lehrer-zu-Lehrer-Sync und alte Apps

Alle Schema-Entitäten einschließlich privater Notizen, Archive und Aufgaben werden über den allgemeinen `Store` zwischen Lehrergeräten synchronisiert. Der Merge erfolgt pro Datenbankfeld nach hybrider Uhr und Geräte-ID (`src/core/Store.cpp`, Z. 132–197 und Z. 454–477).

`task.feedback` ist dabei **ein einzelner JSON-Text**. Es gibt keinen semantischen Merge einzelner Feedback-Bestandteile oder History-Einträge. Der Store erzwingt auch nicht `feedback.assigned == task.date`; `DataService::tasks()` blendet eine widersprüchliche Kombination lediglich bei der Anzeige aus.

Antworten alter Schüler-Apps ohne `assigned` werden über den Antwortzeitpunkt zugeordnet: ab lokaler Mitternacht des aktuellen `assigned`-Datums grundsätzlich zulässig, davor nicht (`src/shared/Booklet.cpp`, Z. 154–175). Die Dokumentation nennt ausdrücklich die verbleibende Mehrdeutigkeit: Eine verspätet synchronisierte Antwort der vorherigen Runde mit Zeitstempel am neuen Tag ist nicht sicher von einer Antwort auf die neue Runde unterscheidbar (`docs/student-app.md`, Z. 76–85).

Fehlt `assigned` am Hefttask, bleibt in der neuen Schüler-App das alte Verhalten erhalten; eine bloße Datumsänderung setzt die Werte nicht zurück. Beim nächsten Heft mit neuem Assignment setzt sie `practiced` und `works` zurück, behält `done` und setzt `at = 0` (`student/src/StudentApp.cpp`, Z. 561–602 und Z. 703–719; Test `oldTeacherKeepsFeedback()`, `student/tests/tst_studentapp.cpp`, Z. 240–262).

## 7. Schülerarchiv, PDF und „Archivieren und löschen“

### 7.1 Heutiger Archivinhalt

`DocumentService::studentArchiveHtml()` erzeugt eine HTML-Momentaufnahme mit (`src/app/DocumentService.cpp`, Z. 658–791):

- Personal- und Kontaktdaten, Elternangaben, Instrument/Leihinstrument und allgemeiner Schülernotiz;
- Aktivitäten;
- sämtlichen Membership-Zeiträumen;
- Stundennotizen;
- Werken einschließlich Zustand und Zeiträumen.

**Im gesamten `DocumentService.cpp` gibt es keinen Zugriff auf `task`.** Im Schülerarchiv fehlen daher Aufgaben und deren IDs/Daten, Titel und Hinweise, aktuelles Feedback und `history`, `assigned`, `since` und `closed`. Schülerfragen, Kopplungsinformationen und noch offene Planungen werden ebenfalls nicht übernommen. Auch `dayOverviewHtml()` berücksichtigt nur Notizen und handschriftlichen Platz, keine Aufgaben oder Pläne (`src/app/DocumentService.cpp`, Z. 465–530).

Das führt besonders bei ausschließlicher Aufgabenutzung zu einer erheblichen Dokumentationslücke. Tombstones oder alte Sync-Werte können physisch vorhanden bleiben; ein Anwendungspfad, der daraus ein vollständiges Schülerarchiv rekonstruiert, wurde nicht gefunden.

### 7.2 Speicherung und PDF-Erzeugung

- Archivieren speichert zunächst **kein PDF**, sondern gepacktes HTML in `student_archive`.
- Der Archivdatensatz besitzt die Schüler-ID; erneutes Archivieren ersetzt denselben Eintrag einschließlich Wiederherstellung eines früheren Archiv-Tombstones.
- `archiveEntry()` erzeugt das PDF erst beim Öffnen/Exportieren.
- PDFs entstehen über `QPdfWriter`/`QTextDocument` als A4; im internen Dokumentenordner werden nur die neuesten 30 PDFs behalten.
- Alte Qupil-1.x-Archive werden kompakt konvertiert und mit `Store::rewrite()` ohne neue Sync-Änderung ersetzt.

Belege: `src/app/DocumentService.cpp`, Z. 170–227, Z. 335–370 und Z. 794–813; `src/app/ArchiveFormat.cpp`, Z. 196–230.

### 7.3 Nachgewiesener Ablauf und Fehlerlücken

Der QML-Ablauf in `qml/pages/StudentDetail.qml`, Z. 743–760 lautet:

1. `Docs.archiveStudent(studentId)`;
2. gegebenenfalls asynchron `Booklet.endCoupling(studentId)`;
3. unmittelbar `Data.deleteStudent(studentId)`;
4. unabhängig von den Rückgabewerten Erfolgstoast und Rücknavigation.

`DataService::deleteStudent()` tombstoned Notizen, Werke, Pläne und **Aufgaben** aller Memberships, die Memberships selbst, Aktivitäten und schülerbezogene Erinnerungen, löst Bibliotheksausleihen und tombstoned den Schüler (`src/app/DataService.cpp`, Z. 851–869).

Daraus ergeben sich folgende codebelegte Risiken:

1. **Archivfehler werden ignoriert.** QML wertet den Rückgabewert nicht aus. Beim Ersetzen eines vorhandenen Archivs ignoriert auch `archiveStudent()` das Ergebnis von `Store::update()` und gibt trotzdem die ID zurück (`src/app/DocumentService.cpp`, Z. 794–812).
2. **Löschfehler werden ignoriert.** Der boolesche Rückgabewert von `deleteStudent()` wird nicht geprüft; Toast und Rücknavigation erfolgen trotzdem.
3. **Aufgaben werden vor ihrer Tombstone-Löschung nicht archiviert.** Danach fehlen sie sowohl in der normalen Ansicht als auch im Archiv.
4. **Das Beenden der Kopplung wird nicht abgewartet.** Ohne Nextcloud wird die Kopplung nur lokal beendet; der entfernte Link kann weiter bestehen. Schlägt das Entfernen des Shares online fehl, bleibt die Kopplung aktiv (`src/app/BookletService.cpp`, Z. 196–231).
5. **`deleteStudent()` behandelt `coupling` nicht.** Der Datensatz mit Share- und Schlüsseldaten bleibt auch nach erfolgreichem Beenden als beendete Kopplung erhalten; bei einem Remote-Fehler kann eine aktive Kopplung ohne sichtbaren aktiven Schüler zurückbleiben.

### 7.4 PDF-Ausgabe und fehlende Fassungstrennung

- `qml/pages/ArchiveEntryPage.qml`, Z. 26–31 bietet genau eine PDF-Aktion (`Docs.archiveEntry(...)`); eine Auswahl zwischen zwei Fassungen existiert nicht.
- `DocumentService::archiveEntry()` erzeugt aus dem gespeicherten HTML unmittelbar eine PDF (`src/app/DocumentService.cpp`, Z. 335–346). `writePdf()` schreibt genau eine Datei über `QPdfWriter`/`QTextDocument` (`src/app/DocumentService.cpp`, Z. 170–227); ein Fassungs- oder Kennzeichnungsparameter fehlt.
- `archiveStudent()` speichert gepacktes HTML, kein PDF (`src/app/DocumentService.cpp`, Z. 794–812). Das PDF entsteht erst beim Öffnen/Exportieren.
- `studentArchiveHtml()` enthält persönliche Daten, Kontakte, Aktivitäten, Notizen und Werke, aber keine Aufgaben, kein Feedback, keine Schülerfragen und keine offenen Planungen (`src/app/DocumentService.cpp`, Z. 658–791; siehe §7.1). Die im Ziel geforderten PDF-Fassungen können daher nicht aus dem heutigen Archivbestand allein gespeist werden.
- Eine Kennzeichnung „LEHRERINTERN – MIT PRIVATEN NOTIZEN“, „Private Lehrernotiz“ oder „Nur für mich“ sowie eine PDF-Filterung wurde im PDF-Pfad nicht gefunden.

## 8. Produktive QML-Oberfläche und Schüler-App

### 8.1 Schülerseite und Haupteinstiege

`qml/pages/StudentDetail.qml`, Z. 52–81 gruppiert `Data.tasks()` in `taskLessons` nach `task.date`. Eine Notiz desselben Datums wird als derzeit so bezeichnete „private Notiz“ der Aufgaben-Stundenkarte zugeordnet; übrige Notizen bleiben normale Notizkarten. Weil offene Aufgaben beim Weitertragen ihr Datum ändern, kann eine alte Aufgaben-Karte verschwinden, wenn dort keine weitere Aufgabe und keine Notiz verbleibt. Die heutige Bezeichnung „private Notiz“ und das Schloss sind Ist-Zustand; die fachliche Einordnung nach D-35 ist standardmäßig normal mit optionaler Markierung „Nur für mich“.

Die produktiven schwebenden Einstiege sind derzeit **Planung** sowie **Aufgaben** bei gekoppelten Schülern beziehungsweise **Notiz** ohne Kopplung; im Werke-Tab **Werk** (`qml/pages/StudentDetail.qml`, Z. 642–669). Der Abschnitt heißt weiterhin „Notizen“ (`qml/pages/StudentDetail.qml`, Z. 621–637). `ScheduleOverview.qml`, Z. 792–814 und `LessonDetail.qml`, Z. 106–138 bieten ebenfalls Notiz/Aufgaben und Planung im jeweiligen Unterrichtskontext. Die Ziel-Haupteinstiege „+ Stunde“ und „Vorbereiten“ sind produktiv noch nicht umgesetzt.

### 8.2 Aufgaben-Karte und Kartenmenüs

`qml/components/TaskLessonCard.qml`, Z. 107–203 zeigt je Aufgabe Titel, Üben-/To-do-Symbol, Lehrerabschluss, aufklappbare Hinweise, „offen seit …“ und die **aktuelle** Rückmeldung. Ungelesene Schülerfragen erscheinen auf der neuesten Karte; die private Notiz wird vollständig und umbrechend mit Schloss dargestellt (Z. 206–284). Die produktive Karte enthält **keine Wochen- oder Übephasenbalken und keine Darstellung der Feedback-`history`**.

Die Karte besitzt ein einheitliches Menü über „⋯“, langes Drücken, Rechtsklick, Tastatur und Accessibility-Aktion. Aufgabenüberschriften, Hinweise und private Notiz haben eigene Accessible-Rollen (`TaskLessonCard.qml`, Z. 41–59 und Z. 107–203). In `StudentDetail.qml` sind vorhanden:

- `noteMenu`: Neue Notiz daraus (heute), Nächste Stunde planen, Bearbeiten, Als Nachricht teilen, Löschen (Z. 796–840);
- `taskMenu`: Nächste Stunde planen, Bearbeiten, Löschen einschließlich privater Notiz nach Rückfrage und Für-alle-Option (Z. 841–905);
- `planMenu`: Bearbeiten, Auf nächste Stunde verschieben, Verwerfen (`PlanCard`, Z. 1612–1635).

Ein normaler Karten-Tipp klappt auf und öffnet keinen Editor. Notiz- und Aufgabenmenü sind je eines pro Schülerseite; jede `PlanCard` besitzt ihr eigenes Menü. Diese bestehenden Abläufe gehören zum geschützten Bestand.

### 8.3 Produktive Editoren und Planung

- `qml/editors/NoteEditor.qml`, Z. 39–165 bearbeitet Notiz oder ungekoppelte Planung, einschließlich Entwurfssicherung. `copy()` erzeugt eine neue heutige Notiz aus altem Text; die Übernahmezeile besitzt **Leeren** (Z. 263–317). Das ist kein allgemeiner „Leeres Blatt“-Mechanismus für Aufgaben.
- `qml/editors/TaskEditor.qml`, Z. 45–74 lädt zuerst `openTasksBefore()`, danach Aufgaben des gewählten Datums. Ein leerer Eintrag wird ergänzt, wenn nach den übernommenen keine aktuellen Aufgaben folgen. Es gibt keinen eigenen „Leeres Blatt“-Knopf.
- Übernommene Aufgaben behalten ID, `since`, Art und Feedback (`TaskEditor.qml`, Z. 129–146). Beim Speichern wird eine frühere, jetzt abgehakte Aufgabe an ihrer alten Stunde geschlossen; übrige Aufgaben gehen an `saveTasks()` (Z. 215–251).
- Aufgaben-Titel bleiben einzeilig; Hinweise brechen sichtbar um und wachsen, bleiben aber logisch jeweils ein Hinweis. Enter erzeugt den nächsten Hinweis beziehungsweise eine neue Aufgabe (`TaskEditor.qml`, Z. 384–518).
- `qml/editors/PlanFinish.qml`, Z. 80–125 hakt beim Abschluss einer fälligen Planung zunächst alle Punkte an; aus Notiz oder Aufgaben erzeugte Planungen beginnen ohne Haken. Blöcke oder einzelne Zeilen sind wählbar. Private Planblöcke können in die private Notiz statt ins Übeheft gehen (Z. 314–344).

### 8.4 Reguläre Schüler-App

Die reguläre Schüler-App gruppiert weiterhin nach **„Aufgaben vom …“** (`student/qml/HomePage.qml`, Z. 295–328). `student/qml/components/TaskCard.qml`, Z. 22–45, Z. 81–95 und Z. 123–143 zeigt Hinweise beziehungsweise Feedback an der Aufgabe. Die durchgehende Ziel-Hauptansicht „Das läuft“ ohne primäre Datumsgruppierung ist dort nicht umgesetzt; sie existiert nur im simulierten Schülerblick des Probierstands.

## 9. Probierstand-Technik

### 9.1 Einstieg, Datenlebensdauer und Beispielfälle

Der Einstieg liegt unter Einstellungen › Für das Testteam › **Neue Idee ausprobieren** (`qml/pages/SettingsPage.qml`, Z. 77–85; `qml/pages/MorePage.qml`, Z. 267–275). Jede `IdeaPage` erzeugt ein eigenes `IdeaModel` (`qml/idea/IdeaPage.qml`, Z. 13–22).

`qml/idea/IdeaModel.qml`, Z. 4–12 und Z. 335–409 belegt ausdrücklich:

- alle Daten leben nur im Arbeitsspeicher;
- nichts wird gespeichert oder synchronisiert und kein echter Schüler wird verändert;
- `reset()` erzeugt die Daten beim Öffnen neu und setzt `useTasks = true`;
- es gibt keine Store-, Datenbank- oder produktive Sync-Anbindung;
- `useTasks` ist eine reine In-Memory-Demoeinstellung; es gibt keine persistente allgemeine Einstellung und keine Verbindung zu `Data.setting`.

Enthalten sind die erfundenen Fälle **Jonas Beispiel** (lange Aufgaben, gekoppelt), **Mia Muster** (viele kleinere Aufgaben, gekoppelt) und **Paul Probe** (keine Kopplung, nur Notizen). Ihre Ausgangsdaten stehen in `IdeaModel.qml`, Z. 348–402. Die produktive `Data`-Verwendung beschränkt sich im Wesentlichen auf Datum und Datumsformatierung.

### 9.2 Implementierte Demo-Bedienung

`qml/idea/IdeaStudentPage.qml` zeigt laufende, pausierte und geschaffte Aufgaben, Status und Wochenbalken, Verlauf, **Vorbereiten** und **Stunde**. Enthalten sind außerdem:

- Karte „Vorbereitet für …“ mit Aufgaben, privaten Punkten, „Außerdem“ und freier Notiz (Z. 103–167);
- Karte „Pause vorbei“ mit bewusstem Wiederaufnehmen, ohne automatischen Zustandswechsel (Z. 77–101);
- Schalter **Aufgaben verwenden** und **Von vorn beginnen** in `IdeaPage.qml`, Z. 103–122;
- simulierter Schülerblick „Das läuft“ mit Wochenfrage, Pausiert ohne Frage und Geschafft (`IdeaPupilSheet.qml`);
- private Punktfilterung nur innerhalb dieses simulierten Schülerblicks.

Der Schalter setzt `IdeaModel.useTasks`. Die Sichtbarkeit der Aufgabenoberfläche folgt im Probierstand der Regel `useTasks || s.coupled || s.tasks.some(t => t.state !== "done")` (`IdeaModel.qml`, Z. 71–75). Bei ausgeschaltetem Schalter bleiben daher gekoppelte Schüler und Schüler mit laufenden, pausierten oder abgeschlossenen Aufgaben sichtbar; das ist die historische Probierstand-Regel, die D-36 bewusst ändert. `IdeaStudentPage.qml`, Z. 20 und Z. 169–301, blendet damit Aufgabenüberschrift und Aufgabenkarte aus. `IdeaLessonSheet.qml`, Z. 76 und Z. 80–82, setzt `tasksShown` und bei einem Schüler ohne sichtbare Aufgaben `noteOnly`; die freie Notiz beziehungsweise Vorbereitung bleibt dadurch nutzbar. Es gibt keine schülerspezifische Sperranzeige und keinen Hinweis für gekoppelte Schüler.

`IdeaLessonSheet.qml` verwendet für Vorbereitung und Stunde dieselben Aufgaben-/Punktmodelle. `pendingPriv` ist beim Vorbereiten standardmäßig privat (Z. 65–104). „dran“ ersetzt dort den großen Aufgaben-Haken. **Alle abhaken** erscheint unter bestimmten Bedingungen in der Stunde und wirkt auf vorhandene laufende Aufgaben (Z. 212–224). **Außerdem · nur für mich** ist als separate Demo-Liste implementiert (Z. 325–368). Diese drei Verhalten sind nach dem Gesamtkonzept ausdrücklich nicht als Zielvorgaben zu lesen.

### 9.3 Speichern, Pause und nachträgliche Korrektur

`IdeaModel.saveLesson()`, Z. 107–184 erzeugt Verlaufslinien, speichert private Notiz und Außerdem-Punkte, löscht die Vorbereitung, schiebt das Demodatum um **sieben Tage** weiter und simuliert neue Schülerantworten. Dies entspricht weder der Ziel-Trennung Speichern/Abschließen noch phasen- statt wochenbasierter Rückmeldung.

`IdeaModel.setState()`, Z. 77–105 zentralisiert Pausieren/Wiederaufnehmen. `savePrepare()`, Z. 185–203 verwendet diese Funktion und übernimmt damit auch Zustandsänderungen aus der Vorbereitung. Der in der historischen Datei noch offen beschriebene Fehler beim Wiederaufnehmen ist im aktuellen Code daher behoben; `idea-demo` prüft diesen Ablauf. Alte Branch-, CI- und Merge-Hinweise dazu sind keine aktuellen Aufträge.

`saveTask()` erlaubt Änderungen zwischen Stunden; `deleteTask()` erhält vorhandene Verlaufswortlaute. `saveEntry()`, Z. 263–333 ändert dagegen Verlaufstexte und zugleich aktuelle Aufgaben-/Punkttexte oder macht Häkchen und Zustandswechsel rückgängig. `lineTitle()` und `changeText()` lesen vorhandene Aufgaben/Punkte mit ihrem **heutigen** Text (Z. 43–53). Dadurch können historisch ausgegebene Texte nachträglich verändert wirken; das Ziel verlangt hier eine nachvollziehbare Korrektur mit rekonstruierbarem Original.

### 9.4 Dateigrenzen und nicht produktive Eigenschaften

Der Probierstand ist unter `qml/idea/` gebündelt, unter anderem in `IdeaModel.qml`, `IdeaPage.qml`, `IdeaStudentPage.qml`, `IdeaLessonSheet.qml`, `IdeaTaskEdit.qml`, `IdeaTaskSheet.qml`, `IdeaEntrySheet.qml`, `IdeaPupilSheet.qml`, `IdeaTask.qml`, `IdeaPoint.qml`, `IdeaEntry.qml`, `IdeaLink.qml` und `IdeaFold.qml`. Gruppenvergabe mit Abwesenheit, persistente Historie, produktive Synchronisation und Schülerarchiv/PDF sind dort nicht umgesetzt. Die Einstellung „Aufgaben verwenden“ ist nur eine Demovariable im Arbeitsspeicher; sie wird weder gespeichert noch synchronisiert und hat keine Verbindung zur produktiven Aufgaben- oder Kopplungslogik.

## 10. Vorhandene Tests und Abdeckungslücken

Die folgenden Testquellen sind im geprüften Commit vorhanden. **Keiner dieser Tests wurde für diese Dokumentation ausgeführt.** Existenz und Inhalt der Testfälle sind daher keine aktuellen Grün-Meldungen.

### 10.1 Probierstand und Texteingabe

| Test / Bereich | Nachgewiesener Inhalt | Quelle |
|---|---|---|
| `idea-demo` | Jonas-Ausgang, Punkte/Aufgaben, Pause, Verlauf und Korrektur, Vorbereitung mit Wiederaufnehmen und „dran“, unbestätigter Eingabetext, Öffnen während Schließen, simulierte Schülerantwort, Ausschalten von „Aufgaben verwenden“ und Paul mit freier Vorbereitung/Notiz; produktive `Data.revision` bleibt unverändert. Der Fall prüft nicht das Ausblenden vorhandener Aufgaben bei einem nicht gekoppelten Schüler und nicht den Vorrang einer Kopplung. | `src/app/UiTestIdea.cpp`, Z. 29–122 |
| `idea-point-wrap` | Langer Punkt bricht um; Enter erzeugt Punkt und leert das wieder einzeilige Feld. | `src/app/UiTestIdea.cpp`, Z. 124–150 |
| `idea-fold-arrow` | Pfeil und Titel klappen Aufgabe auf/zu. | `src/app/UiTestIdea.cpp`, Z. 153–175 |
| `text-field-wipe` | Langer Werk-Titel: seitliches Wischen, unveränderter Cursor, Textanfang nach Fokusverlust. | `src/app/UiTest.cpp`, Z. 1853–1896 |
| `tasks-long-texts` | Langer Aufgabentitel mit Wischen; langer Hinweis mit Umbruch/Wachstum; Enter und vollständiges Speichern. | `src/app/UiTest.cpp`, Z. 2631–2708 |
| `tasks-text-touch`, `card-long-texts` | Touch-Auswahl im Aufgaben-Editor beziehungsweise umbrechende private Notiz/Blocküberschrift. | `src/app/UiTest.cpp`, Z. 2540–2630 und Z. 2710–2750 |

**Namenswechsel:** `tasks-hint-wipe` ist im aktuellen Baum nicht mehr vorhanden. Der erweiterte aktuelle Fall heißt **`tasks-long-texts`**. Der historische Name darf nicht als zusätzlich vorhandener Test gezählt werden.

Nicht durch eigene Idea-Cases direkt nachgewiesen sind insbesondere „Alle abhaken“, „Pause vorbei“, Mias konkreter Ablauf, Zurücksetzen, Aufgabe löschen und Pausendatum-Verhalten. Eine separate Unit-Test-Suite für `IdeaModel` wurde nicht gefunden.

### 10.2 Produktive UI-Tests

- **Aufgaben:** `tasks-enter`, `tasks-text-touch`, `tasks-long-texts`, `card-long-texts` (`src/app/UiTest.cpp`).
- **Kartenmenüs:** `note-menu`, `tasks-menu` prüfen Aufklappen ohne Editor, Menüwege, Planen, Bearbeiten und Löschen; beim Planen bleiben Originalaufgaben erhalten (`src/app/UiTestNoteMenu.cpp`, Z. 70–190).
- **Übeheft:** `booklet-sheet`, `booklet-questions`, `booklet-devices` (`src/app/UiTest.cpp`).
- **Notizen:** `note-save`, `note-cancel`, `note-touch-select`, `note-share`, Entwurfsfälle `restart-prepare` und `restart-draft`.
- **Planung:** `plan-save`, `plan-finish-lines`, `plan-from-note-lines`, `plan-tasks`, `plan-tasks-edit`, `plan-icon-coming`, `lesson-plan-for-all`.
- **Mehrere Unterrichtstage:** `together` und `together-new` für Verbinden/Trennen sowie gemeinsame Notizen, Pläne und Werke (`src/app/UiTest.cpp`, Z. 3238–3356).
- **Werke/Dialoge:** `piece-new`, `text-field`, `text-field-wipe`, `date-calendar` sowie `dialogs-note`, `dialogs-plan`, `dialogs-tasks`, `dialogs-plan-finish`, `dialogs-booklet`, `dialogs-piece`, `dialogs-ready-pieces` und `dialogs-all` (`src/app/UiTestDialogs.cpp`).

Ein dedizierter UI-Test für Schülerarchivierung oder aktuelle Archivanzeige wurde nicht gefunden. Die Screenshot-Tour öffnet Archivliste und -eintrag (`src/app/ScreenshotTour.cpp`, Z. 239–240), ist aber kein vergleichbarer Assert-Test.

### 10.3 C++-Tests Lehrer, Booklet und Schüler-App

`tests/tst_tasks.cpp` enthält unter anderem:

- `saveAndEdit`, `openTasksMoveOn`, `groupCopies`, `feedback`;
- `feedbackFollowsAssignment` für Reset, `done`, `history`, veraltete Antworten und Export ohne History;
- `secondLessonOnlyResetsWhatItCarries` – eine zweite Stunde setzt nur mitgeführte Aufgaben zurück, nicht alle aktiven;
- `legacyFeedbackIsKeptForItsLesson`, `historyAcrossDevices`;
- `questionsAndRead`, `couplingDevices`;
- `planToTasks`, `blocksAndTasks`, `planPrivatePart`;
- `bookletContent` einschließlich positiver Datenschutzprüfung.

`student/tests/tst_booklet.cpp` prüft Links, Versiegelung, Dateinamen/URLs und Assignment-Zugehörigkeit. `student/tests/tst_teacherside.cpp` prüft Nextcloud-Freigaben, Inbox-Auswahl je Gerät, veraltete Vergaben/Alt-Apps, Geräteangaben und Wertebegrenzung. `student/tests/tst_studentapp.cpp` prüft Heftladen, Feedback-Rückweg, Teacher-Echo, Assignment-Reset, altes Lehrerheft, Fehler, Neustart und verschiedene UI-/Kopplungsfälle. Registrierungen stehen in `CMakeLists.txt`, Z. 589–638 und `student/CMakeLists.txt`, Z. 213–222.

`tests/tst_notes.cpp` deckt Notizformat, alte Archive und Packung ab; `tests/tst_core.cpp` deckt unter anderem Feldmerge, Sync-Grundlagen, Archiv-Rewrite, Legacy-Import, Backups sowie Schema-/Sync-Kompatibilität ab. Ein Test des aktuellen `DocumentService::studentArchiveHtml()` und seiner Aufgabenlücke wurde nicht gefunden. Eine eigene `tst_pieces`-Suite existiert nicht.

### 10.4 Wesentliche Testabdeckungslücken

- `secondLessonOnlyResetsWhatItCarries()` verwendet nur eine Membership; `together` prüft Notiz, Plan und Werk, aber keine Aufgaben. Eine durchgängige Kombination aus echtem `shared_key`, zwei Memberships, Aufgaben-Weiterführung und Schülerheft wurde nicht gefunden.
- Kein dedizierter Test des aktuellen Schülerarchiv-Generators mit Aufgaben, Feedback oder Archivfehlern beim anschließenden Löschen.
- Kein durchgängiger Test der Zielanforderungen: konkrete Stundenidentität, aktive Aufgaben je abgeschlossener Stunde und Unterrichtskarte, Gruppenabwesenheit, Punktidentitäten, private Punkte im realen Sync oder vollständiger Aufgaben-PDF-Verlauf.
- Kein Test für die Trennung von Unterrichtsbereich und Unterrichtskarte, Statuswechsel vor der Übephase, Punktfortführung, „Entkopplung ausstehend“, die Markierung „Nur für mich“/PDF-Filterung oder die zwei PDF-Fassungen.
- Kein Test für D-36: weder das vollständige Ausblenden vorhandener Aufgaben bei einem nicht gekoppelten Schüler noch den zwingenden Vorrang einer Kopplung, die gesperrte Ein-Anzeige im Schülerkontext oder die Datenunverändertheit beim Umschalten.
- Keine hier ausgeführten Laufzeit-, Plattform- oder echten Gerätetests.

## 11. Bedien- und Gerätelehren

Dieser Abschnitt trennt **im Code belegte Schutzmechanismen** von historischen Geräteberichten. Er behauptet keine erneute Sicht- oder Hardwareprüfung.

### 11.1 Fokus neben Textfeldern

Buttons neben Eingabefeldern verwenden an vielen Stellen `focusPolicy: Qt.TabFocus`, unter anderem in `qml/components/Sheet.qml`, Z. 319–365 und Z. 421–447, `qml/idea/IdeaLink.qml`, Z. 15–20, `IdeaTaskEdit.qml`, `IdeaLessonSheet.qml`, `TaskEditor.qml` und `NoteEditor.qml`. Codekommentare begründen dies damit, dass sonst ein Tipp den Textfokus entzieht und Tastatur sowie Fenster wechseln können. Das ist der aktuelle Implementierungsstand, kein neuer iOS-Gerätetest.

### 11.2 Mehrzeilige Eingaben und erneutes Öffnen

`qml/components/InputField.qml`, Z. 18–21, Z. 51–79 und Z. 114–138 unterscheidet sichtbar umbrechende logisch einzeilige Werte von echten mehrzeiligen `TextArea`-Feldern. `IdeaLessonSheet.qml`, Z. 370–386 und `IdeaEntrySheet.qml`, Z. 139–150 erzeugen Notizfelder bei jedem sichtbaren Öffnen durch einen `Loader` neu. Der Kommentar verweist auf eine frühere iOS-Bindungsschleife beim externen Leeren des vorherigen Feldes.

### 11.3 Öffnen während des Schließens

`IdeaLessonSheet.qml`, Z. 52–73 nutzt `queued`, `closing`/`leaving`, `onClosed` und einen 120-ms-Timer, damit ein Fenster nicht während des Ausblendens erneut geöffnet wird. Requests bei vollständig geöffnetem Fenster werden ignoriert. `qml/components/Sheet.qml`, Z. 87–143 und Z. 195–244 enthält den allgemeinen Schließmechanismus; auf iOS wird bei sichtbarer Tastatur zuerst diese ausgeblendet. `IdeaTaskSheet` und `IdeaEntrySheet` besitzen keine vergleichbare Warteschlange.

### 11.4 Lange Texte und Accessibility

`qml/components/LineScroll.qml`, Z. 23–110 verschiebt überlangen einzeiligen Text per Touch, ohne Cursor oder Auswahl zu verändern; ohne Fokus wird der Textanfang gezeigt. Die produktive Instanziierung erfolgt über `qml/components/TextTouch.qml`, Z. 264–271 und damit über `InputField` beziehungsweise den Aufgaben-Editor. Hinweise brechen inzwischen um; Wischen betrifft vor allem lange Titel und andere nicht umbrechende Felder.

Die produktive Aufgaben-Karte und Demo-Punktzeilen besitzen eigene Accessible-Rollen. Dies erhält die frühere Lehre, dass Text in einer als Knopf fungierenden Karte für Screenreader und Tests eigene Rollen benötigt. `note-menu`, `tasks-menu` und `idea-demo` decken Teile dieser Bedienung ab; eine visuelle oder Screenreader-Geräteprüfung fand hier nicht statt.

### 11.5 iOS-Grenzen und historische Angaben

Qupils eigene Auswahl-/Griffsteuerung ist unter iOS deaktiviert (`TextTouch.qml`, Z. 29–36); die Systemauswahl bleibt maßgeblich. `LineScroll` wird davon getrennt trotzdem instanziiert. Der allgemeine `addTextTouchCases()`-Block wird unter iOS übersprungen (`src/app/UiTest.cpp`, Z. 1560–1568); `tasks-text-touch` ist ebenfalls ausgeschlossen, `tasks-long-texts` dagegen nicht. Ein aktueller echter iOS-Gerätenachweis ergibt sich daraus nicht.

Die historische Vorgabe, iOS-Testläufe nie konkurrierend zu starten, bleibt als Projektregel relevant. Alte CI-Wartezeiten, Simulatorergebnisse, TestFlight-Buildnummern 53–58 und der frühere offene Wiederaufnahme-Fix werden **nicht** als aktueller Auslieferungs- oder Teststand übernommen. Auch der alte Darstellungsbefund zu langen Aufgaben-Titeln wird nicht ohne neue Sichtprüfung als weiterhin sichtbarer Fehler beziehungsweise als am Gerät behoben ausgegeben; vorhanden sind lediglich aktuelle Schutzmechanismen und Tests.

## 12. Unterschiede zwischen Ist-Zustand und fachlichem Ziel

Diese Tabelle beschreibt nur Abweichungen. Die maßgeblichen Anforderungen stehen im Gesamtkonzept und werden hier nicht neu definiert.

| Zielbezug | Geprüfter Ist-Zustand und Lücke |
|---|---|
| D-01, D-17, D-22: einfache Nutzung, zwei Einstiege, Aufgaben ohne Kopplung | Notizen, Blöcke, Planung, Werke und Erinnerungen sind vorhanden. Produktive Aufgaben-Einstiege richten sich an gekoppelte Schüler; die Haupteinstiege sind Planung plus Aufgaben/Notiz. Ein produktiver Aufgabenbetrieb ohne Kopplung und die zwei Ziel-Haupteinstiege sind nicht umgesetzt. |
| D-02: vier Hauptaufgaben-Zustände | Real vorhanden sind offen/geschlossen über `closed`; geplant und pausiert existieren nur für Werke beziehungsweise im Probierstand, nicht im realen Aufgabenmodell. |
| D-03: stabile Punkte mit eigenen Häkchen | Reale Hinweise sind Textzeilen ohne IDs, Häkchen oder private Zustände. Nur der Probierstand besitzt eigene Demo-Punktobjekte; seit 14.12.2026 hat zusätzlich der isolierte Testmodus persistente Aufgaben und Punkte (`practice_task`/`task_point`, Schema 9), produktiv bleibt das alte Modell. |
| D-04, D-05: Privatheit getrennt von Entwurf | Reale Notizen und private Planblöcke werden derzeit aus dem Schülerheft ausgeschlossen; eine Markierung „Nur für mich“ fehlt. Private Aufgaben/Punkte und Sichtbarkeitsprüfung fehlen produktiv. Der Probierstand setzt beim Vorbereiten standardmäßig privat und ist nicht zielführend. |
| D-06: konkrete Stundenidentität | `lesson` ist der wiederkehrende Kontext; konkrete Inhalte hängen an `date`. Kein unabhängiges Einzelstunden-, Abschluss- oder Ausfallmodell. |
| D-07: verbundene Unterrichtstage | `shared_key`, `together()`, `membershipOn()` und Verbinden/Trennen sind vorhanden und werden auch von Aufgaben verwendet. Jede reale Einzelstunde besitzt aber noch keine eigene Identität/Historie. |
| D-08, D-09: private Vorbereitung und „dran“ | Reale Pläne sind Textblöcke und erzeugen neue Aufgaben statt Referenzen. „dran“ und die reichere Vorbereitung existieren nur im Probierstand; dessen Schülerkarte „Vorbereitet für …“ ist nicht das Ziel. |
| D-10: Speichern versus bewusster Abschluss | Produktives Speichern schreibt Aufgaben/Notizen direkt und kann durch Datumsweiterführung eine neue `assigned`-Runde auslösen. Ein bewusster, idempotenter Stundenabschluss mit Veröffentlichung und Historie fehlt. |
| D-11: neue Phase für alle aktiven sichtbaren Aufgaben der Karte | `assigned` ist `task.date`; nur tatsächlich weitergetragene Aufgaben werden zurückgesetzt. Der Test `secondLessonOnlyResetsWhatItCarries` bestätigt, dass eine zweite Stunde nicht alle aktiven Aufgaben zurücksetzt. Gleiche Tage und Datumskorrekturen sind nicht eindeutig. Eine Trennung nach Unterrichtsbereich und Unterrichtskarte ist nicht modelliert. |
| D-12: gemeinsame Gruppenaufgabe mit individuellem Stand und Abwesenheit | Gruppenkopien besitzen getrennte IDs und Feedback, aber kein gemeinsames Aufgaben-/Phasenobjekt, keinen Anwesenheitsstatus und keine historische Gruppenzusammensetzung. |
| D-13: verfügbare dokumentierte Historie und Korrekturen | `history` enthält nur bestimmte Feedback-Werte, keine Aufgabenstände. Texte/Hinweise werden überschrieben; nicht dokumentierte oder bereits überschriebene Stände sind nicht rekonstruierbar. Der Probierstand kann historische Texte mit heutigem Text verändern. |
| D-14: Werke optional verknüpft, Vorspielreife zusätzlich | `task` und `piece` sind unverknüpft; `piece.state` macht Vorspielreife exklusiv. Vorspielabschluss und Werkzustände sind vorhanden und müssen geschützt werden. Eine eindeutige maßgebliche Datenquelle für gemeinsam verwendete Werkangaben ist im Aufgabenmodell nicht abgebildet. |
| D-15: „Das läuft“ ohne primäre Datumsgruppierung | Nur der simulierte Schülerblick zeigt diese Richtung. Die reguläre Schüler-App gruppiert nach „Aufgaben vom …“. |
| D-16: laufende Aufgaben sofort in der Stunde | Der reale Aufgaben-Editor lädt offene frühere Aufgaben automatisch und verwendet ihre IDs weiter. Ein konkreter neuer Stundenabschluss und die Zielhistorie fehlen; „heute besprochen“ wird nicht als eigene Information gespeichert. |
| D-18: kompakte Phasenbalken | Produktive Karten zeigen nur die aktuelle Rückmeldung. Wochenbalken existieren nur im Probierstand. |
| D-19 bis D-21: kein Fortschrittsstatus, dezente Pause, vorhandene Erinnerungen | Kein zusätzlicher produktiver Fortschrittsstatus gefunden. Pausenhinweis und „Außerdem“ existieren nur im Probierstand; persistente Schüler-Erinnerungen existieren separat. |
| D-23: vollständiges Archiv/PDF und Löschschutz | Archiv enthält keine Aufgaben/Feedback-Historie und keine offenen Pläne. Archiv- und Löschfehler werden ignoriert; die Kopplung wird nicht abgewartet. |
| D-24: Schutz vor alten Apps und Datenverlust | BUG-003 filtert viele veraltete Antworten, verwendet aber Datums-/Zeitfallbacks und ein JSON-Feldmerge. Alte Lehrerversionen werden nicht durch Schema-/Formaterhöhung ausgebremst; konkrete Restrisiken in §13. Gelesen-Status und „offen seit“ sind vorhanden, aber nicht im Archiv gesichert. |
| D-30: Unterrichtsbereich und Unterrichtskarte | Kein eigenes Feld für Lehrkraft/Unterrichtsbereich; Aufgaben hängen an `membership_id`, Gruppenkopien an `group_key`, verbundene Einzeltermine an `shared_key`. Eine eigenständige Kartenbildung aus einem oder mehreren bewusst verbundenen Terminen und eine Fortschreibung nur der zugehörigen Karte fehlen. |
| D-31: Statusänderungen vor der Übephase | Reale Zustände geplant/pausiert fehlen; der Reset erfolgt beim Weiterführen mitgeführter Aufgaben. Eine Reihenfolge „Statusänderung, dann Ermittlung, dann Phase“ ist nicht abgebildet. |
| D-32: Punktfortführung als neuer Punkt | Hinweise sind Textzeilen ohne IDs und ohne Historie. Ein neuer Punkt kann nicht unabhängig vom alten Text historisch erhalten werden. |
| D-33: Entkopplung ausstehend | Der QML-Löschablauf wartet die Entkopplung nicht ab und ignoriert Rückgabewerte; der Kopplungsdatensatz wird beim Löschen nicht entfernt. Ein Zustand „Entkopplung ausstehend“ und eine Wiederholungssperre fehlen. |
| D-34: zwei PDF-Fassungen | Es gibt genau eine PDF-Aktion aus dem Archiv; `studentArchiveHtml()` enthält keine Aufgaben, kein Feedback, keine Fragen und keine offene Planung. Eine Standard-/Privatfassung mit Kennzeichnung sowie eine Notizmarkierung „Nur für mich“ oder PDF-Filterung existieren nicht. |
| D-35: freie Notizen normal/„Nur für mich“ | Notizen besitzen im Code keine Normal-/Privat-Markierung und keine PDF-Filterung. Die UI bezeichnet die Notiz der Aufgabenkarte derzeit als privat; das ist Ist-Zustand, nicht die Zielregel. Historische Notizen sind nicht nachträglich markiert. |
| D-36: allgemeine Einstellung „Aufgaben verwenden“ | Nur der Probierstand besitzt einen In-Memory-Schalter `useTasks`; seine Sichtbarkeitsregel enthält noch die Ausnahme für vorhandene nicht erledigte Aufgaben. Eine persistente allgemeine Einstellung, eine daraus abgeleitete Aufgabenverfügbarkeit und die gesperrte Ein-Anzeige im Schülerkontext fehlen produktiv. Produktive Aufgaben-Einstiege hängen derzeit an der Kopplung. |

## 13. Migrationsrisiken, Kompatibilität und bekannte Datenlücken

### 13.1 Vorhandener Migrationsmechanismus

Datenbanken mit höherem Schema werden abgelehnt. `plan` wurde in Schema 5, `task`/`coupling` in Schema 8 ergänzt; `shared_key` in 6 und `reminder.lesson_id` in 7. Ältere Geräte bewahren unbekannte Entitäten/Felder im Log und wenden sie nach einem Update über `Store::catchUp()` an (`src/core/Database.cpp`, Z. 92–102 und Z. 154–238; `src/core/Store.cpp`, Z. 479–515 und Z. 542–590).

### 13.2 BUG-003 ohne Schema- oder Formatmigration

`ca6355a` erhöht weder `Schema::Version = 8` noch `Booklet::Format = 1`. `assigned` und `history` sind neue Bedeutungen innerhalb bereits bekannter JSON-Texte.

- Alte Feedback-Daten werden beim Öffnen nicht migriert.
- Fehlendes `assigned` wird beim Lesen nur in der zurückgegebenen Map ergänzt, nicht dauerhaft gespeichert.
- Frühere Aufgabenfassungen oder Rückmeldungsrunden werden nicht nachträglich rekonstruiert.
- `history` entsteht erst bei späteren Weiterführungen und nur aus den dann noch vorhandenen Werten.

### 13.3 Gemischte Lehrerversionen

Der lesend geprüfte Diff zum Elterncommit zeigt: Vor BUG-003 fehlen Assignment-Reset, History-Erhalt in `applyFeedback()` und das Entfernen von `history` beim Schülerheft-Export. Da Schema und Format unverändert bleiben, verhindert der Versionsmechanismus gemischte Lehrerversionen nicht.

**Codebasierte, nicht mit alten Binärversionen ausgeführte Risiken:**

- Ein alter Lehrer kann beim Übernehmen einer Antwort die gesamte Feedback-Map einschließlich neuer History durch eine Map ohne History ersetzen.
- Ein alter Lehrer kann vorhandene History ins Schülerheft zurückspiegeln.
- Nach Weiterführen durch einen alten Lehrer können `task.date` und altes `feedback.assigned` auseinanderlaufen; ein neuer Lehrer blendet dieses Feedback aus.
- Der allgemeine Feldmerge schützt nicht semantisch zwischen aktueller Antwort und History innerhalb desselben JSON-Textes.

Diese Befunde sind keine Behauptung über tatsächlich beobachtete Nutzerdaten oder erfolgte Datenverluste.

### 13.4 Uhrzeit, Datum und Konflikte

Gleiche Assignment-Runden werden über das vom Gerät stammende `at` verglichen; der Alt-App-Fallback hängt zusätzlich vom lokalen Mitternachtszeitpunkt ab. Geräteuhren, Zeitzonen und verspätete Antworten bleiben Risiken. Gleiche Kalenderdaten können unterschiedliche reale Vergaben nicht unterscheiden. Der Reset-Zeitpunkt des Lehrers kann außerdem als „letzte Rückmeldung“ erscheinen (§3.5).

### 13.5 Referenzielle und historische Datenlücken

1. **Keine alten Aufgaben-Snapshots:** Weiterführen schreibt denselben Datensatz auf ein neues Datum um; alte Texte/Hinweise/Reihenfolgen sind nicht rekonstruierbar.
2. **Unvollständige Feedback-Historie:** Komplett leere Runden werden nicht an `history` angehängt; vor BUG-003 liegende Runden werden nicht erfunden.
3. **Archiv:** Aufgaben, Feedback, offene Pläne und Kopplungs-/Frageinformationen fehlen; beim anschließenden Löschen kann selbst der aktuelle Aufgabenbestand aus der sichtbaren Dokumentation verschwinden.
4. **Kurze Membership:** `endMembership()` prüft im Löschzweig nur Notizen und Werke als erhaltenswerten Inhalt, nicht Aufgaben. Pläne und Membership werden tombstoned, Aufgaben jedoch nicht; dadurch können Aufgaben auf eine gelöschte Membership verweisen (`src/app/DataService.cpp`, Z. 556–573).
5. **Gruppenzusammensetzung:** „Für alle“ verwendet heute aktive Mitglieder, nicht zwingend die Zusammensetzung der bearbeiteten historischen Stunde.
6. **Kopplung:** Der Kopplungsdatensatz wird beim Schülerlöschen nicht entfernt; Remote-Fehler können eine aktive Kopplung zurücklassen.
7. **Keine Foreign Keys:** Referenzielle Integrität hängt von Anwendungspfaden ab; die Membership-Lücke zeigt ein konkretes Risiko.
8. **Legacy:** Der Qupil-1.x-Importer übernimmt unter anderem Schüler, Lessons, Memberships, Notizen, Werke, Aktivitäten, Vorspiele, Erinnerungen und alte Archive, aber keine persistenten Aufgaben-/Assignment-Historien (`src/core/LegacyImporter.cpp`, Z. 279–321, Z. 323–418 und Z. 500–518).

### 13.6 Verbleibende unbestätigte Punkte

Nicht durch diese Prüfung bestätigt sind:

- tatsächliches Laufzeitverhalten mit realen alten Lehrer- oder Schüler-Apps;
- Verhalten gegen eine echte Nextcloud sowie auf Android/iOS;
- Häufigkeit bereits verwaister oder widersprüchlicher Datensätze in bestehenden Nutzerdatenbanken;
- erneutes erfolgreiches Ausführen der in Commit- oder historischen Dokumenten genannten Tests;
- vollständige Aufgabenabdeckung für echte `shared_key`-Mehrtageskonstellationen und konkurrierende Lehreränderungen;
- aktuelle visuelle Darstellung, Accessibility und Touch-Verhalten auf echten Geräten.

Für Architekturentscheidungen sind deshalb neben dem fachlichen Ziel erneute Codeprüfung, konkrete Altdateianalyse mit erfundenen Testdaten und ausdrücklich beauftragte Regressionstests erforderlich. Aus diesem Bestandsdokument folgt keine Schema- oder Migrationsfreigabe.

## 14. Nachtrag 07.12.2026: Format-3-Codec (isoliert, noch nicht produktiv)

- `Change::schema` beschreibt die Schema-Version, unter der eine Änderung ursprünglich entstanden ist. `Change::SchemaUnknown = -1` ist ausdrücklich von gültigen Versionen `>= 1` getrennt.
- `SyncFormat::encodeV3()`/`decodeV3()` sind getrennt aufrufbare Format-3-Funktionen. Struktur: `{"v":3,"changes":[[origin, seq, ms, counter, entity, id, fields, schema], …]}`. `schema` ist eine positive Ganzzahl oder `null` für ausdrücklich unbekannt.
- Fehlende, nichtnumerische, nicht ganzzahlige, negative oder überläufige Schema-Werte werden abgewiesen; ältere Schemata werden nicht auf die aktuelle Version angehoben.
- `SyncFormat::Version` bleibt `2`. `FolderSync` und `WifiSession` verwenden weiterhin ausschließlich Format 2; Format 3 ist noch nicht produktiv verdrahtet.
- `Change::schema` wird noch nicht in `change_log` gespeichert. Die dauerhafte Speicherung, Migration und die kontrollierte Übernahme der Schema-8-Historie bleiben spätere, gesondert zu prüfende Schritte.
- Test `syncFormat3` deckt Schema 8/9/10, gemischte Batches, Weiterleitung, unbekannte und ungültige Kennungen sowie die unveränderte Format-2-Funktion ab. Lokal mit Qt 6.8.3: `core` 43/43, `notes` und `tasks` grün.

## 15. Nachtrag 14.12.2026: Erster Funktionsmeilenstein Aufgaben im Testmodus

Branch `feature/aufgaben-additiv` (auf Basis der versionierten Entwicklungsleitlinie, nicht auf `main`). Nur der isolierte Testmodus führt erstmals echte, persistente Aufgaben mit Punkten; produktive Daten und das produktive Aufgabenmodell bleiben unverändert.

- **Datenmodell:** `practice_task` und `task_point` sind additive Entitäten in Schema 9 (`src/core/Schema.cpp`). `Schema::Version` bleibt 8; produktive `Database::open()` lehnt Schema 9 weiter ab. `Schema::entity(name, version)`, `EntityDef::hasField(field, version)` und die Store-Schreibpfade sind versionsbewusst; `Database::migrate()` erzeugt neue Entitäten nur bis zur Zielversion, und `catchUp` bleibt für V8 unverändert. Nur `Database::openTestModeDatabase()` (friend `AppController`) öffnet die Testdatenbank mit Ziel 9; vorhandene Schema-9-Testdatenbanken ohne `practice_task`/`task_point` werden als inkompatibel abgelehnt.
- **Testmodus-Lebenszyklus (`AppController`):** `testmode/qupil.db` bleibt beim Beenden, beim mobilen Hintergrundwechsel und über einen Neustart erhalten; nach jedem Start ist der Testmodus aus und die produktive Datenbank offen. Beim Einschalten wird eine vorhandene Testdatenbank zuerst per Probe geprüft; beschädigte, leere oder inkompatible Dateien werden nicht gelöscht, sondern über `testModeError` gemeldet. `resetTestData()` löscht beziehungsweise ersetzt ausschließlich `testmode/`, erzeugt neue erfundene Daten, bleibt im Testmodus und sendet `testDataReset()`; die Oberfläche kehrt zur Übersicht zurück. Die orange Leiste enthält „Testdaten zurücksetzen“ mit Bestätigungsdialog; About zeigt bei Fehlern einen Dialog mit bewusstem Reset.
- **Aufgaben-UI:** `src/app/DataServicePractice.cpp` bietet `practiceTasksAvailable()`, `practiceTasks(membershipId)`, `savePracticeTask()` und `deletePracticeTask()`; IDs sind stabile Store-UUIDs, wiederholtes Speichern erzeugt keine Duplikate, entfernte Punkte werden tombstoned. Die neue `qml/components/PracticeTasksCard.qml` nutzt `IdeaTask`, `IdeaPoint` und `IdeaLink`; `IdeaTaskSheet` wird über `forPractice`/`requireTitle` wiederverwendet (Titel, Punkte, Häkchen, privat; kein Pausieren/Löschen). `StudentDetail` zeigt die Karte im Notizen-Tab der gewählten Unterrichtskarte ausschließlich im Testmodus. Speichern veröffentlicht nichts, startet keine Feedback-Runde und berührt die Beta-`task`-Tabelle nicht; normaler Notizenfluss und Probierstand bleiben unverändert.
- **Tests:** Neuer CTest `testmode` (`tests/tst_testmode.cpp`) prüft Persistenz über Verlassen/Neustart, stabile IDs/Reihenfolge/Häkchen, Reset, beschädigte/leere/inkompatible Testdatenbanken und unberührte produktive Daten. `tst_core`/`tst_tasks` prüfen Schema-8-Gating und unveränderte Catch-up-Namen. Der UI-Fall `practice-tasks` (Handy und breit) prüft Anlegen/Bearbeiten/Häkchen, Ansichtswechsel, Verlassen/Wiedereintritt sowie Reset mit Abbruch und Bestätigung; die `restart`-Phase prüft echten Neustart, nicht automatischen Testmodus, Fehlerdialog und bewussten Reset. Ergebnis des Abschlusslaufs: `ctest` ohne UI-Tests 7/7 grün (`languagemanager`, `core` 63/63, `metronome`, `notes`, `testmode` 5/5, `tasks` 13/13, `qml_smoke` 0 QML-Probleme); `ui_test_phone` (657,46 s) und `ui_test_wide` (652,95 s) im seriellen Abschlusslauf grün, jeweils 81/81 Fälle sowie Neustart- und Reset-Phase bestanden..
- **Offen:** Produktive Aktivierung, kartenbezogene Einstellung „Aufgaben verwenden“ (D-36), Beta-Aufgabenübernahme, Feld-Herkunft/Bearbeitungsschutz, Synchronisation/Veröffentlichung/Rückmeldung, Stundenabschluss/Historie, Gruppen-/Pausenvarianten und echte Gerätetests (Android/iOS, Hintergrundwechsel) bleiben spätere, ausdrücklich zu beauftragende Schritte.

### 15.1 Nachtrag 15.12.2026: Prioritätssortierung und Kürzel entfernt

- Das Unterrichtskürzel oben rechts in der Aufgabenkarte ist entfernt; der Unterricht steht weiterhin in der Unterrichtsauswahl darüber.
- Aufgaben und Punkte lassen sich am Griff-Symbol rechts per Drag and Drop verschieben, wie in der Programmfolge einer Veranstaltung (`EventDetail.qml`): Zeile anheben, andere machen Platz, Pfeiltasten und Accessibility-Aktionen am Griff bleiben verfügbar. Die Liste ist von oben nach unten sortiert = Übepriorität, das Wichtigste steht oben. Neue Einträge beginnen am Ende. Der Griff erscheint erst ab zwei Aufgaben beziehungsweise zwei Punkten; die früheren Auf/Ab-Pfeile sind entfernt.
- Rechts stehen bei einer Aufgabe in dieser Reihenfolge: Aufklapp-Pfeil, Bearbeiten-Stift, Griff. Aufklappen ist die häufigere, ungefährliche Aktion und steht deshalb näher am Inhalt; der Stift folgt, der Griff bleibt ganz außen. Die drei Knöpfe haben 40×40-px-Trefferflächen, einen engen Abstand von 2 px (Mittenabstand 42 px) und sitzen rechts 14 px in der Kartenpolsterung, also näher am Kartenrand; die Symbolgrößen bleiben klein (Pfeil 16, Stift 18, Griff 20). Sie teilen sich denselben ruhigen Stil: kein dauerhafter Hintergrund, nur bei Drücken/Hover/Fokus erscheint ein mittiger 40-px-Kreis, der die volle Trefferfläche füllt und nur 2 px neben dem Nachbarkreis liegt; die Aufgabenzeile ist dafür mindestens 40 px hoch, sodass der Kreis nicht übersteht. Der Griff zeigt denselben Kreis beim Ziehen, die angehobene Zeile reicht rechts weiter mit.
- Im Aufgabeneditor sind die Punktzeilen genauso kompakt: Schloss, Papierkorb und Punkt-Griff haben 40×40 px mit 2 px Abstand und demselben ruhigen Kreis; Schloss und Papierkorb sind quiet (gefüllt nur bei privatem Punkt), Eingabefeld und Hinzufügen-Zeile (Schloss, Plus) nutzen ebenfalls 40-px-Knöpfe und 2 px Abstand. Das freie Textfeld gewinnt dadurch auf dem Handy spürbar Breite. Die gleichnamige Hinzufügen-Zeile in `IdeaTaskEdit.qml` ist angeglichen.
- `DataServicePractice::movePracticeTask()` schreibt die `position`-Werte in einer Transaktion neu; IDs, Texte, Häkchen und Reihenfolge der Punkte bleiben erhalten. Die UI speichert die Punktreihenfolge über den vorhandenen `savePracticeTask()`-Pfad.
- Getestet: `tst_testmode` (Fall `practiceTaskOrderMovesAndPersists`), UI-Fall `practice-tasks` für 390×844 und 1280×800 mit echtem Ziehen von Aufgabe und Punkt per Touch-Geste inklusive Persistenz. Die Idee- und Punktumbruch-Fälle blieben grün.

### 15.2 Nachtrag 15.12.2026: Meilenstein 2 – Stunde abschließen und Unterrichtsverlauf

- **Nur Testmodus/Schema 9:** `Schema::Version` bleibt 8, produktive Datenbanken kennen die neue Entität nicht. `practice_lesson` (`student_id`, `membership_id`, `date`, `completed_at`, `snapshot`) ist additiv in Schema 9. `verifyPracticeSchema()` und `practiceTasksAvailable()` verlangen jetzt auch `practice_lesson`; ältere Schema-9-Testdatenbanken ohne diese Tabelle werden als inkompatibel gemeldet und bewusst über „Testdaten zurücksetzen“ neu angelegt.
- **Abschluss (`DataService::completePracticeLesson(studentId, membershipId, date)`):** prüft Schema/Verfügbarkeit, gültiges ISO-Datum und Zugehörigkeit der Membership zum Schüler; pro Membership und Tag idempotent (wiederholter Aufruf liefert dieselbe ID, kein zweiter Eintrag). Erzeugt einen unveränderlichen JSON-Snapshot der aktuellen Aufgaben und Punkte in Reihenfolge (`id`, `title`, `position`, `points` mit `id`, `text`, `position`, `done`, `priv`); auch leere Aufgabenkarten werden als leerer Snapshot dokumentiert; `completed_at` kommt aus `Clock::now()` (UTC). `practiceLessons(membershipId)` liefert Einträge neueste zuerst (`date DESC, completed_at DESC, id DESC`). Spätere Änderungen, Löschen oder Umordnen aktueller Aufgaben ändern gespeicherte Einträge nicht.
- **UI:** `PracticeTasksCard` zeigt unter „+ Neue Aufgabe“ eine Trennlinie und die Schaltfläche „Stunde abschließen“; nach Abschluss am selben Tag stattdessen die Statuszeile „Stunde heute abgeschlossen“. Der Bestätigungsdialog in `StudentDetail` erklärt, dass der aktuelle Stand festgehalten wird und spätere Änderungen den Eintrag nicht ändern; danach kurzer Toast „Stunde abgeschlossen“. Neue `PracticeHistoryCard.qml` („Unterrichtsverlauf“) sitzt direkt unter der Aufgabenkarte: leerer Hinweis „Noch keine abgeschlossenen Stunden“ oder aufklappbare Einträge pro Stunde (Kopf mit Datum, Screenreader-Name „Stunde vom …“; aufgeklappt Aufgaben und Punkte als `IdeaPoint` mit Häkchen und Schloss; leere Stunden zeigen „Keine Aufgaben in dieser Stunde“). Die Karte erscheint nur im Testmodus; Veröffentlichung im Stundenabschluss, Übephasen und Rückmeldungen bleiben spätere Schritte.
- **Tests:** `tst_testmode::practiceLessonCompletionSnapshotsAndPersists` prüft leere und gefüllte Stunden, ungültiges Datum/fremde Membership/produktives Schema, Idempotenz, Sortierung, Unveränderlichkeit nach Bearbeiten/Löschen/Umordnen, neue Snapshots nach späteren Änderungen, Persistenz über Verlassen/Wiedereintritt und Reset. `tst_core`/`tst_tasks` prüfen Schema-8/9-Gating samt `practice_lesson`. Der UI-Fall `practice-tasks` prüft Abschlussdialog mit Abbrechen/Bestätigen, Schnappschussdaten, Verlaufskarte mit Aufklappen, ausgeblendetes erneutes Abschließen am selben Tag; die `restart`-Phase prüft die erhaltene Historie nach echtem Neustart; Reset- und Fehlerprüfungen verlangen leere `practice_lesson`. Letzter Lauf (Qt 6.8.3, offscreen): `ctest` ohne UI 7/7 grün, `ui_test_phone` 665,69 s grün, `ui_test_wide` 668,91 s grün. Keine Gerätetests.
