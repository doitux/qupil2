# Qupil 2 – Verbindliche Entwicklungsleitlinien

**Stand:** 15.12.2026 (Rollen, Arbeitsweise §4.6, Prüfberichte §4.7, Detailfragen §6)  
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

- **Claude (Opus 5.5)** ist seit 15.12.2026 der ausführende Entwicklungsagent
  für Qupil 2, insbesondere für „Aufgaben, Stunde, Verlauf“
  (`qupil2-roadmap-aufgaben.md`).
- **OpenCode pausiert.** Es schreibt nicht auf dieselben Branches, weil
  parallele Arbeit Konflikte und doppelte Arbeit erzeugt. Eine Wiederaufnahme
  braucht einen ausdrücklichen Auftrag.
- Andere KI-Modelle dürfen bei Bedarf unabhängig bewerten. Sie ändern nicht
  eigenständig das Repository.
- Ein unabhängiger Prüfchat prüft sicherheitskritische Änderungen gezielt gegen
  festgelegte Anforderungen, insbesondere vor einer Übernahme nach `main`.
  Grundlage ist ein Prüfbericht nach §4.7.
- Fachliche Fragen an den Nutzer werden als Situation aus dem Unterricht oder
  aus der App gestellt, mit Varianten und einer Empfehlung, verständlich ohne
  Technikwissen. Technische Details entscheidet der ausführende Agent und
  nennt die Entscheidung kurz. Jede Entscheidung kommt in die Dokumente.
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

### 4.6 Arbeitsweise bei jeder Änderung

Diese fünf Regeln gelten für jede Änderung, egal von welchem Agenten. Sie sind
bewusst Mechanik statt Vorsicht: Die Regression vom November 2026 (fehlendes
TextTouch) war ein Prozessfehler, kein Mangel an Tiefe.

1. **Erst suchen, dann bauen.** Vor neuem Code, neuen Bauteilen oder
   Hilfsmitteln wird geprüft, ob es im Repository (Probierstand, vorhandene
   Komponenten, Testskripte) oder in Qt schon eine Lösung gibt. Gleiches wird
   gleich gebaut (`qupil2-regel-antippbar.md`).
2. **Datenpfade zuerst mit Test.** Bei Änderungen an Daten, Sync, Migration,
   Kopplung, Archiv oder Löschen kommt zuerst der Test, der ohne die Änderung
   rot ist, dann der Code, dann eine Gegenprobe. Tests sind unabhängig
   voneinander: eigener Datenordner, kein `sleep`, kein Zufall, keine echte Uhr
   ohne Steuerung, nur erfundene Daten.
3. **Auswirkung benennen.** Jede Pull-Request-Beschreibung beantwortet kurz:
   Was hängt daran? Welche festen Regeln gelten (z. B. TextTouch, antippbar
   heißt reagiert, nichts Privates nach außen)? Welcher Test beweist es? Die
   Vorlage dafür ist `.github/pull_request_template.md`.
4. **Regelprüfung bleibt grün.** `tools/dev/check-rules.py` (CTest `rules`,
   CI-Job „Project rules“) prüft in Sekunden: Textfelder der Lehrer-App haben
   TextTouch; `Schema::Version` bleibt 8 und `SyncFormat::Version` bleibt 2,
   bis sie ausdrücklich freigegeben werden. Ändert sich `src/core` ohne Test,
   gibt es eine Warnung. Eine Regel ändert sich nur zusammen mit diesem
   Abschnitt. Eine automatische Prüfung aller Symbole auf eine Tippfunktion ist
   am 25.11.2026 abgelehnt und gehört nicht hinein.
5. **Prüfschleife vor „fertig“.** `tools/dev/check-all.sh` (Regeln, Bau, alle
   Tests ohne Oberfläche, betroffene UI-Fälle im Handy- und Breitformat), die
   Bilder der UI-Fälle ansehen, dann die CI auf dem Branch abwarten. Was nicht
   geprüft wurde, steht ausdrücklich im Bericht.

**Checkliste S1–S5** – nur bei Änderungen, die eine Sicherheitsgrenze
berühren (Schema, Migration, Sync, Kopplung, Löschen, Archiv, Verschlüsselung,
Schüler-Dateien):

