# Qupil 2 – Roadmap „Aufgaben, Stunde, Verlauf“

**Stand:** 16.12.2026 (Entscheidungen in §7.0, Verhältnis zu anderen Dokumenten in §11).  
**Status:** Verbindlicher Arbeitsplan. Maßgeblich bleiben die Leitlinien (`qupil2-entwicklungsleitlinien.md`) und das fachliche Gesamtkonzept; diese Datei legt Reihenfolge, Architektur Weg B und Prüfstellen fest. Fortschritt wird nur in §9 („Stand“ je Phase) knapp nachgetragen, keine Chronik.

Geschrieben von Claude (Opus 5.5) nach Durchsicht aller Branches, der Doku in `.qupil-wissen`, des Machbarkeitstests und der Gespräche vom 14. und 15.12.2026.

Die fachliche Entscheidung steht. Umgesetzt wird das Gesamtkonzept D-01 bis D-36 auf dem additiven Weg B. Dieses Dokument beschreibt den Stand und den Weg dorthin. Es öffnet keine fachliche Entscheidung neu.

---

## 1. Kurzfassung

1. **Ziel:** das Gesamtkonzept „Aufgaben, Stunde, Verlauf“ (D-01 bis D-36) vollständig umsetzen, auf dem rein additiven Weg B (§5). Fachliche Entscheidungen werden dabei nicht neu geöffnet; die Technik folgt ihnen.
2. **Echte Daten bleiben bis Phase 6 auf Schema 8.** Zuerst kommt die Datensicherung (Phase 1, Einzelheiten in `qupil2-datenbewahrung.md`). Erst Phase 6 stellt die echten Daten auf Schema 9 um, mit Sicherung, Probelauf und ausdrücklicher Freigabe.
3. **Prototyp:** Auf `feature/aufgaben-additiv` gibt es einen Testmodus mit Aufgaben, Punkten und Stundenabschluss. Seine Oberfläche wird weiterverwendet; seine Tabellen werden in Phase 2 durch das Zielmodell ersetzt (§4).
4. **Umfang:** etwa 22–30 Arbeitstage für den vollen Umfang, 6–8 Wochen Kalenderzeit mit Gerätetests. Erste Ergebnisse im Testmodus nach rund 1,5 Wochen, produktive Nutzung auf den eigenen Geräten nach etwa 4–5 Wochen.
5. **Qualität:** feste Arbeitsweise und Prüfberichte nach Leitlinien §4.6/§4.7; drei Prüfstellen für den unabhängigen Reviewer (§8).

---

## 2. Branches (Stand 16.12.2026)

| Branch | Inhalt | Umgang |
|---|---|---|
| `main` | produktiver Code, Schema 8; seit Phase 0 mit Leitlinien, Regelprüfung und Roadmap | Grundlage |
| `feature/aufgaben-additiv` | Testmodus-Prototyp: dauerhafte Testdatenbank, Aufgaben mit Punkten (Schema 9 nur im Testpfad), Sortieren per Griff, „Stunde abschließen“ mit Verlaufskarte | Arbeitsbranch; wird in Phase 2 auf das Zielmodell umgebaut |
| `experiment/additive-tasks-feasibility` | Machbarkeitstest Weg B (22 Fälle), Bericht `docs/feasibility-additive-tasks-2026-12-14.md` | bleibt als Nachweis; die Fälle werden in Phase 2 Abnahmetests |
| `feature/entwicklung`, `feature/common-base-v2-protected`, `feature/m1-…`, `feature/m2-…` | eingefrorener Epoch-Unterbau | nur einzelne Bausteine nach §6 |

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
- der harte Umstieg mit koordinierten Updates, eine harte Sync-Sperre und vier Datenbank-Stufen V9–V12
- eine globale statt kartenbezogene Einstellung

Kurz begründet in Leitlinien §5.2 und §11 dieser Roadmap.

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
| Karte | `membership_id` | eigene Unterrichtskarte mit stabiler ID und genau einer Einstellung; Termine (Mitgliedschaften) verweisen auf ihre Karte; das bestehende Verbinden über `shared_key` bleibt (D-07, D-30, D-36) |
| Gruppen | keine | individuelle Kopien je Schüler mit `group_key`; gruppenweite und individuelle Änderungen unterscheidbar (D-12, D-26) |
| Notiz-Privatheit | – | Notizen normal oder „Nur für mich“ (D-35) |
| Schüler-App | – | `heft2.qupil` „Das läuft“; `heft.qupil` als Abbild für alte Apps |
| Produktiv | nein | additive Schema-Stufe mit Freischaltung (§5) |

