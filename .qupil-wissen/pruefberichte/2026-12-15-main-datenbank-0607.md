# Prüfbericht: Datenbank- und Sync-Änderungen auf `main` vom 06./07.12.2026

**Datum:** 15.12.2026 · **Verfasser:** Claude (Opus 5.5) · **Anlass:** Roadmap Phase 0, Leitlinien §4.7 (noch nicht ausgelieferte Datenbank- und Sync-Änderungen)

## 1. Auftrag und Ergebnis

Geprüft wurde, ob die seit dem letzten ausgelieferten Build (TestFlight 63, Stand `6cdb034` vom 04.12.) auf `main` hinzugekommenen Änderungen an Datenbank, Store und Sync echte Daten gefährden können. **Ergebnis: auslieferbar.** Der produktive Pfad bleibt Schema 8 und Sync-Format 2. Die neuen Prüfungen schlagen im Zweifel fehl, statt Daten anzulegen oder zu ersetzen. Ein vorbestehender Befund (F1) wird in Phase 1 behoben. Er ist durch diese Änderungen nicht entstanden.

## 2. Geänderte Stellen

| Commit | Inhalt |
|---|---|
| `7519652` | Transaktionen: fehlgeschlagener Beginn oder Commit gilt als Fehler; Rollback; `applyRemote`/`catchUp` melden `-1`; Uhr und Benachrichtigungen erst nach erfolgreichem Commit |
| `c211111` | Sync-Format 3 als **isolierter** Codec (`encodeV3`/`decodeV3`), von `FolderSync` und WLAN nicht benutzt |
| `76eb014`, `ae08045` | geschützte V9-Testmigration (`openInternal`, nur über `DatabaseTestAccess` aus den Tests erreichbar), Lesen der Schemaversion über eine eigene Nur-lesen-Verbindung (WAL-sicher), Prüfung „Hauptdatei fehlt/leer, aber Nebendateien vorhanden“, strenge Prüfung der gespeicherten Schemaversion, Kompaktierung verweigert bei `change_log.schema` |

Dateien: `src/core/Database.{h,cpp}`, `Store.{h,cpp}`, `Schema.{h,cpp}`, `FolderSync.{h,cpp}`, `tests/tst_core.cpp`, `tests/tst_v8_wal_writer.cpp`.

## 3. Sicherheitsgrenzen (Checkliste)

- **S1 – Schülerdaten:** Keine Änderung löscht oder überschreibt Datensätze. Neu: Bei leerer oder fehlender Hauptdatei mit vorhandenen Nebendateien startet Qupil nicht mehr mit einer neuen leeren Datenbank, sondern meldet einen Fehler. Das ist sicherer als vorher. Siehe aber F1.
- **S2 – Migration:** Der produktive Aufruf `Database::open()` ruft `openInternal(path, Schema::Version = 8, allowProtectedMigration = false)` auf. Eine V9-Migration ist damit produktiv nicht erreichbar. Eine Datenbank mit V9-Spalten, aber gespeicherter Version < 9, wird abgelehnt („widerspricht ihrer Version“). Eine neuere Datenbank wird wie bisher nicht geöffnet. Die Sicherung `before-update-*.db` vor einer Migration bleibt unverändert.
- **S3 – Stundenabschlüsse:** nicht berührt (gibt es produktiv noch nicht).
- **S4 – Private Inhalte:** nicht berührt; keine Schüler-Dateien geändert.
- **S5 – Cloud-Daten:** `SyncFormat::Version` bleibt 2. Format 3 wird weder geschrieben noch gelesen. Alte Geräte werden nicht ausgesperrt. `applyRemote` meldet einen fehlgeschlagenen Commit jetzt als Fehler, statt einen Erfolg vorzutäuschen.
- **Außerdem:** keine Geheimnisse, keine neuen Bibliotheken.

## 4. Nachweise

