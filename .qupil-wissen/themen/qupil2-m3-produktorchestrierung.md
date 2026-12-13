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
- **Unmittelbare Baseline-Härtung:** `refresh()`, `publishObservation()`,
  `publishProposal()`, `publishClaim()` und `activateAndPublish()` prüfen die
  übergebene Baseline gegen eine aktuelle `V9Baseline::capture()` aus der
  lokalen Datenbank. Eine offensichtlich veraltete oder nicht belegte Baseline
  wird abgelehnt; `refresh()` geht in `Conflict`.
- Tests: Offline-Gerät fehlt zunächst, später konvergiert die Baseline;
  Capability-Lücke; abweichende Baseline; kein Claim bei veralteter Baseline;
  Baseline-Änderung nach `refresh()` blockiert Observation/Proposal/Claim/
  Aktivierung.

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
- Auch mit der neuen Prüfung bleibt ein kleines Zeitfenster zwischen der
  Baseline-Aufnahme und dem tatsächlichen Schreiben, weil lokale
  `Store`-Schreibvorgänge nicht durch den `SyncCoordinator` gesperrt werden.
  Eine vollständige Bindung der Baseline an den tatsächlichen Schreibvorgang
  ist vor produktiver Aktivierung nachzuweisen.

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
- **Lokaler Anker:** Ist lokal eine Epoch aktiv, wird das persistierte lokale
  Zertifikat X vor jeder Remote-Prüfung als erster Auditwert gespeichert.
  Ein Remote-Speicher, der X verbirgt und nur Y zeigt, erzeugt deshalb einen
  persistenten Konflikt statt Y als ersten Nachweis zu akzeptieren.
- Gleiche Zertifikate sind idempotent. Unterschiedliche gültige Zertifikate
  derselben Epoch werden mit beiden Hashes persistent als Konflikt gespeichert.
- Der Orchestrator lädt aktive Zertifikate auch nach einem Neustart und beim
  späten Auftauchen; ein Konflikt bleibt sichtbar und blockiert die Aktivierung.
  Direkte `publishProposal()`-/`publishClaim()`-/`activateAndPublish()`-Aufrufe
  laden den gespeicherten Audit und den lokalen Anker erneut.
- Tests: gleiche/abweichende Zertifikate, umgekehrte Sichtbarkeitsreihenfolge,
  Persistenz über Reload, späteres konkurrierendes Zertifikat, lokal aktives X
  bei remote verborgenem X und nur sichtbarem Y.

### Weitere Sicherheitsnachbesserungen

- **Content-addressed Ablage:** `EpochRepository::loadFolder()` vergleicht den
  vollständigen relativen Pfad einschließlich Hash-Dateiname. Ein gültig
  signiertes Dokument unter einem falschen `.json`-Namen wird als inkonsistent
  abgelehnt (ROT/GRÜN).
- **Sequenzgrenzen:** `EpochBaselineObservation::fromBody()` akzeptiert nur
  endliche, ganzzahlige, nichtnegative und exakt darstellbare Werte bis
  `2^53 - 1`. `2^53`, `2^63`, Brüche, negative Werte, Strings und Bool werden
  abgelehnt; der lokale Sequenzzähler wird vor der Erhöhung geprüft.
- **Bootstrap fail-closed:** Ein beschädigter persistierter Bootstrap wird im
  Konstruktor erkannt und blockiert auch direkte Operationen ohne vorheriges
  `refresh()`. Ein regulär leerer Bootstrap bleibt eine gültige
  Erstinitialisierung. Nach Reparatur ist ein neuer Orchestrator/Refresh nötig.
- **Beobachtungskonflikte persistent:** Widersprüchliche signierte
  Beobachtungen derselben Geräte-ID/Epoch/Sequenz werden mit beiden
  Dokumenten und dem Grund unter `epoch/observation_conflicts` gespeichert.
  Ein entferntes Remote-Dokument oder Neustart beseitigt den Konflikt nicht;
  ein fehlgeschlagenes Speichern führt zu `Conflict`, nicht zu `Ready`.
