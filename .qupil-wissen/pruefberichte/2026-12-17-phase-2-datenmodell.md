# Prüfbericht: Phase 2 – Endgültiges Datenmodell und Kernlogik

**Datum:** 17.12.2026  
**Branch:** `feature/phase-2-datenmodell` (Entwurfs-PR #28), Basis `main` nach Phase 1 (#25) und #26/#27  
**Status:** Prüfstelle 1, Runde 1 erledigt (SubQ Savant, DeepSeek, ChatGPT am Stand `53cc21e`); Befunde behoben, §10. Noch nicht nach `main`.  
**Prüfstelle 1 bestanden (17.12.2026):** Die Runde auf §13 (ChatGPT, Stand `13cde48`) fand keinen Freigabeblocker (Leitlinien §4.7, Punkt 5). Merge nach `main` nach Freigabe des Nutzers.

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
| `5522b41` | **Test** | Abschlüsse in derselben Millisekunde behalten die Kettenreihenfolge | 2 rot, 30 grün |
| `dc746e0` | Code | Kettenreihenfolge statt Zeitstempel | – |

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

- Lokal (Qt 6.4): alle 10 Testprogramme ohne Oberfläche grün, `tst_practice` mit 50 Fällen (nach Runde 1); zusätzlich `tst_testmode` und `tst_practice` mit AddressSanitizer/UBSan ohne Befund.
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
- **Testmodus-Hülle** findet die Stunde über Karte und Datum (zwei Stunden am selben Tag): die Lehrer-Oberfläche in Phase 3 arbeitet mit der `lesson_entry`-ID (ChatGPT, später).
- **Schüler löschen** im Testmodus lässt die neuen Aufgaben- und Abschlussdaten stehen; „Archivieren und löschen" nutzt in Phase 5 `Store::retire()` für Abschlüsse und Rückmeldungen.
- **Ganz kaputte Kette** (Kreis ohne klaren Stand davor): `currentState()` ist leer; die Schüler-App (Phase 4) muss dann die letzte Schülerdatei stehen lassen, statt eine leere zu schreiben.
- **`linkLessons`** prüft Schüler und Einzelunterricht; die übrigen Grenzen des Unterrichtsbereichs (D-07) kommen vor der Freigabe der Kartenverbindung in Phase 7 (ChatGPT, später).
- **Entscheidung E1** (Roadmap §5.1, späte Altänderungen „bewusst akzeptiert“): am 17.12.2026 bestätigt (Variante A); der Code dazu kommt in Phase 6.

## 9. Fragen an den Reviewer

1. Ist die Regel „Abschluss nur bei aktiver Aufgabenführung mit Runde; bei ruhender Führung wird nur die Stunde festgehalten und der öffentliche Stand übernommen“ (`closeLesson`) eine richtige Umsetzung von I-10, I-24 und §7.14 G?
2. Reicht die Konfliktregel (verschiedene Kettenenden mit verschiedenem Inhalt; bis zur Auswahl der letzte unstrittige Stand) für zwei Geräte, die dieselbe Stunde offline abschließen?
3. Ist die Abweichung bei den 22 Fällen (§6) vertretbar, oder fehlt für Phase 2 ein Fall, der schon jetzt angebunden werden müsste?
4. Siehst du einen Weg, auf dem eine Schema-8-Datenbank (echte Daten) durch diesen Stand verändert werden könnte?

## 10. Prüfstelle 1, Runde 1: Befunde und Behebung

Geprüft von SubQ Savant, DeepSeek und ChatGPT am Stand `53cc21e`. Jeder Befund wurde im Code nachgeprüft; keiner wurde herabgestuft. Nutzerentscheidungen vom 17.12.2026: **A1** (Korrektur nur mit Häkchen), **B1** (abgeschlossene Aufgabe nur bis zum nächsten Abschluss rückgängig), **C1** (kaputte Kette: letzter klarer Stand plus Konflikt), **Zusammenlegung** beim Terminwechsel in einen Termin mit eigener Karte.

| Befund | Von | Einordnung | Behebung | Test (roter Lauf) |
|---|---|---|---|---|
| Abschlüsse nur per Konvention unveränderlich | SubQ, ChatGPT | Blocker, stimmt | Speicher sperrt `lesson_close` und `task_feedback` (Ändern, Löschen, zweites Anlegen, fremde Änderung); Löschen nur über `Store::retire()`, eine Richtung, für „Schüler löschen" | `ab31475`, `dbc6687` (2 rot) |
| Rückmeldung doppelt bei zwei Geräten, Felder gemischt | alle drei | Blocker, stimmt | Jede Antwort ein eigener, unveränderlicher Datensatz mit fester ID (UUIDv5 aus Aufgabe, Schüler, Runde, Zeit); die neueste zählt | `9338ab7` (Zwei-Datenbanken-Test rot) |
| Runde/Aufgabe/Schüler bei Rückmeldung nicht geprüft | DeepSeek | später → gleich behoben | Prüfung in `recordFeedback` | `9338ab7` |
| Scheinkonflikt nach inhaltsgleichen Abschlüssen | SubQ | Blocker, stimmt | Eine Kettenanalyse (`Practice::chain`); der nächste Abschluss erledigt gleiche Enden über `resolves`; gleich heißt: gleicher Stand **und** gleiche Runden-Entscheidung | `cbb8cb6` (2 rot) |
| Kaputte Kette aktiviert beliebigen Stand | ChatGPT | Blocker, stimmt | C1: ein nicht erledigter Kreis ist ein Konflikt; bis zur Auswahl der letzte klare Stand (oder nichts) | `cbb8cb6` (2 rot) |
| Vergessene ganze Aufgabe nicht nachtragbar | SubQ | Blocker, stimmt | A1: `correct(..., additions)`; dabei selbst gefunden: neue Punkte gingen bisher automatisch mit (gegen I-25), jetzt nur angehakte | `dc68751` (2 rot) |
| Reihenfolge in der Korrektur widersprüchlich | SubQ | später → gleich behoben | Reihenfolge wie gegeben, Position = Reihenfolge, auch beim Abschluss | `dc68751` |
| Terminwechsel verdrängt vorhandene Zielkarte | SubQ, ChatGPT | Blocker, stimmt | Zusammenlegung (`Merged`), bei verschiedener Einstellung Rückfrage (`NeedsChoice`); der Wechsel selbst wird nie verweigert | `dc68751` (2 rot) |
| (selbst gefunden beim Vergleich mit `linkLessons`) Verbinden zweier Karten mit Verlauf ergibt Dauerkonflikt | – | Blocker | Gemeinsames `mergeCards()` mit Abschluss der Art „verbunden" (kind 4), der die zweite Kette erledigt | `dc68751` (rot) |
| Abgeschlossene Aufgabe reaktivierbar | SubQ, ChatGPT | Blocker, stimmt | B1 | `dc68751` (rot) |
| Neue Tabellen nur nach Spaltennamen geprüft | SubQ | später → gleich behoben | Exakte Prüfung aller Felder | `e2c78e8` (rot) |
| Kein Pfadschutz in `openTestModeDatabase` | alle drei | später → gleich behoben | Nur Datenbanken im Ordner `testmode`; der rote Test zeigte, dass sonst eine echte Schema-8-Datei umgestellt würde | `e2c78e8` (rot) |
| `ensureCard` schreibt gelöschte Karte | DeepSeek | später → gleich behoben | Nichts geschrieben | `e2c78e8` (rot) |
| `addTask` ohne Prüfung der Kartenzugehörigkeit | DeepSeek | später → gleich behoben | Prüfung | `e2c78e8` (rot) |
| Leere Runde | DeepSeek (später), SubQ (akzeptiert) | gleich behoben | Runde nur, wenn etwas zum Üben gegeben wird | `e2c78e8` (rot) |
| `correct()` veröffentlicht Entwürfe ohne Runde | DeepSeek | geklärt | Nach A1 nur angehakte, wirklich vergebene Nachträge (D-13); `published_in` zeigt auf die Korrektur | – |
| `recountHeldBack` stempelt `Schema::Version` | DeepSeek | akzeptiert | Kein Fehler: der Stempel steht für die App-Version, damit nach dem Update auf 9 neu gezählt wird; produktiv sind beide 8 | – |
| Lokale Läufe auf Qt 6.4 / CI nicht selbst geprüft | DeepSeek | akzeptiert | Maßgeblich ist die CI mit Qt 6.8.3 auf drei Systemen | – |
| Abschluss während offenem Konflikt | SubQ (Frage) | geklärt | Baut auf dem neuesten Ende auf; der Konflikt bleibt bis zur Auswahl (`docs/tasks-model.md`) | – |

Gegenproben: Für jede neue Regel wurde die Prüfung im Code einzeln entfernt (Speichersperre lokal und bei fremden Änderungen, feste Antwort-ID, Erledigen gleicher Enden, Kreis-Erkennung, Runden-Entscheidung im Vergleich, Häkchen bei der Korrektur, B1, Abschluss der Art „verbunden", Rückfrage bei verschiedener Einstellung, Pfadschutz); jedes Mal wurde mindestens der passende Test rot.

Läufe nach Runde 1 (lokal, Qt 6.4): alle 10 Testprogramme ohne Oberfläche grün, `tst_practice` 50 Fälle; Oberflächenfälle `test-mode`, `practice-tasks`, `restart-prepare` und `restart` in beiden Größen grün.

## 11. Fix-Runde (Stand `5f56a34`): Befunde und Behebung

Geprüft von ChatGPT und SubQ Savant. Jeder Befund im Code nachgeprüft; alle Blocker stimmen.

| Befund | Von | Behebung | Test |
|---|---|---|---|
| Verschiedene Antworten zur exakt gleichen Zeit: Geräte werden nie einig | beide | Der Inhalt gehört zum Namen der festen ID; gleiche Antwort = ein Datensatz, verschiedene = zwei, die größere ID entscheidet überall | `feedbackAtTheSameInstantFromTwoDevicesAgrees` (rot in `874cbbf`) |
| Rückmeldung an Korrektur/Auswahl/Abschluss ohne Runde oder für nicht vergebene Aufgabe | ChatGPT (Blocker), SubQ (später) | Nur eine echte Runde (`new_round = 1`), und die Aufgabe wurde in dieser Runde zum Üben gegeben – im Abschluss selbst oder per Korrektur nachgetragen (A1) | `feedbackOnlyForARoundTheTaskWasGivenIn` (rot) |
| Zusammenlegen: alte Karte ohne Abschluss, neue mit laufender Runde → Runde weg | beide | Keine eigene Kette: die andere Kette läuft einfach weiter, ohne Abschluss „verbunden" | `changeFromACardWithoutHistoryKeepsTheRunningRound` (rot) |
| Zusammenlegen: gleiche Enden der bleibenden Karte nicht erledigt | SubQ | `resolves` nimmt sie mit | `joiningSettlesEqualEndsOfTheRemainingCard` (rot) |
| Kreis plus intakter Zweig: Zweig galt als klarer Stand | ChatGPT | Während eines unerledigten Kreises zählt nur, was alle Enden und alle Kreis-Abschlüsse gemeinsam haben, sonst nichts Neues (die Schüler-App behält ihren Stand); der bisherige Test wurde entsprechend angepasst | `circleWithAnIntactBranchShowsNothingNew`, `brokenChainsShowTheLastClearState` (rot) |
| Pfadschutz über Link umgehbar | ChatGPT (Blocker), SubQ (später) | Datei und Ordner werden aufgelöst; ein Link oder ein Ordner, der woanders hinzeigt, wird abgelehnt | `testModeRefusesALinkToRealData` (rot; unter Windows übersprungen) |
| B1 sperrt wegen verworfener Fassung | SubQ (später) | Nur die gültige Kette zählt | `finishedOnlyInADiscardedVersionDoesNotLock` (rot) |
| Vorbereitete Stunde beim Zusammenlegen unsichtbar | SubQ (später) | Jede Stunde zählt als Inhalt und geht mit | `preparedLessonOfTheNewLessonIsJoinedToo` (rot) |
| „Verbunden" als Stunde ohne Datum im Verlauf | SubQ (später) | Abschlüsse ohne Stunde erscheinen nicht im Verlauf | `joinIsNoLessonInTheHistory` (rot) |
| `id`/`deleted` nicht exakt geprüft | beide (später) | Exakte Prüfung | `tst_core wrongDefinitionsInNewV9TablesAreRejected` (rot) |
| `Store::retire()` nicht an den Schüler gebunden | SubQ (später) | bleibt später: in Phase 5 nur über „Schüler löschen" erreichbar; heute nicht in QML | – |
| `addTask` lässt ehemalige Mitgliedschaft zu | SubQ (Hinweis) | später, Phase 3 (Oberfläche) | – |
| Geplante Aufgabe vor dem Nachtrag aktivieren | ChatGPT (Hinweis) | Phase 3 (Bedienung) | – |

Gegenproben: feste ID ohne Inhalt, Zusammenlegen mit leerer Kette wie vorher, gleiche Enden nicht mitgenommen, alle Link-Prüfungen entfernt – jeweils wird der passende Test rot. Zwei Schutzschichten sind doppelt und darum einzeln nicht rot zu bekommen: die Bedingung `new_round = 1` (ein Abschluss ohne Runde ist nie selbst eine Runde, die Prüfung „in dieser Runde gegeben" fängt ihn auch) und `isSymLink` (die Pfadauflösung fängt ihn auch).

Läufe (lokal, Qt 6.4): alle 10 Testprogramme ohne Oberfläche grün, `tst_practice` 59 Fälle.

## 12. Mini-Runde (Stand `8570559`): Befunde und Behebung

Geprüft von ChatGPT; alle übrigen §11-Befunde bestätigt. Zwei Blocker, beide im Code nachgeprüft, beide stimmen.

| Befund | Behebung | Test |
|---|---|---|
| B1 im offenen Konflikt: Aufgabe vor der Auswahl wieder zu öffnen, obwohl eine Fassung sie abgeschlossen zeigt | Solange ein Konflikt offen ist, zählt jede seiner Fassungen; nach Auswahl der aktiven Fassung erlaubt, nach Auswahl der abgeschlossenen gesperrt | `finishedInAnOpenConflictLocksUntilTheChoice` (rot in `4b8281f`) |
| Pfadschutz: Ordner `testmode` als Link auf einen anderen Ordner namens `testmode` | Ein Testmodus-Ordner, der selbst ein Link ist, wird abgelehnt, egal wie sein Ziel heißt | `testModeRefusesALinkToRealData` (Fall `linked3`, rot) |

Nachgezogen nach den neuen Gegenproben (Leitlinien §4.7, Nutzerauftrag 17.12.2026), bevor der Stand zum Reviewer ging:

| Gegenprobe | Lücke | Behebung | Test |
|---|---|---|---|
| Zeitpunkt „nachher" bei B1 | Aufgabe hier wieder geöffnet, bevor die abgeschlossene Fassung des anderen Geräts ankam; die Lehrkraft wählt diese Fassung, die Aufgabe bliebe aktiv und käme mit dem nächsten Abschluss wieder | `choose()` setzt Aufgaben, die die gewählte Fassung abgeschlossen zeigt, auf abgeschlossen | `choosingTheFinishedVersionFinishesTheTask` (rot) |
| Gegner-Sicht beim Pfadschutz | harter Link auf die echte Datenbank; verlinkte Begleitdatei (`-wal`); Pfad mit `..` | Datei und Begleitdateien dürfen weder symbolischer noch harter Link sein; der Pfad wird bereinigt | `testModeRefusesALinkToRealData` (Fälle `hard`, `companion`, `..`; rot beim harten Link) |

Gegenprobe: ohne die Prüfung auf harte Links wird der Fall `hard` rot.

Warum die Selbstprüfung das nicht verhindert hat: Bei den kleinen Reparaturen der Fix-Runde wurde nur das gemeldete Beispiel abgesichert, nicht die Varianten (Zeitpunkt „Konflikt noch offen"; Gegner-Sicht „gleicher Name am Ziel").

Gegenprobe: ohne die Prüfung auf einen verlinkten Ordner wird der neue Fall rot; ohne die Konflikt-Fassungen war der B1-Test rot (roter Lauf).

**Seltener Absturz im Handyformat (Qt 6.4):** im Oberflächenfall „practice-tasks" etwa 1 von 6 Läufen. Unter dem Debugger: Absturz in Qts eigenem Zeichencode für Formen (`QQuickShape::updatePaintNode` → `QPainterPath::operator=` im Software-Renderer), ausgelöst beim Neuzeichnen der Symbole (`Icon.qml`) auf der Aufgabenkarte; kein Bild unseres Codes im Absturz-Stapel. Mit Qt 6.8.3 (CI, Linux, Windows, macOS, beide Größen) in über 20 Läufen nie aufgetreten. Einordnung: Qt-6.4-Fehler, kein Befund an Qupil; beobachten, falls er je mit 6.8.3 auftritt.

Läufe (lokal, Qt 6.4): alle 10 Testprogramme ohne Oberfläche grün, `tst_practice` 61 Fälle.

## 13. Reparaturrunde (Stand `114db56`): Befunde und Behebung

Geprüft von ChatGPT; die übrigen §12-Reparaturen bestätigt. Zwei Blocker, beide im Code nachvollzogen, beide stimmen. Diesmal mit allen Gegenproben aus Leitlinien §4.7 (Zeitpunkt, Gegner-Sicht) vor dem Code.

| Befund | Behebung | Test (rot in `20b47ad`) |
|---|---|---|
| Auswahl der aktiven Fassung ließ die Aufgabe abgeschlossen; der nächste Abschluss hätte „abgeschlossen" gezeigt | `choose()` entscheidet die Zustände, in denen sich die Fassungen unterscheiden: gewählte Fassung „abgeschlossen" → abgeschlossen (B1); sonst übernimmt eine Aufgabe, die noch im Zustand einer nicht gewählten Fassung steht, den gewählten Zustand; ein nach den Abschlüssen bewusst gesetzter Zustand (keine Fassung hat ihn) bleibt; worin die Fassungen übereinstimmen, wird nicht angefasst | `choosingAVersionSettlesTheStatesItDecides`: vier Fälle (Zeile wie verworfene Fassung, gewählt abgeschlossen, später pausiert, später pausiert und gewählt abgeschlossen), eine unberührte zweite Aufgabe, jeweils auch der nächste Abschluss |
| Geprüfter und geöffneter Pfad verschieden: verlinkter Ordner in `testmode` plus `..` erreichte die echte Datei | Kein `..` im Pfad; geöffnet wird genau der geprüfte, bereinigte Pfad; nur der Dateiname `qupil.db`; unter Windows auch keine Verbindungspunkte (Junctions) | `testModeRefusesALinkToRealData`, Fälle `alias/..`, `./sub/..`, anderer Dateiname; die echte Datei bleibt Schema 8, im Testordner entsteht nichts |

Gegner-Sicht, weiter durchgespielt: Groß-/Kleinschreibung oder Windows-Kurznamen des Ordners (`TestMode`, `TESTMO~1`) werden abgelehnt, weil der Name exakt `testmode` sein muss; Ordner oberhalb von `testmode` dürfen Links sein (das Datenverzeichnis liegt auf manchen Systemen hinter einem Link, etwa `/var` → `/private/var` unter macOS). **Bewusst akzeptiert:** Wer Dateien genau zwischen Prüfung und Öffnen austauschen kann, kann die echte Datenbank auch direkt ändern; dagegen schützt keine Pfadprüfung.

Gegenproben: ohne die `..`-Sperre entsteht im Testordner eine Datei (Test rot); ohne die Regel „Zeile im Zustand einer verworfenen Fassung" bleibt der Fall „aktiv gewählt" abgeschlossen (Test rot).

Läufe (lokal, Qt 6.4): alle 10 Testprogramme ohne Oberfläche grün, `tst_practice` 62 Fälle; Oberflächenfälle des Testmodus grün.

**Ergebnis der Runde auf §13 (ChatGPT, Stand `13cde48`):** keine Freigabeblocker. Beide Reparaturen akzeptiert, Test-vor-Code-Reihenfolge bestätigt, der bewusst akzeptierte Austausch zwischen Prüfung und Öffnen bestätigt. Hinweis ohne Blocker: Die Link-Tests laufen unter Windows nicht (fehlende Rechte); die Windows-Prüfung ist im Code und baut, ein eigener Lauf dieser Tests unter Windows ist nicht belegt. Empfehlung des Reviewers: Prüfstelle 1 abschließen, PR #28 nach `main`.
