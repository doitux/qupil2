# Qupil 2 – Verbindliche Entwicklungsleitlinien

**Stand:** 16.12.2026 (Pflege von `.qupil-wissen` §4.5, Auto-Fix §4.8, §5 und §6 gekürzt)  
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
Zwischenstand. Keine ungefragten Architektur-Nebenprojekte: Ein größerer Umbau
wird vorgeschlagen (§4.8), nicht still begonnen – und nicht verschwiegen.

Tritt ein bisher nicht erkannter Sicherheitsfehler auf, wird er im kleinsten
angemessenen Umfang korrigiert; beim zweiten Fehler derselben Art gilt §4.8,
Punkt 2. Erscheint stattdessen eine größere
Umgestaltung nötig, sind Ursache und einfache Alternativen zu dokumentieren und
eine ausdrückliche Entscheidung einzuholen.

### 4.4 Stoppregel gegen endlose Nachhärtung

Ein Auftrag ist abgeschlossen, wenn:

- seine vereinbarten Abnahmekriterien erfüllt sind,
- seine relevanten Tests bestanden sind,
- keine nachgewiesenen Freigabeblocker offen sind,
- verbleibende nichtkritische Punkte eingeordnet und dokumentiert sind.

Zusätzliche theoretische Risiken verlängern den Auftrag nicht automatisch.

**Ausstiegsregel Y (Nutzerentscheidung 19.12.2026):** Freigabeblocker ist, was bei
normaler Nutzung passieren kann, auch bei mehreren Geräten nacheinander. Ein Fall,
der nur eintritt, wenn zwei Geräte oder Fenster denselben Eintrag gleichzeitig offen
haben und dazwischen speichern, ist „Später“: Er kommt als „bekannte Grenze“ mit
Nummer auf die Liste der offenen Punkte und wird dort mit Test behoben. Ausnahme:
Gelangt dabei Privates zum Schüler (S4) oder gehen gespeicherte Notizen verloren
(S1), bleibt es ein Freigabeblocker. Zum Speichern von Notizen und Planungen gilt
§3 („neuerer Wert gewinnt“) mit genau einer zentralen Prüfung für Privates und
Gelöschtes (Entscheidung 19.12.2026, `docs/tasks-model.md`, „The privacy gate“).
Benötigt ein Lösungsansatz mehrfach zusätzliche Sicherheitsmechanismen, ist vor
weiterer Nachhärtung die Notwendigkeit des Ansatzes zu überprüfen.

**Leitplanke B – zentral abgesicherte Bereiche (Nutzerentscheidung 21.12.2026, gilt ab
der Bewertung von Runde 14, zusätzlich zu Regel Y):** Ist ein Bereich an einer Stelle
abgesichert, durch die alle betroffenen Wege gehen müssen, und erzwingt eine Regel- oder
Testprüfung das (heute: der Türsteher für Privates, das Schließen der Fenster und Dialoge
beim Datenwechsel, die Dateiauswahl, die Hintergrundarbeit über `BackgroundWork.h`), dann
gilt für Befunde in diesem Bereich:
1. **Blocker** bleibt ein neuer Weg an der Absicherung vorbei (ein zweiter Eingang) und ein
   Loch in der Absicherung selbst.
2. **„Später“** ist, was erst passiert, nachdem die Absicherung gegriffen hat: Meldungen,
   Aufräumen, Komfort, Wiederholen. Jeder solche Punkt kommt mit Nummer und Test auf die
   Liste der offenen Punkte und wird im direkt folgenden PR erledigt.
3. **Immer Blocker, auch hier:** Privates beim Schüler (S4), verlorene gespeicherte Notizen
   (S1), Testdaten in echten Daten oder umgekehrt. Im Zweifel zählt ein Befund als Blocker.
4. Prüfaufträge bitten die Reviewer, auch die Einstufung zu prüfen; ist sie zu mild, ist es
   ein Blocker. Der Merge in `main` ist kein Release: dafür gelten weiter die Grenzen aus §5.3.

### 4.5 Dokumentation

