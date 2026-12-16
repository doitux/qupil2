# Prüfbericht: Aufräumen von `.qupil-wissen`

**Datum:** 16.12.2026  
**Branch:** `feature/wissen-aufraeumen` (PR #22), Basis `main` `249231f`  
**Umfang:** nur Dokumentation in `.qupil-wissen` und eine Meldung in `tools/dev/check-rules.py`; kein Programmcode.  
**Status:** Nachweis nach Leitlinien §4.7, zur Freigabe durch den Nutzer.

## 1. Auftrag

Der Nutzer wollte am 16.12.2026, dass alle Dokumente in `.qupil-wissen` zusammenpassen: keine logischen Widersprüche, keine Doppelungen, Überholtes heraus und nur kurz als Historie erwähnt. Alle fachlichen Entscheidungen des Nutzers bleiben erhalten. Die Technik passt sich ihnen an. Echte Widersprüche zu Nutzerentscheidungen werden ihm als Situation mit Varianten vorgelegt. Die Dokumente sollen für ein anderes Modell und für einen Menschen verständlich sein.

## 2. Vorgehen

1. Alle 34 Themendateien, README, Übergabe, Projektentscheidungen und der Prüfbericht vom 15.12. wurden vollständig gelesen; Befunde je Datei wurden notiert.
2. Jede Aussage über gebautes Verhalten, die einer anderen widersprach, wurde gegen den Code oder den Git-Verlauf geprüft (Stichproben: Commits `203f85b`, `ea506c5`, `ca6355a`; `src/app/UiTestIdea.cpp`; `tools/i18n/`; die Code-Lücken in `qupil2-datenbewahrung.md` §5 auf `main` vom 16.12.).
3. Für jede zu löschende Datei wurde festgestellt, wo ihr gültiger Inhalt schon steht oder neu hingehört. Erst dann wurde gelöscht.
4. Zum Schluss wurden alle Verweise und Links maschinell geprüft und die Regelprüfung lief (`check-rules.py`: 0 Probleme).

**Ergebnis in Zahlen:** 34 → 24 Themendateien; 40 Dateien geändert; 646 Zeilen hinzu, 3 687 Zeilen weg. Davon sind 2 860 Zeilen gelöschte Dateien, deren gültiger Inhalt anderswo steht.

## 3. Gelöschte Dateien und wohin ihr Inhalt ging

Alle gelöschten Dateien bleiben im Git-Verlauf lesbar (`git show 249231f:.qupil-wissen/…`).

| Gelöschte Datei | Was sie war | Gültiger Inhalt steht jetzt in | Bewusst nicht übernommen |
|---|---|---|---|
| `qupil-aufgaben-stunde-verlauf-architektur.md` (1 321 Zeilen) | technischer Architekturentwurf vom 06.12. (Epoch-Weg „A“) | `qupil2-datenbewahrung.md` §1–4 und §6 (Bestandsbericht, geprüfte Sicherung, kopieren statt verschieben, Archivfassungen, Löschschutz, alte Archive, Testwege A/B, Belastungstest); Roadmap §5.2 (Benutzerführung bei der Freischaltung, Abschluss-Kette mit parallelem Abschluss, Archiv-Paar); Roadmap §11 (Tabelle alt → neu, kurze Historie) | vier Datenbank-Stufen V9–V12, harte Sync-Sperre „Qupil-Sync2“, koordinierte Updates, nur noch neues Schülerheft, globale statt kartenbezogene Einstellung (alles durch Weg B bzw. D-36 ersetzt); Standard-PDF ohne Kontakt- und Elterndaten (widerspricht D-23) |
| `…-grundkonzept.md`, `…-zieldatenmodell.md` (04.12.), `…-konzept.md` (23.11.) | Vorgängerfassungen des Konzepts | Gesamtkonzept (am 05./06.12. daraus zusammengeführt); Absatz „Herkunft“ am Ende des Gesamtkonzepts | – (die Herkunftsmatrix hatte die Vollständigkeit nachgewiesen) |
| `…-herkunftsmatrix.md` | Nachweis, dass jeder gültige Abschnitt der Vorgänger im Gesamtkonzept steht | Ergebnis als Satz im Absatz „Herkunft“ des Gesamtkonzepts | die Abschnittstabelle selbst (Zweck erfüllt) |
| `…-bestand-technik.md` | technischer Ist-Zustand vom 05./06.12., nicht normativ | die noch gültigen Code-Lücken, auf `main` vom 16.12. neu geprüft: `qupil2-datenbewahrung.md` §5; der verschwundene Commit `ca6355a`: Roadmap §10 | veraltete Zeilennummern und Zustände vor den Änderungen vom 06./07.12. |
| `qupil-uebeheft-konzept.md` und `uebergabe-schueler-app.md` | Übeheft-Konzept (07.11.) und Übergabe der Schüler-App (25.11.) | zusammen in `qupil2-schueler-app.md` (neu geschrieben): alle Nutzerentscheidungen §2, gebautes Verhalten §3, Technik §4, Datenschutz §5, Bauen/Testen §6, Fallstricke §7, offene Punkte §8 | Build-Stände, Verweise auf Dateien außerhalb des Repos |
| `qupil2-autofix-protokoll.md` | Regel „was ohne Rückfrage behoben wird“ plus Fehlerchronik | die Regel als Leitlinien §4.8; die Erkenntnis zum Notiz-Entwurf in `qupil2-tests.md` | die Chronik (die Korrekturen stehen im Git-Verlauf; Leitlinien §4.5 verbietet Chroniken) |
| `qupil2-textauswahl-touch.md` | Vorgeschichte der Textauswahl, selbst als „überholt“ markiert | `qupil2-editor-touch-plan.md` §1 (Anlass), §2 (Format-Leiste unten = Nutzerentscheidung „Vorschlag B“), §5 (Testwerkzeuge) | Build-43-Details |
| `qupil2-testflight-beide-apps.md` und `qupil2-testtext-regel.md` | zwei Teile derselben TestFlight-Regeln | zusammen in `qupil2-testflight-regeln.md` (dort auch die Regel zur englischen Testtext-Fassung aus der Probierstand-Datei); der technische Anlass (iOS-Audio-Sitzung) als Nachtrag in `qupil2-lautstaerke-ios.md` | Stand der Builds vom 25.11., Stand des Testtexts vom 11.11. |
| `uebergabe.md` | Orientierung für Agenten | `README.md` (Projekt, Stand, „Gelernt aus früheren Änderungen“); Branch-Stände in Roadmap §2 | die Liste „damals offen“ (in Roadmap §5.1 gelöst) |

## 4. Neue Dateien

- **`qupil2-datenbewahrung.md` (verbindlich):** Bestandsbericht, geprüfte Sicherung, Umstellung (kopieren statt verschieben, Probelauf), Archiv und Löschschutz, sechs auf `main` geprüfte Code-Lücken, Testwege. Grundlage für Phase 1.
- **`qupil2-testflight-regeln.md` (verbindlich):** siehe oben. Unterrichtszeiten, Kontodaten und Namen bleiben bewusst im claude.ai-Projekt und kommen nicht ins öffentliche Repo.
- **dieser Prüfbericht.**

## 5. Geänderte Dateien

| Datei | Änderung |
|---|---|
| Gesamtkonzept | Kopf (Stand, Geltung) ohne Verweise auf gelöschte Dateien; zwei Tabellenzeilen mit überzähliger Spalte repariert; D-24 und D-36 verweisen für die Technik auf die Roadmap statt „bleibt offen“; O-16a-Satz „bleibt offen“ entfernt (am 15.12. entschieden); O-17 um die Klarstellung „Knopf ist eine Handlung, keine Voreinstellung“ ergänzt; O-18 nur noch einmal erklärt statt dreimal; O-01–O-13 mit technischem Status; O-09 erledigt; D-34 um E8 ergänzt; Protokollzeile 16.12.; Absatz „Herkunft“ und neuer „Nächster Schritt“ |
| Roadmap | Kurzfassung und Branch-Tabelle neu (16.12.); verworfene Ansätze ergänzt; Probierstand-Abweichungen (§4); Abschluss-Kette mit Wiederholung, parallelem Offline-Abschluss und altem Kartenwert; Archiv-Paar; Datenmodell §5.3 mit `lesson_card`, `own_fields`, Abschluss je Schüler, `task_feedback`, `coupling.end_state`; §7.0-Tabelle repariert, E8 ergänzt; Phase 1 berichtigt (siehe §6, Nr. 1); Phase 6 legt Karten je `shared_key` an; §8 ohne Ich-Absatz; §11 neu (Rangfolge, Historie, alt → neu, O-Fragen, Abgleich E1/E2/E4) |
| Entwicklungsleitlinien | §4.5 Pflege von `.qupil-wissen` (Nutzerauftrag 16.12.); §4.6 Testregel präzisiert; §4.8 Auto-Fix; §5.1 gekürzt (offene Liste ist gelöst); §5.2 Epoch-Projekt auf vier Sätze Historie; §6 ohne Doppelung von D-36 |
| Projektentscheidungen | nach Bereichen und Datum geordnet; englische Zeilen übersetzt; jede Entscheidung erhalten; teilweise abgelöste (Übeheft 06.11., Testregel 06.11.) markiert mit Verweis; Entscheidungen vom 15./16.12. ergänzt |
| README | neu als Einstieg: Projekt in fünf Sätzen, Lesereihenfolge, Rangfolge, Stand, Statuslegende, alle Dateien nach Status, kurze Historie |
| `qupil2-schueler-app.md` | neu geschrieben (siehe §3) |
| `qupil2-editor-touch-plan.md` | auf Regeln und Stand gekürzt; Lauf-IDs, APK-Prüfsummen und Merge-Chronik entfernt; Textauswahl-Vorgeschichte aufgenommen |
| `qupil2-tests.md` | Regeln präzisiert; veraltete Fallzahl („18 Fälle“) und Nachträge (Chronik) entfernt; Testliste ergänzt um `tasks`, `metronome`, `v8_wal_writer`, `rules`, Sanitizer |
| `qupil2-stand-sync-und-funktionen.md` | Karten-Bedienung nach `203f85b` berichtigt; Schema-3/4/5-Update-Hinweise entfernt; Verweis auf privaten Starter klargestellt |
| `qupil-idee-probierstand.md` | als „nicht das Zielmodell“ gekennzeichnet; Abweichungen vom Gesamtkonzept aufgeführt; offener Fix als erledigt (`ea506c5`) |
| `qupil-planung-konzept.md` | Bedienung „beim Wischen“ → Menü „⋯“; Idee „Rückmeldung je Block“ als überholt markiert |
| `qupil2-doppelstunde.md` | Ausblick an Roadmap Phase 6 angepasst (eine Karte je `shared_key`) |
| `qupil2-regel-antippbar.md` | Stand: Korrektur seit Build 62; offener Rest benannt |
| `qupil2-geraeteversionen.md` | „Schema zurzeit 7“ → 8 |
| `qupil2-zuruecksetzen.md` | CI-Störungen vom 19.11. entfernt |
| `qupil2-logo.md` | SVG-Quelltexte entfernt (liegen in `assets/icons/`) |
| `qupil2-lokale-qt683-umgebung.md` | Ergebnistabellen durch einen Satz ersetzt; Status erklärt Abgrenzung zur Cloud-Umgebung (Qt 6.4) |
| `qupil2-i18n-darkmode.md` | veraltete Pfade und Textanzahl berichtigt |
| übrige (`aeltere-kopie`, `android-fenster`, `erinnerungen`, `lautstaerke-ios`, `oberflaeche-grundsaetze`, `tastatur-und-eingabefenster`) | einheitlicher Kopf mit Stand und Status statt des Hinweises „Historische Themendatei … OpenCode“; Inhalt unverändert |
| `tools/dev/check-rules.py` | Fehlermeldung verweist auf `qupil2-editor-touch-plan.md` statt auf die gelöschte Datei |

## 6. Gefundene Widersprüche und wie sie gelöst sind

| Nr. | Widerspruch | Lösung |
|---|---|---|
| 1 | Roadmap Phase 1 (Fassung 15.12.) hätte Kontakt-/Elterndaten und Rückmeldungen aus der PDF genommen; D-23 verlangt, dass bestehende PDF-Inhalte bleiben | Phase 1 berichtigt: bestehende Inhalte bleiben, Aufgaben und Rückmeldungen kommen dazu, nur Interna (Vorbereitung, offene Planungen, Schülerfragen) fehlen in der PDF |
| 2 | Architekturentwurf gegen Weg B und D-36 (globale Einstellung, harte Sperre, V9–V12) | Entwurf entfernt, gültige Teile übernommen (§3) |
| 3 | Gesamtkonzept nannte O-16a „offen“, obwohl am 15.12. entschieden | Satz entfernt; Entscheidung steht in der O-16-Zeile und im Detailabschnitt |
| 4 | Gesamtkonzept nannte die Kompatibilitätsstrategie (D-24) und den Mehrgerätefall (D-36) „offen“ | Verweis auf Roadmap §5 und §5.2 |
| 5 | Gesamtkonzept §8 führte O-01–O-13 als „Offen“, die Roadmap beantwortet sie | Status je Frage nachgetragen |
| 6 | „Tipp auf Notiz macht neue Notiz“ und „Knopf beim Wischen“ (Stand Nov.) gegen Code seit `203f85b` | an den Code angepasst (Sync-und-Funktionen, Planung) |
| 7 | Testregel „jede neue Funktion → Testfall“ gegen „keine zusätzlichen Tests“ (25.11.) | kein echter Widerspruch: Ablauf-Testfall ja, keine Extra-Fälle nur für einzelne Bedienelemente; so in Leitlinien §4.6, Tests und Projektentscheidungen |
| 8 | Leitlinien §5.1 listete Punkte als „offen/fehlerhaft“, die Roadmap §5.1 löst | Liste durch Verweis ersetzt |
| 9 | Planung: „Blöcke brauchen später eine Kennung für Rückmeldungen“ gegen Zielmodell (Rückmeldung je Aufgabe) | als überholt markiert |
| 10 | Übeheft-Entscheidung 06.11. (Aufgaben nur bei Kopplung, Punkte nicht privat) gegen D-22/D-04/D-36 | beide erhalten; die ältere als „teilweise abgelöst“ markiert, mit Verweis |
| 11 | Schema-Angabe 7, Verweise auf nicht vorhandene Dateien (`claude/…`, `qupil2-testflight.md`, `qupil2-uebergabe.md`), Meldung der Regelprüfung auf gelöschte Datei | berichtigt |
| 12 | formale Fehler: zwei Tabellenzeilen mit Zusatzspalte im Gesamtkonzept; E7-Zeile außerhalb der Tabelle und unerklärter Verweis „(E-03)“ in der Roadmap; O-18 dreifach erklärt | repariert |

**Kein Widerspruch zu einer fachlichen Entscheidung des Nutzers musste aufgelöst werden.** Die Abweichungen lagen immer in technischen oder veralteten Texten. Ein Punkt war nicht entschieden und wurde dem Nutzer gestellt (E8, siehe §7).

## 7. Entscheidungen des Nutzers in diesem Schritt

- **16.12.2026, Pflege-Regel:** `.qupil-wissen` wird bei jeder Entscheidung mitgeprüft (Leitlinien §4.5).
- **16.12.2026, E8:** Schülerfragen mit Antworten stehen im internen Archiv und in der Privatfassung der PDF, nicht in der Standardfassung. Eingetragen in Gesamtkonzept D-34 und Protokoll, Roadmap §7.0 und Phase 1, Datenbewahrung §4, Projektentscheidungen.
- **16.12.2026, O-09:** Auf die Suche nach dem verschwundenen Rückmeldungs-Fix `ca6355a` wird verzichtet, weil das Zielmodell ihn ersetzt.

## 8. Kontrolle: Nutzerentscheidungen erhalten

Geprüft wurde, dass jede in den gelöschten Dateien genannte Nutzerentscheidung weiterhin in einer gültigen Datei steht. Beispiele:
- Übeheft 06.11. (Notizen immer privat, Teilen per Messenger, Planung beim gekoppelten Schüler im Aufgaben-Editor) → `qupil2-schueler-app.md` §2–3 und Projektentscheidungen.
- Geräteinfos bewusst wenig (24.11.), Duzen in der Schüler-App, Name „Qupil – Musik üben“ (20.11.) → `qupil2-schueler-app.md` §2.
- Format-Leiste unten (10.11.) → `qupil2-editor-touch-plan.md` §2.
- Keine Builds von Hand, Rhythmus, nie in der Unterrichtszeit, Testtext nur mit Geprüftem → `qupil2-testflight-regeln.md`.
- Auto-Fix-Grenzen (06.11.) und Bild-Durchgang vor UI-Commits (09.11.) → Leitlinien §4.8.
- D-01–D-36, I-01–I-29, O-Entscheidungen → unverändert im Gesamtkonzept; dort wurden nur Status-, Verweis- und Formfehler korrigiert sowie E8 ergänzt.

## 9. Grenzen dieser Prüfung

- Die englischen technischen Dokumente im Repo unter `docs/` wurden **nicht** auf Widersprüche zu `.qupil-wissen` geprüft. Sie beschreiben Code und folgen ihm.
- Aussagen über gebautes Verhalten wurden nur dort gegen den Code geprüft, wo sie anderen Aussagen widersprachen (Stichproben in §2). Sonst gilt ihr Hinweis „bei Abweichungen gilt der Code“.
- Die Dateien im claude.ai-Projekt (außerhalb des Repos) wurden nicht aufgeräumt; nur die Roadmap dort wurde auf den Repo-Stand gebracht.
- Keine CI-Läufe nötig außer der Regelprüfung; kein Code geändert.

## 10. Offen

- **E3 / O-14** (Verbinden und Trennen von Karten mit unterschiedlicher Einstellung) wird vor Phase 7 gestellt.
- Die ältere Testdatei `idea-fold-arrow` soll in `idea-demo` aufgehen (klein, entfällt mit dem Probierstand).

## 11. Nachtrag: Abgleich mit `docs/` und der README im Projektstamm

Beim anschließenden Abgleich mit den englischen Technikdokumenten fielen vier Fehler auf, die mit diesem PR entstanden oder stehen geblieben waren. Sie sind berichtigt:
- Die README im Projektstamm nannte noch „technical inventory and an architecture draft“ in `.qupil-wissen`. Der Satz beschreibt jetzt den neuen Inhalt.
- `projekt-entscheidungen.md` führte „Codesignatur über SignPath gewünscht“ als gültig. Die Entscheidung wurde am 04.11.2026 abgelöst: Microsoft Store statt SignPath. Das ist jetzt markiert.
- `qupil2-schueler-app.md` beschrieb den Kopplungslink falsch. Richtig ist base64url-JSON nach `#`, laut `src/shared/Booklet.h`.
- `qupil2-i18n-darkmode.md` nannte für die Darstellung den alten Ort „Mehr“ statt „Einstellungen“.
