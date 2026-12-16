# Qupil 2 – Roadmap „Aufgaben, Stunde, Verlauf“

**Stand:** 15.12.2026 (Entscheidungen in §7.0).  
**Status:** Verbindlicher Arbeitsplan. Maßgeblich bleiben die Leitlinien (`qupil2-entwicklungsleitlinien.md`) und das fachliche Gesamtkonzept; diese Datei legt Reihenfolge, Architektur Weg B und Prüfstellen fest. Fortschritt wird nur in §9 („Stand“ je Phase) knapp nachgetragen, keine Chronik.

Geschrieben von Claude (Opus 5.5) nach Durchsicht aller Branches, der Doku in `.qupil-wissen`, des Machbarkeitstests und der Gespräche vom 14. und 15.12.2026.

Die fachliche Entscheidung steht. Umgesetzt wird das Gesamtkonzept D-01 bis D-36 auf dem additiven Weg B. Dieses Dokument beschreibt den Stand und den Weg dorthin. Es öffnet keine fachliche Entscheidung neu.

---

## 1. Kurzfassung

1. **Das Fundament ist besser als vor drei Tagen.**
   - Es gibt verbindliche Entwicklungsleitlinien mit fünf Sicherheitsgrenzen (S1–S5).
   - Ein ehrlicher Machbarkeitstest für Weg B liegt vor: 22 Fälle, mit Gegenproben, die einen Fehler gezielt rot machen.
   - Auf `feature/aufgaben-additiv` gibt es zwei nutzbare Meilensteine im Testmodus.
2. **Weg B trägt.** Zwei Punkte hat der Test als offen markiert: die Herkunft der Feld-Uhren und den Schutz vor späten Altänderungen. Beide lassen sich ohne neue Sync-Technik lösen (§5.1).
3. **Der Testmodus-Prototyp ist noch nicht das Zielmodell.** Er hat noch kein Speichern-und-Abschließen, keine Status, keine Übephasen und keine Rückmeldung, die an eine Runde gebunden ist. Er hält einen Abschluss je Tag fest, und das widerspricht D-06. Die Oberfläche ist brauchbar und wird weiterverwendet. Die Tabellen werden vor der produktiven Freigabe einmal endgültig festgelegt (Phase 2).
4. **Echte Daten sind derzeit sicher.**
   - Produktiv gilt weiter Schema 8.
   - Der letzte TestFlight-Build ist Nr. 63 vom 04.12.
   - Die Änderungen an Store und Datenbank auf `main` vom 06./07.12. sind noch auf keinem Gerät. Sie werden vor allem anderen geprüft und ausgeliefert (Phase 0).
5. **Roadmap:** acht Phasen.
   - Datensicherung zuerst und produktiv.
   - Dann wird das Datenmodell einmal festgelegt.
   - Lehrer-Oberfläche, Schüler-App, Archiv und Freischaltung folgen in Schritten, die man am Gerät sehen kann.
   - Etwa 22–30 Arbeitstage für den vollen Umfang des Konzepts.
   - Erste sichtbare Ergebnisse im Testmodus nach rund 1,5 Wochen, produktive Nutzung auf den eigenen Geräten nach etwa 4–5 Wochen.
6. **ECC:** Das Paket wird nicht geladen. Seine nützlichen Disziplinen stehen als feste, prüfbare Regeln in den Leitlinien §4.6, abgesichert durch Regelprüfung, Sanitizer-Lauf und Prüfschleife (§8, E7).

---

## 2. Was auf den Branches liegt

| Branch | Stand | Inhalt | Umgang |
|---|---|---|---|
| `main` | `739550a` (07.12.) | produktiver Code, Schema 8; Transaktionssicherheit im `Store`, geschützte V9-Testmigration | Grundlage; Leitlinien fehlen hier noch |
| `docs/entwicklungsleitlinien-2026-12-14` | `39dccb8` | Leitlinien, D-36 kartenbezogen ins Gesamtkonzept übernommen | nach `main` übernehmen (Phase 0) |
| `experiment/additive-tasks-feasibility` | `704130c` | Machbarkeitstest Weg B, `writeDerived`, versionsabhängige Schema-Suche | Erkenntnisse übernehmen, Branch als Nachweis erhalten |
| `feature/aufgaben-additiv` | `bf0a4a3` (15.12.) | Testmodus: dauerhafte Testdatenbank, Aufgaben mit Punkten (Schema 9 nur im Testpfad), Sortieren per Griff, „Stunde abschließen“ mit Verlaufskarte; 43 Dateien, +3.774 Zeilen | **Arbeitsbranch**, wird weitergeführt |
| `feature/entwicklung`, `feature/common-base-v2-protected`, `feature/m1-…`, `feature/m2-…` | 11.–13.12. | Epoch-Unterbau | eingefroren; einzelne Bausteine nur gezielt übernehmen (§6) |