Dauerhafte Erkenntnisse werden knapp und an einer eindeutigen Stelle
dokumentiert. Keine wiederholten Gesamtkonzepte, keine immer längeren
Fortschrittschroniken, keine ungefragten neuen Nummernsysteme.

`.qupil-wissen` sichert die maßgeblichen Entscheidungen und das Wissen aus
Chats und Sitzungen, das sonst durch Kontextkomprimierung verloren ginge.
Verbindlich für seine Pflege (Nutzerauftrag vom 16.12.2026):

- **Fachliche Entscheidungen des Nutzers bleiben.** Jede beantwortete Frage
  zum Ablauf wird festgehalten und nie gelöscht. Technik und Architektur passen
  sich ihnen an. Ergibt sich ein logischer Widerspruch, wird er dem Nutzer als
  Situation mit Varianten vorgelegt (§4.1), nicht still aufgelöst.
- **Jede Entscheidung wird gegen alle Dokumente geprüft.** Was ihr
  widerspricht, wird im selben Schritt angepasst; es bleiben keine zwei
  gültigen Fassungen.
- **Keine Doppelungen.** Jedes Thema hat genau eine gültige Stelle; andere
  Dateien verweisen dorthin.
- **Obsoletes kommt heraus.** Abgelehnte oder überholte Planungen werden
  gelöscht und nur in zwei, drei Sätzen als Historie erwähnt (was es war, dass
  es erledigt und nicht mehr gültig ist). Der Git-Verlauf bewahrt den Wortlaut.
  Gutes und Richtiges bleibt, egal welcher Agent es geschrieben hat.
- **Verständlich:** so technisch genau wie nötig, so verständlich wie möglich –
  für ein anderes Modell und für einen Menschen ohne Vorwissen.
- **Jede Datei nennt oben ihren Status:** verbindlich, beschreibt gebautes
  Verhalten, oder Nachweis/Prüfbericht. Der Einstieg ist `README.md`.

**Aufteilung zwischen `docs/` und `.qupil-wissen` (Nutzerentscheidung
16.12.2026, Variante C):**

- `docs/` (Englisch) ist die technische Referenz: wie der Code funktioniert –
  Formate, Abläufe, Dateien, Tests. Es wird **im selben Commit** wie der Code
  geändert, den es beschreibt.
- `.qupil-wissen` (Deutsch) hält die Entscheidungen des Nutzers, die
  verbindlichen Regeln, den Arbeitsplan und je Thema eine kurze, verständliche
  Zusammenfassung des gebauten Verhaltens mit Verweis auf `docs/`. Technische
  Einzelheiten werden dort nicht ein zweites Mal beschrieben.
- Widersprechen sich beide, gilt für gebautes Verhalten der Code, für
  Entscheidungen `.qupil-wissen`; die falsche Seite wird im selben Schritt
  berichtigt.

**Sprache auf GitHub (Nutzerentscheidung 16.12.2026, Variante A):** Alles, was
auf GitHub sichtbar ist, ist Englisch: PR-Titel und -Beschreibungen, die
PR-Vorlage, Commit-Nachrichten, Issues und Code-Kommentare. Deutsch bleiben
`.qupil-wissen` mit den Prüfberichten und alles, was der Nutzer im Chat
bekommt (Berichte, Fragen, Freigaben). Ältere PRs bleiben, wie sie sind.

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
   rot ist, dann der Code, dann eine Gegenprobe. Nachweisbar (Nutzerauftrag
   16.12.2026): Der Test steht in einem eigenen Commit vor dem Code, und der
   Prüfbericht nennt seinen roten Lauf. Erst den Fehlerfall als Test zu
   schreiben zwingt dazu, die Zustände der Daten vorher durchzudenken; eine
   Gegenprobe hinterher ersetzt das nicht. Tests sind unabhängig
   voneinander: eigener Datenordner, kein `sleep`, kein Zufall, keine echte Uhr
   ohne Steuerung, nur erfundene Daten.
