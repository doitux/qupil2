# Qupil 2 – Verbindliche Entwicklungsleitlinien

**Stand:** 14.12.2026  
**Status:** Verbindlich. Diese Datei ist die maßgebliche Quelle für
Entwicklungsprioritäten, Sicherheitsgrenzen und den Umgang mit Prüfbefunden.
Sie ersetzt keine fachlichen Entscheidungen; das fachliche Gesamtkonzept mit
D-01 bis D-36 bleibt eigenständig maßgeblich.

## 1. Leitsatz

> Qupil ist eine Anwendung für den Musikunterricht, kein Selbstzweck für
> technische Architektur. Wir entwickeln die einfachste Lösung, die die
> tatsächlich beschlossenen Funktionen zuverlässig erfüllt. Fortschritt wird
> zuerst an nutzbaren Funktionen gemessen, nicht an Codezeilen,
> Architekturbausteinen oder Testzahlen. Sicherheit schützt diese Funktionen
> und die vorhandenen Daten; sie darf nicht ohne nachgewiesenen Bedarf immer
> neue Infrastruktur erzeugen.

Daraus folgt verbindlich:

- Bestehende, funktionierende Mechanismen bevorzugen.
- Neue Architektur nur bei einem konkret nachgewiesenen Bedarf.
- Rein additive Erweiterungen bevorzugen.
- Bestehende Daten und Schnittstellen nicht ohne Not umdeuten.
- Jede größere Entwicklungsaufgabe braucht ein verständliches, überprüfbares
  Nutzerergebnis.
- Zusätzliche Mechanismen müssen in einem angemessenen Verhältnis zum
  tatsächlichen Risiko stehen.
- Bereits investierte Entwicklungszeit rechtfertigt keine Fortsetzung unnötiger
  Architektur.

## 2. Fünf Sicherheitsgrenzen

Für die folgenden Fälle sind eine sichere Umsetzung und geeignete Tests
verpflichtend. Sie gelten unabhängig vom technischen Entwicklungsweg.

### S1 – Schülerdaten verschwinden

Eine vollständige Schülerakte oder andere wesentliche historische Nutzerdaten
dürfen nicht durch normale Bedienung, Synchronisierung oder fehlerhafte
technische Operationen verloren gehen.

### S2 – Migration beschädigt Altbestände

Bei einer Datenumstellung dürfen vorhandene Lehrerdaten nicht still
überschrieben, falsch zugeordnet oder gelöscht werden. Vor der Nutzung echter
Daten sind eine konsistente, geprüfte Sicherung, geeignete Vergleichsprüfungen
und ein verlässlicher Abbruch-/Wiederherstellungsweg notwendig.

### S3 – Historische Stundenabschlüsse verschwinden

Bereits abgeschlossene Unterrichtsstunden und ihre dokumentierten Fassungen
dürfen durch spätere Korrekturen oder konkurrierende Geräteänderungen nicht
unbemerkt verloren gehen.

### S4 – Private Inhalte gelangen zum Schüler

Private Lehrerinformationen dürfen nicht in Schülerdateien, Rückmeldungen oder
andere für Schüler erreichbare Übertragungen gelangen. Sie sind vor der
Übertragung auszuschließen, nicht nur in der Oberfläche auszublenden.

### S5 – Fehlerhafte Cloud-Daten löschen lokale Daten

Fehlende, beschädigte, veraltete oder widersprüchliche Nextcloud-Daten dürfen
nicht automatisch zum Löschen oder Ersetzen des lokalen Bestands führen.

## 3. Bewusst akzeptierte Vereinfachung

Nicht jeder gewöhnliche Bearbeitungskonflikt erfordert eine eigene
Konfliktverwaltung. Für übliche Änderungen einzelner Notiztexte, Bezeichnungen
oder vergleichbarer Felder kann die vorhandene Regel „neuerer Wert gewinnt“
ausreichen. Wird derselbe kurze Notiztext auf zwei Geräten verändert, darf der
bestehende Sync eine Fassung als aktuellen Wert bestimmen; dafür muss kein
neues Versions- oder Konfliktsystem entstehen.

Auch bei seltenen Konflikten ist zu unterscheiden zwischen:

- dem vorhandenen lokalen Datenbestand,
- dem aktuell angezeigten Feldwert,
- der dauerhaft zu bewahrenden historischen Information.

Nicht jeder abweichende Textwert muss dauerhaft als eigene Version gespeichert
werden. Die Vereinfachung gilt nicht, wenn dadurch eine der fünf
Sicherheitsgrenzen verletzt würde.

## 4. Entwicklungsprozess

### 4.1 Rollen

