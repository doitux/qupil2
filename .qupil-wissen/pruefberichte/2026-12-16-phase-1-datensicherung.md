# Prüfbericht: Phase 1 – Datensicherung

**Datum:** 16.12.2026  
**Branch:** `feature/phase-1-datensicherung`, Basis `main` (nach #22–#24)  
**Status:** Nachweis nach Leitlinien §4.7, vor der Übernahme nach `main`. Nach drei unabhängigen Reviews ergänzt (§7).  
**Für den unabhängigen Reviewer:** Kategorien Blocker / später / akzeptiert; Fragen am Ende.

## 1. Ergebnis

Phase 1 der Roadmap ist umgesetzt. Sie bringt **keine Schemaänderung**: `Schema::Version` bleibt 8, `SyncFormat::Version` bleibt 2, es entstehen keine neuen Tabellen oder Felder. Die Regelprüfung bestätigt das. Die echten Daten sind danach in sechs Punkten besser geschützt:

1. **Archivieren und löschen** löscht nur noch, wenn das Archiv gespeichert und zurückgelesen ist. Ein gekoppelter Schüler bleibt erhalten, bis die Verbindung zu Qupil Üben wirklich beendet ist. Es gibt keine falsche Erfolgsmeldung mehr.
2. **Das Archiv ist vollständig** (D-29): Es enthält Aufgaben mit Hinweisen und letzter Rückmeldung, Vorspiele, Leihnoten und Erinnerungen. Offene Planungen und Schülerfragen stehen in einem internen Teil, der in der PDF fehlt (D-34, E8).
3. **Erneutes Archivieren** behält den alten Inhalt als eigenen Eintrag.
4. **Geprüfte Sicherungen:** Bestandsbericht, `integrity_check`, Vergleich nur lesend, SHA-256. Übernehmen, Wiederherstellen, Ersetzen durch die Nextcloud und die einmaligen Umwandlungen finden ohne geprüfte Sicherung nicht mehr statt. Bisher wurde das Ergebnis der Sicherung ignoriert.
5. **Eine unlesbare Datenbank** wird mit ihren WAL-Dateien aufbewahrt (Befund F1 vom 15.12.).
6. **Pro Datenordner läuft nur ein Qupil.**

Dazu kommen die Abnahmetests für S5 (Cloud-Fehler löschen nichts) und Testweg B (1.4.1 → Qupil 2 → Archiv).

## 2. Änderungen im Einzelnen

Die Commit-Nummern sind die nach dem Rebase auf `main` (PR #25); die Reparaturen aus der Review-Runde stehen in §7.

| Commit | Datei(en) | Inhalt |
|---|---|---|
| `1a3100e` | `src/app/DocumentService.cpp`, `src/app/DataService.cpp`, `qml/pages/StudentDetail.qml`, `tools/i18n/catalog.py`, Tests | `archiveStudent`: Batch; bestehender Eintrag mit anderem Inhalt wird vorher als neuer Datensatz kopiert; danach Rücklesen (`TextPack::unpack(stored) == html`), sonst leere ID. `deleteStudent` verweigert bei aktiver Kopplung (`isCoupled`). `endMembership` zählt Aufgaben als Inhalt. QML-Ablauf `removeStudent()`: archivieren → prüfen → bei Kopplung zuerst `Booklet.available` prüfen, dann `endCoupling` und auf das Signal `ended` warten → `deleteStudent` → Meldung nur bei Erfolg |
| `2ca2df7` | `src/core/TakeOver.{h,cpp}`, `src/app/AppController.cpp` | `TakeOver::keepDatabaseFiles()` verschiebt Haupt-, `-wal`-, `-shm`- und `-journal`-Datei. Schlägt eine Verschiebung fehl, wird nichts ersetzt (Meldung `setup.error.keep_unreadable`). `startEmpty` greift auch, wenn nur eine WAL vorhanden ist |
| `721f26c` | `DocumentService.cpp`, `src/app/ArchiveFormat.{h,cpp}` | neue Archivabschnitte; `taskFeedback()`; interner Teil mit `<!--qupil-internal-->…<!--/qupil-internal-->`; `ArchiveFormat::standardVersion()` entfernt ihn für die PDF; ein nicht geschlossener Marker entfernt alles danach (lieber zu wenig drucken) |
| `19d53da` | `src/core/Inventory.{h,cpp}`, `src/core/Database.{h,cpp}`, `AppController.cpp` | `Inventory::of()`: Zeilen je Tabelle (gesamt/sichtbar), Datumsbereiche, SHA-256 über alle Zeilen je Tabelle (Spaltenname=Wert, nach `id` bzw. `origin, seq`), Herkunft aus `meta`. `toText()` ohne Namen und Pfade. `Database::verifiedBackupTo()`: `VACUUM INTO` → Kopie mit `QSQLITE_OPEN_READONLY` öffnen → `PRAGMA integrity_check` = ok → `Inventory` gleich → SHA-256; bei Fehler wird die Kopie gelöscht. Alle Aufrufer nutzen das. `safetyBackup` gibt bei Fehler false zurück; Übernahme/Wiederherstellung, `replaceWithEmpty`, `upgradeNotes` und `upgradeArchives` brechen dann ab |
| `48ca327` | `src/core/InstanceLock.{h,cpp}`, `src/main.cpp` | `QLockFile` `qupil.lock` im Datenordner, `setStaleLockTime(0)` (kein Verfall nach Zeit; die Sperre eines beendeten Prozesses übernimmt `QLockFile`). Ist sie von einem anderen Qupil gehalten, erscheint ein kleines Hinweisfenster, dann Ende. Ein Ordner ohne Schreibrecht blockiert nicht (das meldet dann die Datenbank) |
| `fd0fb0a`, `26b657c`, `6d2813b` | Tests | S5-Abnahme, Testweg B, Wiederherstellung einer geprüften Sicherung |

## 3. Sicherheitsgrenzen (Checkliste)

- **S1 – Schülerdaten:** Löschen nur nach bestätigtem Archiv; Aufgaben nicht mehr verwaist; erneutes Archivieren überschreibt nichts still; eine unlesbare Datenbank wird mit WAL aufbewahrt; ersetzende Abläufe brauchen eine geprüfte Sicherung.
- **S2 – Migration:** keine Schemaänderung. Die vorhandenen einmaligen Umwandlungen (Notizen, Archive) laufen nur noch nach einer geprüften Sicherung.
- **S3 – Stundenabschlüsse:** nicht berührt (kommt in Phase 2).
- **S4 – Private Inhalte:** Das Archiv ist intern, der PDF-Export nimmt den internen Teil heraus. Schüler-Dateien sind nicht berührt.
- **S5 – Cloud-Daten:** Test mit fünf Fehlerfällen; kein Code geändert, der Sync war schon richtig.

## 4. Nachweise

**Neue Tests**
- `tst_archive` (neu): `archiveReadsBack`, `archivingAgainKeepsEarlierContent`, `sameContentAddsNoCopy`, `deletedEntryIsReplacedWithoutCopy`, `archiveIsComplete`, `legacyThenQupil2ThenArchive`, `unknownStudentIsNotArchived`.
- `tst_tasks`: `deleteNeedsEndedCoupling`, `endMembershipKeepsTasks`.
- `tst_core`: `unreadableDatabaseIsKeptWithItsWal`, `verifiedBackup` (mit Wiederherstellung an anderem Ort), `oneQupilPerDataFolder`, `cloudFaultsDeleteNothing`.
- `tst_notes`: `archiveStandardVersion`.
- Oberflächentest `student-archive-delete` (Handy und breit; Bild der Meldung angesehen).

**Gegenproben** (Tests gegen den alten Code oder einen absichtlichen Fehler)
- Mit dem alten `DataService.cpp` und `DocumentService.cpp` scheitern `deleteNeedsEndedCoupling`, `endMembershipKeepsTasks` und `archivingAgainKeepsEarlierContent`.
- Ein Sync, der bei einem Fehler Schüler löscht, lässt `cloudFaultsDeleteNothing` scheitern.

**Läufe**
- Lokal (Qt 6.4): alle 8 Tests ohne Oberfläche grün, Oberflächenfall in beiden Größen grün, Phase `reset` grün.
- CI mit Qt 6.8.3 auf dem Branch vor dem Rebase (alles bis auf den letzten Test-Commit): Linux, Windows und macOS grün, einschließlich der vollständigen Oberflächenläufe und des Sanitizer-Laufs; Android grün. Die Läufe für den PR stehen im PR.

**Sichtprüfung**
- Archiv als PDF in voller Fassung und in der Standardfassung gerendert: Der interne Teil fehlt in der Standardfassung.
- Hinweisfenster „Qupil ist schon geöffnet“ unter X11 angesehen.

## 5. Befunde

| Nr. | Kategorie | Befund |
|---|---|---|
| P1 | akzeptiert | Ein gekoppelter Schüler kann ohne Nextcloud auf diesem Gerät nicht gelöscht werden; die Meldung sagt das. Den automatischen späteren Versuch („Entkopplung ausstehend“, D-33) bringt Phase 5 mit `coupling.end_state`. |
| P2 | akzeptiert | `verifiedBackupTo` liest die ganze Datenbank zweimal (Bestand live und Kopie). Bei 100.000 Notizen dauert das einige Sekunden. Die tägliche Sicherung läuft 5 s nach dem Start im Hauptthread; bei sehr großen Beständen in Phase 8 in einen Arbeitsthread verlegen. |
| P3 | später | Der Bestandsbericht ist noch nicht in der Oberfläche abrufbar (z. B. „Bestandsbericht kopieren“ unter Daten und Backups). Er wird in Phase 6 vor der Umstellung gebraucht. |
| P4 | akzeptiert | Das Hinweisfenster der Instanzsperre nutzt den einfachen Qt-Stil, nicht Qupils Theme. Es ist selten und wird vor jeder anderen Oberfläche gezeigt. |
| P5 | später | „Schüler löschen“ ohne Archiv bleibt eine bewusste Handlung nach Rückfrage. Nur die Kopplungsregel gilt auch hier. |
| P6 | Hinweis | In `LegacyFixture` gehört die Notiz „Letzte Stunde vor dem Umzug“ laut `palid` zu Lenas zweitem Unterricht, nicht zu Tom. Der Test prüft deshalb bei Tom den alten Unterrichtsnamen. |

## 6. Fragen an den Reviewer

1. Reicht das Rücklesen des Archivs (gepackter Inhalt gleich dem geschriebenen HTML) als „gegen die Quelldaten geprüft“? Die Vollständigkeit des Inhalts sichern die Tests des Generators ab, nicht eine Prüfung zur Laufzeit.
2. Ist es richtig, dass die einmaligen Umwandlungen ohne geprüfte Sicherung still übersprungen und beim nächsten Start erneut versucht werden? Die Alternative wäre eine Meldung.
3. Soll bei einem nicht geschlossenen Marker für den internen Teil die PDF lieber gar nicht erzeugt werden, statt den Rest wegzulassen?

## 7. Review-Runde (16.12.2026)

Drei unabhängige Reviews (ChatGPT, SubQ Savant, DeepSeek) haben den Stand `2d395c8` gelesen. Jeder Befund wurde im Code nachgeprüft. Bestätigt und behoben:

| Nr. | Gefunden von | Befund | Reparatur | Test (scheitert ohne die Reparatur) |
|---|---|---|---|---|
| R1 | alle drei | `keepDatabaseFiles()` war nicht alles oder nichts: scheiterte die zweite Datei, lagen Hauptdatei und WAL an zwei Orten. | Bereits verschobene Dateien gehen bei einem Fehler zurück; die Gruppe bleibt am alten Ort beisammen. | `tst_core::unreadableDatabaseIsKeptWithItsWal` (Fehler bei der WAL nach der Hauptdatei) |
| R2 | DeepSeek | Scheiterte beim Übernehmen die geprüfte Sicherung oder das Aufbewahren, blieb die App „beschäftigt“, Arbeits- und Importordner blieben liegen, die Datenbank blieb zu. | Ein gemeinsamer Abbruch für alle Gründe (`abandon`): nicht mehr beschäftigt, Ordner weg, Merker zurückgesetzt; eine vorher offene Datenbank wird wieder geöffnet. | Oberflächenfall `takeover-backup-fails` (Sicherungsordner durch eine Datei blockiert; Bild der Meldung angesehen) |
| R3 | ChatGPT | Ein fehlgeschlagener Lesezugriff sah beim Archivieren aus wie „keine Daten“; das unvollständige Archiv las sich trotzdem exakt zurück. | `DataService::rows()` zählt Fehler; `archiveStudent()` bricht ab, wenn beim Erzeugen ein Lesezugriff scheiterte. | `tst_archive::readErrorStopsArchiving` |
| R4 | ChatGPT | Eine ohne Nextcloud beendete Kopplung hob die Löschsperre auf, obwohl die Freigabe noch bestehen konnte (D-33). | Ohne Bestätigung bleibt `share_id` stehen; `DataService::linkMayRemain()` sperrt das Löschen, bis ein Gerät mit Nextcloud die Freigabe entfernt hat (`endCoupling` versucht es erneut und leert dann `share_id`; eine schon entfernte Freigabe gilt als entfernt). Keine Schemaänderung. | `tst_tasks::deleteNeedsEndedCoupling`, Oberflächenfälle `student-archive-delete` und `booklet-sheet` |
| R5 | ChatGPT | Die Hintergrund-Umwandlung alter Archive (und die beim Öffnen) schrieb ohne geprüfte Sicherung. §1 Punkt 4 und §3 S2 stimmten deshalb nicht. | `DocumentService::setRewriteGuard()`: geändert wird erst nach einer geprüften Sicherung (`before-archives`), einmal je Start gefragt; scheitert sie, bleiben die Einträge unverändert und werden nur zum Anzeigen umgewandelt. | `tst_archive::legacyUpkeepNeedsCheckedBackup` |
| R6 | DeepSeek | `Inventory::toText()` zeigte `imported_copy`, den Dateinamen einer gewählten Kopie (kann einen Namen enthalten). | Nur „(set)“ oder „-“, wie bei `imported_from`. | `tst_core::verifiedBackup` |
| R7 | alle drei (Frage 3) | Bei nicht paarigen Markern des internen Teils wurde still abgeschnitten. | `standardVersion(html, &ok)`: Start ohne Ende, Ende ohne Start oder verschachtelt → keine PDF, verständliche Meldung (`archive.pdf_marks`). `internalPart()` entfernt Marker aus dem Inhalt. Die befürchtete Kollision mit Nutzertext war nicht erreichbar (Fragen und Notizen werden escaped), die Absicherung kostet aber nichts. | `tst_notes::archiveStandardVersion` |
| R8 | DeepSeek | Die Commit-Nummern in §2 waren vor dem Rebase. | Berichtigt. | – |
| R9 | DeepSeek | Neue Tabellen in Phase 2 könnten im Bestandsvergleich fehlen. | Test: jede synchronisierte Tabelle steht in `Inventory::tables()`. | `tst_core::verifiedBackup` |

Kommentar in `archiveStudent()` präzisiert (SubQ): Ein vom Lehrer gelöschter Eintrag wird ohne Kopie ersetzt.

**Gegenproben:** Für R1–R7 und R9 wurde jede Reparatur einzeln zurückgenommen oder sabotiert; der jeweilige Test scheiterte. **Läufe:** lokal (Qt 6.4) alle 8 Tests ohne Oberfläche grün, die Oberflächenfälle `student-archive-delete`, `takeover-backup-fails`, `booklet-sheet`, `archive-pdf` und die Phase `reset` in beiden Größen grün. Die CI mit Qt 6.8.3 steht im PR.

**Antworten auf die Fragen in §6:**
1. Rücklesen beweist die Speicherung, nicht die Vollständigkeit; die liefern die Generator-Tests. Mit R3 wird „nicht lesbar“ nicht mehr mit „leer“ verwechselt. Mehr ist für Phase 1 nicht nötig (alle drei Reviews).
2. Nutzerentscheidung 16.12.2026, **Variante A:** Überspringen ist richtig; die Lehrkraft sieht vorerst nichts, es steht nur im Protokoll. Ein sichtbarer Hinweis bei dauerhaft scheiternder Sicherung kommt mit den Fehlermeldungen in Phase 8.
3. Keine PDF, sondern eine Meldung (R7).

**Später (nicht blockierend):**
- `fsync` der Sicherung vor der echten Umstellung in Phase 6 (SubQ).
- Prüfsumme im Bestandsbericht unterscheidet NULL und leeren Text nicht (SubQ); für den Vergleich derselben Quelle unkritisch.
- R4: Bestehende, früher mit Nextcloud beendete Kopplungen haben ihre `share_id` noch; beim Löschen wird die Freigabe einmal erneut entfernt (braucht Verbindung zur Nextcloud).
- P1: Ein dauerhaft verlorenes Schülergerät sperrt das Löschen nicht; nur eine fehlende Nextcloud-Verbindung tut das. Eine erzwungene Variante bleibt eine Produktentscheidung (D-33).
- Getrennte Ablage von interner und Standardfassung kommt mit Schema 9 (`student_archive.internal_content`, D-34).
- Lokal läuft Qt 6.4; Qt 6.8.3 prüft die CI auf allen Plattformen.

## 8. Nachprüfung der Reparaturen (16.12.2026)

Ein Reviewer (DeepSeek) hat nur den Reparatur-Commit `8f3511b` geprüft. Alle vier Befunde wurden im Code bestätigt und behoben:

| Nr. | Einstufung | Befund | Reparatur | Test (scheitert ohne die Reparatur) |
|---|---|---|---|---|
| N1 | Blocker | R4: Die Freigabe wurde immer auf der Nextcloud des aktuellen Kontos entfernt. Hatte die Kopplung eine andere, zählte „nicht gefunden“ als entfernt, und der Schüler wurde gelöscht, obwohl die Freigabe dort weiter funktionieren konnte. In §7 war das nur „später“. | `NextcloudShares::sameServer()`: Eine Kopplung einer anderen Nextcloud wird hier nur unbestätigt beendet; der Schüler bleibt, mit eigener Meldung (`student.delete_kept_other_cloud`, im Kopplungsfenster `booklet.error.other_nextcloud`). | `tst_tasks::sameNextcloud` |
| N2 | Blocker | R5: Eine erfolgreiche Sicherung galt für die ganze Laufzeit, auch nach dem Testmodus (dort ohne Sicherung) und nach einem Wiederherstellen oder Übernehmen anderer Daten. | Die Antwort gilt nur für die Daten, für die sie gegeben wurde (Datei, Geräte-ID, Testmodus); bei anderen Daten wird neu gesichert. | `tst_archive::rewriteAnswerHoldsOnlyForItsData` |
| N3 | später | R2: Der letzte Abbruchweg (neue Datei lässt sich nicht an ihren Platz bringen oder nicht öffnen) räumte `work/` und den Importordner nicht auf. | Bewusst so gelassen und kommentiert: Dort liegt dann noch die neue Datenbank, die alte ist schon durch die Sicherung ersetzt; Löschen könnte nur die Sicherung übrig lassen. Zurückgesetzt wird jetzt der Merker für die Beispieldaten. | – (Begründung im Code) |
| N4 | später | R4: Bei einer aktiven und einer älteren, unbestätigt beendeten Kopplung wurde pro Versuch nur eine beendet; das Löschen scheiterte beim ersten Mal. | `DataService::openLinks()` liefert alle offenen Freigaben; `endCoupling` entfernt alle in einem Durchgang und meldet Erfolg nur, wenn alle weg sind. | `tst_tasks::allOpenLinksAreEndedTogether` |

**Gegenproben:** N1, N2 und N4 einzeln sabotiert, der jeweilige Test scheiterte. **Läufe:** lokal (Qt 6.4) alle 8 Tests ohne Oberfläche grün; `student-archive-delete`, `takeover-backup-fails`, `booklet-sheet`, `archive-pdf` und `reset` in beiden Größen grün. Das Entfernen auf einem echten Server ist nicht automatisch getestet (keine Nextcloud in den Tests); geprüft sind der Serververgleich und die Auswahl der Freigaben.

## 9. Mini-Runde und Umschau (16.12.2026)

DeepSeek hat den Commit `1f66824` geprüft (letzte Runde nach Leitlinien §4.7, nur Blocker). Weil es um Löschschutz und Datenverlust ging, hat der Nutzer Variante B gewählt: gründlich reparieren und danach ein letzter Blick von außen. Neben den gemeldeten Stellen wurde die Umgebung gegen die vier Fälle aus §4.7 geprüft (andere Daten im selben Lauf, anderer Server oder anderes Konto, mehrere Einträge, Abbruch mittendrin).

| Nr. | Herkunft | Befund | Reparatur | Test (scheitert ohne die Reparatur) |
|---|---|---|---|---|
| M1 | DeepSeek, Blocker | Ein anderes Konto auf derselben Nextcloud antwortet beim Entfernen „nicht gefunden“; das zählte als entfernt. Dasselbe Muster wie N1: Qupil hat **geraten**, ob der Link weg ist. | Kein Raten mehr: Nach dem Entfernen (nur auf der eigenen Nextcloud) fragt Qupil den Link selbst, so wie Qupil Üben es tut (`NextcloudShares::publicLinkState`, `endLink`). Nur „401/403/404“ dort heißt weg. Deckt anderen Server, anderes Konto, alte Einträge und leere Serverangaben ab. Neue Meldung „Der Link funktioniert noch …“ (`student.delete_kept_link_works`, `booklet.error.link_works`). | `tst_tasks::endingConfirmedByTheLinkItself` (nachgemachte Nextcloud: entfernt, anderes Konto, andere Nextcloud, alte Nextcloud, nicht erreichbar) |
| M2 | DeepSeek, Blocker | Archiveinträge, die nach der Sicherung kamen (Abgleich, Übernahme), wurden mit der alten Zusage umgewandelt; das Ergebnis einer laufenden Umwandlung konnte in andere Daten geschrieben werden. | Geändert wird nur ein Eintrag, der **genau so** in einer geprüften Sicherung steht (Prüfsumme je Eintrag); sonst erst eine neue Sicherung. Gefragt wird beim Schreiben, nicht beim Start der Umwandlung. | `tst_archive::lateEntryNeedsItsOwnBackup`, `rewriteAnswerHoldsOnlyForItsData` |
| M3 | DeepSeek, Blocker | „Leer“ hieß „keine Schüler, Unterrichte, Veranstaltungen“. Daten nur mit Archiv, Bibliothek oder Einstellungen wurden ohne Sicherung ersetzt. | `Database::holdsData()`: irgendein Eintrag in irgendeiner Tabelle oder im Änderungsprotokoll. Gilt für Übernehmen und Wiederherstellen, Ersetzen durch die Nextcloud oder WLAN, **Zurücksetzen** und die **tägliche Sicherung** (die beiden letzten aus der Umschau). | `tst_core::holdsDataDecidesBackups`; Oberflächenfall `takeover-archive-only` (nur Archiv übrig, Wiederherstellen: Sicherung entsteht, Daten zurück) |
| M4 | Umschau (aus DeepSeeks „später“) | Beim Ersetzen wurde die alte Datenbank gelöscht, **bevor** die neue an ihrem Platz war und sich öffnen ließ; ein Fehler danach ließ nur die Sicherung übrig. Der nächste Versuch hätte die liegen gebliebene neue Datei gelöscht. | `TakeOver::swapInto()`: alte Daten samt WAL beiseite, neue einsetzen und öffnen; bei Fehler alles zurück, die alten Daten wieder offen. Was nicht zurück kann, kommt in die Sicherungen (`not-applied-…`, `kept-…`), nie in den Arbeitsordner. Für Übernehmen, Wiederherstellen und Ersetzen durch Nextcloud/WLAN. | `tst_core::swapIsAllOrNothing` |
| M5 | Umschau | Wird während des Beendens einer Kopplung (Netzwerk, Sekunden) eine Sicherung wiederhergestellt, hätte das Ergebnis in den neuen Daten einen Schüler löschen können. | Antworten gelten nur für die Daten, aus denen die Links gelesen wurden; sonst wird nichts markiert und nichts gelöscht („offline“, erneut versuchen). | Code-Prüfung (Zeitfenster im Test nicht herstellbar) |
| M6 | Umschau | Das Datenbank-Update beim Öffnen älterer Daten sicherte ungeprüft. | `migrate()` nutzt `verifiedBackupTo`; der Bestandsbericht ordnet ein älteres Änderungsprotokoll nach seiner Schreibreihenfolge. | vorhandene Migrations-Tests in `tst_core` (Schema 2 und 3 mit Sicherung) |

**Gegenproben:** M1–M4 einzeln sabotiert (Vertrauen auf „nicht gefunden“, alte „leer“-Prüfung, Löschen vor dem Einsetzen, Zusage ohne Prüfsumme); jeder zugehörige Test scheiterte, der Oberflächenfall `takeover-archive-only` mit der alten Prüfung bei „Sicherung vorher angelegt“.

**Läufe:** lokal (Qt 6.4) alle 8 Tests ohne Oberfläche grün; `student-archive-delete`, `takeover-backup-fails`, `takeover-archive-only`, `booklet-sheet`, `archive-pdf` und `reset` in beiden Größen grün.

**Bewusst nicht abgedeckt (später):**
- Das Entfernen auf einem echten Nextcloud-Server läuft nur gegen die nachgemachte Nextcloud im Test, nicht gegen eine echte.
- Doppelter Fehler beim Ersetzen (neue Daten öffnen nicht **und** die alten lassen sich nicht zurückschieben): Die alten Daten liegen dann in `backups/kept-…`, die App hat keine Daten offen und zeigt die Fehlermeldung. Nicht automatisch getestet.
- Ein Gerät mit älterer Qupil-Version kann einen gekoppelten Schüler weiter ohne diese Prüfung löschen; das kommt mit Phase 5 und der Gerätefreischaltung.
- WLAN-Kopplung: Ein Gerät nur mit Archivdaten gilt beim Koppeln als „ohne Daten“ und fragt nicht nach Zusammenführen; es wird zusammengeführt, nicht ersetzt, also ohne Datenverlust.

## 10. Letzte Runde (16.12.2026)

DeepSeek hat `87b191f` geprüft. In Löschschutz und Archiv-Umwandlung: kein Blocker. Ein Blocker beim Ersetzen der Daten, im Code bestätigt und behoben:

| Nr. | Herkunft | Befund | Reparatur | Test (scheitert ohne die Reparatur) |
|---|---|---|---|---|
| L1 | DeepSeek, Blocker | Daten, die da sind, aber nicht offen (beim Start nur geöffnet, wenn die Hauptdatei Inhalt hat; nach einem Absturz kann alles in der WAL stehen; oder nach einem gescheiterten Wiederöffnen), wurden beim Übernehmen ohne Sicherung ersetzt und die WAL gelöscht. Die Umschau fand dieselbe Lücke bei **Zurücksetzen** und **Ersetzen durch Nextcloud/WLAN**. | Eine Stelle für alle Wege (`AppController::keepFilesOfClosedData`): Ist die Datenbank nicht offen und liegen Haupt-, WAL- oder Journal-Datei mit Inhalt da, kommen sie unverändert nach `backups/unreadable-…`; klappt das nicht, wird nichts ersetzt oder gelöscht. Gilt für Übernehmen/Wiederherstellen, Ersetzen durch Nextcloud/WLAN, Zurücksetzen und „leer beginnen“. | Oberflächenfall `takeover-closed-data` (Datenbank zu, Hauptdatei leer, Daten nur in der WAL; Wiederherstellen: die WAL liegt Byte für Byte in den Sicherungen, die Daten sind wieder offen) |
| L2 | DeepSeek, später | Ließ sich beim Zurückrollen die neue Datenbank nicht an ihren Platz zurücklegen, wurde sie gelöscht. | `swapInto(…, asideAs)`: sie kommt nach `backups/not-applied-…`; gelöscht nur, wenn auch das nicht geht (ihre Quelle ist dann noch da). | `tst_core::swapIsAllOrNothing` (Platz inzwischen belegt) |
| L3 | DeepSeek, später | `holdsData()` sieht die Tabelle `meta` nicht. | Bewusst so: `meta` hat jede Datenbank ab dem ersten Öffnen (Geräte-ID, Schema). Nur `meta` heißt also „neu, unbenutzt“; Kopplungslisten und Importangaben stehen nur neben echten Einträgen. | – |

**Gegenproben:** L1 mit der alten Bedingung (nur bei Startfehler aufbewahren): `takeover-closed-data` scheitert bei „WAL in den Sicherungen“. L2 ohne Ausweichplatz: `swapIsAllOrNothing` scheitert.

**Läufe:** lokal (Qt 6.4) alle 8 Tests ohne Oberfläche grün; `student-archive-delete`, `takeover-backup-fails`, `takeover-archive-only`, `takeover-closed-data`, `booklet-sheet`, `archive-pdf` und `reset` in beiden Größen grün.

Nach Leitlinien §4.7 ist das die letzte Runde. Weil L1 Datenverlust betraf, entscheidet der Nutzer, ob noch ein Blick von außen nötig ist.