3. **Auswirkung benennen.** Jede Pull-Request-Beschreibung beantwortet kurz:
   Was hängt daran? Welche festen Regeln gelten (z. B. TextTouch, antippbar
   heißt reagiert, nichts Privates nach außen)? Welcher Test beweist es? Die
   Vorlage dafür ist `.github/pull_request_template.md`.
4. **Regelprüfung bleibt grün.** `tools/dev/check-rules.py` (CTest `rules`,
   CI-Job „Project rules“) prüft in Sekunden: Textfelder der Lehrer-App haben
   TextTouch; `Schema::Version` bleibt 8 und `SyncFormat::Version` bleibt 2,
   bis sie ausdrücklich freigegeben werden; offene Punkte stehen mit Stand und
   Nachweis im Bericht ihrer Phase, Prüfberichte haben Auftrag „ganzer Code“ und
   einen Abgleich mit Belegen (§4.7; als Test zählen die Tests beider Apps, `tests/` und
   `student/tests/`). Ändert sich ein Datenweg (`src/core`,
   Datenklassen in `src/app`) ohne einen Test, der diese Klasse benutzt, gibt es
   eine Warnung (Aufruf mit `--base`). Eine Regel ändert sich nur zusammen mit diesem
   Abschnitt. Eine automatische Prüfung aller Symbole auf eine Tippfunktion ist
   am 25.11.2026 abgelehnt und gehört nicht hinein.
5. **Prüfschleife vor „fertig“.** `tools/dev/check-all.sh` (Regeln, Bau, alle
   Tests ohne Oberfläche, betroffene UI-Fälle im Handy- und Breitformat), die
   Bilder der UI-Fälle ansehen, dann die CI auf dem Branch abwarten. Was nicht
   geprüft wurde, steht ausdrücklich im Bericht.

Zu Tests gelten zwei Nutzerentscheidungen zusammen: Jede neue Funktion bekommt
einen Oberflächentestfall für ihren Ablauf (06.11.2026). Zusätzliche Testfälle
nur zum Absichern einzelner Bedienelemente gibt es nicht, weil sie jeden Lauf
verlängern; dafür gelten die Prinzipien aus `qupil2-regel-antippbar.md`
(25.11.2026).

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

**Auftrag an den Reviewer: immer der ganze neue Code, in der Tiefe
(Nutzerauftrag 18.12.2026, ausdrücklich bekräftigt).** Jeder Prüfauftrag – im
Bericht und in dem Text, den der Nutzer dem Reviewer gibt – umfasst immer den
gesamten neuen und geänderten Code der Prüfung (vollständiger Diff gegen
`main`), nie nur einzelne Stellen. Verdachtsmomente des Agenten werden
zusätzlich genannt. Vorlage: `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md`. Die Prüffragen
sind zusätzliche Hinweise, wo der ausführende Agent selbst etwas vermutet; sie
begrenzen den Umfang nicht. Wert hat das Review gerade dort, wo der Agent
nichts vermutet hat. Der Bericht nennt dazu den Umfang (Commits, Dateien) und
bittet den Reviewer, am Ende anzugeben, was er tatsächlich gelesen hat und was
nicht.

**Offene Punkte gehen nicht verloren (Nutzerauftrag 18.12.2026).** Jeder als
„später“ eingestufte Punkt kommt mit Nummer, Herkunft und Zielphase in
`.qupil-wissen/themen/qupil2-offene-punkte.md`. Vor dem Start einer Phase liest
der Agent alle Punkte dieser Phase und nimmt sie in seine Aufgabenliste auf; der
Prüfbericht der Phase nennt jeden mit Nummer und Stand. Verschieben entscheidet
der Nutzer.

**Abgleich mit den Leitlinien (Nutzerauftrag 18.12.2026).** Jeder Prüfbericht
hat einen Abschnitt „## Abgleich mit den Leitlinien“: jede Regel aus §4.6 und
§4.7, wie sie erfüllt wurde, mit Commit oder Test, und wo nicht. So kann der
Reviewer nachprüfen, statt zu glauben.

