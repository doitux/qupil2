# Qupil 2 – M1: Epoch- und Capability-Fundament

Stand: 11.12.2026. **M1 ist als geschütztes technisches Fundament in
`feature/entwicklung` integriert** (Fast-Forward auf `af4c90b`, anschließender
Dokumentationscommit). Der frühere Prüfbranch `feature/m1-epoch-foundation`
bleibt erhalten.

Status: **M1 integriert: geschütztes technisches Fundament. Nicht abgenommen:
der vollständige produktive Epoch-Wechsel.** `Schema::Version` bleibt 8, die
produktive V9-Migration bleibt gesperrt, `Qupil-Sync2` bleibt aus. Es gibt
keinen Produktpfad, der einen Epoch aktiviert oder echte Nutzerdaten in einen
neuen Strom schreibt. Die vier verbindlichen offenen Abnahmekriterien A–D in
Abschnitt 5 dürfen nicht als durch die M1-Integration erledigt gelten.

## 1. Was M1 bereitstellt

### Geräteidentität und signierte Dokumente

- `EpochIdentity` erzeugt ein langlebiges EdDSA-Schlüsselpaar (Monocypher,
  64/32 Byte) und bindet es an die lokale Datenbank-Geräte-ID.
- `EpochIdentity::save/load/loadOrCreate` speichert den Schlüssel lokal mit
  Eigentümerrechten. Eine beschädigte oder fremde Schlüsseldatei wird niemals
  still überschrieben.
- Signierte Dokumente sind kanonisches JSON:
  `{ "v": 1, "body": { "kind", "device", "publicKey", … }, "signature": … }`.
  Die Signatur deckt exakt die kanonischen Bytes des Bodys. Nextcloud, WLAN und
  Tests prüfen dieselben Bytes.

### Vorschlag, verbindliche Zusage und Aktivierung

- Ein `EpochProposal` nennt Ziel-Epoch, Vorgänger-Epoch, die vollständige
  erwartete Gerätemenge (ID + Public Key), Baseline (Daten-Hash,
  Versionsvektor-Hash, Schema) und erforderliche Capabilities.
- **Genau ein Vorschlag pro erwartetem Gerät und Epoch.** Ein zweiter,
  abweichender Vorschlag desselben Geräts wird abgelehnt und führt nicht zu
  einer stillen Ersetzung. Dadurch ist die Vorschlagsmenge nach Sichtbarkeit
  aller erwarteten Geräte stabil.
- Erst wenn alle erwarteten Vorschläge sichtbar sind, wählt jedes Gerät
  deterministisch den Vorschlag mit dem kleinsten Content-Hash.
- Ein `EpochClaim` bestätigt genau diesen Vorschlag mit derselben Baseline und
  mindestens den geforderten Capabilities.
- **Einmalige, persistente Zusage:** Der erste erfolgreiche Claim eines Geräts
  wird in `epoch_own_claims` (Snapshot und Datenbank-Metadaten) festgehalten.
  Ein späterer Claim für einen anderen Vorschlag derselben Epoch wird
  verweigert. Ein bereits aktives Zertifikat, das nicht zur lokalen Zusage
  passt, wird beim Laden als Konflikt behandelt.
- Ein Doppel-Claim desselben Geräts für zwei verschiedene Vorschläge wird,
  sobald sichtbar, als Konflikt erkannt. Zwei vollständig bestätigte
  Vorschläge bleiben ein Konflikt.
- Historische Dokumente einer bereits aktiven Epoch sowie Dokumente für eine
  spätere Übergangsrunde werden beim Import **ignoriert**, nicht als neuer
  Konflikt behandelt. Beschädigte Signaturen bleiben ein Fehler. Ein
  tatsächlich widersprüchliches aktives Zertifikat wird nicht ignoriert; die
  Produktanbindung muss beim Laden mehrerer Zertifikate für dieselbe Epoch
  deren Inhalt vergleichen und bei Abweichung `Conflict` setzen.
- Das Zertifikat enthält den signierten Gewinner-Vorschlag und alle signierten
  Claims. `verifyCertificate()` prüft Signatur, Gerätemenge, Baseline und
  Vollständigkeit erneut.

### Ohne Nextcloud-CAS

- Vorschläge und Claims liegen content-addressed unter
  `Qupil/epochs/<n>/activation/{proposals,claims}/<hash>.json`.
- Schreiben heißt: Pfad aus dem Body-Hash bilden, vorhandene Datei exakt
  vergleichen oder neu schreiben, anschließend zurücklesen und byteweise
  vergleichen. Eine vorhandene abweichende Datei ist ein harter Fehler.