**CI auf `feature/aufgaben-additiv`:**
- Mobile-Builds sind grün.
- Der Desktop-Lauf ist rot, aber nicht wegen des Codes: Unter Linux liefert das Paketarchiv von Microsoft beim `apt update` den Fehler 403. Das wird in Phase 0 behoben.
- Laut Doku waren die lokalen Läufe grün: `ctest` 7/7 und beide UI-Läufe je 81/81.

**Stichprobe zur Textauswahl:** Alle Eingabefelder der neuen Aufgabenoberfläche laufen über `InputField` und haben damit TextTouch. Die Regression vom November wiederholt sich hier also nicht.

---

## 3. Was fachlich entschieden ist

Maßgeblich ist das Gesamtkonzept `.qupil-wissen/themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md`: D-01 bis D-36, die Invarianten I-01 bis I-29 und die Akzeptanzfälle §7.1 bis §7.15.

**Kurz zusammengefasst:**
- **Aufgaben:** Hauptaufgaben bleiben über viele Stunden bestehen. Sie haben vier bewusst gesteuerte Zustände: geplant, aktiv, pausiert („bis etwa …“) und abgeschlossen. Ihre Punkte haben eigene Kennungen, sind einzeln abhakbar und können privat sein.
- **Vorbereiten und Stunde:**
  - „Vorbereiten“ bleibt beim Lehrer und ist ein Entwurf. „dran“ ist eine Absicht, keine Statusänderung.
  - „Speichern“ und „Stunde abschließen“ sind zwei verschiedene Aktionen (D-10).
  - Neue Aufgaben und Punkte werden erst beim Abschluss veröffentlicht (D-25).
  - Statusentscheidungen kommen vor der neuen Übephase (D-31).
- **Übephasen und Verlauf:**
  - Eine Übephase gilt je Karte und entsteht durch einen Abschluss, nicht durch eine Kalenderwoche (D-11, D-26).
  - Die Historie bleibt auch bei Korrekturen erhalten (D-13).
  - Die kompakten Rückmeldungsbalken zeigen Übephasen, keine Wochen (D-18).
- **Karten und Gruppen:**
  - Unterrichtsbereich und -karte (D-30) mit verbindbaren Terminen (D-07).
  - Gruppen verbinden eine gemeinsame Vergabe mit individuellem Stand. Abwesende Schüler bekommen die Aufgaben trotzdem (D-12).
- **Lehrertypen:**
  - „Aufgaben verwenden“ wird je Karte eingestellt, eine Kopplung hat Vorrang (D-36).
  - Die reine Notizführung bleibt wie bisher (D-28, Akzeptanzfall Paul §7.3).
  - Freie Notizen sind normal, „Nur für mich“ ist ausdrücklich privat (D-35).
- **Schüler-App:** Die Hauptansicht heißt „Das läuft“, getrennt nach Karte (D-15). „Geübt/Klappt“ gilt je Aufgabe und Übephase.
- **Archiv:** Das Archiv ist vollständig, es gibt zwei PDF-Fassungen ohne zweiten Exportknopf (D-23, D-29, D-34). Schlägt das Archiv fehl, wird nicht gelöscht. „Entkopplung ausstehend“ ist ein eigener Zustand (D-33).

**Detailfragen:** O-16/O-16a und O-17 sind am 15.12.2026 entschieden (§7.0). Offen ist nur noch O-14 (Verbinden oder Trennen von Karten mit unterschiedlicher Einstellung); sie wird vor Phase 7 gestellt.

**Was verworfen wurde:**
- Epochen mit Konsens, signierte Gerätezusagen, Quarantäne, Leases, Common Base v2, Re-Origining und Trust-Anchor
- der harte Umstieg mit koordinierten Updates
- eine globale statt kartenbezogene Einstellung

Das steht so in den Leitlinien §5.2 und im README von `.qupil-wissen`.

---

## 4. Was der Testmodus-Prototyp schon kann – und was zum Zielmodell fehlt

**Vorhanden auf `feature/aufgaben-additiv`, nur im isolierten Testmodus:**
- Die Testdatenbank `testmode/qupil.db` bleibt dauerhaft erhalten. Sie lässt sich bewusst zurücksetzen, und eine beschädigte Datei wird gemeldet, nicht gelöscht.
- Aufgaben mit Punkten: Häkchen, privat, Sortieren per Griff, Bearbeiten im wiederverwendeten Aufgabenfenster aus dem Probierstand
- „Stunde abschließen“ hält eine unveränderliche Momentaufnahme fest, darunter steht die Karte „Unterrichtsverlauf“.
- Tests: `tst_testmode`, der UI-Fall `practice-tasks` (Handy und breit) und eine Neustart-Phase

**Zum Zielmodell fehlt:**

