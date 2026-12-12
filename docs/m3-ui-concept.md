# Qupil 2 – M3: UI-Konzept für geschützte Synchronisierung und Geräte

Stand: 12.12.2026  
Status: **Konzept zur Freigabe. In M3 wurde keine sichtbare Oberfläche implementiert.**

Dieses Dokument beschreibt die späteren M3-Oberflächen für Lehrkräfte. Es ist
keine Freigabe für produktive V9-Migration, Epoch-Aktivierung oder echte
Nutzerdaten. Die technische Zustandslogik liegt im geschützten
`EpochProductOrchestrator`; die sichtbare Anbindung folgt erst nach Freigabe
dieses Konzepts.

## 1. Gestaltungsgrundsätze

- Qupil spricht Lehrkräfte mit „Sie“ an.
- Im Vordergrund steht, ob die eigenen Daten sicher und nutzbar sind – nicht
  die technische Ursache.
- Keine Anleitungen zu Datenbanken, App-Passwörtern, Sync-Reset oder
  Dateipfaden als normaler Lösungsweg.
- Warten ist kein Fehler. Ein verständlicher Wartezustand darf die normale
  Arbeit mit den vorhandenen Daten nicht blockieren.
- Widersprüche werden sichtbar und niemals still zusammengeführt.
- Bestehende Qupil-Muster verwenden: ruhige Karten, klare Abschnitte,
  vorhandene Symbole und Typografie, keine neue Farbsemantik.
- Desktop und Mobilgeräte: auf schmalen Bildschirmen eine Liste statt einer
  breiten Tabelle; alle Zeilen und Schaltflächen mit mindestens 44 px
  Tippfläche; keine Information nur über Farbe.
- Übersetzungen: alle Texte über `qtTrId`/bestehende i18n-Struktur; keine
  fest eingebauten deutschen Texte in QML.
- Dark Mode und große Schrift berücksichtigen.

## 2. Einstiegspunkt

Neuer Abschnitt in den Einstellungen:

**„Synchronisierung und Geräte“**

Aufbau:

1. **Statuskarte** – ein Satz, was gerade gilt, plus eine ruhige
   Handlungsmöglichkeit, falls vorhanden.
2. **Geräteliste** – alle erwarteten Geräte mit Name, Plattform, letzter
   Verbindung, App-Stand und Status.
3. **Hinweise** – nur wenn erforderlich: Warten, veralteter Datenstand,
   Konflikt, spätes Altgerät, unsicherer Wiederanlauf.
4. **Technische Details** – einklappbar, standardmäßig geschlossen; keine
   Rohdaten, Hashes oder Dateipfade in der Hauptansicht.

Die normale V8-Synchronisierung bleibt außerhalb dieses Abschnitts unverändert
sichtbar. Der Abschnitt erklärt nur den zusätzlichen geschützten Zustand.

## 3. Zustände und Texte

### 3.1 Alles aktuell

**Status:** „Ihre Geräte sind auf demselben Stand.“  
**Zusatz:** „Sie können Qupil auf allen Geräten normal weiterverwenden.“  
**Aktion:** keine erforderlich; optional „Geräte prüfen“.

### 3.2 Warten auf andere Geräte

**Status:** „Qupil wartet auf ein weiteres Gerät.“  
**Zusatz:** „Ihre Daten auf diesem Gerät bleiben verfügbar. Sobald das Gerät
wieder verbunden ist, wird der Abgleich automatisch fortgesetzt.“  
**Geräteliste:** fehlende Geräte mit „Noch nicht verbunden“ und, falls
bekannt, „Zuletzt gesehen: …“.  
**Aktion:** „Erneut prüfen“ (löst nur einen normalen Sync aus, keinen Reset).

Keine Formulierung wie „Sie müssen das Gerät jetzt einschalten“ als
Voraussetzung für die lokale Weiterarbeit.

### 3.3 Veralteter Datenstand / automatische Wiederholung

**Status:** „Die Geräte gleichen noch einen älteren Datenstand ab.“  
**Zusatz:** „Qupil wiederholt den Abgleich automatisch. Es werden keine Daten
zusammengeführt, solange die Stände nicht übereinstimmen.“  
**Details:** betroffene Geräte, letzter automatischer Versuch, nächster
Versuch.  
**Aktion:** „Jetzt erneut versuchen“; kein manuelles Zurücksetzen.

Wenn nach mehreren Versuchen keine Annäherung erfolgt, wechselt der Zustand in
„Sicher blockiert“ und nennt das betroffene Gerät.

### 3.4 Sicher blockierter Konflikt

**Status:** „Qupil hat unterschiedliche Angaben erkannt und nichts
zusammengeführt.“  
**Zusatz:** „Ihre bisherigen Daten bleiben erhalten. Bitte prüfen Sie die
betroffenen Angaben, bevor Qupil sie zusammenführt.“  
**Karte:** Datensatzart (z. B. Schülerarchiv, Notiz), Gerät A, Gerät B, Zeitpunkt,
kurze verständliche Beschreibung.  
**Aktion:** „Details prüfen“ (spätere Konfliktoberfläche) und „Später
entscheiden“. Kein „Automatisch reparieren“.

Vertrauliche Schülerarchivinhalte werden in der Konfliktübersicht nicht
offen angezeigt. Es wird nur die Art des Konflikts und die betroffene
Datensatz-ID beschrieben; die Detailansicht folgt der bestehenden
Berechtigungs- und Datenschutzlogik.