Aus dem Probierstand („Neue Idee ausprobieren“) und dem Prototyp werden **nicht** übernommen, was das Gesamtkonzept verworfen hat: „Alle abhaken“ (D-03), das automatische Schloss beim Vorbereiten (D-05), die Liste „Außerdem · nur für mich“ (D-21), die Schülerkarte „Vorbereitet für …“ (D-08), das Speichern als Abschluss mit Wochensprung (D-10, D-11) und das rückwirkende Ändern von Verlaufseinträgen (D-13).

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
  - Der Hinweis bietet nur ungefährliche Schritte an (warten, erneut prüfen, das andere Gerät aktualisieren, ein Gerät ausdrücklich als entfernt markieren, Details anzeigen), nie „Daten ersetzen“ oder Löschen. Das ist die Regel zur Benutzerführung bei Sperren aus der früheren Planung, übertragen auf Weg B.
- **Übernahme der Beta-Aufgaben:**
  - Feste IDs (UUIDv5) machen die Übernahme wiederholbar.
  - Die Übernahme läuft einmal je Gerät bei der Freischaltung, in einer Transaktion, mit der Regel aus §5.1.
  - Das Werkzeug `Store::writeDerived` aus dem Experiment wird übernommen und angepasst.
- **Abschluss-Kette (S3):**
  - `lesson_close` ist nach dem Anlegen unveränderlich. Der Store verweigert Updates, und ein Grabstein ist nur bei einer ausdrücklichen Auswahl erlaubt.
  - Jeder Abschluss hat Vorgänger. Gibt es zwei Enden, ist das ein Konflikt: Beide bleiben erhalten und werden angezeigt, veröffentlicht wird der letzte unbestrittene Stand.
  - Eine Korrektur ist ein neuer Abschluss ohne neue Runde.
  - Wiederholtes Abschließen derselben Stunde ohne geänderten Inhalt erzeugt nichts Neues (D-10, I-09).
  - Schließen zwei Geräte dieselbe Stunde offline ab, bleiben beide Abschlüsse erhalten. Sind sie inhaltsgleich, gilt einer als ersetzt; sonst erscheint der Konflikt, und die Lehrkraft wählt. Bis dahin sieht der Schüler den letzten bestätigten Stand. Runden einer verworfenen Fassung bleiben in der Historie, zählen aber nicht als aktive Runde.
  - Ein Abschluss, den ein Gerät noch unter einem alten Kartenwert „Aufgaben verwenden“ gemacht hat (Mehrgerätefall in D-36), bleibt gültig und sichtbar; er wird nie still gelöscht.
  - Die Vorgänger werden auf Zyklen und Duplikate geprüft.
- **Schüler-Dateien (S4):**
  - `heft2.qupil` und das Abbild `heft.qupil` entstehen nur aus dem öffentlichen Stand des geltenden Abschlusses.
  - Private Inhalte werden schon beim Schreiben herausgefiltert.
  - Ein automatischer Test vergleicht beide Dateien mit Markierungen, die nur privat vorkommen.