| Bereich | Prototyp | Zielmodell (Konzept) |
|---|---|---|
| Stunde | `practice_lesson` mit einer Momentaufnahme je Karte und Tag | eigene Stunde mit zufälliger ID (D-06); Abschluss als Kette unveränderlicher Datensätze (S3) |
| Speichern/Abschließen | nur Abschließen | „Speichern“ als Entwurf und „Stunde abschließen“ als Veröffentlichung (D-10, D-25, D-27) |
| Aufgabenzustand | `closed`-Text | geplant/aktiv/pausiert mit „bis etwa“/abgeschlossen (D-02, D-20) |
| Veröffentlichung | keine | neue Punkte sind bis zum Abschluss Entwurf (D-05, D-25) |
| Übephasen/Rückmeldung | keine | Runde = Abschluss mit neuer Vergabe; „Geübt/Klappt“ je Aufgabe und Runde (D-11, D-18) |
| Karte | `membership_id` | Karte = Mitgliedschaft; verbundene Termine über `shared_key`; Einstellung je Karte (D-07, D-30, D-36) |
| Gruppen | keine | Kopien je Schüler mit `group_key`, individuelle Häkchen (D-12, D-26) |
| Notiz-Privatheit | – | Notizen normal oder „Nur für mich“ (D-35) |
| Schüler-App | – | `heft2.qupil` „Das läuft“; `heft.qupil` als Abbild für alte Apps |
| Produktiv | nein | additive Schema-Stufe mit Freischaltung (§5) |

Die Oberfläche (Karten, Griff, Aufgabenfenster, Verlauf) bleibt erhalten und wird an das Zielmodell angebunden. Neu gebaut werden nur die Tabellen und die Logik dahinter. Weil es nur der Testmodus ist, ist das jetzt noch billig. Nach der produktiven Freigabe wäre jede Änderung eine weitere Schema-Stufe.

---

## 5. Architektur Weg B – die verbindliche Fassung

### 5.1 Die zwei offenen Punkte aus dem Machbarkeitstest

**Punkt 1 – Feld-Herkunft:** Bei gleicher Uhr und verschiedenen ursprünglichen Geräten liefen die übernommenen Fassungen auseinander. Der Grund ist eine Inkonsistenz: Lokal trug der Feldstempel das ursprüngliche Gerät, die versendete Änderung aber das importierende Gerät.

*Lösung:* Ursprüngliche Uhrzeit, aber **überall die Kennung des importierenden Geräts**, im lokalen Stempel wie in der versendeten Änderung. Dann laufen alle Geräte garantiert zusammen, weil alle dieselben Paare aus Zeit und Gerät vergleichen. Das Ergebnis entspricht dem heutigen Sync („neuerer Wert gewinnt“). Abweichen kann es nur bei exakt gleichem hybridem Zeitstempel. Das kommt praktisch nur bei derselben ursprünglichen Änderung vor, und dann ist auch der Wert gleich.

Damit braucht es kein Herkunftsfeld und keinen Merge-Hook. Die Kategorie ist **„bewusst akzeptiert“** (Leitlinien §3). Der Gegenbeispiel-Test bleibt erhalten und prüft künftig die Konvergenz statt der exakten Herkunft.

**Punkt 2 – späte Altänderungen:** Ein Gerät, das schon Schema 9 hat, dessen Freischaltung aber noch nicht gilt, ändert offline noch eine alte Aufgabe. Diese Änderung kommt erst nach der Umstellung bei den anderen an.

*Lösung:* Die Änderung wird nach derselben Regel übernommen wie jede andere: die neuere Änderung gewinnt, je Feld. Liegt die Altänderung zeitlich hinter einer Bearbeitung in der neuen Oberfläche, gewinnt sie, denn sie ist die spätere menschliche Eingabe. Liegt sie davor, verliert sie.

Neu ist nur, dass das sichtbar wird. Das synchronisierte Kennzeichen `edited` an der neuen Aufgabe sorgt bei jeder solchen Übernahme für einen Hinweis an der Aufgabe: „Auf Gerät X wurde nach der Umstellung noch die alte Fassung geändert“, mit beiden Werten.

Nichts geht still verloren:
- Der alte Datensatz bleibt unverändert.
- Das Änderungsprotokoll behält jeden Wert.
- Die abgeschlossenen Stunden sind unveränderlich und davon gar nicht betroffen.

**Ergänzende Regel:** Sobald die Freischaltung auf einem Gerät gilt, kann man dort alte Aufgaben nicht mehr bearbeiten. Das Zeitfenster für Altänderungen sind also nur Geräte, die ihre Freischaltung noch nicht erfahren haben.

Diese Lösung ist kleiner als beide Varianten aus dem Bericht und erfüllt S1–S5. Bei der Freigabe von Phase 2 muss sie bestätigt werden (Entscheidung E1).

### 5.2 Regeln für alle Geräte und Versionen

- **Nur ergänzen, nie umdeuten:**
  - Neue Tabellen und Felder werden mit Versionsangabe angelegt (`FieldDef.version`, `EntityDef.version`). Diese Felder gibt es auf dem Feature-Branch schon.
  - Alte Tabellen werden nicht umgeschrieben.
  - `SyncFormat` bleibt unverändert: Ein neues Format würde alte Geräte aussperren, denn `FolderSync` meldet dann „Outdated“.
