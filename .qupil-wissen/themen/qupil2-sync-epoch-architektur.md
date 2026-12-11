# Qupil 2 – Verbindliche Synchronisierungsarchitektur: additiv, Feature-Gates, Epochs

Stand: 11.12.2026, `feature/entwicklung` nach Fast-Forward auf `af4c90b`
(plus Dokumentationscommit dieser Integration).
Status: **Architekturentscheidung beschlossen; M1 als geschütztes technisches
Fundament integriert. M2 (additive V9-Felder, Migration, kanonische Baseline
und Archivpaar-Konsistenz) liegt als geschützter Prüfstand vor; der vollständige
produktive Epoch-Wechsel ist nicht abgenommen.**
Produktive V9-Aktivierung und Epoch-Aktivierung: **weiterhin gesperrt.**
Verbindliche offene Abnahmekriterien A–D:
[M1: Epoch- und Capability-Fundament](qupil2-m1-epoch-fundament.md), Abschnitt 5.

## 1. Entscheidung

Qupil erhält eine dauerhaft nutzerfreundliche Synchronisierungsarchitektur:

1. **Additive Erweiterungen sind der Standard.** Neue Felder und Entitäten werden so ergänzt, dass ältere Clients sie unbekannt lassen, im Änderungsprotokoll behalten und weiterreichen können. `Store::applyRemote()` und `Store::catchUp()` sind dafür die vorhandene Grundlage.
2. **Capability-/Feature-Gates** halten neue Funktionen zurück, bis die dafür erforderlichen aktiven Geräte kompatibel sind. Die UI erklärt in Alltagssprache, welches Gerät fehlt. Alte Funktionen bleiben nutzbar.
3. **Versionierte Synchronisierungs-Epochs** lösen inkompatible, nicht-additive Änderungen. Die neue App liest ältere Daten, schreibt nur den aktuellen Epoch und aktiviert einen neuen Epoch erst, wenn alle aktiven Geräte ihn vollständig und widerspruchsfrei bestätigt haben. Alte Clients werden nicht durch neuen Code am Schreiben gehindert; sie schreiben in den alten Strom, der nach dem Epoch-Wechsel nicht mehr unkontrolliert in den aktiven Bestand einfließt.
4. **Gemeinsame Synchronisierungssteuerung:** Nextcloud und WLAN werden von einem gemeinsamen Koordinator serialisiert. Während kritischer Migrationen oder Epoch-Wechsel werden neue Syncs abgelehnt und laufende abgewartet.
5. **Automatische lokale Migrationen:** Jedes Gerät migriert seine lokale Datenbank beim App-Update automatisch, transaktional und mit Sicherung. Der Nutzer führt keine Datenbankmigration und keine Sicherungsprozedur durch.
6. **Keine Abhängigkeit von Nextcloud-CAS.** Die Architektur darf keine atomare WebDAV-Neuerstellung oder ETag-Compare-and-Swap voraussetzen. Aktivierung und Konflikterkennung müssen ohne diese Garantie fail-closed funktionieren.
7. **Schutz lokaler Fachdaten:** Beschädigte, fehlende oder widersprüchliche Cloud-Bestände führen zu einem sicheren Stopp, nicht zu automatischem Löschen oder Ersetzen lokaler Daten.

## 2. Verbindliche Produktanforderung

Nach der ersten öffentlichen Veröffentlichung dürfen auch größere Updates **keine** verlangen:

- manuelle Datenbankmigration,
- Passwortrotation,
- erneute Nextcloud-Anmeldung,
- manuelle Sicherungsprozedur,
- koordinierte technische Bedienabläufe auf mehreren Geräten.

Normale App-Updates dürfen nacheinander auf den Geräten erfolgen. Neue Funktionen dürfen warten, bis weitere Geräte aktualisiert wurden. Nextcloud wird einmalig auf gewöhnliche Weise eingerichtet.

Vor der ersten öffentlichen Veröffentlichung dürfen die drei heutigen Pilotnutzer einmalig auf einen epochfähigen Build gebracht werden. Dabei sind **alle tatsächlich verwendeten Geräte** zu berücksichtigen, nicht nur drei Geräte. Diese einmalige Vorbereitung ist der Bootstrap; sie ist keine dauerhafte Ausnahme.