**Zusagen nur mit Absicherung (Nutzerauftrag 18.12.2026).** Sagt der Agent zu,
etwas künftig zu tun, nennt er, was das sicherstellt (Regelprüfung, Test, Liste,
Leitlinie). Gibt es keine Absicherung, sagt er das.

**Was die Regelprüfung daran prüft (verschärft nach Review-Runde 2, 18.12.2026):**
Sie prüft Form und Belege, nicht die fachliche Richtigkeit – die bleibt Sache
des Reviewers.
- Jede Zeile der Liste offener Punkte folgt dem Format; eine Zeile, die wie ein
  Punkt aussieht, aber abweicht, ist ein Fehler.
- Der neueste Bericht einer Phase hat einen Abschnitt „## Offene Punkte“ mit
  einer Zeile je Punkt dieser Phase: `- OP-NN | Stand: erledigt | Nachweis: …`
  oder `- OP-NN | Stand: verschoben | Grund: … (Entscheidung des Nutzers am …)`.
  „offen“ gibt es im Bericht nicht. Der Stand muss mit der Liste übereinstimmen.
- Ein erledigter Punkt braucht einen Bericht seiner Phase.
- Der Abschnitt „## Abgleich mit den Leitlinien“ ist eine Tabelle mit einer
  Zeile je Schlüssel aus der Liste unten; jede Zeile hat einen Nachweis oder
  „nicht anwendbar: Grund“.
- Im Nachweis genannte Testnamen (in `Backticks`) müssen in `tests/` oder in den
  Oberflächentests stehen; genannte Commits müssen es im Repository geben.
- Berichte ab 18.12.2026 heißen `JJJJ-MM-TT-phase-N-thema.md`, oder sie sagen
  in einer Zeile `Phase: keine`.
- Die Bitte um den ganzen neuen Code steht als eigener Satz im Bericht, nicht
  in einem Zitat oder Codeblock.
- Ergänzt nach Review-Runde 4 (18.12.2026): Der Beleg einer Abgleich-Zeile steht
  in der Nachweis-Spalte selbst; was in HTML-Kommentaren steht, zählt nicht;
  Textfelder brauchen ein echtes `TextTouch`-Element (kein Kommentar), die
  Versionsgrenzen zählen nur die eine Definition außerhalb von Kommentaren; ein
  Klassenname in einem Text (String) ist kein Testaufruf; mit `--strict` ist ein
  fehlgeschlagener Vergleich mit der Basis ein Fehler.
- **Schreibwege der Aufgaben (Review-Runde 4, 18.12.2026):** Jede schreibende
  Funktion in `src/app/DataServicePractice.cpp` und jede öffentliche schreibende
  Funktion von `Practice` steht in der Tabelle „Write paths and their guards“ in
  `docs/tasks-model.md`, mit einer Angabe zu jeder Schutzprüfung (beendeter
  Unterricht, Beginn, fremde Daten, geladene Werte, „Nur für mich“: `yes …`,
  `no – Grund` oder `n/a – Grund`) und einem Test. Ein neuer Schreibweg ohne
  Zeile lässt die Regelprüfung scheitern – so wird jede Schutzprüfung beim Bauen
  bedacht, nicht erst im Review.
- **Vorprüfung durch einen frischen Agenten (Nutzerentscheidung 18.12.2026, nach Review-Runde 5):**
  Bevor ein Prüfauftrag an die Reviewer geht, prüft ein frisch gestarteter Agent, der die Arbeit nicht
  geschrieben und nicht begleitet hat, den ganzen neuen Code nach derselben Vorlage. Seine Befunde und was
  daraus wurde (repariert, als offener Punkt, begründet abgelehnt) stehen im Bericht unter „## Vorprüfung
  durch einen frischen Agenten“; fehlt der Abschnitt, scheitert die Regelprüfung. Die Reviewer (andere
  Modelle) bleiben die eigentliche Prüfung.
- Ergänzt nach Review-Runde 5: `--strict` ohne `--base` ist ein Aufruffehler; ein Test- oder Code-Name,
  der nur in einem Text (String) steht, zählt nicht als Beleg.
