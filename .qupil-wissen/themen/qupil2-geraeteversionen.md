> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Geräte nennen ihre Version beim Sync; Geräteliste aufräumen (Stand 19.11.2026, main e55d6c2)

## Anlass
- Bei einer Kollegin fehlten auf einigen Geräten Einträge. Ursache waren ältere Builds auf diesen Geräten; nichts hatte darauf hingewiesen.
- Entschieden am 19.11.: Build-Nummern taugen zum Vergleich nicht (iPad-Builds haben eigene Nummern). Entscheidend ist der Datenbankstand (`Schema::Version`, zurzeit 7). Er steigt nur, wenn neue Arten von Daten oder Felder dazukommen.

## Was vorher schon da war
- Änderungen von einem neueren Qupil (unbekannte Entität, unbekanntes Feld) bewahrt ein älteres Gerät im Änderungsprotokoll auf. Es reicht sie an andere Geräte weiter und holt sie nach dem Update nach (`Store::catchUp`, `Schema::addedEntities/addedFields`). Verloren geht nichts, aber es war nicht sichtbar.
- Nextcloud: Neueres Dateiformat (`SyncFormat::Version`) → Status Outdated („bitte aktualisieren“). WLAN: anderes Protokoll (`ProtocolVersion`) → Kopplung zeigt „ein Gerät braucht ein Update“. Beides greift nur bei groben Formatänderungen.

## Versionen (main 2f3f1c4)
- **Jedes Gerät nennt seinen Stand:**
  - In seiner Gerätedatei im Nextcloud-Ordner (`devices/<id>.bin`): `app` (z. B. „2.0.0 (0c34f48)“), `schema`, `format`.
  - Über WLAN beim Koppeln und bei jedem Sync im verschlüsselten Teil (`about`: app, schema). Ältere Geräte ignorieren das Feld.
  - Ein Gerät, das nichts sagt, ist ein älteres Qupil (schema −1). 0 heißt: noch nicht bekannt (seit dem Update noch kein Sync).
- **Zurückgehaltene Änderungen werden gezählt:** `Store::heldBack()`, Meta `held_back` = „<Schema>:<Anzahl>“.
  - `applyRemote` zählt neue Änderungen mit unbekannter Entität oder unbekanntem Feld; bekannte Felder derselben Änderung werden trotzdem übernommen. Doppelt Empfangenes zählt nicht doppelt.
  - Nach einem Update (Schema anders als beim Zählen) zählt `recountHeldBack()` neu: noch unbekannte Entitäten aus dem Protokoll, Felder ab dann. Steht in `App.info.heldBack`.
- **Anzeige:**
  - Synchronisation › Geräte: unter jedem Gerät sein Qupil. In Orange „Älteres Qupil: zeigt neue Einträge erst nach einem Update“ bzw. „Neueres Qupil: bitte Qupil auf diesem Gerät aktualisieren“. Gilt für Nextcloud- und WLAN-Geräte; dieses Gerät zeigt seine eigene Version.
  - Auf einem Gerät, das hinterherhängt: Banner oben auf der Sync-Seite. Die Sync-Karte (Einstellungen; unter Mehr nur bei Problemen, also dann auch) zeigt „Bitte Qupil aktualisieren“ mit „N Änderungen von einem neueren Qupil können hier noch nicht angezeigt werden“ bzw. „Auf <Gerät> läuft ein neueres Qupil“.
  - Einmal je neuer Anzahl ein Toast (QSettings `hints/heldBackShown`), nicht im Testmodus.
- **Grenzen:** Den Hinweis auf eigene fehlende Einträge zeigen nur Geräte ab dieser Version. Noch ältere Geräte erscheinen auf den neuen als „Älteres Qupil“. Gleicher Datenbankstand mit älterem Build wird nicht gemeldet (die Daten sind dann vollständig darstellbar).
- **Technik:** `FolderSync::setAppVersion`, `FolderSync::Device`, `Sync.devices` (jetzt Liste von Objekten, QSettings `sync/deviceList`; die alte Namensliste `sync/devices` wird übernommen); `WifiSync::Identity::app`, `Peer::app/schema`, `Stats::peerApp/peerSchema`; `Wifi.peers` mit app, schema; `App.schemaVersion`, `App.refreshInfo()`; `Labels.versionState/versionLine`.

## Geräteliste aufräumen (main e55d6c2)
- **Anlass:** Die Liste am Android-Handy zeigte sechs Nextcloud-Geräte, alle orange. Jede neue Datenbank ist für den Sync ein neues Gerät (Neuinstallation, wiederhergestelltes Backup, „Durch die Daten aus der Nextcloud ersetzen“, Zurücksetzen, Qupil-1.x-Übernahme: `Database::resetDeviceId`). Die alte Gerätedatei blieb für immer liegen und meldete nach dem Versions-Update dauerhaft „Älteres Qupil“.
- **Letzter Sync:** Unter jedem Nextcloud-Gerät steht „Zuletzt: …“ (aus `lastSync` der Gerätedatei).
- **Nicht mehr aktiv:** Geräte ohne Sync seit 30 Tagen (`Labels.deviceActive`) stehen eingeklappt unter „Nicht mehr aktiv (n)“, grau, ohne Versionswarnung, mit „Entfernen“ (`Sync.removeDevice(id)`). Entfernen löscht beim nächsten Sync nur die kleine Gerätedatei; die Änderungen bleiben. Ein Gerät, das noch benutzt wird, schreibt seine Datei beim nächsten Sync wieder. Die Sync-Karte beachtet für den Update-Hinweis nur aktive Geräte.
- **Selbst aufräumen:** `AppController::noteDeviceId()` merkt sich die eigene ID (QSettings `device/id`, nicht im Testmodus; bei Phase Ready und nach ersetzten Daten). Ändert sie sich, kommt die alte auf `device/remove` (höchstens 20). Der nächste Nextcloud-Sync löscht diese Dateien (`FolderSync::setDevicesToRemove`; nie die eigene ID; eine fehlende Datei gilt als erledigt) und streicht Erledigtes aus der Liste. Die Gruppe `device` übersteht das Zurücksetzen (das löscht nur sync, wifi, draft).
- Eine Datenkopie auf ein anderes Gerät (z. B. Datenordner von Windows auf den Mac) löst nichts aus, weil die Einstellungen dort leer sind.
- `RemoteFolder::remove` (WebDAV DELETE; 404 gilt als erledigt).
- Bestehende alte Einträge verschwinden nicht von selbst: Sie stehen nach 30 Tagen ohne Sync unter „Nicht mehr aktiv“ und lassen sich dort entfernen.

## Tests
- tst_core: `countsHeldBack` (zählen, nicht doppelt, Neuzählung nach Update); Gerätedatei und WLAN tragen app und schema; Gerätedateien entfernen (nur diese, nie die eigene, das Gerät schreibt seine Datei wieder).
- UI-Test-Phase reset: Fall `update-hint` (eine Änderung einer unbekannten Entität → „Bitte Qupil aktualisieren, 1 Änderung …“ unter Mehr); nach Zurücksetzen und Wiederherstellen steht die alte ID auf `device/remove`.
- Grün auf Linux, Windows, macOS, Android, iPhone, iPad. Am Gerät noch nicht ausprobiert; in whats-new.txt mit „bitte am Gerät prüfen“.
