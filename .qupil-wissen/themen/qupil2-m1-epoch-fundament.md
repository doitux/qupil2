# Qupil 2 – M1: Epoch- und Capability-Fundament

Stand: 11.12.2026. Arbeitsbranch `feature/m1-epoch-foundation`, Basis
`feature/entwicklung` bei `3c159ea`.

Status: **M1-Grundlage implementiert und synthetisch geprüft; nicht produktiv
aktiviert.** `Schema::Version` bleibt 8, die produktive V9-Migration bleibt
gesperrt, `Qupil-Sync2` bleibt aus. Es gibt keinen Produktpfad, der einen Epoch
aktiviert oder echte Nutzerdaten in einen neuen Strom schreibt.

## 1. Was M1 jetzt bereitstellt

### Geräteidentität und signierte Dokumente

- `EpochIdentity` erzeugt ein langlebiges EdDSA-Schlüsselpaar (Monocypher,
  64/32 Byte) und bindet es an die lokale Datenbank-Geräte-ID.
- `EpochIdentity::save/load/loadOrCreate` speichert den Schlüssel lokal mit
  Eigentümerrechten. Eine beschädigte oder fremde Schlüsseldatei wird niemals
  still überschrieben.
- Signierte Dokumente sind kanonisches JSON:
  `{ "v": 1, "body": { "kind", "device", "publicKey", … }, "signature": … }`.
  Die Signatur deckt exakt die kanonischen Bytes des Bodys. Dadurch prüfen
  Nextcloud, WLAN und Tests dieselben Bytes.

### Vorschlag, Bestätigung und Aktivierung

- Ein `EpochProposal` nennt Ziel-Epoch, Vorgänger-Epoch, die vollständige
  erwartete Gerätemenge (ID + Public Key), Baseline (Daten-Hash,
  Versionsvektor-Hash, Schema), erforderliche Capabilities und eine
  Vorschlagssequenz.
- Jedes erwartete Gerät veröffentlicht zuerst einen eigenen Vorschlag. Erst
  wenn alle erwarteten Vorschläge sichtbar sind, wählt jedes Gerät
  deterministisch den Vorschlag mit dem kleinsten Content-Hash. Damit können
  unterschiedlich schnell sichtbare Vorschläge nicht zu unterschiedlichen
  Signaturen führen.
- Ein Gerät ersetzt einen veralteten eigenen Vorschlag durch eine höhere
  `proposalSeq`. Nur der höchste Vorschlag je Gerät zählt. Zwei verschiedene
  Vorschläge derselben Sequenz sind ein Konflikt.
- Ein `EpochClaim` bestätigt genau einen Vorschlag mit derselben Baseline und
  mindestens den geforderten Capabilities. Ein Claim mit abweichender Baseline,
  fehlender Capability oder fremdem Gerät wird abgelehnt.
- Aktiviert wird nur, wenn **jedes** erwartete Gerät denselben Vorschlag
  bestätigt. Mehr als ein vollständig bestätigter Vorschlag ist ein Konflikt.
  Fehlende Geräte, abweichende Baselines oder beschädigte Dokumente führen zu
  Warten bzw. `Conflict`, nie zu einer Teilaktivierung.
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
  einer lokalen Datei. Sie wendet nichts an und geht beim Schreiben nicht
  verloren. Der eigentliche Import/Konfliktweg bleibt M3.

### Gemeinsame Sync-Steuerung

- `SyncCoordinator` serialisiert Nextcloud- und WLAN-Sync. Nur ein normaler
  Sync hält gleichzeitig eine Lease.
- Eine kritische Operation (`Migrating`, `EpochSwitch`) blockiert sofort neue
  Syncs, wartet auf laufende und läuft erst danach. Bei Zeitüberschreitung wird
  die Anfrage zurückgenommen.
