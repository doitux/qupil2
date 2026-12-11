# Qupil 2 – Altgeräte-Grenze beim V8→V9-Übergang

Stand: 10.12.2026, Branch `feature/entwicklung`. Der Schritt ist Teil des
geschützten Testpfads. `Schema::Version` bleibt 8, `Qupil-Sync2` bleibt
deaktiviert, es gibt keine produktive Migration oder Aktivierung. Alle Tests
verwenden ausschließlich synthetische Daten; es gibt keine echten
Nextcloud-Zugriffe und keine Passwortwiderrufe auf realen Konten.

**Aktuelle Einordnung (11.12.2026):** Dieser Text beschreibt den **harten
V8→V9-Cutover-Test-/Zukunftspfad**, nicht den produktiven Entwicklungsweg.
Verbindlich ist die additive, epochfähige Architektur:
[Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md).
`releaseAllowed = false` gilt weiterhin für diesen Cutover-Pfad. Unter dem
präzisierten Schutzmodell ist der Widerruf aller alten App-Passwörter **kein
allgemeiner Produktblocker** mehr, sondern eine optionale Strong-Mode-Maßnahme.
Die V9-Sicherheitsregeln bleiben bis zu einer ausdrücklich geprüften Anpassung
wirksam.

## Ausgangsbefund

- `Cutover`/`CutoverManifest*` prüfen eine Cutover-Generation, ihre Policy und
  die Zustände Prepared/Committed. Ein gültiges Manifest ist **keine**
  Altgeräte-Freigabe und **kein** Nachweis, dass alte Geräte keinen Zugriff
  mehr haben.
- Die bisherige V8-Synchronisierung verwendet den gemeinsamen
  Nextcloud-Bereich `Qupil/` mit einem gerätespezifischen App-Passwort aus
  Login Flow v2. Ein neuer V9-Bereich ist nur eine logische Trennung; ein
  altes Gerät kann seinen bisherigen Bereich weiter beschreiben, solange sein
  Token nicht widerrufen wurde.
- WebDAV liefert Qupil keinen technisch prüfbaren Nachweis, dass ein
  App-Passwort auf dem Nextcloud-Konto widerrufen wurde. Der Widerruf ist eine
  externe, serverseitige Aktion im Nextcloud-Konto. Qupil kann sie anstoßen
  oder dokumentieren, aber nicht als erledigt verifizieren.
- Deshalb wird kein Freigabemechanismus gebaut, der einen bloßen Operator-,
  Test- oder Synthetik-Nachweis als echten Widerruf ausgibt.

## Freigabevertrag `V9OldDeviceBoundary`

`src/core/V9OldDeviceBoundary.h/.cpp` ist eine reine, lesende Prüfung der
übergebenen Nachweise. Sie öffnet keine Datenbank, kein Netzwerk und keine
Datei.

Eingaben je Altgerät:

- technische Geräte-ID,
- `V8MigrationArchive::Result` des Geräts,
- Offline-Kennzeichen und eine **ausdrückliche** Entscheidung
  (`explicitlyAccountedFor`),
- Erklärung, dass das Archiv außerhalb des gefährdeten Geräts verfügbar ist.

Weitere Eingaben: aktive V9-Origins, getrennter Legacy-/V9-Wurzelpfad, eigener
V9-Schlüssel und die Art der Widerrufs-Evidenz (`Missing`, `OperatorClaim`,
`SyntheticTest`).

Lokale Blocker:

- keine dokumentierten Altgeräte, ungültige oder doppelte Geräte-ID,
- fehlendes Archiv, falsche Geräte-ID, kein V8-Archiv,
- Archiv nicht verifiziert oder nicht tatsächlich wiederhergestellt,
- Archiv nicht außerhalb des Geräts erklärt,
- Offline-Gerät ohne ausdrückliche Entscheidung (keine automatische Aufnahme),
- Altgerät noch in den aktiven V9-Origins,
- gleicher oder verschachtelter Legacy-/V9-Wurzelpfad,
- kein getrennter V9-Schlüssel.

Der Vertrag liefert `localEvidenceComplete` nur für vollständige lokale
Nachweise. `legacyAccessRevocationVerified` und `releaseAllowed` sind in diesem
Baustein **immer false**. Der externe Widerruf bleibt als
`LegacyAccessRevocationUnverified` blockierend; die Fehlermeldung nennt
zusätzlich, ob gar keine, eine Operator-Behauptung oder synthetische Evidenz
vorlag. Ein späterer Freigabeschritt benötigt eine unabhängig geprüfte,
tatsächlich externe Sicherheitsgarantie; sie ist hier nicht implementiert.

## Legacy-Riegel für `unlock()` und `startOver()`