- **Archiv-Paar:** `content` und `internal_content` eines Archiveintrags tragen dieselbe Archivstand-Kennung (`format_version` plus Prüfsumme des Inhalts). Ändert ein älteres Gerät nur `content` (es kennt `internal_content` nicht), passt das Paar nicht mehr; ein solcher Eintrag gilt als nicht bestätigt und ist nie Grundlage einer Löschung (D-29, I-20).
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
| `lesson_card` | Unterrichtskarte: stabile zufällige ID, Schüler (Einzel) oder Termin der Gruppe, `tasks_enabled` (genau eine Einstellung je Karte, D-30/D-36). Der Unterrichtsbereich wird aus dem Termin abgeleitet (Fach/Instrument, Einzel oder Gruppe, konkrete Gruppe) und beim Verbinden geprüft; er braucht keine eigene Tabelle |
| `membership.card_id` | Termin → Karte. Verbinden (D-07) setzt die Karte; bei zwei Karten mit Aufgaben werden die Aufgaben ohne Kopie auf die verbleibende Karte umgehängt. Die Karte überdauert einen Terminwechsel |
| `practice_task` | Hauptaufgabe: Karte (`card_id`), Schüler, `group_key`, `own_fields` (individuell geänderte Felder einer Gruppenkopie, damit „für alle“ sie nicht überschreibt), Titel, Art, Zustand, `paused_until`, Position, privat, `piece_id` (D-14), `edited`, `source_task_id` |
| `task_point` | Punkt: Aufgabe, Text, Position, erledigt am, privat, `published_in` (leer = Entwurf, D-05/D-25) |
| `lesson_entry` | konkrete Stunde: zufällige ID, Karte, Datum, Vorbereitung (Entwurf), Änderungen an „dran“, Verweis auf Notiz/Planung |
| `lesson_close` | unveränderlicher Abschluss je Schüler: Stunde, Vorgänger, Art (Abschluss / Korrektur / Übernahme bei der Freischaltung / Auswahl bei Konflikt), öffentlicher und interner Stand, `new_round` (nur bei Art Abschluss) |
| `note.visibility` | normal / „Nur für mich“ für die ganze Notiz (D-35); einzelne Textbereiche „Nur für mich“ als Markierung im Notiztext, ohne eigenes Feld |
| `student_archive.internal_content`, `format_version` | vollständiges internes Archiv (D-29), als normale versionierte Felder; `content` wird die Standardfassung (D-34) |
| `coupling.end_state` | „Entkopplung ausstehend“ mit automatischer Wiederholung (D-33); der Schüler wird bis dahin nicht endgültig gelöscht |
| `task_feedback` | Rückmeldung „Geübt/Klappt“ (bei Erledigungsaufgaben der Schüler-Haken) je Aufgabe und Runde (Runde = ID des Abschlusses) dauerhaft in der Datenbank, damit der Verlauf sie je Übephase zeigt (D-13, D-18). Transportiert wird sie wie bisher über die Rückmeldedatei, zusätzlich mit Runde. Als eigene Datensätze kann ein paralleles Offline-Gerät keine Rundenhistorie mehr überschreiben (heute liegt sie im selben JSON-Feld wie die aktuelle Rückmeldung) |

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

### 7.0 Getroffen am 15. und 16.12.2026

| Nr. | Situation | Entscheidung |
|---|---|---|
| E6 | Wer baut die Funktion? | **Nur Claude baut.** OpenCode pausiert für diese Funktion und schreibt nicht auf dieselben Branches. Der Prüfchat prüft an den drei Prüfstellen (§8). |
| E1 | Das iPad ist umgestellt und hat eine Beta-Aufgabe in eine neue Aufgabe mit Punkten umgewandelt. Danach ändert ein altes Gerät noch den Hinweis der Beta-Aufgabe und synchronisiert. | **Die neueste Änderung gewinnt, dazu ein Hinweis.** Ist die Änderung am alten Gerät später als die letzte Änderung an der neuen Aufgabe, wird sie übernommen, sonst nicht. An der Aufgabe erscheint ein Hinweis mit beiden Fassungen. Technisch wie in §5.1. |
| E2 (O-17) | Mit welchem Wert startet „Aufgaben verwenden“ nach der Umstellung? | **Überall Ein.** Ein einmaliger Hinweis erklärt, dass die Aufgaben je Unterrichtskarte abschaltbar sind. Im Hinweis gibt es den Knopf „Bei allen nicht gekoppelten Karten ausschalten“. Denselben Einmal-Knopf (eine Aktion, kein Schalter) gibt es dauerhaft in den Einstellungen. Bei gekoppelten Schülern bleibt die Aufgabenführung nach D-36 immer aktiv; der Hinweis und der Knopf betreffen sie nicht. Bestehende Notizen bleiben „normal“ (D-35), Beta-Aufgaben werden zu aktiven Aufgaben mit veröffentlichten Punkten, Beta-Rückmeldungen bleiben Rohdaten; die erste neue Runde beginnt mit dem nächsten Abschluss. |
| E4 (O-16/O-16a) | Eine Gruppenkarte steht auf „Aus“, ein Mitglied ist gekoppelt, die anderen nicht. | **Aufgaben bleiben sichtbar, mit Hinweis** „aktiv wegen Kopplung (N Mitglieder)“. Neue Runden bekommt nur, wessen Aufgabenführung aktiv ist (D-26). Technisch: Veröffentlichung und Runde je Mitglied getrennt (O-16a). |
| E8 (16.12.) | Ein Schüler hat über die App Fragen geschickt. Später wird er archiviert und die normale PDF gedruckt, die z. B. an die Eltern gehen kann. | **Nur intern.** Schülerfragen mit Antworten und Gelesen-Status stehen im internen Archiv und in der Privatfassung der PDF, nicht in der Standardfassung (Ergänzung zu D-34). |
| E5 | Welche Schema-Nummer? | Technisch entschieden: Aufgabenmodell und Archivfelder gemeinsam als produktive Version 9. |
| E7 | Welche ECC-Skills werden übernommen? | Technisch entschieden: Kein ECC-Paket wird installiert. Übernommen sind die Testpraxis aus `cpp-testing` (Regel 2), eine eigene Checkliste S1–S5 statt `security-review` (dessen Inhalt Web-Angriffe behandelt), etwa zehn C++-Punkte aus `cpp-coding-standards` und ein Sanitizer-Lauf in der CI. `search-first` steckt in Regel 1; `coding-standards`, `context-and-decisions`, `context-budget` und `strategic-compact` entfallen. |