- **Archivfelder als normale versionierte Felder:** `student_archive.internal_content` und `format_version` werden wie alle anderen Felder geführt, statt über den Sonderweg `v9Columns`. Dann übernimmt auch `catchUp()` sie. Das war Befund „A – rot“ im Machbarkeitstest.
- **Nextcloud und WLAN parallel:** Beide liefern in `Store::applyRemote()`. Für beide gelten also dieselben Regeln, und es braucht keine eigenen Transportwege. Die Gerätedatei schreibt `FolderSync` erst nach dem Hochladen der Änderungen (Zeilen ~394 → ~402). Meldet ein Gerät dort die neue Version, liegen alle seine früheren Änderungen also schon bereit.
- **Freischaltung `tasksV2Ready()`:**
  - Sie gilt, wenn jedes bekannte, nicht ausdrücklich entfernte Gerät die neue Version meldet, über die Gerätedateien und über `about.schema` per WLAN.
  - Es gibt keine automatische Ausnahme nach 30 Tagen.
  - Bis dahin bleibt die bisherige Bedienung, und ein Hinweis nennt das Gerät, auf das gewartet wird. Normale Eingaben werden nie blockiert.
- **Übernahme der Beta-Aufgaben:**
  - Feste IDs (UUIDv5) machen die Übernahme wiederholbar.
  - Die Übernahme läuft einmal je Gerät bei der Freischaltung, in einer Transaktion, mit der Regel aus §5.1.
  - Das Werkzeug `Store::writeDerived` aus dem Experiment wird übernommen und angepasst.
- **Abschluss-Kette (S3):**
  - `lesson_close` ist nach dem Anlegen unveränderlich. Der Store verweigert Updates, und ein Grabstein ist nur bei einer ausdrücklichen Auswahl erlaubt.
  - Jeder Abschluss hat Vorgänger. Gibt es zwei Enden, ist das ein Konflikt: Beide bleiben erhalten und werden angezeigt, veröffentlicht wird der letzte unbestrittene Stand.
  - Eine Korrektur ist ein neuer Abschluss ohne neue Runde.
  - Die Vorgänger werden auf Zyklen und Duplikate geprüft.
- **Schüler-Dateien (S4):**
  - `heft2.qupil` und das Abbild `heft.qupil` entstehen nur aus dem öffentlichen Stand des geltenden Abschlusses.
  - Private Inhalte werden schon beim Schreiben herausgefiltert.
  - Ein automatischer Test vergleicht beide Dateien mit Markierungen, die nur privat vorkommen.
- **Cloud-Fehler (S5):** Fehlende, beschädigte oder neuere Dateien in der Cloud führen nie zum Löschen oder Ersetzen lokaler Daten. Dazu gibt es einen eigenen Test.
- **Datenbank-Umstellung (S2):**
  1. vorher ein Bestandsbericht (Zahlen, Datumsbereiche, Prüfsummen ohne Inhalte) und eine geprüfte Sicherung
  2. die Umstellung in einer Transaktion
  3. danach ein zweiter Bestandsbericht: Alte Tabellen müssen gleich geblieben sein, sonst wird zurückgerollt
  4. Probelauf an einer Kopie
- **Zweite Programminstanz:** Eine Sperrdatei (`QLockFile`) verhindert sie, nach dem Prinzip von `V9RecoveryLock`.
- **Ältere Kopie auf neueren Daten:** Das bestehende Verhalten (`qupil2-aeltere-kopie.md`) bleibt. Eine ältere App öffnet eine neuere Datenbank nicht und zeigt „Hier läuft eine ältere Qupil-Version“. Auswahlpunkte, die die Daten ersetzen würden, liegen hinter „Andere Möglichkeiten anzeigen“. In Phase 6 wird das mit der echten Version 9 noch einmal geprüft.

### 5.3 Datenmodell (wird in Phase 2 endgültig festgelegt)

Ein Vorschlag, der aus dem Experiment und dem Prototyp zusammengeführt ist. Die genauen Feldnamen werden in Phase 2 festgelegt und getestet.

| Tabelle/Feld | Zweck |
|---|---|
| `practice_task` | Hauptaufgabe: Karte (`membership_id`), `group_key`, Titel, Art, Zustand, `paused_until`, Position, privat, `piece_id` (D-14), `edited`, `source_task_id` |
| `task_point` | Punkt: Aufgabe, Text, Position, erledigt am, privat, `published_in` (leer = Entwurf, D-05/D-25) |
| `lesson_entry` | konkrete Stunde: zufällige ID, Karte, Datum, Vorbereitung (Entwurf), „dran“-Liste, Verweis auf Notiz/Planung |
| `lesson_close` | unveränderlicher Abschluss: Stunde, Vorgänger, Art (Abschluss/Korrektur/Auswahl), öffentlicher und interner Stand, `new_round` |
| `membership.tasks_enabled` | „Aufgaben verwenden“ je Karte (D-36); gemeinsam geführte Termine (`shared_key`) bekommen denselben Wert |
| `note.visibility` | normal / „Nur für mich“ (D-35) |
| `student_archive.internal_content`, `format_version` | vollständiges internes Archiv (D-29), als normale versionierte Felder |
| Rückmeldung | in der vorhandenen Rückmeldedatei, zusätzlich mit Runde (= ID des Abschlusses) |