- **Zertifikatskonflikte nicht zurücksetzen:** Ein persistierter
  Zertifikatskonflikt bleibt fail-closed. Die kontrollierte Auflösung ist eine
  offene UI-/Produktanforderung (siehe Abschnitt 5).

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
- Der Journalzustand bleibt bei einem vorübergehenden Archiv-/Dateifehler
  zunächst `prepared`/`v9_schema`; erst der tatsächliche Austausch setzt
  `rolling_back`. Ein `rolling_back` ohne Fingerabdruck wird bei
  `V9Incomplete` erneut über den semantischen Vergleich geführt.
- Tests: unverändertes Absturzfenster wird automatisch wiederhergestellt;
  verändertes V9 wird mit `RecoveryUnsafe` abgelehnt und bleibt erhalten;
  vorübergehend entferntes Archiv blockiert, nach Rückkehr des Archivs gelingt
  derselbe Recovery-Lauf ohne manuelle Eingriffe.
- Der Test war mit der alten, vergleichsfreien Wiederherstellung rot; der
  Wiederholungstest war mit dem alten `rolling_back`-Zustand rot.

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

- `tst_core`: 160/160
- `tst_epoch`: 36/36
- `tst_archive`: 9/9
- gezielter CTest: 11/11 in 12,69 s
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
- V9-Recovery E/F: siehe oben, einschließlich wiederholbarem Recovery nach
  vorübergehend fehlendem Archiv.
- Sicherheitsnachbesserung: lokaler Zertifikatsanker, vollständiger
  Content-Addressing-Pfad, Sequenzgrenzen und lokaler Zähler, beschädigter
  Bootstrap bei direkten Operationen, persistente Beobachtungskonflikte,
  Baseline-Neubewertung nach `refresh()`.

## 5. Verbleibende Grenzen

- Keine sichtbare M3-Oberfläche; das Konzept liegt zur Freigabe vor.
- Keine AppController-/QML-Anbindung des Orchestrators.
- Keine echte WLAN-Dokumentenaustausch-Anbindung. Der Orchestrator ist
  transportneutral; Nextcloud nutzt den vorhandenen `RemoteFolder` über
  `EpochRepository`. Ein WLAN-Adapter und die produktive Verdrahtung bleiben
  vor einer Aktivierung erforderlich.
- Keine echten Nextcloud-Schreibversuche, keine Geräte-/Plattformtests.
- B-Restfall nach veröffentlichtem Proposal (siehe oben) und das verbleibende
  Zeitfenster zwischen Baseline-Prüfung und lokalem Schreibvorgang.
- Kontrollierte Auflösung von Zertifikats- und Beobachtungskonflikten ist noch
  nicht implementiert. Erforderlich sind eine sichtbare Prüfung beider
  Nachweise durch eine berechtigte Lehrkraft, die Bestätigung der erwarteten
  Geräte und ein neuer, signierter Übergang mit vollständigen Nachweisen.
  Keine automatische Löschung, kein stiller Epoch-Reset.
- Keine produktive V9-Migration, keine Epoch-Aktivierung, keine
  `main`-Integration.
- Eine unabhängige Prüfung dieses korrigierten M3-Stands steht aus.

### Offene kontrollierte Konfliktauflösung

Ein späterer, ausdrücklich freizugebender UI-/Produktablauf muss mindestens
leisten:

- Eine berechtigte Lehrkraft sieht die betroffenen Geräte, Epoch, Zeitpunkt,
  Konfliktgrund und beide Nachweise; interne Schülerarchivinhalte werden dabei
  nicht in einen Schüler-Stream oder eine unberechtigte Ansicht übernommen.
- Die Auflösung ist eine ausdrückliche, nachvollziehbare Entscheidung; sie
  löscht weder Zertifikat noch Beobachtung still.