Die Prüfung selbst hat Gegentests (`tools/dev/test_check_rules.py`): Berichte,
die durchfallen müssen.

Pflichtzeilen im Abgleich (die Regelprüfung liest diese Liste; eine neue Regel
in §4.6 bis §4.8 bekommt hier ihren Schlüssel; „Berichte ab JJJJ-MM-TT“ nimmt
ältere aus):
<!-- abgleich-start -->
- `A-4.6.1` Erst suchen, dann bauen
- `A-4.6.2` Datenpfade zuerst mit Test: roter Commit vor dem Code, roter Lauf genannt, Gegenprobe
- `A-4.6.3` Auswirkung in der PR-Beschreibung benannt
- `A-4.6.4` Regelprüfung grün
- `A-4.6.5` Prüfschleife vor „fertig“: check-all, Bilder angesehen, CI abgewartet
- `A-UI` Oberflächentestfall je neuer Funktion
- `A-S1` Kein Schülerdatensatz verloren oder unauffindbar
- `A-S2` Schemaänderungen ergänzend und gesichert
- `A-S3` Abgeschlossene Stunden unverändert
- `A-S4` Nichts Privates nach außen
- `A-S5` Fremde Dateien löschen nichts
- `A-4.7-Code` Prüfauftrag über den ganzen neuen Code
- `A-4.7-OP` Offene Punkte genannt
- `A-4.7-Zusagen` Zusagen mit Absicherung
- `A-4.7-Fälle` Fünf Fälle vor dem Review
- `A-4.7-Reparatur` Reparaturen mit Zeitpunkt- und Gegner-Gegenprobe
- `A-4.7-Runden` Review-Runden mit festem Ende
- `A-4.8` Grundriss geprüft: gleiche Fehler an der Ursache behoben, Umbauten vorgeschlagen (Berichte ab 2026-12-24)
<!-- abgleich-end -->

Der Reviewer antwortet mit Befunden nach §4.2. Danach gilt die Stoppregel
§4.4.

**Vor dem Review (Nutzerauftrag 16.12.2026):** Der ausführende Agent prüft
jede Änderung an Daten-, Lösch- und Sicherungswegen gezielt gegen fünf Fälle:
andere Daten im selben Lauf (Wiederherstellen, Übernehmen, Testmodus), anderer
Server oder anderes Konto, mehrere Einträge statt einem, Abbruch mittendrin, und
jeder Zustand, in dem die Daten sein können (offen, da aber nicht offen,
unlesbar, nur WAL nach einem Absturz, leer, Testmodus). Wege, die dasselbe tun,
werden nebeneinandergelegt: Behandelt einer einen Fall, den der andere nicht
behandelt, ist das ein Befund.

**Jede Reparatur genauso gründlich wie der erste Stand (Nutzerauftrag
17.12.2026):** Die Selbstprüfung gilt von Anfang an und für jede Reparatur,
auch die kleinste am Ende einer Review-Runde. Eine Reparatur sichert nie nur das
gemeldete Beispiel ab. Zusätzlich zu den fünf Fällen bekommt sie mindestens
diese Gegenproben, jeweils als Test:
1. **Zeitpunkt:** vorher, währenddessen und nachher (z. B. vor, während und
   nach einem offenen Konflikt, vor und nach einer Auswahl oder einem Sync).
2. **Gegner-Sicht bei Schutzfunktionen:** Wie würde ich meinen eigenen Schutz
   umgehen? (Link auf Datei oder Ordner, gleicher Name am Ziel, anderer Ordner,
   anderer Weg zur selben Funktion.)
Eigene Befunde zu S1–S5 stuft er nie selbst auf „später“ herab; er legt sie
dem Nutzer als Situation mit Varianten vor (§4.1).

**Review-Runden mit festem Ende (Nutzerauftrag 16.12.2026):**

1. Erste Runde: der ganze Stand, gern mehrere Reviewer.
2. Reparaturen daraus sind neuer Code: eine kurze Runde nur auf diesen Commit,
   ein Reviewer.