## 3. Epoch-Mechanismus

### 3.1 Zwei Ströme

- Der bisherige `Qupil/`-Bereich und Format 2 bleiben der Ausgangspunkt.
- Ein neuer Epoch-Strom liegt innerhalb desselben Nextcloud-Bereichs (eigener Unterordner oder eigenes Dateinamensschema). Es entsteht **kein neuer Nextcloud-Postkasten, keine neue Anmeldung und kein neues Konto**.
- Alte Clients kennen den neuen Strom nicht und schreiben weiter in den alten Strom.
- Neue Clients lesen den alten Strom für Import/Zusammenführung und schreiben ausschließlich in den aktuellen Epoch-Strom.
- Nach dem Epoch-Wechsel werden alte Schreibvorgänge **nicht mehr auf den aktiven Epoch angewendet**. Sie bleiben als Quarantäne/Altstrom erhalten und können beim Update eines Altgeräts kontrolliert importiert werden.

### 3.2 Aktivierung ohne CAS

Eine Epoch gilt nur als aktiv, wenn alle aktiven Geräte sie bestätigt haben. Die Bestätigung erfolgt über:

- **geräteeigene, signierte Aktivierungsdateien** (Geräteschlüssel, Geräte-ID, Ziel-Epoch, `caps`, Baseline-Hash, Versionsvektor, Zeitpunkt),
- **append-only und content-addressed** Dateien, keine überschreibbare Einzeldatei,
- eine **erwartete aktive Gerätemenge**; fehlende Geräte blockieren die Aktivierung,
- **dieselbe Baseline** (Daten-Hash und Versionsvektor) auf allen bestätigenden Geräten,
- **genau einen Vorschlag je Gerät und Epoch** sowie **eine einmalige,
  persistierte Zusage je Gerät und Übergang**; ein Gerät wechselt seinen
  bestätigten Vorschlag nicht nachträglich,
- fail-closed bei unvollständiger Liste, ungültiger Signatur, widersprüchlichen Epochs oder abweichender Baseline,
- dieselbe Regel für Nextcloud und WLAN; bei Abweichung wird nicht aktiviert.

Eigene Dateipfade allein sind **keine** Unveränderlichkeits- oder Einigkeitsgarantie. Ohne per-Gerät-Signatur und vollständige erwartete Gerätemenge ist die Aktivierung nicht belastbar. Content-addressed Dateien sind nicht automatisch serverseitig unveränderlich.

### 3.3 Bootstrap der Pilotnutzer

Vor der ersten öffentlichen Version werden alle Geräte der drei Pilotnutzer auf den epochfähigen Build gebracht. Die erste öffentliche Version enthält den Mechanismus bereits. Danach gibt es keine öffentliche V8-Basis. Ein verlorenes Pilotgerät wird ausgeschlossen und archiviert; es blockiert die öffentliche Version nicht dauerhaft.

### 3.4 Späte Altänderungen

- Ein unveränderter V8-Client kann nicht durch neuen Code auf anderen Geräten am Schreiben gehindert werden. Das wird nicht behauptet.
- Seine Änderungen bleiben im alten Strom und auf dem Gerät erhalten. Der aktive Epoch wird dadurch nicht beschädigt, weil neue Clients alte Schreibvorgänge nach dem Wechsel nicht mehr anwenden.
- Nach dem Update eines Altgeräts migriert die neue App dessen lokalen alten Änderungsstand und importiert ihn kontrolliert. Konflikte bleiben sichtbar; es gibt kein stilles Überschreiben.
- Ein dauerhaft nicht aktualisiertes Gerät bleibt in der alten Welt. Seine Änderungen sind nicht im neuen Epoch, aber nicht verloren.

## 4. Synchronisierungssteuerung

Ein gemeinsamer Koordinator ersetzt die bisher unabhängigen Zeitgeber und Worker:

- Zustände mindestens: `Idle`, `SyncingNextcloud`, `SyncingWifi`, `Migrating`, `EpochSwitch`, `Conflict`.
- Alle Einstiegspunkte (`SyncController`, `WifiController`, `FolderSync`, `WifiSync`) prüfen denselben Zustand.
- Während `Migrating`/`EpochSwitch` werden neue Syncs abgelehnt und laufende abgewartet; lokale kritische Schreibvorgänge sind blockiert.
- Eine kritische Operation startet nur, wenn ihr Schutzstatus transaktional
  persistiert wurde; Lease-Freigaben sind an die erzeugende Instanz gebunden,
  und höchstens eine kritische Lease ist gleichzeitig aktiv.
- Der Zustand ist crash-sicher; nach einem Neustart wird fortgesetzt oder fail-closed gestoppt.
- `LegacySyncGuard` bleibt als lokale Prüfung erhalten und wird von „nur unverändertes V8“ auf „erlaubter Epoch-/Migrationszustand“ erweitert. Er wird nicht umgangen.

## 5. V9 bis V12

| Stufe | Inhalt | Einordnung | Erforderliche Behandlung |
|---|---|---|---|
| **V9** | `student_archive.internal_content`, `format_version`, `archive_revision`, `archive_pair_id`, `archive_content_hash`, `archive_internal_hash`, `change_log.schema` | Additive Felder; 1a.1 auf geschützter V9-Testkopie implementiert, M2 ergänzt `addedFields()`/`catch_up`, Migration, Baseline und Archivpaar-Prüfung synthetisch | Produktive V9-Migration erst nach M1/M2-Nachweisen und Produktanbindung aktivieren; interne Archive erst nach Gate |
| **V10** | `teaching_area`, `teaching_card`, `card_unit`, `lesson_session`; `note.session_id`, `plan.session_id` | Neue Entitäten/Felder; additiv | Feature-Gate; Datenmigration erst beim Freischalten; alte Notiz-/Plan-UI bleibt bis dahin Quelle |
| **V11** | `main_task`, `task_recipient`, `task_point`, `point_state`, `publication`, `feedback_round`, `feedback` | Neue Entitäten; alte `task`-Tabelle bleibt unangetastet; kein Dual-Write | Feature-Gate; Migration der Altaufgaben erst beim Freischalten; alte Aufgaben-UI bleibt Fallback |
| **V12** | `note.visibility`, `private_blocks`, `deletion_job`, `coupling.end_state` | Privatheits-/Löschsemantik, nicht rein additiv | Strengeres Gate: alle aktiven Geräte auf neuem Epoch oder eigener verschlüsselter Bereich/Schlüssel; gesonderte Freigabe |

**Grundsatz:** Additive Änderungen können ohne harten Cutover ausrollen. Nicht-additive Änderungen werden über einen neuen Epoch automatisch gesteuert. Ein „seltener manueller Cutover“ ist keine akzeptable Zukunftslösung.

## 6. Bereits vorhanden – und was es wirklich belegt

- `Store::applyRemote()` hält unbekannte Felder/Entitäten im Änderungsprotokoll; `catchUp()` wendet sie nach dem Update an. Durch Schema 5–7 belegt.
- `Schema::addedEntities()`, `addedFields()`, `renamedFields()` und `currentFields()` sind die vorhandene Migrations-/Leseschicht.
- `V8MigrationArchive` ist als Core-Baustein implementiert und synthetisch geprüft; nutzbar für automatische Sicherung/Rollback, aber nicht alleinige Freigabe.
- Die V9-Testbausteine (`V9SyncWorker`, `V9HistoryGate`, `V9ReceiveService`, `V9BatchFileAdapter`, `V9BaselineInitializer`) sind geschützter Testpfad, nicht produktiv aktiviert.
- `LegacySyncGuard` ist umgesetzt und in M1 auf Epoch-/Koordinatorzustände
  erweitert; die produktive Aktivierung bleibt trotzdem gesperrt.
- 1a.1 trennt auf der V9-Testkopie Standard- und Internarchiv; `DocumentService::archiveStudent()` schreibt beide transaktional und prüft sie zurück. Alte Archive bleiben `format_version = 0`.
- Gerätedateien und WLAN-`about` nennen `app`/`schema`; das ist Anzeige/Warnung, keine harte Sperre.