- Es gibt keine überschreibbare Einzeldatei und keine Annahme über atomare
  WebDAV-Neuerstellung oder ETag-CAS.

### Getrennte Änderungsströme

- `EpochStreamLayout` bildet den alten Strom auf `Qupil/changes` und
  `Qupil/devices` ab, einen neuen Epoch auf `Qupil/epochs/<n>/changes` und
  `.../devices`. `key.json` bleibt gemeinsam im `Qupil`-Stamm.
- `FolderSync::setStreamPrefix()` kann denselben verschlüsselten Sync-Code für
  einen Epoch-Strom verwenden. Der Standard bleibt unverändert.
- `EpochStreamRouter` klassifiziert Änderungen: aktiver Strom wird angewendet,
  ältere Ströme werden quarantänisiert, zukünftige Ströme abgelehnt.
- `EpochQuarantine` speichert späte Altänderungen unverändert und atomar in
  einer lokalen Datei. Erkannte Sequenzkonflikte werden mit **beiden**
  Änderungsdatensätzen, Quellepoche, Zeitpunkt und Grund dauerhaft gespeichert
  (Format 2). Ein Neustart verliert den Konfliktstatus nicht. Der eigentliche
  Import/Konfliktoberfläche bleibt M3.

### Gemeinsame Sync-Steuerung

- `SyncCoordinator` serialisiert Nextcloud- und WLAN-Sync. Nur ein normaler
  Sync hält gleichzeitig eine Lease.
- Eine kritische Operation (`Migrating`, `EpochSwitch`) blockiert sofort neue
  Syncs, wartet auf laufende und läuft erst danach. Bei Zeitüberschreitung wird
  die Anfrage zurückgenommen. Eine zweite gleichzeitig wartende kritische
  Anforderung erhält `Busy`; es gibt höchstens eine aktive kritische Lease.
- Der Zustand wird additiv in `sync/coordinator_*` gespeichert. Die
  Zustandsänderung läuft in einer Datenbanktransaktion; ein Fehlschlag verhindert
  den Start. Eine kritische Operation startet nur mit offener Datenbank und
  erfolgreich persistiertem Schutzstatus.
- Jede Lease trägt eine Eigentümerkennung. `end()` und `endCritical()` geben nur
  die eigene, noch aktive Lease frei; eine falsche, verspätete oder fremde
  Freigabe wird abgelehnt.
- Nach einem Neustart wird ein abgebrochener normaler Sync auf `Idle` gesetzt;
  ein abgebrochener kritischer Vorgang wird `Conflict` und bleibt gesperrt, bis
  er ausdrücklich geklärt wird.
- `SyncController`, `WifiController` und `setPassword()` nehmen vor dem Start
  eine Lease. `LegacySyncGuard` blockiert den alten V8-Transport zusätzlich bei
  `migrating`, `epoch_switch` und `conflict`. Einzige Ausnahme: Die eigene,
  gültige kritische Migrations-Lease darf den Guard während `migrating`
  passieren; eine normale V8-Sync-Lease kann das nie.

### Fehlende oder beschädigte Cloud-Bestände

- `FolderSync::Status::StoreMissing` ersetzt den früheren `NoPassword`-Fall,
  wenn `key.json` eines bekannten Bestands fehlt. Der Schlüssel und die lokalen
  Daten bleiben; es wird kein neuer leerer Austauschbereich angelegt.
- Neue Bestände erhalten `store.json` und je eine Markierungsdatei
  `.qupil-store` in `changes/` und `devices/`. Fehlt nach der Einrichtung eine
  dieser Markierungen oder ein Ordner, liefert `run()` `Damaged` und baut
  nichts nach. Der Schlüssel und die lokalen Daten bleiben erhalten.
- Bestände aus der Zeit vor dieser Markierung werden beim ersten erfolgreichen
  Lauf einmalig nachgerüstet und danach gleich geschützt. Für diese Altbestände
  lässt sich eine bereits vorher erfolgte Teil-Löschung nicht rückwirkend
  beweisen; das wird nicht behauptet.
- `Status::Damaged` gilt außerdem für unlesbares/incompletes `key.json` oder
  einen nichtleeren Ordner ohne `key.json`. `unlock()` legt nur in einem
  vollständig leeren Ordner einen neuen Bestand an.
- `SyncController` behält bei beiden Zuständen den Schlüssel und zeigt den
  Text `sync.error.store_missing`.