- **S1:** Kann ein Schülerdatensatz verloren gehen, überschrieben oder
  unauffindbar werden? Wird vor dem Löschen archiviert und zurückgelesen?
- **S2:** Ist jede Schemaänderung ergänzend, in einer Transaktion, mit
  geprüfter Sicherung vorher? Bleiben alte Tabellen nachweisbar gleich?
- **S3:** Bleiben abgeschlossene Stunden unverändert, auch bei Korrektur,
  Konflikt und Sync?
- **S4:** Kann etwas Privates („Nur für mich“, private Punkte, interne
  Notizen, Kopplungslink) in eine Schüler-Datei, die PDF-Standardfassung, ein
  Protokoll oder einen Screenshot gelangen?
- **S5:** Kann eine fehlende, beschädigte oder neuere Datei aus Nextcloud oder
  per WLAN lokale Daten löschen oder ersetzen?
- **Außerdem:** keine Tokens, Passwörter oder Kopplungslinks in Code, Tests,
  Protokollen oder Bildern; Daten von außen (Sync-Dateien, Rückmeldungen)
  werden geprüft und bei Fehlern verworfen, nie mit Löschen beantwortet; neue
  Bibliotheken nur mit Begründung und passender Lizenz.

C++: Ressourcen über RAII bzw. Qt-Elternbesitz, kein rohes `delete`,
Fehlerwerte von Datenbank und Datei werden geprüft und weitergegeben, nicht
verschluckt.

### 4.7 Prüfberichte an kritischen Stellen

An kritischen Stellen schreibt der ausführende Agent einen **Prüfbericht für
den unabhängigen Reviewer**, bevor etwas nach `main` geht:

- an den drei Prüfstellen der Roadmap (nach Phase 2, nach Phase 4, vor
  Phase 6),
- bei jeder Änderung auf `main`, die eine Sicherheitsgrenze S1–S5 berührt,
- bei der Prüfung noch nicht ausgelieferter Datenbank- oder Sync-Änderungen.

Ablage: `.qupil-wissen/pruefberichte/JJJJ-MM-TT-thema.md`, nur mit erfundenen
Daten. Inhalt:

1. Auftrag und Ergebnis in zwei Sätzen,
2. geänderte Stellen (Branch, Commits, Dateien),
3. betroffene Sicherheitsgrenzen mit der Antwort auf die Checkliste,
4. Nachweise: Tests mit Gegenprobe, CI-Läufe, was **nicht** geprüft wurde,
5. eigene Befunde mit Kategorie (Freigabeblocker / Später / Bewusst akzeptiert),
6. konkrete Prüffragen an den Reviewer.

Der Reviewer antwortet mit Befunden nach §4.2. Danach gilt die Stoppregel
§4.4.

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

Am 15.12.2026 entschieden: **O-17** (alle Karten starten mit Ein, einmaliger
Hinweis mit Knopf zum Abschalten bei allen nicht gekoppelten Karten, derselbe
Knopf dauerhaft in den Einstellungen) und **O-16/O-16a** (Aufgaben bleiben
sichtbar mit Hinweis „aktiv wegen Kopplung“; Veröffentlichung und Runde je
Mitglied getrennt). Einzelheiten im Gesamtkonzept §8. Offen bleibt nur die
Detailfrage **O-14** (Verbinden/Trennen von Karten mit unterschiedlicher
Einstellung); sie wird vor Phase 7 der Roadmap gestellt.

Wirft der technische Weg B eine weitere offene fachliche Frage auf, wird sie als
offen benannt; es wird keine Entscheidung erfunden.

## 7. AGENTS.md

Seit 15.12.2026 gibt es eine versionierte, kurze `AGENTS.md` im Projektstamm.
Sie verweist nur auf diese Leitlinie, die Roadmap und `.qupil-wissen/README.md`
und enthält keine eigenen Regeln. Eine frühere lokale Fassung (über
`.git/info/exclude` ausgeschlossen) ist damit ersetzt; liegt sie noch im
Arbeitsordner, wird sie vor dem nächsten `git pull` umbenannt, sonst bricht
Git das Holen ab.
