# Prüfbericht: Phase 2 – Endgültiges Datenmodell und Kernlogik

**Datum:** 17.12.2026  
**Branch:** `feature/phase-2-datenmodell` (Entwurfs-PR #28), Basis `main` nach Phase 1 (#25) und #26/#27  
**Status:** Nachweis nach Leitlinien §4.7 für **Prüfstelle 1**. Noch nicht nach `main`.  
**Für den unabhängigen Reviewer:** Kategorien Blocker / später / akzeptiert; Fragen am Ende (§9).

## 1. Ergebnis

Das Datenmodell für Aufgaben, Punkte, Stunden und Stundenabschlüsse ist festgelegt, umgesetzt und durch die Akzeptanzfälle des Konzepts belegt. **Nur im Testmodus:** `Schema::Version` bleibt 8, `SyncFormat::Version` bleibt 2; Schema 9 öffnet ausschließlich die isolierte Testmodus-Datenbank. Echte Daten werden nicht berührt; eine Schema-8-Datenbank, die schon eine Spalte von Schema 9 hat, wird als widersprüchlich abgelehnt.

Technische Beschreibung: `docs/tasks-model.md`. Fachliche Grundlage: D-01 bis D-36, I-01 bis I-29, Akzeptanzfälle §7.1 bis §7.15 des Gesamtkonzepts. Nutzerentscheidung dieser Phase: **Terminwechsel, Variante A** (17.12.2026).

## 2. Das Modell in Kürze

| Teil | Speicherung | Regel |
|---|---|---|
| Unterrichtskarte | `lesson_card` (`tasks_enabled`, `merged_into`), `membership.card_id` | ID auf jedem Gerät gleich (UUIDv5 aus Gruppenstunde, verbundenen Wochentagen oder Termin); Verbinden ohne Kopien, abweichende Einstellungen werden nicht stillschweigend zusammengeführt (O-14) |
| Hauptaufgabe, Punkt | `practice_task`, `task_point` | vier echte Zustände; Punkte mit eigener ID, `done_on` je Punkt, `published_in` (Entwurf bis zum Abschluss) |
| Stunde | `lesson_entry` | eigene ID, Datum veränderbar, abgesagt schließt nichts ab |
| Abschluss | `lesson_close` | unveränderlich, je Schüler, mit Vorgänger, öffentlichem und internem Stand, `new_round`; Korrektur und Auswahl sind eigene Abschlüsse |
| Rückmeldung | `task_feedback` | je Aufgabe und Runde; eine ältere Antwort überschreibt keine neuere |
| Notiz „Nur für mich“ | `note.visibility` | Feld angelegt; genutzt ab Phase 5 (PDF) |
| Archiv | `student_archive.internal_content`, `format_version` | jetzt normale versionierte Felder (vorher Sonderweg) |

Abgeleitet, nie gespeichert: Aufgabenverfügbarkeit und Aufgabenführung je (Schüler, Karte) = `tasks_enabled || linkMayRemain(Schüler)`; eine ausstehende Entkopplung zählt als gekoppelt (I-28). Kein Feld `coupling.end_state`: „Entkopplung ausstehend“ ist seit Phase 1 „beendet und `share_id` gesetzt“.

## 3. Arbeitsweise: Test zuerst (Leitlinien Regel 2)

Jeder Daten-Pfad hat seinen Test in einem eigenen Commit **vor** dem Code; der rote Lauf steht in der Commit-Nachricht.

| Commit | Art | Inhalt | Roter Lauf |
|---|---|---|---|
| `87b0bbb` | Einbau | Prototyp auf Phase 1; `Inventory::tables()` aus dem Schema abgeleitet (der Wächter-Test aus Phase 1 hatte die fehlenden Tabellen gemeldet) | – |
| `2c827bc`, `fb751ac` | Doku | Modell, Entscheidung Terminwechsel | – |
| `7592fc4` | **Test** | 16 Akzeptanzfälle, `Practice` nur als Schnittstelle | 16 von 16 rot |
| `c65196d` | Code | Schema 9, `Practice`, Hüllen für die Testmodus-Oberfläche | – |
| `1037583` | **Test** | Korrektur darf spätere Statusänderung nicht veröffentlichen | 1 rot |
| `dfce356` | Code | Korrektur behält den gegebenen Zustand; keine gelöschte Karte | – |
| `2296e17` | **Test** | Konflikte und Auswahl | 1 rot |
| `23842b1` | Code | Kettenenden, Konflikt, Auswahl | – |
| `6a8e9f9` | **Test** | Archivfelder versioniert; v8 mit v9-Feld abgelehnt | 2 rot |
| `fac4048` | Code | Archivfelder als Felder, jede v9-Spalte exakt geprüft | – |
| `73c11cd` | Test | A-Fälle des Machbarkeitstests am echten Schema | (Nachweis nach dem Code, siehe §6) |
| `bc902c1` | Test | Reihenfolge der Lehrkraft (I-14) bleibt je Abschluss erhalten | nach dem Code geschrieben, sofort grün; Gegenprobe: Sortierung nach `position` entfernt → rot |
| `3ae5a9b` | **Test** | Runden einer nicht gewählten Fassung zählen nie als aktive Runde (Roadmap §5.2) | 2 rot, 28 grün |
| `2323221` | Code | `activeRound()` | – |
| `e21e4c7` | CI | „Show failed unit tests“ zeigt jeden fehlgeschlagenen Unit-Test (vorher feste Liste von drei) | – |
| `TESTCOMMIT` | **Test** | Abschlüsse in derselben Millisekunde behalten die Kettenreihenfolge | 2 rot, 30 grün |
| (Code-Commit) | Code | Kettenreihenfolge statt Zeitstempel | – |

## 4. Akzeptanzfälle (Gesamtkonzept §7) → Tests

Alle in `tests/tst_practice.cpp`, alle grün.

| Fall | Test |
|---|---|
| §7.1 Jonas, drei Runden | `jonasThreeRounds` (Punkte einzeln abgehakt, nichts kopiert, Vergangenheit unverändert, Rückmeldung bleibt bei ihrer Runde, neue Hauptaufgabe nach Abschluss, I-03) |
| §7.2 Mia | in `jonasThreeRounds`/`correctionKeepsTheOriginal` (Punkte einzeln, Reihenfolge, Rückmeldung je Aufgabe und Runde); „kein Alle abhaken“ ist Oberfläche, Phase 3 |
| §7.3 Paul, nur Notizen | Notizablauf unverändert (vorhandene Tests); Karte Aus in `cardOffRestsTaskManagement`; Ablauf in der Oberfläche Phase 3 |
| §7.4 verbunden / nicht verbunden | `linkedLessonsShareOneCard`, `separateCardsStaySeparate` |
| §7.5 Gruppe, Emma abwesend | `groupLessonWithAbsentMember` |
| §7.6 verschoben, ausgefallen, geplant | `movedAndCancelledLessons` |
| §7.7 Vertraulichkeit | `privateStaysPrivate` |
| §7.8 Korrektur | `correctionKeepsTheOriginal`, `correctionDoesNotPublishStateChanges` |
| §7.9 Pause | `pauseAndResume` |
| §7.10 Archiv, Entkopplung | Phase 1 (#25) und Phase 5 |
| §7.11 alte Geräte | `oldDeviceRelaysAndCatchesUpNewRecords`, `oldDeviceAppliesKnownFieldsAndCatchesUpNewOnes`, `feedbackOfARoundIsNotOverwrittenByAnother` |
| §7.12 kein Rückschritt | vorhandene Tests unverändert grün; Testmodus-Oberfläche läuft auf dem neuen Modell (`test-mode`, `practice-tasks`, Neustart) |
| §7.13 zwei PDF-Fassungen | Phase 5 |
| §7.14 A–H Karte Aus/Ein, Kopplung | `cardOffRestsTaskManagement` (A, G, H), `couplingOverridesCardOff` (B, C), `separateCardsStaySeparate` (D), `groupWithMixedCoupling` (E); F über die vorhandenen Notiz-/Archivtests |
| §7.15 gemischt | Kombination aus §7.4 und §7.14 |
| I-14 Reihenfolge der Lehrkraft | `teacherOrderCountsAndStaysInTheHistory` |
| §5.2 aktive Runde nach Konflikt, Auswahl, Korrektur | `roundsOfTheVersionNotChosenDoNotCount`, `choosingTheOtherVersionMakesItsRoundCount` |
| Gleiche Zeitstempel (Windows-CI) | `closingsAtTheSameInstantKeepTheirOrder`, `lastUndisputedIsTheNewestOfTheChain`, `screenReturnsTheClosingNotItsCorrection` |
| I-09 erneutes Abschließen | `closingAgainMakesNothing` |
| Terminwechsel (Entscheidung A) | `changeOfLessonTakesTheCard` |
| Geräte machen dieselbe Karte | `cardsAreTheSameOnEveryDevice` |
| Schema 8 bleibt unberührt | `productiveSchemaDoesNothing`; `tst_core`: `v8SchemaHasNoV9Columns`, `contradictoryV8WithAnyV9FieldIsRejected` |

## 5. Eigene Prüfung nach Leitlinien §4.7 (fünf Fälle, gleichartige Wege)

Gefunden und behoben, jeweils mit Test:
- **Korrektur gegen Abschluss nebeneinander gelegt:** Eine Korrektur übernahm den aktuellen Aufgabenzustand. Hätte die Lehrkraft nach der Stunde für die nächste Woche pausiert und dann einen Tippfehler korrigiert, hätte der Schüler die Pause zu früh gesehen (I-24). Jetzt behält die Korrektur den Zustand, wie er gegeben wurde.
- **Zustand „gelöscht“:** `ensureCard` hätte die ID einer auf einem anderen Gerät gelöschten Karte zurückgegeben.
- **Alte Migration v2→v3:** Sie las alle Felder ohne Versionsangabe; mit v9-Feldern an alten Tabellen hätte sie sich bei sehr alten Datenbanken anders verhalten. Sie liest jetzt die Felder bis Schema 8, also genau wie vorher.
- **Abgleich mit der Roadmap §5.2:** Die Regel „Runden einer verworfenen Fassung zählen nicht als aktive Runde“ war nicht umgesetzt; die Schüler-App (Phase 4) hätte sie selbst herleiten müssen. Jetzt gibt es `activeRound()`: von dem Abschluss, der gilt, rückwärts zur letzten Runde; während eines Konflikts die Runde des letzten unstrittigen Stands.
- **Gleiche Zeitstempel (gefunden durch die Windows-CI):** Zwei Abschlüsse in derselben Millisekunde wurden nach dem Zufallsteil der ID sortiert. Folgen: falsche Reihenfolge im Verlauf und – schwerer – bei einem Konflikt konnte ein älterer statt des neuesten gemeinsamen Stands als „letzter unstrittiger Stand“ gelten. Jetzt gilt überall die Kette (jeder Abschluss nach seinem Vorgänger), die Zeit nur noch innerhalb gleicher Stufe; Rückmeldungen folgen derselben Reihenfolge. Die Testmodus-Hülle liefert zudem beim erneuten Abschließen sicher den Abschluss der Stunde, nicht eine Korrektur dazu (dieser Test war schon vorher grün, weil SQLite zufällig richtig lieferte; er sichert das ab).
- **Zustand „v8 mit v9-Spalte“:** wurde bisher nur für die Archiv- und Protokollspalten erkannt; jetzt für jede Spalte von Schema 9.

Geprüft, ohne Befund: andere Daten im selben Lauf (`Practice` hält keinen Zustand), mehrere Einträge (Gruppenkopien, mehrere Kettenenden, verbundene Karten über `merged_into`), Abbruch mittendrin (jeder Schreibweg in einer Transaktion), Testmodus gegen die Schutzregeln aus Phase 1 (kein Weg erreicht echte Daten), kaputte Ketten (Kreise werden abgefangen).

**Gegenproben:** Zehn Regeln des Modells einzeln sabotiert (erneutes Abschließen, ruhende Führung, Kopplungsvorrang, private Punkte, Runde für pausierte Aufgaben, Runde bei Korrektur, feste Karten-IDs, ältere Rückmeldung, O-14 beim Verbinden, Gruppenkopien); jede machte mindestens einen Test rot. Ebenso die Konflikterkennung (zwei Sabotagen), die gelöschte Karte, `activeRound()` (Konflikt nicht beachtet; jeder Abschluss als Runde) und die Kettenreihenfolge (Vorgänger nicht beachtet → beide neuen Tests rot).

## 6. Machbarkeitstest (22 Fälle) – Abweichung vom Roadmap-Wortlaut

Die Roadmap sah vor, alle 22 Fälle aus `experiment/additive-tasks-feasibility` an den echten Code anzubinden. Sie testen ein früheres Versuchsschema; anbindbar ist nur, wofür es echten Code gibt:

| Gruppe | Fälle | Stand |
|---|---|---|
| A – alte und neue Geräte | 4 | **angebunden** (`tst_practice`); A3 war dort absichtlich rot (Archivfelder kamen nicht nach) und ist jetzt der Nachweis der Lösung |
| D – Stunden und Abschlusskette | 5 | durch die Akzeptanzfälle abgedeckt: zwei Stunden am selben Tag (`movedAndCancelledLessons`), unabhängige Einträge und gleichzeitige Abschlüsse (`conflictingClosingsWaitForAChoice`, `equalClosingsAreNoConflict`), Korrektur (`correctionKeepsTheOriginal`), Auswahl (`conflictingClosingsWaitForAChoice`) |
| B – Übernahme der Beta-Aufgaben | 8 | brauchen den Übernahme-Code (§5.1, E1); **Phase 6**. Der zweite rote Fall (spätere Änderung eines alten Geräts nach der Übernahme) wird dort zum Nachweis |
| C – lange offline, Freigabe | 3 | hängen an Übernahme und Freigabeprüfung; **Phase 6** |
| E – Schüler-App | 2 | **Phase 4** |

## 7. Läufe

- Lokal (Qt 6.4): alle 10 Testprogramme ohne Oberfläche grün, `tst_practice` mit 33 Fällen; zusätzlich `tst_testmode` und `tst_practice` mit AddressSanitizer/UBSan ohne Befund.
- Oberflächenfälle `test-mode`, `practice-tasks`, `restart-prepare` und die Phase `restart` in beiden Größen grün.
- **Windows-CI:** `tst_testmode` schlug zweimal fehl. Beim ersten Mal war wegen einer veralteten CI-Liste keine Ausgabe zu sehen (ich hielt es zunächst für einen Absturz); nach der CI-Korrektur zeigte sich der Zeitstempel-Fehler oben.
- **Einmaliger Absturz:** Im Handyformat ist der erste Lauf einmal mit einem Speicherfehler abgebrochen. In 15 weiteren Läufen (8 davon unter gdb) trat er nicht mehr auf. Er ließ sich nicht nachstellen und nicht zuordnen; Qt 6.4 ist für Abstürze seines Software-Renderers in einzelnen Oberflächenfällen bekannt. Maßgeblich ist die CI mit Qt 6.8.3 auf Linux, Windows und macOS (PR #28).

## 8. Offen und bewusst später

- **Oberfläche:** `moveStudent` (Terminwechsel) und `linkLessons` werden von der Oberfläche ab Phase 3 aufgerufen; heute sind sie nur Schnittstelle und Test.
- **Gruppen „für alle“ (`own_fields`):** Feld angelegt, Logik mit den Gruppen in Phase 7.
- **`edited` und `source_task_id`:** für die Übernahme in Phase 6.
- **O-14** (Verbinden bei unterschiedlichen Einstellungen): wird verweigert; die sichere Entscheidung mit der Lehrkraft kommt vor Phase 7.
- **Aufgaben, die nach dem Verbinden noch auf der alten Karte entstehen** (Sync-Wettlauf zweier Geräte): bleiben dort gespeichert, sind aber nicht sichtbar; Behandlung mit Phase 7.
- **Konflikte** sind über die Schnittstelle lösbar; die Anzeige für die Lehrkraft kommt mit Phase 3.
- **Archiv-Paar** (gleiche Archivstand-Kennung in `content` und `internal_content`, Roadmap §5.2): die Felder sind angelegt; Kennung und Prüfung kommen mit der Trennung der Fassungen in Phase 5/6.
- **Entscheidung E1** (Roadmap §5.1, späte Altänderungen „bewusst akzeptiert“) soll bei der Freigabe von Phase 2 bestätigt werden; der Code dazu kommt in Phase 6.

## 9. Fragen an den Reviewer

1. Ist die Regel „Abschluss nur bei aktiver Aufgabenführung mit Runde; bei ruhender Führung wird nur die Stunde festgehalten und der öffentliche Stand übernommen“ (`closeLesson`) eine richtige Umsetzung von I-10, I-24 und §7.14 G?
2. Reicht die Konfliktregel (verschiedene Kettenenden mit verschiedenem Inhalt; bis zur Auswahl der letzte unstrittige Stand) für zwei Geräte, die dieselbe Stunde offline abschließen?
3. Ist die Abweichung bei den 22 Fällen (§6) vertretbar, oder fehlt für Phase 2 ein Fall, der schon jetzt angebunden werden müsste?
4. Siehst du einen Weg, auf dem eine Schema-8-Datenbank (echte Daten) durch diesen Stand verändert werden könnte?