- **OpenCode** ist der ausführende Entwicklungsagent.
- Andere KI-Modelle dürfen bei Bedarf unabhängig bewerten. Sie ändern nicht
  eigenständig das Repository.
- Ein unabhängiger Prüfchat prüft sicherheitskritische Änderungen gezielt gegen
  festgelegte Anforderungen, insbesondere vor einer Übernahme nach `main`.
- Keine endlosen allgemeinen Prüf- und Gegenprüfungsrunden.

### 4.2 Prüfbefunde

Ein Prüfbefund muss möglichst einen reproduzierbaren Fehler, ein konkretes
Gegenbeispiel oder eine nachweisbare Verletzung einer Anforderung benennen.
Jeder Befund wird genau einer Kategorie zugeordnet:

1. **Freigabeblocker:** Verletzung einer verbindlichen Sicherheitsgrenze oder
   einer anderen ausdrücklich verpflichtenden Anforderung.
2. **Später:** sinnvolle Verbesserung, aber für den aktuellen Meilenstein nicht
   erforderlich.
3. **Bewusst akzeptiert:** dokumentierter, vertretbarer Produktkompromiss.

Nicht jeder Befund wird automatisch ein Entwicklungsauftrag. Der Prüfer darf
ausdrücklich feststellen, dass eine Lösung unverhältnismäßig kompliziert ist,
und eine einfachere Alternative vorschlagen; diese muss die verbindlichen
Anforderungen erfüllen.

### 4.3 Produktorientierte Aufträge

Jeder größere Auftrag muss vorab enthalten:

- Welches konkrete Nutzerverhalten soll am Ende funktionieren?
- Woran lässt sich das Verhalten in der Anwendung oder einem geeigneten Test
  erkennen?
- Welche bestehenden Funktionen müssen unverändert bleiben?
- Welche der fünf Sicherheitsgrenzen sind tatsächlich betroffen?
- Was gehört ausdrücklich nicht zum Auftrag?

Vor neuer Infrastruktur ist zu prüfen, ob die Aufgabe mit den vorhandenen
Komponenten lösbar ist. Entwickelt wird in überschaubaren, funktionsbezogenen
Schritten; nach Möglichkeit liefert jeder Schritt einen nutzbaren
Zwischenstand. Keine ungefragten Architektur-Nebenprojekte.

Tritt ein bisher nicht erkannter Sicherheitsfehler auf, wird er im kleinsten
angemessenen Umfang korrigiert. Erscheint stattdessen eine größere
Umgestaltung nötig, sind Ursache und einfache Alternativen zu dokumentieren und
eine ausdrückliche Entscheidung einzuholen.

### 4.4 Stoppregel gegen endlose Nachhärtung

Ein Auftrag ist abgeschlossen, wenn:

- seine vereinbarten Abnahmekriterien erfüllt sind,
- seine relevanten Tests bestanden sind,
- keine nachgewiesenen Freigabeblocker offen sind,
- verbleibende nichtkritische Punkte eingeordnet und dokumentiert sind.

Zusätzliche theoretische Risiken verlängern den Auftrag nicht automatisch.
Benötigt ein Lösungsansatz mehrfach zusätzliche Sicherheitsmechanismen, ist vor
weiterer Nachhärtung die Notwendigkeit des Ansatzes zu überprüfen.

### 4.5 Dokumentation

Dauerhafte Erkenntnisse werden knapp und an einer eindeutigen Stelle
dokumentiert. Keine wiederholten Gesamtkonzepte, keine immer längeren
Fortschrittschroniken, keine ungefragten neuen Nummernsysteme.

Bei Kontextkomprimierung oder neuem Agenten-/Chat-Kontext sind die verbindlichen
Entwicklungsregeln, der aktuelle Branch, die fachlichen Entscheidungen, der
letzte nachgewiesene Stand und die Freigabegrenzen erneut zu lesen.
Historische Dokumente sind keine offenen Arbeitsaufträge.

## 5. Aktuelle technische Marschrichtung (14.12.2026)

### 5.1 Weg B ist der bevorzugte Entwicklungspfad

Der rein additive Weg B ist der bevorzugte Entwicklungspfad für „Aufgaben,
Stunde, Verlauf“. Er ist durch den Machbarkeitstest auf
`experiment/additive-tasks-feasibility`, Commit `704130c`, technisch teilweise
bestätigt, aber **noch nicht produktionsreif und nicht endgültig freigegeben**.

Bericht (nur auf dem Experiment-Branch, nicht auf `main`):
<https://github.com/doitux/qupil2/blob/experiment/additive-tasks-feasibility/docs/feasibility-additive-tasks-2026-12-14.md>

Bestätigt wurden im synthetischen Test insbesondere:

