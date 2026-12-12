# Qupil 2 – M3: Geschützte Produktorchestrierung und Spätgeräte

Stand: 12.12.2026, `feature/entwicklung` nach der geschützten M1-/M2-Integration.
Dieser Stand ist ein **geschütztes technisches Fundament**, keine produktive
Aktivierung. `Schema::Version` bleibt 8.

## 1. Ziel und harte Grenze

M3 bereitet die Produktorchestrierung für Geräte-Bootstrap, Feature-Gates,
Baseline-Abgleich, signierte Vorschläge/Claims/Zertifikate, Wiederanlauf,
Quarantäne und späte Altgeräte vor. Die sichtbare Oberfläche ist noch nicht
implementiert; das Konzept liegt zur Freigabe in `docs/m3-ui-concept.md`.

Nicht aktiviert:

- keine produktive V9-Migration,
- keine produktive Epoch-Aktivierung,
- kein `Qupil-Sync2`, Format 3 oder harter Cutover,
- keine AppController-/QML-Anbindung des Orchestrators,
- keine echten Nutzerdaten und keine echten Nextcloud-Schreibversuche.

## 2. Neue Bausteine

`src/core/EpochM3.h/.cpp` enthält:

- `EpochDeviceAnnouncement`: signierte Geräteankündigung mit Geräte-ID,
  Public Key, Schema, App-Version und Capabilities.
- `EpochBootstrap`: lokal persistierter Bootstrap. Ankündigungen sind zunächst
  „pending“ und werden nur durch ausdrückliche Bestätigung zu erwarteten
  Geräten. Fremde Schlüssel für dieselbe Geräte-ID werden abgelehnt.
- `EpochBaselineObservation`: signierte Beobachtung von Baseline, Sequenz und
  Capabilities. Höhere Sequenzen ersetzen ältere; gleiche Sequenz mit anderem
  Inhalt ist ein Konflikt.
- `EpochProgress`: transportneutraler Baseline-/Capability-Gate mit den
  Zuständen Warten auf Geräte, Warten auf Baseline, Warten auf Fähigkeiten,
  Bereit und Konflikt.
- `EpochCertificateAudit`: vergleicht aktive Epoch-Zertifikate. Gleiche Bytes
  sind idempotent, unterschiedliche gültige Zertifikate derselben Epoch werden
  persistent als Konflikt gespeichert.
- `EpochProductOrchestrator`: hart deaktivierte Fassade
  (`Mode::Disabled` als Standard, nur `Mode::ProtectedTest` für kontrollierte
  Tests). Sie verbindet Bootstrap, Fortschritts-Gate, `EpochActivation`,
  Zertifikats-Audit, `EpochRepository` (bestehender `RemoteFolder`) und die
  Quarantäne. Alle schreibenden Orchestrator-Schritte und der Refresh laufen
  unter einer kritischen `SyncCoordinator`-Lease (`EpochSwitch`), damit
  Nextcloud-/WLAN-Sync und Epoch-Schreiben nicht parallel laufen. Es gibt
  keinen Produktpfad, der die Fassade konstruiert.

`EpochActivation` ergänzt:

- `claimDocumentPersisted()`: erzeugt und speichert die einmalige Zusage,
  bevor der Claim zurückgegeben wird. Bei Speicherfehler wird kein Claim
  zurückgegeben.
- `activatePersisted()`: aktiviert und speichert das Zertifikat vor der
  Rückgabe.

`EpochStream` ergänzt:

- `EpochQuarantine::appendAndSave()`: speichert die Quarantäne einschließlich
  erkannter Konflikte, auch wenn `append()` wegen des Konflikts `false`
  zurückgibt. Der Konflikt bleibt lokal, unabhängig von einem später
  gelöschten Server-Eintrag.

`EpochRepository` ergänzt additive Dokumentpfade:

- `epochs/<n>/observations/<hash>.json`
- `epochs/<n>/activation/certificates/<hash>.json`

Proposals und Claims bleiben auf den bestehenden M1-Pfaden.

## 3. Abnahmekriterien A–F

### A – Lokale Zusage vor Claim-Veröffentlichung

**Status: implementiert und synthetisch geprüft.**