### 3.5 Spätes Altgerät / kontrollierter Import

**Status:** „Ein älteres Gerät hat noch Änderungen gesendet.“  
**Zusatz:** „Diese Änderungen wurden nicht automatisch übernommen. Sie bleiben
erhalten und können geprüft werden.“  
**Karte:** Gerätename, Anzahl der Änderungen, Zeitraum, Status
„Wartet auf Prüfung“.  
**Aktion:** „Änderungen prüfen“ (späterer Importdialog). Kein automatisches
Überschreiben des aktuellen Bestands.

Bei einem erkannten Widerspruch gilt zusätzlich der Konfliktzustand 3.4.

### 3.6 Fehlgeschlagene Migration / unsicherer Wiederanlauf

**Status:** „Qupil konnte den Datenstand nicht sicher übernehmen.“  
**Zusatz:** „Es wurde nichts ersetzt. Ihre vorhandenen Daten und die
Sicherung bleiben erhalten.“  
**Details:** Zeitpunkt, betroffener Vorgang, ob eine Sicherung vorhanden ist,
Verweis auf Support/Diagnose.  
**Aktion:** „Erneut prüfen“ nur wenn der technische Zustand es zulässt;
sonst „Diagnose kopieren“ für den Support. Keine Anleitung zum Löschen oder
manuellen Ersetzen von Datenbankdateien.

Der Zustand bleibt nach einem Neustart sichtbar. Ein grüner Normalzustand wird
nicht angezeigt, solange der unsichere Zustand besteht.

### 3.7 Neues Gerät / Bootstrap

**Status:** „Ein neues Gerät möchte Teil Ihrer Qupil-Geräte werden.“  
**Zusatz:** „Bestätigen Sie das Gerät nur, wenn Sie es selbst eingerichtet
haben.“  
**Karte:** Name, Plattform, App-Version, Sicherheitscode/Fingerabdruck in
kurzer, vergleichbarer Form.  
**Aktion:** „Gerät bestätigen“ / „Nicht bestätigen“.

Ohne ausdrückliche Bestätigung wird ein angekündigtes Gerät nicht Teil der
erwarteten Gerätemenge.

## 4. Geräteliste

Spalten/Chips:

- Name (fett), Plattform (klein)
- „Zuletzt verbunden: vor 5 Minuten / gestern / unbekannt“
- App-Stand: „Aktuell“ / „Update ausstehend“ / „Ältere Version“
- Status: „Bereit“, „Wartet“, „Offline“, „Konflikt“, „Altgerät“
- Optional: „Dieses Gerät“

Auf dem Telefon:

- zweizeilige Karten statt Tabelle,
- Status als Text + Symbol,
- Details durch Antippen der Zeile,
- keine horizontal scrollende Tabelle.

Auf dem Desktop:

- kompakte Tabelle mit ausreichenden Zeilenhöhen,
- Statusspalte und Aktion rechts,
- Details in einem seitlichen Bereich oder Dialog.

## 5. Zustandsabbildung auf die technische Logik

| UI-Zustand | `EpochProductOrchestrator::Phase` | Sichtbare Aussage |
|---|---|---|
| Deaktiviert | `Disabled` | Kein M3-Hinweis; normaler V8-Betrieb |
| Neues Gerät | `Bootstrap` | Gerät bestätigen |
| Warten auf Geräte | `WaitingForDevices` | „Qupil wartet auf …“ |
| Veralteter Stand | `WaitingForBaseline` | „Gleicht älteren Datenstand ab“ |
| Fehlende Fähigkeit | `WaitingForCapabilities` | „Ein Gerät benötigt ein Update“ |
| Bereit für Vorschlag | `BaselineReady` | „Abgleich wird vorbereitet“ |
| Vorschläge | `CollectingProposals` | „Geräte stimmen sich ab“ |
| Zusagen | `CollectingClaims` | „Bestätigungen werden gesammelt“ |
| Bereit | `Ready` | „Umstellung kann abgeschlossen werden“ |
| Aktiv | `Active` | „Ihre Geräte sind auf demselben Stand“ |
| Konflikt | `Conflict` / `CertificateConflict` | „Sicher blockiert“ mit Details |

## 6. Was nicht angezeigt wird

- Datenbankpfade, Dateinamen, Journal- oder Archivpfade.
- Rohe Hashes, Epoch-Nummern oder Schema-Versionen in der Hauptansicht.
- Aufforderungen zu App-Passwort-Rotation, Sync-Reset oder manuellem
  Datenbankeingriff.
- Automatische „Reparatur“-Schaltflächen für Konflikte.
- Inhalte interner Schülerarchive in einer für Schüler sichtbaren Ansicht.

## 7. Freigabepunkte

Vor der Implementierung sind mindestens zu bestätigen:

1. Einstiegspunkt „Synchronisierung und Geräte“ und die vier Statuskarten.
2. Wortlaut für Warten, veralteten Stand, Konflikt und unsicheren Wiederanlauf.
3. Geräteliste als Karten (mobil) und Tabelle (Desktop).
4. Sichtbarkeit von Geräte-Fingerabdrücken beim Bootstrap.
5. Keine technischen Reparaturanleitungen in der normalen Oberfläche.
6. Datenschutzregel für Konflikte mit internen Schülerarchiven.

Die technische Zustandslogik und die synthetischen Tests sind davon getrennt
implementiert. Ohne diese Freigabe wird keine sichtbare M3-Oberfläche
hinzugefügt.