---

## 6. Bausteine aus dem eingefrorenen Epoch-Projekt

Übernommen wird nur, was ein konkretes Ziel aus §5 erfüllt. Die Auswahl folgt der Empfehlung des Machbarkeitstests.

- **Übernehmen:**
  - das Prinzip von `V9RecoveryLock`, umbenannt als allgemeiner Instanzschutz
  - den Kern von `LegacyFixture` und den Altdaten-Testwegen, soweit noch nicht auf `main`
  - den Archiv-Langzeittest
  - Teile von `V8MigrationArchive` als Vorbild für die geprüfte Sicherung, angepasst an ergänzende Schemata
- **Nicht übernehmen:** `V9Migration`, `V9Baseline`, `Epoch*`, `Cutover*`, den V9-Sync-Worker, Common Base v2 und `LegacySyncGuard`. Die Freischaltung ersetzt die Sperre.

---

## 7. Entscheidungen

### 7.0 Getroffen am 15.12.2026

| Nr. | Situation | Entscheidung |
|---|---|---|
| E6 | Wer baut die Funktion? | **Nur Claude baut.** OpenCode pausiert für diese Funktion und schreibt nicht auf dieselben Branches. Der Prüfchat prüft an den drei Prüfstellen (§8). |
| E1 | Das iPad ist umgestellt und hat eine Beta-Aufgabe in eine neue Aufgabe mit Punkten umgewandelt. Danach ändert ein altes Gerät noch den Hinweis der Beta-Aufgabe und synchronisiert. | **Die neueste Änderung gewinnt, dazu ein Hinweis.** Ist die Änderung am alten Gerät später als die letzte Änderung an der neuen Aufgabe, wird sie übernommen, sonst nicht. An der Aufgabe erscheint ein Hinweis mit beiden Fassungen. Technisch wie in §5.1. |
| E2 (O-17) | Mit welchem Wert startet „Aufgaben verwenden“ nach der Umstellung? | **Überall Ein.** Ein einmaliger Hinweis erklärt, dass die Aufgaben je Unterrichtskarte abschaltbar sind. Im Hinweis gibt es den Knopf „Bei allen nicht gekoppelten Karten ausschalten“. Denselben Einmal-Knopf (eine Aktion, kein Schalter) gibt es dauerhaft in den Einstellungen. Bei gekoppelten Schülern bleibt die Aufgabenführung nach D-36 immer aktiv; der Hinweis und der Knopf betreffen sie nicht. Bestehende Notizen bleiben „normal“ (D-35), Beta-Aufgaben werden zu aktiven Aufgaben mit veröffentlichten Punkten, Beta-Rückmeldungen bleiben Rohdaten (E-03). |
| E4 (O-16/O-16a) | Eine Gruppenkarte steht auf „Aus“, ein Mitglied ist gekoppelt, die anderen nicht. | **Aufgaben bleiben sichtbar, mit Hinweis** „aktiv wegen Kopplung (N Mitglieder)“. Neue Runden bekommt nur, wessen Aufgabenführung aktiv ist (D-26). Technisch: Veröffentlichung und Runde je Mitglied getrennt (O-16a). |
| E5 | Welche Schema-Nummer? | Technisch entschieden: Aufgabenmodell und Archivfelder gemeinsam als produktive Version 9. |

Noch offen, wird vor Phase 7 als Frage zum Ablauf gestellt: **E3 (O-14)**, Verbinden von zwei Karten mit unterschiedlicher Einstellung.

| E7 | Welche ECC-Skills werden übernommen? | Technisch entschieden: Kein ECC-Paket wird installiert. Übernommen sind die Testpraxis aus `cpp-testing` (Regel 2), eine eigene Checkliste S1–S5 statt `security-review` (dessen Inhalt Web-Angriffe behandelt), etwa zehn C++-Punkte aus `cpp-coding-standards` und ein Sanitizer-Lauf in der CI. `search-first` steckt in Regel 1; `coding-standards`, `context-and-decisions`, `context-budget` und `strategic-compact` entfallen. |

**Form künftiger Fragen:** als Situation aus dem Unterricht oder der App, mit Varianten A/B/C und einer Empfehlung. Verständlich ohne Technikwissen. Die Entscheidung kommt danach in die Dokumente.

### 7.1 Ursprüngliche Vorschläge (zur Nachvollziehbarkeit)

Jeweils mit Vorschlag. Diese Entscheidungen legen nur Lücken fest, sie öffnen nichts neu.