- Tests auf `main` (`tests/tst_core.cpp`), unter anderem `failedTransactionBeginIsNotSuccess`, `failedBatchCommitRollsBack`, `applyRemoteFailedCommitReportsFailure`, `catchUpFailedCommitReportsFailure`, `v9MigrationWithoutApprovalLeavesFileUntouched`, `v9MigrationWithoutApprovalKeepsWalAndShm`, `v8CrashWithWalOpensAndKeepsChanges` (echter Absturz eines Schreibprozesses mit offener WAL), `v8OpenRejectsLiveV9DatabaseWithWal`, `emptyDatabaseFileWithSidecarsIsRejected`, `syncFormat3`.
- CI auf `main` (`739550a`, 07.12.): Linux und Windows grün mit allen Tests einschließlich der UI-Läufe, Mobile grün. macOS wurde abgebrochen (Runner), nicht wegen eines Fehlers. Auf `feature/aufgaben-additiv`, das diese Änderungen enthält, lief macOS am 15.12. mehrfach grün.
- Lokal (Qt 6.4, 15.12.) auf dem Stand von `feature/aufgaben-additiv`, der diese Änderungen enthält, und auf `chore/phase-0`: alle Tests ohne Oberfläche grün, einschließlich `core`.
- Neu ab Phase 0: Die Regelprüfung (`tools/dev/check-rules.py`) schlägt fehl, sobald `Schema::Version` ≠ 8 oder `SyncFormat::Version` ≠ 2 wird.
- **Nicht geprüft:** echte Geräte mit diesem Stand; Verhalten der Fehlerseite bei „Nebendateien ohne Hauptdatei“ am Gerät; Qt 6.8 lokal.

## 5. Befunde

| Nr. | Kategorie | Befund |
|---|---|---|
| F1 | **Später** (Phase 1, S1) | Ist die Datenbank unlesbar und wählt der Nutzer danach „Wiederherstellen“ oder „Übernehmen“, verschiebt `AppController` nur die Hauptdatei nach `backups/unreadable-*.db`. Anschließend löscht `removeDatabaseFiles(live)` die Nebendateien `-wal`/`-shm`. Gerade im neu erkannten Fall „Hauptdatei fehlt oder ist leer, WAL vorhanden“ können die Daten aber in der WAL liegen. **Vorbestehend**, nicht durch diese Commits entstanden. Behebung: die Nebendateien zusammen mit der Hauptdatei verschieben, mit Test. |
| F2 | Später | Der Fehlertext bei „Nebendateien ohne Hauptdatei“ ist technisch (englische SQLite-Meldung in der allgemeinen Fehlerseite). Er ist selten und harmlos, sollte aber in Phase 8 verständlich werden. |
| F3 | Bewusst akzeptiert | `v9Columns()` ist ein Sonderweg für die Archivfelder. Er wird in Phase 2 durch normale versionierte Felder ersetzt (Roadmap E5). Bis dahin ist er nur aus Tests erreichbar. |
| F4 | Bewusst akzeptiert | Format 3 bleibt ungenutzter Code. Er schadet nicht und wird bei Bedarf in Phase 6 bewertet oder entfernt. |

Keine Freigabeblocker.

## 6. Prüffragen an den Reviewer

1. Gibt es einen produktiven Aufrufweg zu `openInternal` mit `targetVersion = 9` außer über `DatabaseTestAccess`?
2. Kann die neue Nur-lesen-Verbindung in `schemaVersionForProtectedOpen` auf iOS oder Android einen WAL-Checkpoint auslösen oder die Hauptverbindung blockieren?
3. Ist F1 richtig als „Später“ eingeordnet, oder soll er vor der Auslieferung dieser Änderungen behoben werden?
4. Fehlt ein Fall, in dem die strengere Prüfung der Schemaversion eine echte, bisher lesbare Datenbank ablehnen würde (z. B. sehr frühe Qupil-2-Testbuilds ohne `schema_version`)?