- Der Zustand wird additiv in `sync/coordinator_*` gespeichert. Nach einem
  Neustart wird ein abgebrochener normaler Sync auf `Idle` gesetzt; ein
  abgebrochener kritischer Vorgang wird `Conflict` und bleibt gesperrt, bis er
  ausdrücklich geklärt wird.
- `SyncController`, `WifiController` und `setPassword()` nehmen vor dem Start
  eine Lease. `LegacySyncGuard` blockiert den alten V8-Transport zusätzlich bei
  `migrating`, `epoch_switch` und `conflict`.

### Fehlende oder beschädigte Cloud-Bestände

- `FolderSync::Status::StoreMissing` ersetzt den früheren `NoPassword`-Fall,
  wenn `key.json` eines bekannten Bestands fehlt. Der Schlüssel und die lokalen
  Daten bleiben; es wird kein neuer leerer Austauschbereich angelegt.
- `Status::Damaged` gilt für unlesbares/incomplete `key.json` oder einen
  nichtleeren Ordner ohne `key.json`. `unlock()` legt nur in einem vollständig
  leeren Ordner einen neuen Bestand an.
- `SyncController` behält bei beiden Zuständen den Schlüssel und zeigt den
  neuen Text `sync.error.store_missing`.

### Capability- und Versionsinformationen in beiden Transporten

- Nextcloud-Gerätedateien enthalten additiv `caps` und `epoch`. Alte Clients
  ignorieren die Felder; neue Clients lesen fehlende Felder als leer/0.
- WLAN-`about` enthält additiv `caps` und `epoch`; `Peer` und `Stats` tragen sie
  weiter. Alte Gegenstellen funktionieren unverändert.
- Die Epoch-Dokumente selbst sind transportneutral. Der Nextcloud-Adapter
  (`EpochRepository`) ist implementiert; WLAN kann dieselben Dokumente über
  einen späteren Nachrichtenrahmen übertragen. Ein WLAN-Claim-Austausch ist
  **noch nicht** in das bestehende WLAN-Protokoll eingebaut.

## 2. Wichtige technische Entscheidungen

1. **Zwei Runden statt sofortiger Signatur.** Erst alle Vorschläge sichtbar,
   dann deterministisch den kleinsten Hash wählen. Das verhindert, dass zwei
   Geräte wegen unterschiedlicher Sichtreihenfolge verschiedene Kandidaten
   signieren.
2. **Höchste Vorschlagssequenz je Gerät.** Ein Gerät kann nach einem
   erforderlichen Nachsync seinen veralteten Vorschlag überholen, ohne dass ein
   alter Kandidat den Epoch dauerhaft blockiert. Gleiche Sequenz mit anderem
   Inhalt bleibt ein Konflikt.
3. **Vollständige Gerätemenge statt Mehrheit.** Eine Aktivierung ohne ein
   erwartetes Gerät wäre eine Teilwahrheit. Fehlende Geräte warten; Ausschluss
   und Ersatz gehören zu M3.
4. **Signierte Metadaten, keine Schülerdaten.** Die Aktivierungsdateien
   enthalten Geräte-IDs, Public Keys, Hashes und Capabilities, aber keine
   Fachdaten. Sie liegen im selben Nextcloud-Bereich `Qupil/epochs/...`.
5. **Kein automatisches Weiterlaufen nach kritischem Absturz.** Ein
   unterbrochener Epoch-Wechsel wird `Conflict`. Ein blindes Wiederaufnehmen
   könnte einen halb migrierten Bestand als aktiv behandeln.
6. **Bestandslöschung ist kein neuer Bestand.** Ein fehlendes `key.json` wird
   als fehlender Bestand behandelt, nicht als Einladung, einen neuen leeren
   Ordner anzulegen.

## 3. Tests (tatsächlich ausgeführt)

Neues Ziel `epoch` (`tests/tst_epoch.cpp`, 16 Fälle) und die bestehenden
Core-Tests:

- Geräteidentität: Signatur, Manipulation, lokale Schlüsseldatei, fremde
  Geräte-ID, beschädigte Datei ohne stilles Überschreiben.
- Vollständige Gerätemenge, gleiche Baseline, erforderliche Capabilities.
- Unterschiedlich sichtbare Vorschläge/Claims; späte Sichtbarkeit; langes
  Offline-Gerät; normaler Abschluss ohne technische Benutzerschritte.
- Konkurrierende Vorschläge, abweichende Baseline, zwei vollständig bestätigte
  Vorschläge (Konflikt), Vorschlag für eine falsche Ziel-Epoch.
- Veralteter Vorschlag wird durch höhere Sequenz ersetzt.
- Content-addressed Repository: idempotentes Schreiben, beschädigte Datei,
  fehlender Claim.
- Getrennte alte/neue Ströme, Quarantäne später Altänderungen.
- Fehlendes/beschädigtes `key.json`; lokale Daten bleiben unverändert.
- Gemischte alte/neue Geräte in Nextcloud-Gerätedateien und WLAN-`about`/Sync.
- Koordinator: Busy, Warten auf laufenden Sync, Blockade neuer Syncs,
  Crash-Recovery, kritischer Abbruch wird Konflikt.
- `LegacySyncGuard`: unverändertes V8 erlaubt, Epoch 0 mit Fundament erlaubt,
  aktiver Epoch/kritischer Koordinator/malformed blockiert.

Ergebnis am 11.12.2026:

- `tst_epoch` 16/16
- `tst_core` 133/133
- gezielter CTest `languagemanager, core, epoch, cutover, webdav_cutover,
  v9_webdav, metronome, notes, tasks, archive, qml_smoke` 11/11 (12,08 s)
- `qupil` baut erfolgreich.

Nicht ausgeführt: vollständige UI-Test-Suite (kein UI-Verhalten geändert),
Android/iOS-Builds und echte Geräte-/Nextcloud-Schreibtests. Die
Aktivierungsdateien wurden nur über den simulierten `RemoteFolder` geschrieben.

## 4. Bewusste Grenzen / offene Nachweise

- **Keine produktive Aktivierung.** Es gibt noch keinen App-Pfad, der
  `EpochIdentity::loadOrCreate`, `EpochRepository` oder `EpochActivation`
  aufruft. Die Funktion ist damit technisch vorhanden, aber für echte
  Nutzerdaten nicht erreichbar. Das ist die M1-Schutzgrenze.
- **Bootstrap der erwarteten Gerätemenge** ist noch nicht aus der bestehenden
  Geräteliste abgeleitet und nicht signiert. M1-Tests übergeben sie explizit.
  M2/M3 müssen den Bootstrap und den Geräteausschluss festlegen.
- **Daten-Hash der Baseline** wird von M1 nur verglichen. Die kanonische
  Berechnung aus dem lokalen V8-Bestand und die Migration gehören zu M2.
- **WLAN-Claim-Austausch** ist nicht in das bestehende WLAN-Protokoll
  eingebaut. Die gemeinsame Prüfregel ist transportneutral; der Rahmen folgt
  mit der Aktivierungs-UI in M3/M4.
- **Quarantäne-Import** ist nur die Ablage. Konfliktoberfläche, Zusammenführung
  und Spätgeräte-Übernahme bleiben M3.
- **Reale Nextcloud-Schreibversuche** bleiben nach dem ETag-/CAS-Befund
  gesperrt. Die Content-Addressing-Logik ist synthetisch geprüft, nicht gegen
  einen echten Sabre-Server.
- **Unabhängige Codeprüfung** steht aus. Kein Merge nach `main`.

## 5. Verweise

- [Verbindliche Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md)
- [Harter V8-Sync-Riegel](qupil2-v8-sync-riegel.md)
- [V9-Synchronisation: Bausteine](qupil2-v9-sync-bausteine.md)
- [V8-Migrationsarchiv](qupil2-v8-migrationsarchiv.md)