3. Höchstens eine weitere Mini-Runde nur auf die Reparaturen der zweiten, nur
   Freigabeblocker. „Später“ kommt auf die Liste im Prüfbericht und blockiert
   nicht.
4. Danach wird nach Reparatur mit Test gemergt. Ausnahme: ein neuer Fehler
   beim Löschschutz oder Datenverlust; dann entscheidet der Nutzer.
5. **Mindestens eine Runde ohne Blocker (Nutzerauftrag 17.12.2026):** Gemergt
   wird erst, wenn ein Reviewer in einer Runde keinen Freigabeblocker mehr
   feststellt. Findet die Mini-Runde noch Blocker, folgt nach der Reparatur eine
   weitere Runde mit einem Reviewer, nur auf die Reparaturen.

### 4.8 Was ohne Rückfrage behoben wird

Eindeutige Fehler behebt der ausführende Agent selbst (vereinbart 06.11.2026):
auf einem Branch `fix/…` mit Testfall; nach `main` erst, wenn alle Läufe grün
sind. Dazu gehören Abstürze, Hänger, QML-Warnungen, Abweichungen vom
vereinbarten Verhalten, falsche oder abgeschnittene Texte, Layoutfehler auf
einer Plattform, fehlende Namen für Screenreader und Reparaturen an Tests.

**Eine Entscheidung des Nutzers brauchen:** neue Funktionen und sichtbar
andere Bedienung, mehrere vernünftige Lösungen, gespeicherte Daten, Sync-Format
und Übernahme aus 1.x, TestFlight außerhalb des Sammellaufs, Verteilung an die
externe Testgruppe, Datenschutz.

Vor jedem Commit mit Oberflächenänderungen werden neue Listen, Menüs und
Pop-ups im Oberflächentest geöffnet, ein Eintrag markiert und das Bild
angesehen (gewünscht 09.11.2026); die Lesbarkeitsprüfung läuft dabei mit.

### 4.8 Sauberer Grundriss statt Flickwerk (Nutzerentscheidung 28.12.2026)

Eine Reparatur, die nur die gemeldete Stelle schließt, ist ein Anbau. Viele davon
machen den Code unübersichtlich, jede Änderung teurer und neue Fehler
wahrscheinlicher. Verbindlich:

1. **Kleines Aufräumen gehört zur Arbeit** und wird nicht erst erfragt: doppelte
   Stellen zusammenlegen, Totes entfernen, Namen und Kommentare berichtigen – dort, wo
   ohnehin geändert wird, mit unverändertem Verhalten und grünen Tests.
2. **Beim zweiten Fehler derselben Art zuerst die Ursache.** Dann wird nicht die
   nächste Stelle geflickt, sondern gesucht, warum der Fehler möglich ist, und an einer
   Stelle behoben, durch die alle Wege gehen. Am besten so, dass man es nicht mehr
   vergessen kann; geht das nicht, hält eine Regelprüfung neue Ausreißer auf.
3. **Vor jeder Phase wird der Grundriss geprüft:** zu große Dateien und Klassen,
   mehrfach gebaute Abläufe, Aufgaben am falschen Ort. Das Ergebnis steht im Bericht
   der Phase davor. Ein größerer Umbau wird dem Nutzer kurz vorgeschlagen (Nutzen,
   Dauer, Risiko), weil er Zeit kostet und Risiko bringt.
4. **Umbau und neue Funktion nie zusammen:** Ein größerer Umbau ist ein eigener PR ohne
   neue Funktion; die Tests bleiben inhaltlich gleich und beweisen, dass sich nichts
   ändert.

Im Abgleich jedes Berichts nennt die Zeile `A-4.8`, was davon getan und was
vorgeschlagen wurde.

## 5. Aktuelle technische Marschrichtung (16.12.2026)

### 5.1 Weg B ist der entschiedene Entwicklungspfad