- **E1 – Herkunft und späte Altänderungen:** wie §5.1, also importierendes Gerät, neuere Änderung gewinnt und ein sichtbarer Hinweis.
- **E2 – O-17, Anfangswerte bei der Umstellung:**
  - Karten mit gekoppeltem Schüler oder vorhandenen Beta-Aufgaben bekommen „Aufgaben verwenden: Ein“, alle anderen „Aus“. Wer nur Notizen führt, merkt so von der Umstellung nichts.
  - Beta-Aufgaben werden zu aktiven Aufgaben, ihre Hinweiszeilen zu veröffentlichten Punkten.
  - Bestehende Notizen bleiben „normal“ (D-35).
  - Die Rückmeldungen aus der Beta bleiben Rohdaten, die nächste Runde beginnt frisch (E-03).
- **E3 – O-14, Verbinden von Karten mit unterschiedlicher Einstellung:** Beim Verbinden fragt Qupil, welche Einstellung gelten soll. Vorgeschlagen ist „Ein“, wenn eine der beiden Karten „Ein“ ist. Beim Trennen behalten beide Karten den bisherigen Wert.
- **E4 – O-16/O-16a, gemischt gekoppelte Gruppe auf einer Aus-Karte:** Die Aufgabenoberfläche der Gruppe bleibt sichtbar, mit dem Hinweis „aktiv wegen Kopplung von N Mitgliedern“. Bei der Veröffentlichung bekommen nur Mitglieder mit aktiver Aufgabenführung eine neue Runde, wie in D-26 beschrieben.
- **E5 – Schema-Nummer:** Aufgabenmodell und Archivfelder kommen zusammen in eine produktive Version 9. Der bisherige V9-Testpfad auf `main` wird dafür umgebaut. Alte Testmodus-Datenbanken werden wie bisher als inkompatibel gemeldet und bewusst zurückgesetzt.
- **E6 – Rollen:**
  - Claude (Opus 5.5) wird der ausführende Agent für diese Funktion.
  - OpenCode schreibt in dieser Zeit nicht parallel auf dieselben Branches, weil das Konflikte erzeugt und doppelte Arbeit macht.
  - Der Prüfchat prüft gezielt an drei Stellen (§8).
  - Die Leitlinien (§4.1) werden entsprechend angepasst.

---

## 8. Qualität: wie Regressionen und Datenfehler verhindert werden

**Zur Frage, ob ich mir diese Komplexität zutraue:**

Ja, unter den folgenden Bedingungen. Die Regression vom November war kein Mangel an Tiefe, sondern ein Prozessfehler. Eine bekannte, feste Regel (TextTouch an allen Textfeldern) wurde bei einer Änderung nicht geprüft. Die Antwort darauf ist deshalb Mechanik, nicht mehr Vorsicht.

**Feste Arbeitsweise:** Die fünf Regeln, die Checkliste S1–S5 und die Prüfberichte stehen verbindlich in den Leitlinien §4.6 und §4.7. Mechanisch abgesichert durch:
- `tools/dev/check-rules.py` (CTest `rules`, CI-Job „Project rules“): TextTouch an Textfeldern der Lehrer-App, `Schema::Version` 8 und `SyncFormat::Version` 2 bis zur Freigabe, Warnung bei `src/core` ohne Test
- CI-Job „Sanitizers (Linux)“: die Datentests mit AddressSanitizer und UBSan
- `tools/dev/check-all.sh`: die lokale Prüfschleife
- `.github/pull_request_template.md`: Auswirkung, Grenzen, Nachweise

**Drei Prüfstellen für den unabhängigen Prüfchat**, jeweils mit Prüfbericht nach Leitlinien §4.7 und den Kategorien Blocker / später / akzeptiert:
1. das endgültige Datenmodell und die Kernlogik (nach Phase 2)
2. Schüler-Dateien, Rückmeldung und Privatheit (nach Phase 4)
3. Umstellung, Freischaltung und Übernahme (vor Phase 6)

**Am Gerät** wird an festen Punkten geprüft:
- Testmodus-Builds nach Phase 3 und 4
- der Probelauf mit einer Kopie der echten Daten in Phase 6
- danach die eigenen Geräte, erst dann die Tester

---

## 9. Roadmap

Ein Arbeitstag heißt ein Tag Arbeit mit Claude einschließlich automatischer Tests. Die Prüfung am Gerät und Wartezeiten bei Apple oder GitHub kommen dazu.

Bis Phase 6 bleiben echte Daten auf Schema 8. Was davor ausgeliefert wird, betrifft entweder nur den isolierten Testmodus oder ist reine Datensicherung.

### Phase 0 – Aufräumen und Grundlage (½–1 Tag)
- Leitlinien und D-36 nach `main` übernehmen, die Rollen nach E6 anpassen.
- Die Änderungen auf `main` vom 06./07.12. (Store-Transaktionen, Codec, V9-Testpfad) gezielt prüfen. Sie sollen mit dem nächsten Sammelbuild auf die Geräte, als Grundlage für alles Weitere.
- Den CI-Fehler bei Linux beheben (Paketquelle von Microsoft vor `apt update` entfernen oder deaktivieren).
- Die Regeltests aus §8 und die Vorlage für die Auswirkungsprüfung anlegen.

**Ergebnis:** CI grün, die Regeln stehen im Repo, `main` ist auf einem geprüften Build.