**Form künftiger Fragen:** als Situation aus dem Unterricht oder der App, mit Varianten A/B/C und einer Empfehlung. Verständlich ohne Technikwissen. Die Entscheidung kommt danach in die Dokumente.

Noch offen: **E3 (O-14)** vor Phase 7 (§11).

---

## 8. Qualität: wie Regressionen und Datenfehler verhindert werden

**Feste Arbeitsweise:** Die fünf Regeln, die Checkliste S1–S5 und die Prüfberichte stehen verbindlich in den Leitlinien §4.6 und §4.7. Mechanisch abgesichert durch:
- `tools/dev/check-rules.py` (CTest `rules`, CI-Job „Project rules“): TextTouch an Textfeldern der Lehrer-App, `Schema::Version` 8 und `SyncFormat::Version` 2 bis zur Freigabe, offene Punkte mit Stand und Nachweis im Phasenbericht, Abgleich-Tabelle mit Belegen, Warnung bei einem Datenweg ohne passenden Test; Gegentests in `tools/dev/test_check_rules.py`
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

**Stand 16.12.2026:** erledigt und auf `main` (PR #21, `249231f`). Prüfbericht zu den Änderungen vom 06./07.12.: `.qupil-wissen/pruefberichte/2026-12-15-main-datenbank-0607.md`.

### Phase 1 – Datensicherung, produktiv (2–3 Tage)
- Bestandsbericht als Funktion und geprüfte Sicherung mit Gegenprobe (`integrity_check`, Datei nur lesend öffnen, Zahlen vergleichen)
- Instanzschutz per Sperrdatei
- Schülerarchiv vervollständigen, ohne Schemaänderung: Es fehlen heute Aufgaben mit Hinweisen und Rückmeldungen, offene Planungen, Schülerfragen mit Gelesen-Status, Vorspielteilnahmen und Erinnerungen (D-29). Alles kommt in die bestehende Archivfassung `content`. Die bestehenden Inhalte der PDF bleiben (D-23); Aufgaben und Rückmeldungen kommen in die PDF dazu. Was nach D-34 nur in die Privatfassung gehört – offene Planungen und Vorbereitungstexte –, wird im Archiv als intern markiert und fehlt in der PDF, bis Phase 5 die Privatfassung bringt. Schülerfragen kommen ins Archiv, aber nach E8 nicht in die PDF. Mit Schema 9 (Phase 6) wird die Fassung in `internal_content` (vollständig) und `content` (Standard) getrennt.
- Löschschutz: „Archivieren und löschen“ löscht nur, wenn das Archiv gespeichert und zurückgelesen ist; sonst bricht der Ablauf mit Meldung ab (D-29, I-20). Dazu die Lücken aus `qupil2-datenbewahrung.md` §5 schließen: geprüfte Rückgabewerte, Kopplung beim Löschen, verwaiste Aufgaben beim Entfernen einer versehentlich angelegten Mitgliedschaft, Nebendateien einer unlesbaren Datenbank (Befund F1).
- Test für S5 (Cloud-Fehler löschen nichts)
- Altdaten-Testwege A und B mit `LegacyFixture` (`qupil2-datenbewahrung.md` §6)

**Ergebnis:** Die echten Daten sind schon vor jeder Umstellung besser geschützt. Das kann über den Sammelbuild ausgeliefert werden. Betroffene Grenzen: S1, S2, S5.

**Stand 16.12.2026:** auf `main` (PR #25) nach vier Prüfrunden, Prüfbericht `.qupil-wissen/pruefberichte/2026-12-16-phase-1-datensicherung.md`. Offen daraus für später: Bestandsbericht in der Oberfläche (Phase 6), automatischer neuer Versuch bei ausstehender Entkopplung (Phase 5).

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

**Stand 17.12.2026:** umgesetzt auf `feature/phase-2-datenmodell` (PR #28), Prüfbericht `.qupil-wissen/pruefberichte/2026-12-17-phase-2-datenmodell.md`; **Prüfstelle 1 bestanden** nach vier Runden (letzte Runde ohne Blocker); Merge nach Freigabe. Abweichung: von den 22 Fällen des Machbarkeitstests sind A angebunden und D durch die Akzeptanzfälle abgedeckt; B und C folgen mit Phase 6, E mit Phase 4 (Bericht §6).

### Phase 3 – Lehrer-Oberfläche, Einzelunterricht (4–6 Tage), im Testmodus
- „+ Stunde“ und „Vorbereiten“ mit laufenden Aufgaben, „dran“ und leeren Eingabefeldern (D-16, D-17)
- Als eigener PR nach PR #29 (PR #30, Bilder am 22.12.2026 bestätigt): „Stunde daraus machen“ auf der Vorbereitungskarte bei Karten mit Aufgaben (Variante C, D-17 vom 20.12.2026, OP-58) und, im selben PR, eine weitere Stunde am selben Tag über „+ Stunde“ (D-06, OP-59), „dran“ über den Stundenabschluss (D-09, OP-60) und der Hinweis „nicht abgeschlossen“ erst ab Beginn der Stunde (OP-61)
- „Speichern“ und „Stunde abschließen“ getrennt, mit dezentem Hinweis bei vergessenem Abschluss
- Zustände der Aufgabe: Pausieren „bis etwa“, Wiederaufnehmen, „Pause vorbei“ (D-20); Abschließen einer Aufgabe
- Unterrichtsverlauf mit kompakter Ansicht, Rückmeldungsbalken je Übephase und Korrektur
- „Aufgaben verwenden“ in den Karteneinstellungen; der Ablauf mit reiner Notizführung (Paul) bleibt unverändert
- Notizen und einzelne Textbereiche mit „Nur für mich“ (D-35)
- Die bestehende Planung einbinden (D-28)
- Probierstand und Prototyp-Oberfläche wiederverwenden, nichts doppelt bauen
- UI-Fälle für jeden Ablauf

**Ergebnis:** Im Testmodus lässt sich der ganze Lehrerablauf am iPad ausprobieren, auch für die Kollegen über den Testmodus-Build. Erstes Ausliefern nach rund 1,5 Wochen ab Start.

**Stand 18.12.2026:** gebaut auf `feature/phase-3-lehreroberflaeche` (PR #29), Prüfbericht `.qupil-wissen/pruefberichte/2026-12-18-phase-3-lehreroberflaeche.md`. **22.12.2026: gemergt** nach Review-Runde 17 ohne Blocker. Die Nacharbeiten (OP-56, OP-64 bis OP-80) und die vier Wünsche (OP-58 bis OP-61) folgen in PR #30. „Nur für mich“ wird mit der Freischaltung in Phase 6 eingeschaltet (Entscheidung 18.12.2026, A).

### Phase 4 – Schüler-App „Das läuft“ und Rückmeldung (3–4 Tage)
**Stand 02.01.2027:** gemergt (PR #32), Prüfbericht `.qupil-wissen/pruefberichte/2026-12-24-phase-4-schueler-app.md`; **Prüfstelle 2 bestanden** in Runde 15 ohne Blocker. Der Nachlauf (PR #33) ist seit dem 01.01.2027 gemergt; PR #34 (Gerät aus einer Systemsicherung) ist in der Prüfung.

- `heft2.qupil`: je Karte die laufenden Aufgaben mit öffentlichen Punkten, Runde und „Geübt/Klappt“; pausierte und abgeschlossene Aufgaben nachrangig (D-15)
- Abbild `heft.qupil` für alte Schüler-Apps
- Die neue App liest `heft2` und fällt sonst auf `heft` zurück.
- Rückmeldung mit Runde; alte und späte Antworten werden keiner falschen Runde zugeordnet.
- Kopplung im Testmodus mit den vorhandenen Testskripten der Schüler-App

**Ergebnis:** Lehrer- und Schüler-App spielen im Testmodus zusammen. Danach folgt **Prüfstelle 2**. Betroffene Grenze: S4.

### Aufräumschritt vor Phase 5 (Dauer wird vor Beginn geschätzt und vorgelegt)
Nutzerentscheidung vom 28.12.2026, Leitlinien §4.8. Reihenfolge: Merge von Phase 4, kleiner PR (OP-103, OP-108, OP-110, OP-112, OP-113, OP-114), PR zur Gerätekennung (OP-117, dazu OP-127), dieser Schritt, dann Phase 5. Der Umbau der vergangenen Programme (OP-125) gehört zu Phase 6 (Entscheidung des Nutzers vom 31.12.2026).
- Die Datenklasse `DataService` (rund 5.100 Zeilen in vier Dateien, Stand 02.01.2027) nach Aufgaben aufteilen, zum Beispiel Schüler und Unterricht, Notizen und Planung, Veranstaltungen, Kopplung und Schüler-App.
- `StudentDetail.qml` (2.239 Zeilen) und `ScheduleOverview.qml` (1.519) in Bausteine zerlegen, die Fenster einzeln.
- Schreiben so aufbauen, dass der gemeinsame Schritt aus Lesen und Schreiben nicht vergessen werden kann, statt ihn nur per Regelprüfung zu fordern.
- Kommentare, die nur auf Prüfrunden verweisen, auf den Grund kürzen.
- Vorher eine Bestandsaufnahme mit Vorschlag; danach verhindert eine Regelprüfung, dass Dateien wieder unbemerkt zu groß werden.
- Zuerst in der Bestandsaufnahme, als eigener PR und nur nach Vorschlag mit Zeitschätzung an den Nutzer: die Kopien der Gruppeneinträge (OP-126).
- Weitere Änderung am Verhalten, als eigener PR: Planungen und Notizen, an die Qupil etwas anhängt, beim Abgleich Punkt für Punkt zusammenführen (OP-120, Entscheidung vom 30.12.2026).
- Im selben PR oder davor: Scheitert nur das Abhaken einer übernommenen Planung, sind die Aufgaben beim zweiten Versuch nicht doppelt (OP-122).
- Sonst keine neuen Funktionen, keine Änderung an gespeicherten Daten; die Tests bleiben inhaltlich gleich.
- Danach die Gegenproben (848 in zwei Listen, ein voller Lauf dauert rund sechs Stunden) durchsehen: Eine fällt nur weg, wenn ihr Fehler nicht mehr möglich ist oder eine andere ihn nachweislich findet, nie nur wegen der Zeit. Dem Nutzer mit der Bestandsaufnahme vorlegen, ob zwischen den Runden nur die betroffenen laufen und alle vor dem Merge (Nachfrage des Nutzers am 28.12.2026; seit dem 30.12.2026 laufen zwischen den Runden nur die betroffenen und alle einmal vor dem Merge).
- Bestandsaufnahme und Plan: `qupil2-aufraeumschritt-plan.md` (Vorschlag vom 02.01.2027: Aufteilung in einzelne PRs mit Reihenfolge, Dauer und Risiko). Der Schritt beginnt erst, wenn der Nutzer darüber entschieden hat.

**Ergebnis:** Die App verhält sich genau wie vorher, der Code ist kleiner aufgeteilt und leichter zu ändern.

### Phase 5 – Archiv, PDF, Löschschutz für die neuen Daten (2–3 Tage)
- Das interne Archiv enthält Aufgaben, Punkte, Abschlüsse, Rückmeldungen und Fragen (D-23, D-29).
- Zwei PDF-Fassungen im bestehenden Export (D-34), mit Kennzeichnung der Privatfassung
- „Entkopplung ausstehend“ mit späterem neuem Versuch (D-33)

**Ergebnis:** Ein Schüler kann mit dem neuen Verlauf gefahrlos archiviert und gelöscht werden. Betroffene Grenzen: S1, S4.

### Phase 6 – Produktive Freigabe und Übergang (4–6 Tage plus Kalenderzeit)
- Schema 9 produktiv mit Bestandsbericht vorher und nachher sowie Rückrollen bei Abweichung
- Freischaltung `tasksV2Ready()` mit Hinweis „wartet auf …“ und „Gerät entfernen“
- „Nur für mich“ (ganze Notizen und markierte Stellen, D-35) mit derselben Freischaltung: erst wenn alle Geräte neu sind (Entscheidung 18.12.2026, Variante A); vorher alte „%%“ in echten Notizen und Planungen sicher maskieren (mit Bestandsbericht), sonst würden sie als privat gelesen
- Unterrichtskarten anlegen: je bestehender Termin-Verbindung (`shared_key`) eine Karte, sonst je Termin eine; feste IDs, damit jedes Gerät dieselben Karten erzeugt
- Übernahme der Beta-Aufgaben nach E1/E2; alte Aufgaben auf freigeschalteten Geräten nur noch lesbar; Hinweis bei späten Altänderungen
- Tests mit zwei und drei Geräten im echten Nextcloud-Testordner und über WLAN, dabei auch ein echtes **altes** Build (Nr. 63 oder Nightly) als Altgerät
- Probelauf an einer Kopie der echten iPad-Daten; erst danach die Umstellung
- Davor **Prüfstelle 3**
- Reihenfolge der Auslieferung: zuerst die eigenen Geräte, nach einigen Tagen Nutzung die Tester. Bei der Übernahme gilt die Sammelbuild-Regel.

**Ergebnis:** Die Aufgaben laufen produktiv auf den eigenen Geräten, die Zehn-Jahres-Daten sind unverändert. Etwa 4–5 Wochen nach Start. Betroffene Grenzen: S1–S5.

### Phase 7 – Gruppen und verbundene Karten (3–4 Tage), ohne Schema-Änderung
- Gruppenaufgaben als individuelle Kopien je Schüler: „für alle“ ändern (überschreibt nur nicht individuell geänderte Felder), individuelle Häkchen und Abweichungen, Abwesende (D-12, D-26)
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
- Sichtbarer Hinweis, wenn die geprüfte Sicherung vor einer einmaligen Umwandlung dauerhaft scheitert (bis dahin nur im Protokoll, Entscheidung 16.12.2026).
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
| Aufräumschritt | wird vorher geschätzt | – (Verhalten unverändert) |
| 5 Archiv, PDF | 2–3 | Testmodus |
| 6 Produktive Freigabe | 4–6 | eigene Geräte, dann Tester |
| 7 Gruppen, Karten | 3–4 | alle |
| 8 Mehr Nutzer | 1–2 | alle |
| **Summe** (ohne den Aufräumschritt) | **22½–33**, realistisch **22–30** | |

**Ehrliche Einordnung:**
- Das ist mehr als meine 9½–12 Tage vom 14.12. Die damalige Zahl galt für einen schlanken Kern: Einzelunterricht, ein Knopf, keine Gruppen, keine PDF-Fassungen. Jetzt umgesetzt wird der volle Umfang D-01 bis D-36 einschließlich Gruppen, Karten, D-35 und D-33.
- Der Machbarkeitstest kam für einen kleineren Umfang auf 95–170 Stunden.
- Kalenderzeit mit Prüfungen am Gerät: etwa 6–8 Wochen.
- Mit einer Verkürzung beginne ich nicht. Wenn es schneller gehen soll, ist der sinnvollste Hebel, Phase 7 nach die erste Nutzung zu legen. Das ist schon so eingeplant.

---

## 10. Offene Punkte

- E3 (O-14) vor Phase 7 als Frage zum Ablauf stellen.
- Die Änderungen vom 06./07.12. gehen mit dem regulären Sammellauf auf die Geräte (vom Nutzer eingerichteter Rhythmus, `qupil2-testflight-regeln.md`); Builds von Hand nur auf Ansage.
- Der Rückmeldungs-Fix „BUG-003“ vom 04.12.2026 (Commit `ca6355a`) ist auf GitHub nicht vorhanden. Der Nutzer verzichtet auf die Suche (16.12.2026); das Zielmodell (`task_feedback` je Runde) ersetzt ihn in Phase 2/6.
- Sync-Wege nach Entscheidung A (16.12.2026, Projektentscheidungen): Phase 6 testet die Freischaltung mit Geräten nur per WLAN, nur per Nextcloud und mit beidem. Ohne Verbindung zur Nextcloud zeigt Qupil bei Qupil Üben einen klaren Hinweis (Phase 4). Vor einer Veröffentlichung: WLAN-Sync zwischen iPad und Windows/Android am echten Gerät prüfen; findet die Kopplung im Schul-WLAN nichts, den Handy-Hotspot als Tipp anzeigen.

## 11. Verhältnis zu anderen Dokumenten und frühere Planungen

**Rangfolge:** Fachlich gilt allein das Gesamtkonzept (D-01 bis D-36, I-01 bis I-29). Technisch gelten diese Roadmap und `qupil2-datenbewahrung.md`. Ergibt sich aus der Technik ein Widerspruch zu einer fachlichen Entscheidung, wird die Technik angepasst oder die Frage dem Nutzer als Situation mit Varianten vorgelegt.

**Frühere Planung (historisch, nicht mehr gültig):** Vom 06. bis 14.12.2026 lag ein technischer Architekturentwurf vor (Epoch-Weg „A“). Er plante vier Datenbank-Stufen V9 bis V12, eine harte Sync-Sperre für ältere Lehrergeräte („Qupil-Sync2“), koordinierte Updates aller Geräte, nur noch das neue Schülerheft-Format und zunächst eine allgemeine statt kartenbezogene Einstellung „Aufgaben verwenden“. Am 14./15.12.2026 wurde stattdessen der additive Weg B entschieden. Der Entwurf wurde am 16.12.2026 entfernt (im Git-Verlauf vorhanden). Seine weiterhin gültigen Teile stehen jetzt hier und in `qupil2-datenbewahrung.md`:

| Aus dem Entwurf | Jetzt |
|---|---|
| Archiv: interne und Standardfassung, zusammengehöriger Archivstand, Löschschutz, Umgang mit alten Archiven | `qupil2-datenbewahrung.md` §4 |
| Bestandsbericht, geprüfte Sicherung, „kopieren statt verschieben“, Testwege A/B, Belastungstest | `qupil2-datenbewahrung.md` §1–3, §6 |
| unveränderliche Veröffentlichungen je Schüler, öffentlicher und interner Stand, Korrektur ohne neue Runde, paralleler Abschluss als sichtbarer Konflikt | §5.2 „Abschluss-Kette“, §5.3 `lesson_close` |
| Benutzerführung bei Sperren: nur ungefährliche Schritte | §5.2 „Freischaltung“ |
| vier Stufen V9–V12 | eine Stufe V9 (E5) |
| harte Sync-Sperre | Halten und Weiterreichen unbekannter Felder, `tasksV2Ready()`, Archiv-Paar |
| `teaching_area`, `teaching_card`, `card_unit` | `lesson_card` mit `membership.card_id`; der Bereich wird abgeleitet (D-07, D-30) |
| gemeinsame Aufgabe mit Empfängerliste | individuelle Kopien je Schüler mit `group_key` und `own_fields` – das Gesamtkonzept spricht selbst von „individuellen Kopien“ (D-26) |
| Standard-PDF ohne Kontakt-, Eltern- und Verwaltungsdaten | verworfen: D-23 verlangt, dass die bestehenden PDF-Inhalte erhalten bleiben |

**Technische Fragen des Gesamtkonzepts (§8):** O-01 bis O-05, O-07 und O-13 sind durch §5 und `qupil2-datenbewahrung.md` beantwortet. O-06 (Mindestversion der Schüler-App): Es braucht keine, weil das alte Schülerheft `heft.qupil` weiter geschrieben wird; neue Funktionen sehen nur Schüler mit der neuen App. O-08 (Werkzustände) wird in Phase 2 mit `piece_id` gelöst, ohne die Werktabelle zu ändern. O-09 ist erledigt (§10, BUG-003). O-10 ist diese Roadmap, O-11 entsteht in Phase 3–5 mit Bildern vorab.

**Abgleich der Entscheidungen vom 15.12. mit dem Gesamtkonzept:**
- E1 (neueste Änderung gewinnt, mit Hinweis) berührt keine abgeschlossene Stunde; D-13 und S3 bleiben erfüllt, weil Abschlüsse unveränderlich sind und das Änderungsprotokoll jeden Wert behält. D-24 verlangt Schutz vor *versehentlichem* Überschreiben durch alte Apps; E1 ist die ausdrückliche Nutzerentscheidung für den Fall einer bewussten späteren Eingabe.
- E2 (alle Karten Ein, Einmal-Knopf) entspricht D-36 (Standard Ein). Der Knopf ist eine bewusste einmalige Handlung, keine Voreinstellung; D-36 verbietet nur, dass eine *Voreinstellung* bestehende Kartenwerte überschreibt. Eine Voreinstellung für neu angelegte Karten (D-36, optional) kann in Phase 3 dazukommen.
- E4/O-16a (Veröffentlichung je Mitglied) erfüllt D-26: Ruhende Mitglieder bekommen keine Runde.

**Offene Fragen an den Nutzer:**
- **E3 / O-14:** Verbinden und Trennen von Karten mit unterschiedlicher Einstellung (vor Phase 7).