- `claimDocumentPersisted()` arbeitet auf einer Kopie, speichert zuerst und
  gibt den Claim erst danach zurück.
- `EpochProductOrchestrator::publishClaim()` persistiert zuerst, dann wird
  veröffentlicht. Ein Schreibfehler verhindert die Veröffentlichung; ein
  Veröffentlichungsfehler hinterlässt eine persistierte Zusage.
- Tests: Speicherfehler liefert keinen Claim; normaler Claim überlebt Reload;
  Publish-Fehler wird mit byte-identischem Claim erneut versucht; ein neu
  gestarteter Orchestrator veröffentlicht dieselbe Zusage.
- Das Zertifikat wird ebenfalls vor der Veröffentlichung gespeichert.

### B – Fortschritt bei veralteter Baseline und Offline-Geräten

**Status: Baseline-/Capability-Gate implementiert; ein Restfall bleibt offen.**

Implementiert:

- Geräte veröffentlichen signierte Baseline-Beobachtungen mit Sequenz.
- Ein Proposal wird nur vorbereitet, wenn alle erwarteten Geräte eine
  Beobachtung mit derselben Baseline und den erforderlichen Capabilities
  sichtbar haben.
- Fehlende Geräte, abweichende Baselines und fehlende Capabilities sind
  getrennte, sichtbare Wartezustände.
- Bei abweichender lokaler Baseline wird kein Claim erzeugt.
- Späte Geräte können durch eine höhere Beobachtungssequenz fortschreiten;
  gleiche Sequenz mit anderem Inhalt ist ein Konflikt.
- Tests: Offline-Gerät fehlt zunächst, später konvergiert die Baseline;
  Capability-Lücke; abweichende Baseline; kein Claim bei veralteter Baseline.

Offen und vor produktiver Aktivierung zu entscheiden:

- Nach einem bereits veröffentlichten Proposal kann eine spätere
  Baseline-Änderung den Übergang blockieren. M3 erkennt und zeigt das sicher,
  ersetzt den Proposal aber nicht automatisch. Eine automatische
  Proposal-Erneuerung würde die M1-Regel „genau ein Proposal je Gerät und
  Epoch“ berühren und ist deshalb **nicht** still eingebaut.
- Eine produktive Lösung braucht entweder einen expliziten, signierten
  Proposal-Rückzug vor der ersten Zusage oder eine verpflichtende
  Schreibsperre ab dem Baseline-Lock. Beides ist eine eigene
  Architekturentscheidung.

### C – Quarantänekonflikte dauerhaft sichern

**Status: implementiert und synthetisch geprüft.**

- `appendAndSave()` speichert die Quarantäne auch bei einem erkannten
  Konflikt.
- Der Konflikt enthält Quellepoch, Empfangszeit, beide Änderungsfassungen und
  den Grund.
- Ein Reload rekonstruiert den Konflikt. Der Nachweis liegt lokal und ist
  nicht von einem später gelöschten Legacy-Eintrag abhängig.
- Der Orchestrator verwendet `appendAndSave()` für den späten Import.

### D – Widersprüchliche aktive Zertifikate

**Status: implementiert und synthetisch geprüft.**

- Zertifikate werden als signierte Envelopes unter dem aktiven Epoch-Pfad
  veröffentlicht.
- `EpochCertificateAudit` verifiziert jedes Zertifikat gegen die erwartete
  Gerätemenge und vergleicht die inneren Zertifikatsbytes.
- Gleiche Zertifikate sind idempotent. Unterschiedliche gültige Zertifikate
  derselben Epoch werden mit beiden Hashes persistent als Konflikt gespeichert.
- Der Orchestrator lädt aktive Zertifikate auch nach einem Neustart und beim
  späten Auftauchen; ein Konflikt bleibt sichtbar und blockiert die Aktivierung.
- Tests: gleiche/abweichende Zertifikate, umgekehrte Sichtbarkeitsreihenfolge,
  Persistenz über Reload, späteres konkurrierendes Zertifikat.

### E – `V9Incomplete` ohne `schemaFingerprint`

**Status: implementiert und mit Rot/Grün geprüft.**