- Ein neuer sicherer Übergang setzt eine unveränderte oder erneut bestätigte
  erwartete Gerätemenge, frische signierte Beobachtungen und einen vollständigen
  neuen Proposal-/Claim-/Zertifikatsnachweis voraus.
- Der alte Konflikt bleibt als historischer Nachweis erhalten; ein bloßes
  Überschreiben des Konflikt-Metafelds ist kein gültiger Reset.
- Ohne diese Nachweise bleibt der Zustand `Conflict`/`CertificateConflict` und
  blockiert jede weitere Aktivierung.

## 6. Common-Base v2: offene Freigabeliste (12.12.2026)

Die Common-Base-Richtung bleibt die bevorzugte Lösung für spätere öffentliche
Updates. Sie ist **nicht zur Implementierung freigegeben**, solange die
folgenden Punkte nicht ausdrücklich entschieden sind. Keine automatische
Ableitung aus dieser Liste.

- **B1 – Gemeinsame Basis verfügbar machen:** Ein signierter Snapshot-Hash
  genügt nicht, wenn die Daten fehlen. Festlegen, wie Geräte B authentifiziert
  erhalten oder rekonstruieren (lokaler Snapshot, verschlüsselte Übertragung,
  gewöhnliche Offline-Rückkehr, bestehender Nextcloud-/WLAN-Vertrag). Kein
  zweiter Nextcloud-Ordner und kein zusätzliches Benutzerpasswort als normaler
  Weg.
- **B2 – `historyRoot` und Kompaktierung:** Erzeugung, Signatur, Speicherung
  und Prüfung des historischen Nachweises festlegen. Bereits kompaktierte
  Daten dürfen nicht als vollständig rekonstruierbar gelten; eine geprüfte
  Basis muss von einer nur behaupteten Wurzel unterscheidbar bleiben.
- **B3 – Re-Origining und Duplikatschutz:** Eine bereits auf mehreren Geräten
  vorhandene Änderung `(origin=A, seq=17)` darf nach dem Übergang nicht
  unbemerkt dreimal als unabhängige V9-Änderung entstehen. Historische
  Änderungsidentität, idempotente Zuordnung, ursprüngliche Zeit-/Kausalität,
  Field-Clock-Tie-Breaker und die Unterscheidung selbst erzeugter von
  empfangenen Änderungen definieren; ein bloßes Audit-Mapping genügt nicht.
- **B4 – v1/v2-Capability-Gate:** Erforderliche Capabilities, signierte und
  persistierte Bestätigung, Behandlung vorhandener v1-Proposals/Claims,
  fail-closed bei Mischbetrieb und Wiederanlauf nach verzögerten Updates
  festlegen. Keine automatische Umdeutung alter Signaturen.
- **B5 – Dreiseitiger Merge und Tombstones:** Konkurrierende Änderungen
  desselben Feldes, Änderung gegen Löschung, Löschung gegen Neuerstellung,
  Erhalt historischer Werte, eindeutige Auflösung und Wiederholung nach
  Neustart präzisieren. Zeitstempel allein beweisen keine Kausalität; ein
  konservativer Konflikt ist keine präzise nachgewiesene Gleichzeitigkeit.
- **B6 – Umfang und Pilotstrategie:** Kurzen, tatsächlich begrenzten globalen
  Lock für die geschützte Pilotphase mit vollständiger Common-Base-v2 vor einer
  öffentlichen Freigabe vergleichen. Gemessene Sperrdauern von Schätzungen
  trennen; ein unter Fehlerbedingungen unbegrenzter Lock ist nicht garantiert
  kurz.

**Empfohlene Reihenfolge:** B4 (Gate) → B1 (Basis verfügbar) → B2
(Historiennachweis) → B3 (Re-Origining) → B5 (Merge/Tombstones) → B6
(Pilot-/Release-Entscheidung). Für die drei Pilotnutzer sind mindestens B1,
B4 und ein gemessener, abbrechbarer B6-Lock erforderlich; B2/B3/B5 sind vor
der öffentlichen Freigabe zwingend, sobald Geräte nach B offline ändern oder
ältere Branches importiert werden. Ohne B3/B5 darf kein öffentlicher
Common-Base-Übergang erfolgen.