### Capability- und Versionsinformationen in beiden Transporten

- Nextcloud-Gerätedateien enthalten additiv `caps` und `epoch`. Alte Clients
  ignorieren die Felder; neue Clients lesen fehlende Felder als leer/0.
- WLAN-`about` enthält additiv `caps` und `epoch`; `Peer` und `Stats` tragen sie
  weiter. Alte Gegenstellen funktionieren unverändert.
- Die Epoch-Dokumente selbst sind transportneutral. Der Nextcloud-Adapter
  (`EpochRepository`) ist implementiert; WLAN kann dieselben Dokumente über
  einen späteren Nachrichtenrahmen übertragen. Ein WLAN-Claim-Austausch ist
  **noch nicht** in das bestehende WLAN-Protokoll eingebaut.

## 2. Wichtige technische Entscheidungen der Korrekturrunde

1. **Ein Vorschlag pro Gerät und Epoch statt nachträglicher Ersetzung.** Die
   frühere Vorschlagssequenz konnte bei verzögerter Sichtbarkeit unterschiedliche
   Vorschlagsmengen und damit unterschiedliche Zusagen erzeugen. Die stabile
   Menge ist die einfachere und belastbarere Grundlage.
2. **Einmalige Zusage pro Gerät und Epoch.** Sie wird lokal persistiert und vor
   jedem neuen Claim geprüft. Damit kann ein ehrliches Gerät nicht nacheinander
   zwei verschiedene Vorschläge bestätigen.
3. **Historische Dokumente sind Historie, keine Konflikte.** Alte Vorschläge und
   Claims werden beim Import ignoriert; beschädigte Signaturen und
   widersprüchliche aktive Zertifikate bleiben Fehler.
4. **Persistenz vor kritischer Ausführung.** Der Koordinator schreibt seinen
   Schutzstatus transaktional und startet ohne erfolgreiche Persistenz keine
   kritische Operation.
5. **Lease-Eigentümerschaft statt globaler Freigabe.** Freigeben darf nur die
   Instanz, die die Lease erzeugt hat; verspätete Freigaben sind wirkungslos.
6. **Bestandslayout als explizite Markierung.** `store.json` plus Marker in
   beiden Unterordnern macht eine Teil-Löschung nach der Einrichtung erkennbar.
7. **Quarantäne-Konflikte bleiben sichtbar.** Beide Datensätze und der Grund
   werden gespeichert; M3 kann den Konflikt später ohne Serverzufall anzeigen.

## 3. Reproduktion der alten Befunde

Gegen den alten Stand `f2544b9` in einem separaten temporären Worktree
(temporäres Prüfprogramm, nicht im Repository) ergaben sich:

- **A:** Zwei getrennte Sichten mit unterschiedlichen Baselines konnten beide
  ein vollständiges Zertifikat erhalten und aktivieren (`true true`,
  unterschiedliche Daten-Hashes).
- **B/G:** Zwei gleichzeitig wartende `beginCritical()`-Aufrufe wurden nach dem
  Ende des normalen Syncs beide `Started` (`started count 2`).
- **C:** Nach dem Entfernen des `changes`-Ordners lieferte der alte `run()`
  wieder `Ok` und legte den Ordner neu an.
- **D:** Der alte Quarantäne-Datensatz meldete `hasConflict`, enthielt aber
  keine Konfliktdetails (`conflicts` fehlte im kodierten Zustand).
- **F:** Ein historischer Vorschlag nach der Aktivierung wurde abgelehnt
  (`accepted=false`) und hätte in der Produktanbindung als Fehler/Konflikt
  gewirkt.
- **E:** Kein Fehler, sondern eine fehlende direkte Save/Load-Testabdeckung.

## 4. Tests (tatsächlich ausgeführt)

Ziel `epoch` (`tests/tst_epoch.cpp`, 25 Qt-Einträge = 23 eigentliche Fälle plus
Init/Cleanup) und die bestehenden Core-Tests:

- Geräteidentität, Signatur, lokale Schlüsseldatei, fremde Geräte-ID,
  beschädigte Datei ohne stilles Überschreiben.
- Vollständige Gerätemenge, gleiche Baseline, erforderliche Capabilities.
- Unterschiedlich sichtbare Vorschläge/Claims; ehrliche getrennte Sichten;
  späte Sichtbarkeit; langes Offline-Gerät; normaler Abschluss.
- Genau ein Vorschlag pro Gerät; eine einmalige Zusage pro Gerät und Epoch;
  persistente Zusage über Datenbank-Reload; widersprüchliche Zusage wird
  Konflikt.