`FolderSync::unlock()` und `FolderSync::startOver()` prüfen jetzt vor jedem
Remote-Zugriff den `LegacySyncGuard`. Auf einer V9- oder Übergangsdatenbank
liefern sie `FolderSync::Status::V9Protected`, schreiben kein `key.json` und
verschieben keinen Remote-Ordner.

`SyncController::setPassword()` öffnet dafür im Worker eine eigene
Datenbankverbindung und übergibt einen `Store`; zuvor wurde `nullptr`
übergeben, sodass der Riegel dort nicht greifen konnte. Normale
V8-Konfigurationen funktionieren unverändert.

## Tests

Neu in `tst_core`:

- `v9OldDeviceBoundaryRequiresLocalEvidence`: vollständige lokale Evidenz;
  fehlendes/nicht verifiziertes/nicht wiederhergestelltes/fremdes/nicht als V8
  belegtes/nicht außerhalb verfügbares Archiv; ungeklärtes Offline-Gerät;
  Altgerät in aktiven V9-Origins; gleicher Root; fehlender getrennter
  Schlüssel; doppelte/ungültige Geräte; ausdrücklich beantwortetes
  Offline-Gerät bleibt lokal vollständig, aber ohne Freigabe.
- `v9OldDeviceBoundaryNeverAcceptsClaimedRevocation`: fehlende
  Widerrufsevidenz, Operator-Behauptung und synthetische Evidenz ergeben
  niemals `releaseAllowed`; die synthetische Variante wird ausdrücklich als
  solche benannt.
- `legacySyncGuardBlocksV9AndTransitionStates`: zusätzlich kein
  `unlock`/`startOver` auf der initialisierten V9-Testkopie und auf den
  Übergangszuständen, ohne Remote-Dateien/-Ordner und ohne Änderung des
  Datenbank-Snapshots.

Ergebnisse am 10.12.2026:

- Rot-Checkpoint `6429d8a`: Freigabevertrag ohne Implementierung, `unlock`
  noch ohne Riegel.
- Grün-Checkpoint `02925d3`: `tst_core` 133/133 bestanden.
- Vollständiger CTest: 11/11 bestanden, 0 fehlgeschlagen (1193,09 s);
  `ui_test_phone` 590,65 s, `ui_test_wide` 593,52 s.
- Die vorhandenen V8-Tests `folderSync` (inklusive `unlock` und `startOver`)
  und `wifiPairAndSync` bleiben grün.

## Tatsächlich nachgewiesene Garantien

- Eine unveränderte V8-Datenbank kann weiterhin normal konfiguriert und
  synchronisiert werden.
- Eine V9-/Übergangsdatenbank erreicht über `FolderSync` weder Uploads noch
  `unlock`-/`startOver`-Remote-Änderungen; der lokale Snapshot bleibt gleich.
- Der Vertrag akzeptiert keinen bloßen Widerruf als sicher und gibt niemals
  eine Freigabe vor.
- Offline-Geräte werden ohne ausdrückliche Entscheidung nicht aufgenommen.

## Verbleibende Freigabeblocker des historischen Cutover-Pfads

**Einordnung (11.12.2026):** Diese Blocker gelten für den harten
V8→V9-Cutover. In der verbindlichen additiven Epoch-Architektur ist der
Widerruf aller alten App-Passwörter **kein allgemeiner Produktblocker** mehr;
alte Clients schreiben in den alten Strom, der nach dem Epoch-Wechsel nicht
unkontrolliert in den aktiven Bestand einfließt. Für private Inhalte bleibt
ein Feature-Gate oder ein eigener verschlüsselter Bereich erforderlich.
Siehe [Additive, epochfähige Synchronisierungsarchitektur](qupil2-sync-epoch-architektur.md).

- Im Cutover-Pfad ist der Widerruf der alten gerätespezifischen
  Nextcloud-App-Passwörter weiterhin eine externe, manuelle Nextcloud-Aktion
  und nicht durch Qupil verifizierbar.
- Ein altes Gerät kann bis zum tatsächlichen Widerruf weiterhin auf den alten
  `Qupil/`-Bereich zugreifen. Im Cutover-Pfad ist das die zentrale
  geräteübergreifende Lücke. In der Epoch-Architektur schreibt es nur in den
  alten Strom; dieser fließt nach dem Epoch-Wechsel nicht unkontrolliert in
  den aktiven Bestand ein. Für private Daten bleibt ein Gate oder ein eigener
  Bereich erforderlich.
- Getrennte V9-Ordner und -Schlüssel sind logische Trennung, keine
  serverseitige Credential-Grenze.
- Archivverfügbarkeit außerhalb des Geräts ist eine Aufrufer-Erklärung und wird
  vom Vertrag nicht physisch geprüft.
- Keine echten Nextcloud-Schreib-, Widerrufs-, Plattform- oder Gerätetests;
  keine produktive V9-Aktivierung.