## 7. Produktentscheidung: Blockierender Aktualisierungsbildschirm beim App-Start (13.12.2026)

Diese Entscheidung ist eine verbindliche Produkt- und Integrationsvorgabe, aber
**kein Auftrag zur Implementierung** des Aktualisierungsbildschirms. Sie gilt
für die spätere Produktanbindung von Recovery und lokaler Migration.

- **Warten auf andere Geräte blockiert Qupil nicht.** Fehlt für einen
  geräteübergreifenden Epoch-Wechsel noch ein Gerät, bleibt die normale
  Unterrichtsarbeit möglich; die neue Funktion beziehungsweise der
  Epoch-Wechsel wartet sichtbar. Ein zwei Wochen alter Laptop darf nicht zwei
  Wochen lang einen blockierenden Aktualisierungsbildschirm zeigen.
- **Die tatsächliche lokale Datenbankmigration darf Qupil vorübergehend
  vollständig sperren.** Sobald der Übergang sicher freigegeben ist und die
  lokale Migration tatsächlich läuft, ist eine kurze lokale Nutzungssperre
  ausdrücklich erlaubt. Sie umfasst nur die lokalen Arbeiten: Exklusivität,
  Sicherung/Archivprüfung, Migration, Erhalt von Änderungen und Metadaten,
  Validierung und geschützten Abschluss. Ihre Dauer hängt nicht von einem
  längeren Offline-Zustand anderer Geräte ab.
- **Startreihenfolge:** 1. App-Start und Basisinitialisierung, 2. Prüfung des
  geschützten Recovery-/Migrationszustands, 3. lokale Exklusivität, 4. Recovery
  oder freigegebene Migration, 5. vollständige Validierung und Abschluss, 6.
  Öffnen des normalen GUI-`Store`, 7. Start der regulären Nextcloud-/WLAN-
  Synchronisierung, 8. Freigabe der Benutzeroberfläche. Vor Schritt 6 und 7
  darf keine normale Datenbank- oder Sync-Nutzung beginnen.
- **Verständliche Darstellung:** „Qupil wird aktualisiert. Deine Datenbank wird
  für die neue Version vorbereitet. Deine bisherigen Daten bleiben erhalten.“
  Dazu eine Ladeanzeige und die aktuelle Phase, zum Beispiel „Sicherung
  erstellen“, „Datenbank aktualisieren“, „Ergebnis überprüfen“. Ein echter
  Prozentbalken nur bei technisch berechenbarem Fortschritt; keine
  vorgetäuschten Prozentwerte.
- **Fehler bleiben geschützt.** Bei einem Fehler wird keine möglicherweise
  beschädigte Datenbank zur normalen Bearbeitung freigegeben. Die Oberfläche
  erklärt den sicheren Wiederanlauf; die technische Exklusivität bleibt
  unabhängig von der UI bestehen.
- **Zweite Instanz:** Die grafische Sperre genügt nicht. Die spätere
  Produktanbindung muss eine zweite gleichzeitig gestartete Qupil-Instanz
  technisch berücksichtigen; `recover()`/die lokale Migration laufen vor jedem
  normalen `Database::open()` und vor `SyncCoordinator::recover()`.
- **Absturz während der Migration:** Journal, Archiv, Backup und Restore-Kopie
  bleiben die Wiederanlaufquelle. Ein Neustart setzt den geschützten Ablauf fort
  oder bleibt fail-closed; er gibt keine ungeprüfte Datenbank frei.

## 8. Verweise

- UI-Konzept: `docs/m3-ui-concept.md`
- M1: `themen/qupil2-m1-epoch-fundament.md`
- M2: `themen/qupil2-m2-v9-migration.md`
- Architektur: `themen/qupil2-sync-epoch-architektur.md`