- Historische Dokumente nach der Aktivierung werden ignoriert; beschädigte
  Dokumente bleiben Fehler.
- Konkurrierende Vorschläge, abweichende Baseline, Doppel-Claim,
  vollständig bestätigte konkurrierende Vorschläge.
- Content-addressed Repository: idempotentes Schreiben, beschädigte Datei,
  fehlender Claim.
- Getrennte alte/neue Ströme, Quarantäne später Altänderungen, persistente
  Konfliktdetails mit beiden Datensätzen.
- Fehlendes/beschädigtes `key.json`; fehlender `changes`-Ordner mit erhaltener
  `key.json`; lokale Daten bleiben unverändert; Altbestand wird einmalig
  nachgerüstet.
- Gemischte alte/neue Geräte in Nextcloud-Gerätedateien und WLAN-`about`/Sync.
- Koordinator: Busy, Warten auf laufenden Sync, zwei gleichzeitige kritische
  Anforderungen (genau eine startet), falsche/fremde/verspätete Lease-Freigabe,
  Persistenzfehler verhindert Start, Crash-Recovery, kritischer Abbruch wird
  Konflikt.
- `LegacySyncGuard`: unverändertes V8 erlaubt, Epoch 0 mit Fundament erlaubt,
  aktiver Epoch/kritischer Koordinator/malformed blockiert; die eigene gültige
  Migrations-Lease passiert `migrating`, fremde/normale Leases nicht.

Ergebnis am 11.12.2026:

- `tst_epoch` 25/25 Qt-Einträge (23 Fälle), wiederholt 5× stabil
- `tst_core` 133/133
- gezielter CTest `languagemanager, core, epoch, cutover, webdav_cutover,
  v9_webdav, metronome, notes, tasks, archive, qml_smoke` 11/11
- `qupil` baut erfolgreich

Nicht ausgeführt: vollständige UI-Test-Suite (kein UI-Verhalten geändert),
Android/iOS-Builds und echte Geräte-/Nextcloud-Schreibtests. Die
Aktivierungsdateien wurden nur über den simulierten `RemoteFolder` geschrieben.

## 5. Verbindliche offene Abnahmekriterien A–D

Diese Punkte sind **nicht durch die M1-Integration abgenommen**. Sie sind
verbindliche Anforderungen für die folgenden Meilensteine und dürfen weder als
Hinweis noch als bereits erledigt behandelt werden.

### A – Zusage vor Veröffentlichung dauerhaft speichern

- **Stand:** `EpochActivation::claimDocument()` erzeugt ein signiertes,
  veröffentlichbares Dokument; das Speichern des lokalen Zustands erfolgt
  separat.
- **Anforderung:** Ein Claim darf die App beziehungsweise den lokalen
  geschützten Ablauf erst verlassen, nachdem die zugehörige einmalige Zusage
  nachweislich dauerhaft gespeichert wurde. Ein Absturz zwischen Erzeugung,
  Speicherung und Veröffentlichung darf niemals dazu führen, dass dasselbe
  Gerät später einen widersprüchlichen Claim für dieselbe Übergangsrunde
  erzeugt.
- **Zuordnung:** Technische Voraussetzung der späteren Aktivierungsanbindung in
  M3; eine Anpassung der Core-Schnittstelle kann in M2 erfolgen.
- **Abnahme:** Gezielte Crash-/Wiederanlauftests vor und nach Persistenz
  beziehungsweise Veröffentlichung.

### B – Automatischer Fortschritt bei veralteter Baseline

- **Stand:** Ein Gerät darf nur einen Vorschlag pro Epoch veröffentlichen. Das
  verhindert widersprüchliche Zusagen, könnte aber blockieren, wenn der
  Vorschlag auf einem später veralteten Datenstand erzeugt wurde.
- **Anforderung:** Ein normaler App-Updatevorgang muss trotz zeitversetzter
  Synchronisierung, Offline-Geräten und zunächst unterschiedlichen Datenständen
  sicher fortschreiten können. Ein zu früh erzeugter Vorschlag darf keine
  dauerhafte Sackgasse erzeugen, die nur durch Datenbankeingriffe,
  Passwortrotation, Sync-Reset oder koordinierte technische Bedienung mehrerer
  Geräte auflösbar ist.
- **Zuordnung:** M2 schafft mit kanonischer Baseline und Abgleich vor dem
  Epoch-Wechsel die technische Grundlage; M3 vervollständigt den automatischen
  Ablauf mit Gerätebeteiligung.