- additive neue Entitäten/Felder über den bestehenden Sync,
- Aufbewahren und Weiterreichen unbekannter Änderungen,
- Nachziehen nach einem Schema-Update,
- deterministische IDs für die Beta-Übernahme,
- das Modell einer unveränderlichen Abschluss-Kette,
- die inhaltliche Trennung zwischen altem und neuem Schülerheft.

Offen beziehungsweise als fehlerhaft nachgewiesen sind insbesondere:

- exakte Weitergabe der ursprünglichen Feld-Herkunft bei der Beta-Übernahme,
- Schutz offline bearbeiteter neuer Aufgaben vor späteren Alt-Importen,
- die Sonderbehandlung der bestehenden V9-Archivspalten,
- echte Schülerheft-Dateien, Verschlüsselung, Feedback-Transport und
  Geräteprüfungen,
- die produktive Benutzeroberfläche.

Diese Punkte sind gezielte Umsetzungs- und Prüfaufgaben, keine automatische
Rechtfertigung für die gesamte Epochenarchitektur.

### 5.2 Umgang mit dem bisherigen Epoch-Projekt

Die Entwicklungsstände auf `feature/entwicklung` und
`feature/common-base-v2-protected` werden vorerst eingefroren und erhalten. Sie
werden nicht gelöscht und nicht pauschal integriert. Einzelne brauchbare
Schutzbausteine oder Testfixtures dürfen nach konkretem Bedarf gezielt
übernommen werden.

Keine eigenständige Fortsetzung von E6–E12, Common Base v2, Re-Origining,
Trust-Anchor oder parallelen Sync-Transportwegen ohne ausdrücklichen neuen
Auftrag.

### 5.3 Unveränderte Freigabegrenzen

- `Schema::Version` bleibt produktiv 8, bis eine Schemaänderung ausdrücklich
  freigegeben wird.
- Keine automatische produktive Migration echter Daten.
- Keine Epoch-Aktivierung.
- Keine Änderung echter Nextcloud-Bestände.
- Keine Veröffentlichung oder TestFlight-Auslieferung ohne ausdrücklichen
  Auftrag.
- Kein Blockieren gewöhnlicher lokaler Eingaben nur deshalb, weil ein anderes
  Gerät noch nicht aktualisiert ist. Neue Funktionen dürfen auf kompatible
  Geräte warten.
- Wochenlang offline arbeitende Geräte sind ein normaler Anwendungsfall; keine
  automatische Sicherheitsfreigabe nach 30 Tagen.
- Vor der ersten Berührung echter Daten durch eine neue Schema-/Aufgabenversion
  müssen die passenden Sicherungs- und Migrationsprüfungen umgesetzt sein.

## 6. Fachliche Quelle und D-36

Das fachliche Gesamtkonzept mit den Entscheidungen **D-01 bis D-36** ist
maßgeblich und wird durch diese Leitlinie nicht stillschweigend geändert:

`.qupil-wissen/themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md`

**D-36 ist am 08.12.2026 kartenbezogen entschieden** und am 14.12.2026 in die
maßgebliche Gesamtkonzeptdatei übernommen:

- „Aufgaben verwenden“ gilt je **Unterrichtskarte**, nicht global.
- Die **Kopplung** mit der Schüler-App hat Vorrang.
- Bei Karteneinstellung **Aus** und nicht gekoppeltem Schüler **ruht die
  Aufgabenführung**: keine neue Aufgabenveröffentlichung, Übephase oder
  Rückmeldungsrunde.
- Vorhandene Aufgaben, Notizen und historische Informationen bleiben unverändert
  erhalten; normale Unterrichtsnotizen bleiben uneingeschränkt möglich.
- Es gibt keinen fünften Aufgabenstatus und keine gespeicherte Statusvormerkung.

Offen bleiben nur die im Gesamtkonzept genannten **Detailfragen** `O-14`
(Verbinden/Trennen von Karten), `O-16`/`O-16a` (gemischte Gruppenanzeige) und
`O-17` (Anfangswerte bei der Migration). Das sind keine offenen Grundsatzfragen
zu D-36.

Wirft der technische Weg B eine weitere offene fachliche Frage auf, wird sie als
offen benannt; es wird keine Entscheidung erfunden.

## 7. Hinweis zur lokalen AGENTS.md

Im Projektstamm gibt es derzeit **keine versionierte `AGENTS.md`**. Eine lokale
Fassung ist über `.git/info/exclude` (`/AGENTS.md`) ausgeschlossen und wird
nicht ungeprüft veröffentlicht. Bis eine ausdrücklich freigegebene, versionierte
`AGENTS.md` vorliegt, sind diese Leitlinie und `.qupil-wissen/README.md` die
verbindlichen Einstiegspunkte für neue Agenten.