- Im Absturzfenster nach dem Öffnen des V9-Schemas, aber vor dem ersten
  Fingerabdruck, wird der V9-Bestand semantisch mit dem authentifizierten
  V8-Archiv verglichen.
- Verglichen werden die V8-Projektion aller Nutzdaten einschließlich
  Tombstones, Änderungsprotokoll, Versionvektor, Origins und Field-Clocks.
- V9-only-Spalten müssen noch auf ihren Defaultwerten stehen; sonst gilt der
  Bestand als verändert.
- Nur bei nachgewiesener Gleichwertigkeit wird automatisch auf V8
  zurückgegangen. Sonst bleiben Live-DB, Journal, Archiv und Restore-Kopien
  erhalten und der Zustand wird blockiert.
- Tests: unverändertes Absturzfenster wird automatisch wiederhergestellt;
  verändertes V9 wird mit `RecoveryUnsafe` abgelehnt und bleibt erhalten.
- Der Test war mit der alten, vergleichsfreien Wiederherstellung rot.

### F – Fehler von `clearMarker()`

**Status: implementiert und mit Rot/Grün geprüft.**

- `clearMarker()` wird an den sicherheitsrelevanten Stellen ausgewertet:
  Migrationsabschluss, Recovery eines aktiven Bestands und Recovery eines
  unfertigen aktiven V9-Bestands.
- Ein fremder Marker oder ein fehlgeschlagenes Entfernen führt zu
  `RecoveryUnsafe`; ein erfolgreicher Migrationsabschluss wird nicht
  vorgetäuscht.
- Tests: normaler Wiederanlauf entfernt den Marker; ein simulierter
  Schreibfehler blockiert und ein späterer Lauf räumt auf; ein fremder Marker
  bleibt erhalten und blockiert.
- Der Test war mit der alten, ignorierenden Aufrufstelle rot.

## 4. Tests

Ausgeführt am 12.12.2026 auf `feature/entwicklung` (M3-Arbeitsstand):

- `tst_core`: 159/159
- `tst_epoch`: 31/31
- `tst_archive`: 9/9
- gezielter CTest: 11/11 in 12,37 s
- `qupil` baut erfolgreich

Neue M3-Tests:

- Bootstrap: unbestätigte Ankündigung bleibt pending, Bestätigung macht sie
  erwartet, fremder Schlüssel und beschädigte Signatur werden abgelehnt,
  Persistenz über Reload.
- Baseline-Gate: fehlende Geräte, fehlende Capabilities, abweichende Baseline,
  gleiche Sequenz mit Widerspruch.
- Orchestrator: standardmäßig deaktiviert; keine Proposal vor Baseline-Gate;
  gemeinsames Proposal/Claim/Activate; persistierte Zusage bei Publish-Fehler;
  Retry nach Neustart; spätes konkurrierendes Zertifikat wird Konflikt;
  der gemeinsame `SyncCoordinator` ist nach jeder Operation wieder `Idle`.
- Quarantäne: Konflikt überlebt `append()`-Fehler und Reload.
- V9-Recovery E/F: siehe oben.

## 5. Verbleibende Grenzen

- Keine sichtbare M3-Oberfläche; das Konzept liegt zur Freigabe vor.
- Keine AppController-/QML-Anbindung des Orchestrators.
- Keine echte WLAN-Dokumentenaustausch-Anbindung. Der Orchestrator ist
  transportneutral; Nextcloud nutzt den vorhandenen `RemoteFolder` über
  `EpochRepository`. Ein WLAN-Adapter und die produktive Verdrahtung bleiben
  vor einer Aktivierung erforderlich.
- Keine echten Nextcloud-Schreibversuche, keine Geräte-/Plattformtests.
- B-Restfall nach veröffentlichtem Proposal (siehe oben).
- Keine produktive V9-Migration, keine Epoch-Aktivierung, keine
  `main`-Integration.
- Eine unabhängige Prüfung dieses M3-Stands steht aus.

## 6. Verweise

- UI-Konzept: `docs/m3-ui-concept.md`
- M1: `themen/qupil2-m1-epoch-fundament.md`
- M2: `themen/qupil2-m2-v9-migration.md`
- Architektur: `themen/qupil2-sync-epoch-architektur.md`