- **Abnahme:** Tests für sichere Blockaden bei echten Widersprüchen **und**
  erfolgreiche gewöhnliche Update-/Wiederholungsabläufe.

### C – Quarantänekonflikte auch bei fehlgeschlagenem Import sichern

- **Stand:** Die Quarantäne kann Konflikte einschließlich beider
  Änderungsfassungen darstellen und serialisieren.
- **Anforderung:** Die spätere Produktanbindung muss den erkannten Konflikt auch
  dann dauerhaft speichern, wenn `append()` einen Fehler zurückgibt. Die
  abgelehnte Änderung darf nicht darauf angewiesen sein, später noch auf
  Nextcloud verfügbar zu sein.
- **Zuordnung:** M3, gemeinsam mit dem tatsächlichen Quarantäne-Import und der
  Konfliktbehandlung.
- **Abnahme:** Nach Neustart sind Konfliktgrund, Quell-Epoch und beide
  betroffenen Änderungsfassungen noch vorhanden.

### D – Widersprüchliche aktive Zertifikate erkennen

- **Stand:** M1 prüft ein Zertifikat und die lokale Zusage; die Produktanbindung
  zum Vergleich mehrerer sichtbar werdender Zertifikate fehlt.
- **Anforderung:** Die spätere Produktanbindung muss mehrere sichtbar werdende
  Zertifikate derselben Epoch vergleichen. Unterschiedliche gültig signierte
  Zertifikate dürfen nicht stillschweigend als gleichwertig akzeptiert werden.
- **Zuordnung:** M3, vor jeder Aktivierung.
- **Abnahme:** Konflikttest mit unterschiedlichen Sichtständen und später
  auftauchenden Zertifikaten.

## 6. Bewusste Grenzen / offene Nachweise

- **Keine produktive Aktivierung.** M1 ist integriert, aber es gibt noch keinen
  App-Pfad, der `EpochIdentity::loadOrCreate`, `EpochRepository` oder
  `EpochActivation` aufruft. Die Funktion ist für echte Nutzerdaten nicht
  erreichbar. Der vollständige produktive Epoch-Wechsel ist nicht abgenommen.
- **Ehrliche Geräte vorausgesetzt.** Ein verändertes oder byzantinisches Gerät
  kann weiterhin zwei Claims signieren. Ohne globalen Konsens/Log kann M1 einen
  solchen Signierer nicht hindern; der lokale Evaluator erkennt sichtbare
  Doppel-Claims als Konflikt. Diese Annahme ist ausdrücklich unbewiesen und
  bleibt eine Grenze der Aktivierungsarchitektur.
- **Bootstrap der erwarteten Gerätemenge** ist noch nicht aus der bestehenden
  Geräteliste abgeleitet und nicht signiert. M1-Tests übergeben sie explizit.
  M2/M3 müssen Bootstrap und Geräteausschluss festlegen.
- **Daten-Hash der Baseline** wird von M1 nur verglichen. Die kanonische
  Berechnung aus dem lokalen V8-Bestand und die Migration gehören zu M2.
- **WLAN-Claim-Austausch** ist nicht in das bestehende WLAN-Protokoll
  eingebaut. Die gemeinsame Prüfregel ist transportneutral; der Rahmen folgt
  mit der Aktivierungs-UI in M3/M4.
- **Quarantäne-Import** ist nur die persistente Ablage. Konfliktoberfläche,
  Zusammenführung und Spätgeräte-Übernahme bleiben M3.
- **Mehrere aktive Zertifikate für dieselbe Epoch** müssen in der
  Produktanbindung verglichen werden; M3-Vertrag: gleiche Epoch mit
  unterschiedlichem Zertifikatsinhalt ist ein Konflikt, niemals stilles
  Ignorieren.
- **Reale Nextcloud-Schreibversuche** bleiben nach dem ETag-/CAS-Befund
  gesperrt. Die Content-Addressing-Logik ist synthetisch geprüft, nicht gegen
  einen echten Sabre-Server.
- **Unabhängige Codeprüfung** der Korrekturrunde steht aus. Kein Merge nach
  `main`.

## 7. Verweise

- [Verbindliche Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md)
- [Harter V8-Sync-Riegel](qupil2-v8-sync-riegel.md)
- [V9-Synchronisation: Bausteine](qupil2-v9-sync-bausteine.md)
- [V8-Migrationsarchiv](qupil2-v8-migrationsarchiv.md)