## 7. Noch zu entwickeln

M1 ist als geschütztes Fundament integriert (Details und offene
Abnahmekriterien A–D in
[M1: Epoch- und Capability-Fundament](qupil2-m1-epoch-fundament.md)). Die
folgenden Punkte bleiben offen:

- Produktive App-Anbindung der Geräteidentität, Bootstrap der erwarteten
  Gerätemenge und WLAN-Austausch der signierten Aktivierungsdokumente.
- Produktive Anbindung des M2-Migrationspfads (`V9Migration`), der kanonischen
  Baseline und der Archivpaar-Prüfung; die Bausteine sind synthetisch geprüft,
  aber nicht an AppController/UI angeschlossen.
- `addedFields()`/`catch_up` für V9-Felder und geräteübergreifende
  Archivpaar-Revision/Hash.
- Automatische Spätgeräte-Übernahme mit Konfliktstatus und Import der
  Quarantäne später Altänderungen.
- Private-Daten-Gate bzw. eigener verschlüsselter Bereich.
- Reale Geräte- und Nextcloud-Nachweise, unabhängige Prüfung.

## 8. Sicherheitsstatus

- **Keine produktive V9-Aktivierung allein aufgrund dieser Architekturentscheidung.** `Schema::Version` bleibt 8, die produktive V9-Migration bleibt gesperrt, `Qupil-Sync2` bleibt deaktiviert.
- `LegacySyncGuard` ist auf Epoch-/Koordinatorzustände erweitert: unverändertes
  V8 und Epoch 0 mit Fundament bleiben erlaubt, aktive Epochs und kritische
  Zustände sind gesperrt. Die produktive Aktivierung bleibt trotzdem aus.
- Gerätesignaturen, Epoch-Aktivierung und transportübergreifender
  Sync-Koordinator sind als **M1-Grundlage** implementiert und synthetisch
  geprüft, aber nicht an den produktiven App-Pfad angeschlossen. Automatische
  Spätgeräte-Übernahme und die vollständige produktive V9-Migration bleiben
  **nicht implementiert**.
- Die Aktivierungs- und Konfliktsicherheit ohne Nextcloud-CAS ist synthetisch
  belegt (Content-Addressing, Read-back, vollständige Gerätemenge,
  Ein-Vorschlag-/Ein-Zusage-Regel, Fail-closed-Konflikte); ein realer
  Nextcloud-Schreibnachweis und die unabhängige Prüfung stehen aus.
- **Ausdrückliche Annahme:** Die erwarteten Geräte sind ehrlich und signieren
  höchstens eine Zusage pro Epoch. Ein verändertes Gerät kann zwei Claims
  signieren; ohne globalen Konsens kann M1 das nicht verhindern. Sichtbare
  Doppel-Claims werden als Konflikt erkannt. Mehrere aktive Zertifikate
  derselben Epoch müssen beim Laden verglichen werden; unterschiedlicher Inhalt
  ist Konflikt, kein stilles Ignorieren.
- Der Nextcloud-Bestand trägt seit M1 `store.json` und Unterordner-Marker. Ein
  nach der Einrichtung fehlender `changes`-/`devices`-Ordner wird als
  `Damaged` erkannt. Für Altbestände vor der Markierung wird eine frühere
  Teil-Löschung nicht rückwirkend behauptet.
- Die additive Übernahme der V9-Archivfelder benötigt Anpassungen an `addedFields()`/`catchUp()` und eine zusätzliche Konsistenzprüfung.
- Die bisherigen V9-Sicherheitsregeln bleiben bis zu einer ausdrücklich geprüften Anpassung wirksam.
- `V9OldDeviceBoundary`, `V9BaselineInitializer`, `V9SyncWorker`/Format 3/Cutover bleiben als geschützte Test-/Zukunftsbausteine erhalten. Sie sind **kein** produktiver Aktivierungsweg.
- Nach dem präzisierten Schutzmodell ist der Widerruf aller alten Nextcloud-App-Passwörter **kein allgemeiner Produktblocker** mehr; er bleibt eine optionale Strong-Mode-Maßnahme für den Pilotbetrieb oder besondere Sicherheitsanforderungen. Das ist eine ausdrückliche Sicherheitsentscheidung, keine stille Lockerung.