**Stand 15.12.2026:** umgesetzt auf `chore/phase-0` (Leitlinien, Regeln, Prüfskripte, CI-Fix, Roadmap). Prüfbericht zu den Änderungen vom 06./07.12.: `.qupil-wissen/pruefberichte/2026-12-15-main-datenbank-0607.md`. Übernahme nach `main` nach Freigabe des Regeltexts.

### Phase 1 – Datensicherung, produktiv (2–3 Tage)
- Bestandsbericht als Funktion und geprüfte Sicherung mit Gegenprobe (`integrity_check`, Datei nur lesend öffnen, Zahlen vergleichen)
- Instanzschutz per Sperrdatei
- Schülerarchiv vervollständigen: Aufgaben, Planungen, Fragen, Vorspiele, Leihdaten (D-29). Gelöscht wird nur, wenn das Archiv gespeichert und zurückgelesen ist.
- Test für S5 (Cloud-Fehler löschen nichts)
- Altdaten-Testwege A und B mit `LegacyFixture`

**Ergebnis:** Die echten Daten sind schon vor jeder Umstellung besser geschützt. Das kann über den Sammelbuild ausgeliefert werden. Betroffene Grenzen: S1, S2, S5.

### Phase 2 – Endgültiges Datenmodell und Kernlogik (3–4 Tage)
- Tabellen nach §5.3 im Schema-9-Testpfad, den Prototyp umbauen
- Archivfelder als normale versionierte Felder
- Kernlogik im `DataService`:
  - Speichern als Entwurf, Abschließen mit Veröffentlichung, Statusentscheidungen vor der Übephase
  - Runde = Abschluss mit neuer Vergabe
  - Korrektur, Konflikt und Auswahl in der Abschluss-Kette
  - Karteneinstellung mit Vorrang der Kopplung
- Die Akzeptanzfälle §7.1 bis §7.15 werden zu Kern-Tests (Jonas, Mia, Paul, Montag/Donnerstag, Emma, Datumskorrektur, Vertraulichkeit, Korrektur, Pause, Karte Aus/Ein).
- Vorhandene Tests weiterverwenden:
  - aus `experiment/additive-tasks-feasibility` die 22 Fälle A–F als Abnahmetests, angebunden an den echten Code; die zwei roten Fälle werden zu Nachweisen der Lösung aus §5.1 und der Archivfelder
  - aus `feature/aufgaben-additiv` die Testmodus-Tests (Neustart, beschädigte und unpassende Testdatenbank, Unberührtheit echter Daten) unverändert, Reihenfolge und Schema-Abgrenzung angepasst; der Test zum Stundenabschluss wird für `lesson_entry`/`lesson_close` neu geschrieben

**Ergebnis:** Das Datenmodell ist festgelegt und durch die Akzeptanzfälle belegt. Danach folgt **Prüfstelle 1**. Betroffene Grenzen: S3, S4.

### Phase 3 – Lehrer-Oberfläche, Einzelunterricht (4–6 Tage), im Testmodus
- „+ Stunde“ und „Vorbereiten“ mit laufenden Aufgaben, „dran“ und leeren Eingabefeldern (D-16, D-17)
- „Speichern“ und „Stunde abschließen“ getrennt, mit dezentem Hinweis bei vergessenem Abschluss
- Zustände der Aufgabe: Pausieren „bis etwa“, Wiederaufnehmen, „Pause vorbei“ (D-20); Abschließen einer Aufgabe
- Unterrichtsverlauf mit kompakter Ansicht, Rückmeldungsbalken je Übephase und Korrektur
- „Aufgaben verwenden“ in den Karteneinstellungen; der Ablauf mit reiner Notizführung (Paul) bleibt unverändert
- Notizen mit „Nur für mich“ (D-35)
- Die bestehende Planung einbinden (D-28)
- Probierstand und Prototyp-Oberfläche wiederverwenden, nichts doppelt bauen
- UI-Fälle für jeden Ablauf

**Ergebnis:** Im Testmodus lässt sich der ganze Lehrerablauf am iPad ausprobieren, auch für die Kollegen über den Testmodus-Build. Erstes Ausliefern nach rund 1,5 Wochen ab Start.

### Phase 4 – Schüler-App „Das läuft“ und Rückmeldung (3–4 Tage)
- `heft2.qupil`: je Karte die laufenden Aufgaben mit öffentlichen Punkten, Runde und „Geübt/Klappt“; pausierte und abgeschlossene Aufgaben nachrangig (D-15)
- Abbild `heft.qupil` für alte Schüler-Apps
- Die neue App liest `heft2` und fällt sonst auf `heft` zurück.
- Rückmeldung mit Runde; alte und späte Antworten werden keiner falschen Runde zugeordnet.
- Kopplung im Testmodus mit den vorhandenen Testskripten der Schüler-App

**Ergebnis:** Lehrer- und Schüler-App spielen im Testmodus zusammen. Danach folgt **Prüfstelle 2**. Betroffene Grenze: S4.