Der rein additive Weg B ist seit 15.12.2026 der entschiedene Entwicklungspfad
für „Aufgaben, Stunde, Verlauf“: neue Tabellen und Felder kommen dazu, alte
werden nicht umgedeutet, der vorhandene Sync (Nextcloud und WLAN) trägt sie,
ältere Geräte reichen Unbekanntes unverändert weiter. Produktiv wird er mit
Phase 6 der Roadmap (`qupil2-roadmap-aufgaben.md`).

Grundlage ist der Machbarkeitstest auf `experiment/additive-tasks-feasibility`
(Commit `704130c`, Bericht `docs/feasibility-additive-tasks-2026-12-14.md` auf
diesem Branch). Die dort offen gebliebenen Punkte sind in der Roadmap gelöst
(Feld-Herkunft und späte Altänderungen §5.1, Archivspalten E5) oder als Phase
eingeplant (Schülerheft und Rückmeldung Phase 4, Oberfläche Phase 3).

### 5.2 Das frühere Epoch-Projekt (historisch)

Vom 06. bis 14.12.2026 wurde ein schwererer Weg „A“ verfolgt: Epochen mit
Konsens, signierte Gerätezusagen, Common Base v2, eine harte Sync-Sperre,
koordinierte Updates und vier Datenbank-Stufen. Er wurde am 14.12.2026
eingefroren und am 15.12.2026 durch Weg B ersetzt, weil er viel Infrastruktur
ohne nutzbare Funktion erzeugte. Die Branches `feature/entwicklung`,
`feature/common-base-v2-protected`, `feature/m1-…` und `feature/m2-…` bleiben als
Archiv; einzelne Bausteine werden nur nach Roadmap §6 übernommen.

### 5.3 Unveränderte Freigabegrenzen

- `Schema::Version` bleibt produktiv 8, bis eine Schemaänderung ausdrücklich
  freigegeben wird.
- Keine automatische produktive Migration echter Daten.
- Keine Epoch-Aktivierung.
- Keine Änderung echter Nextcloud-Bestände.
- Keine Veröffentlichung oder TestFlight-Auslieferung ohne ausdrücklichen
  Auftrag. Der vom Nutzer eingerichtete Sammellauf
  (`qupil2-testflight-regeln.md`) ist dieser Auftrag für das, was auf
  `main` liegt; Builds von Hand nur auf ausdrückliche Ansage.
- Kein Blockieren gewöhnlicher lokaler Eingaben nur deshalb, weil ein anderes
  Gerät noch nicht aktualisiert ist. Neue Funktionen dürfen auf kompatible
  Geräte warten.
- Wochenlang offline arbeitende Geräte sind ein normaler Anwendungsfall; keine
  automatische Sicherheitsfreigabe nach 30 Tagen.
- Vor der ersten Berührung echter Daten durch eine neue Schema-/Aufgabenversion
  müssen die passenden Sicherungs- und Migrationsprüfungen umgesetzt sein.

## 6. Fachliche Quelle

Das fachliche Gesamtkonzept mit den Entscheidungen **D-01 bis D-36**
(`qupil-aufgaben-stunde-verlauf-gesamtkonzept.md`) ist maßgeblich und wird durch
diese Leitlinie nicht geändert. Fachlich offen ist nur **O-14** (Verbinden und
Trennen von Karten mit unterschiedlicher Einstellung „Aufgaben verwenden“); sie
wird vor Phase 7 der Roadmap gestellt. Wirft die Technik eine weitere
fachliche Frage auf, wird sie als offen benannt und dem Nutzer vorgelegt; es
wird keine Entscheidung erfunden.

## 7. AGENTS.md

Seit 15.12.2026 gibt es eine versionierte, kurze `AGENTS.md` im Projektstamm.
Sie verweist nur auf diese Leitlinie, die Roadmap und `.qupil-wissen/README.md`
und enthält keine eigenen Regeln. Eine frühere lokale Fassung (über
`.git/info/exclude` ausgeschlossen) ist damit ersetzt; liegt sie noch im
Arbeitsordner, wird sie vor dem nächsten `git pull` umbenannt, sonst bricht
Git das Holen ab.