### 8.1 Verbindliche offene Abnahmekriterien

Die Integration von M1 erledigt ausdrücklich **nicht**:

- **A:** Claim erst nach dauerhafter lokaler Zusage veröffentlichen; Crash- und
  Wiederanlauftests (M3, ggf. Core-Anpassung in M2).
- **B:** Automatischer Fortschritt bei veralteter Baseline und zeitversetzter
  Synchronisierung ohne dauerhafte Sackgasse; sichere Blockade nur bei echten
  Widersprüchen (M2/M3).
- **C:** Quarantänekonflikt auch bei fehlgeschlagenem `append()` dauerhaft
  sichern; nach Neustart Grund, Quell-Epoch und beide Fassungen (M3).
- **D:** Mehrere aktive Zertifikate derselben Epoch vergleichen; unterschiedliche
  gültige Zertifikate sind Konflikt, kein stilles Akzeptieren (M3).

Details und Abnahmekriterien: [M1: Epoch- und Capability-Fundament](qupil2-m1-epoch-fundament.md).

## 9. Verbindliche nächste Meilensteine

1. **M1 – Epoch-/Capability-Fundament:** Geräteschlüssel, signierte
   Aktivierungsdateien, Capability-Felder in Nextcloud und WLAN,
   fail-closed-Aktivierungsregel, gemeinsamer Sync-Koordinator, angepasster
   `LegacySyncGuard`, Mixed-Version-Tests. **Als geschütztes Fundament in
   `feature/entwicklung` integriert (`af4c90b`); produktiver Epoch-Wechsel
   nicht abgenommen; A–D offen.**
2. **M2 – Additive V9-Integration und automatische Migration:** V9-Felder in `addedFields()`/`catch_up`, Migrationspfad mit Sicherung/Rollback, kanonische Baseline/Vorabgleich, Archivpaar-Revision/Hash, Tests mit altem Client + neuem Client. **Als geschützter Prüfstand implementiert; produktive Anbindung/Integration offen.**
3. **M3 – Feature-Gates und Spätgeräte:** UI-Zustände, Geräteübersicht, Wartezustände, Quarantäne/Import später Altänderungen, keine stillen Merges.
4. **M4 – V9/V10/V11-Aktivierung und Produktionsreife:** V9-Archivfelder, Karten/Stunden, Aufgabenblock hinter Gate; keine sichtbare Freigabe ohne die offenen Nachweise; Gerätetests und unabhängige Prüfung.

## 10. Verweise

- Fachlich maßgeblich für „Aufgaben, Stunde, Verlauf“: [Gesamtkonzept](qupil-aufgaben-stunde-verlauf-gesamtkonzept.md).
- Technischer Bestand: [Bestand Technik](qupil-aufgaben-stunde-verlauf-bestand-technik.md).
- 1a.1-Archivtrennung: [Getrennte Standard- und Internarchive](qupil2-schuelerarchive-standard-intern.md).
- V9-Testbausteine: [V9-Synchronisation](qupil2-v9-sync-bausteine.md).
- V8-Archiv: [V8-Migrationsarchiv](qupil2-v8-migrationsarchiv.md).
- Harter V8-Sync-Riegel (aktuell V8-only): [V8-Sync-Riegel](qupil2-v8-sync-riegel.md).
- Altgeräte-Grenze (harter Cutover, Test-/Zukunftspfad): [Altgeräte-Grenze](qupil2-altgeraete-grenze.md).
- Baseline-Initializer (Test-/Zukunftspfad): [V9-Baseline-Initializer](qupil2-v9-baseline-initializer.md).

**Leitsatz:** Additiv ist der Standard. Epochs sind der automatische Weg für inkompatible Änderungen. Alte Clients werden nicht bekämpft, sondern in ihrem alten Strom erhalten. Lokale Daten werden nie aufgrund eines unklaren Cloud-Bestands automatisch ersetzt oder gelöscht.