### Phase 5 – Archiv, PDF, Löschschutz für die neuen Daten (2–3 Tage)
- Das interne Archiv enthält Aufgaben, Punkte, Abschlüsse, Rückmeldungen und Fragen (D-23, D-29).
- Zwei PDF-Fassungen im bestehenden Export (D-34), mit Kennzeichnung der Privatfassung
- „Entkopplung ausstehend“ mit späterem neuem Versuch (D-33)

**Ergebnis:** Ein Schüler kann mit dem neuen Verlauf gefahrlos archiviert und gelöscht werden. Betroffene Grenzen: S1, S4.

### Phase 6 – Produktive Freigabe und Übergang (4–6 Tage plus Kalenderzeit)
- Schema 9 produktiv mit Bestandsbericht vorher und nachher sowie Rückrollen bei Abweichung
- Freischaltung `tasksV2Ready()` mit Hinweis „wartet auf …“ und „Gerät entfernen“
- Übernahme der Beta-Aufgaben nach E1/E2; alte Aufgaben auf freigeschalteten Geräten nur noch lesbar; Hinweis bei späten Altänderungen
- Tests mit zwei und drei Geräten im echten Nextcloud-Testordner und über WLAN, dabei auch ein echtes **altes** Build (Nr. 63 oder Nightly) als Altgerät
- Probelauf an einer Kopie der echten iPad-Daten; erst danach die Umstellung
- Davor **Prüfstelle 3**
- Reihenfolge der Auslieferung: zuerst die eigenen Geräte, nach einigen Tagen Nutzung die Tester. Bei der Übernahme gilt die Sammelbuild-Regel.

**Ergebnis:** Die Aufgaben laufen produktiv auf den eigenen Geräten, die Zehn-Jahres-Daten sind unverändert. Etwa 4–5 Wochen nach Start. Betroffene Grenzen: S1–S5.

### Phase 7 – Gruppen und verbundene Karten (3–4 Tage), ohne Schema-Änderung
- Gruppenaufgaben als Kopien je Schüler: „für alle“ ändern, individuelle Häkchen und Abweichungen, Abwesende (D-12, D-26)
- Verbinden und Trennen von Karten mit E3
- Gemischt gekoppelte Gruppen nach E4
- Werk-Verknüpfung (D-14)

**Ergebnis:** Der volle Umfang des Konzepts ist erreicht. Das Datenmodell enthält das alles schon seit Phase 2, deshalb ist hier keine weitere Umstellung nötig.

### Phase 8 – Bereit für mehr Nutzer (1–2 Tage plus Kalenderzeit)
- Kompatibilitätsregel in die Leitlinien:
  - Jede künftige Schema-Stufe ist ergänzend.
  - Jede hat einen Test für `catchUp` und eine Freischaltung, wenn die Oberfläche davon abhängt.
  - Das Sync-Format bleibt eingefroren.
- Fehlermeldungen und Hinweise verständlich machen, zum Beispiel „Älteres Qupil auf Gerät X“.
- Testtexte für TestFlight, Store-Texte und Hilfe aktualisieren.

**Ergebnis:** Weitere Lehrkräfte können ohne Begleitung umsteigen, auch mit gemischten App-Versionen.

### Übersicht

| Phase | Arbeitstage | sichtbar für |
|---|---|---|
| 0 Aufräumen | ½–1 | – |
| 1 Datensicherung | 2–3 | alle (unsichtbar, schützt) |
| 2 Datenmodell, Kernlogik | 3–4 | – (Tests) |
| 3 Lehrer-Oberfläche | 4–6 | Testmodus |
| 4 Schüler-App | 3–4 | Testmodus |
| 5 Archiv, PDF | 2–3 | Testmodus |
| 6 Produktive Freigabe | 4–6 | eigene Geräte, dann Tester |
| 7 Gruppen, Karten | 3–4 | alle |
| 8 Mehr Nutzer | 1–2 | alle |
| **Summe** | **22½–33**, realistisch **22–30** | |

**Ehrliche Einordnung:**
- Das ist mehr als meine 9½–12 Tage vom 14.12. Die damalige Zahl galt für einen schlanken Kern: Einzelunterricht, ein Knopf, keine Gruppen, keine PDF-Fassungen. Jetzt umgesetzt wird der volle Umfang D-01 bis D-36 einschließlich Gruppen, Karten, D-35 und D-33.
- Der Machbarkeitstest kam für einen kleineren Umfang auf 95–170 Stunden.
- Kalenderzeit mit Prüfungen am Gerät: etwa 6–8 Wochen.
- Mit einer Verkürzung beginne ich nicht. Wenn es schneller gehen soll, ist der sinnvollste Hebel, Phase 7 nach die erste Nutzung zu legen. Das ist schon so eingeplant.

---

## 10. Offene Punkte

- E3 (O-14) vor Phase 7 als Frage zum Ablauf stellen.
- Nach Phase 0: die Änderungen vom 06./07.12. mit dem nächsten Sammelbuild ausliefern (nur auf ausdrückliche Ansage).
