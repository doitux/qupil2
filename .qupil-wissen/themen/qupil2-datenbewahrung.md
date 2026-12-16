# Qupil 2 – Datenbewahrung: Sicherung, Archiv, Löschschutz, Altdaten

**Stand:** 16.12.2026  
**Status:** Verbindlich. Diese Datei sagt, *wie* die Sicherheitsgrenzen S1, S2 und S5 (Leitlinien §2) bei Sicherung, Archiv, Löschen und Umstellung eingehalten werden. Fachlich maßgeblich sind D-23, D-29, D-33, D-34 und I-20 im Gesamtkonzept; der Zeitplan steht in der Roadmap (Phase 1, 5 und 6).  
**Herkunft:** Abschnitte 4.5 und 7 des Architekturentwurfs vom 06.12.2026 und die Codebefunde des technischen Bestands vom 05./06.12.2026 (beide inzwischen entfernt). Die Befunde in §5 wurden am 16.12.2026 auf `main` nachgeprüft.

Hintergrund: In Qupil stecken bei manchen Lehrkräften über zehn Jahre Unterrichtsdaten, zum Teil aus Qupil 1.x übernommen. Verloren gehen darf davon nichts, auch nicht durch einen Fehler beim Archivieren, Löschen, Synchronisieren oder Umstellen.

## 1. Bestandsbericht

Vor jeder Umstellung und als Funktion für die Fehlersuche:

- Anzahl je Tabelle: Schüler, Unterricht, Mitgliedschaften, Notizen, Werke, Aktivitäten, Vorspiele, Aufgaben, Planungen, Archive.
- Datumsbereiche (früheste und letzte Notiz, Werk, Aufgabe).
- Herkunft: `meta.imported_from`, `imported_revision`, `imported_at`, `imported_copy`. Wurde aus Qupil 1.x übernommen, und gibt es die Sicherungskopie `backups/qupil1-*.db` noch?
- Gibt es Inhalte, die nur in alten Archiveinträgen liegen?
- **Nur Zahlen, Datumsbereiche und Prüfsummen. Keine Namen, keine Notiztexte.**

## 2. Geprüfte Sicherung

1. Datenbank konsistent sichern (WAL und SHM berücksichtigen; `VACUUM INTO` liefert eine geschlossene Kopie).
2. `PRAGMA integrity_check` auf der Kopie.
3. Kopie nur lesend öffnen und die Zahlen aus §1 vergleichen.
4. SHA-256 der Sicherung festhalten.
5. Vor einer Umstellung zusätzlich eine Kopie außerhalb des App-Ordners anbieten und die vorhandene `backups/qupil1-*.db` mitsichern.
6. Wiederherstellung in einem getrennten Profil prüfen: Sicherung zurückkopieren, öffnen, Zahlen vergleichen.

Gelingt einer dieser Schritte nicht, gilt die Sicherung als nicht vorhanden. Was eine Sicherung voraussetzt (Umstellung, Zurücksetzen, Ersetzen), findet dann nicht statt.

## 3. Umstellung: kopieren statt verschieben

- Bestehende Tabellen (`note`, `piece`, `membership`, `activity`, `event`, `student_archive`, `task`, `plan`) werden inhaltlich nicht umgeschrieben. Neue Tabellen bekommen Kopien oder Verweise.
- Die alte Tabelle `task` bleibt als Altbestand stehen; neue Aufgaben verweisen über `source_task_id` auf ihr Original. Der Archivgenerator liest alt und neu und vermeidet Doppelungen über diesen Verweis.
- Ablauf: Bestandsbericht → geprüfte Sicherung → Umstellung in einer Transaktion → zweiter Bestandsbericht. Weichen alte Tabellen ab, wird zurückgerollt.
- Für echte Daten zuerst ein Probelauf an einer Kopie mit datenneutralem Bericht; die echte Umstellung erst danach und nur mit ausdrücklicher Freigabe.
- Die Umstellung ist wiederholbar: Ein zweiter Lauf erzeugt keine Doppelungen.

## 4. Archiv und Löschschutz

**Inhalt (D-29):** Das interne Archiv eines Schülers enthält alles Verfügbare: Stammdaten und Kontakte, Aktivitäten, Unterrichtszeiträume, Notizen mit Blöcken, Werke, Aufgaben mit Punkten und Zuständen, Rückmeldungen und Runden, Korrekturen, Schülerfragen mit Antworten und Gelesen-Status, „offen seit“, offene Planungen und Vorbereitungstexte, Leihinstrument- und Bibliotheksangaben, Vorspielteilnahmen, Erinnerungen. Fehlende alte Daten werden nicht erfunden.

**Zwei Fassungen:** Ab Schema 9 liegt die vollständige Fassung in `student_archive.internal_content`, die Standardfassung für die PDF in `content` (D-34). Bis dahin gibt es eine Fassung; Teile, die nach D-34 nur in die Privatfassung gehören (Vorbereitungstexte, offene Planungen, Schülerfragen nach E8, später „Nur für mich“), sind darin als intern markiert und fehlen in der PDF (Roadmap Phase 1).

**Zusammengehörigkeit:** Beide Fassungen tragen dieselbe Archivstand-Kennung (`format_version` plus Prüfsumme des Inhalts). Passen sie nach einer Synchronisation nicht zusammen – etwa weil ein älteres Gerät nur `content` geändert hat –, gilt der Eintrag als nicht bestätigt.

**Harte Regel (I-20):** Gelöscht wird ein Schüler nur, wenn das Archiv gespeichert, zurückgelesen und gegen die Quelldaten geprüft ist. Scheitert das oder bleibt es unbestätigt, bricht der Ablauf ab, ohne Erfolgsmeldung. Ist das Archiv da, die Entkopplung aber nicht sicher beendet, bleibt der Schüler mit „Entkopplung ausstehend“ bestehen; die Entkopplung wird bei Serververbindung wiederholt (D-33).

**Alte Archive (aus Qupil 1.x und frühen Qupil-2-Versionen):**
- bleiben unverändert und lesbar; sie bekommen `format_version = 0` und kein `internal_content`;
- gelten nicht rückwirkend als geprüfte Standardfassung, denn sie können private oder fremde Inhalte enthalten; beim Anzeigen und Exportieren steht ein Hinweis;
- werden einem Schüler nie über Namensgleichheit zugeordnet, nur nach ausdrücklicher Bestätigung;
- ein fehlendes Datum heißt „Datum unbekannt“, es wird keines erfunden;
- eine neue Archivierung überschreibt einen alten Eintrag nicht still; sein Inhalt wird vorher gesichert.

## 5. Lücken im Code vor Phase 1 (geprüft am 16.12.2026) und ihr Stand

Phase 1 hat die Punkte 1–5 behoben (Prüfbericht `pruefberichte/2026-12-16-phase-1-datensicherung.md`): Löschen nur nach zurückgelesenem Archiv und beendeter Kopplung, vollständiges Archiv mit internem Teil, Aufgaben zählen als Inhalt einer Mitgliedschaft, unlesbare Datenbank samt WAL aufbewahrt. Dazu geprüfte Sicherungen (`Database::verifiedBackupTo`, Bestandsbericht `Inventory`) und eine Sperre gegen zwei Qupil auf demselben Datenordner. Nach drei Reviews kamen dazu: Aufbewahren alles oder nichts, sauberer Abbruch bei gescheiterter Sicherung, kein Archiv bei Lesefehlern, Löschsperre bis zur bestätigten Entfernung der Freigabe, Archiv-Umwandlung im Hintergrund nur nach geprüfter Sicherung, keine PDF bei kaputten Markern (Prüfbericht §7). Nach Nachprüfung und Mini-Runde (§8, §9): Schüler werden erst gelöscht, wenn ihr Link nachweislich nicht mehr funktioniert (Qupil fragt den Link selbst); Archiveinträge werden nur umgewandelt, wenn sie genau so in einer geprüften Sicherung stehen; gesichert wird, sobald überhaupt Daten da sind; ersetzt wird alles oder nichts. Scheitert die Sicherung vor einer einmaligen Umwandlung, wird still übersprungen und beim nächsten Start neu versucht; ein sichtbarer Hinweis kommt in Phase 8 (Nutzerentscheidung 16.12.2026, Variante A). Punkt 6 bleibt bewusst so. Der Befund vor Phase 1 lautete:

1. **Archivieren und löschen prüft nichts.** `qml/pages/StudentDetail.qml` ruft `Docs.archiveStudent()`, dann gegebenenfalls `Booklet.endCoupling()` (ohne zu warten) und sofort `Data.deleteStudent()` auf. Rückgabewerte werden nicht ausgewertet, die Erfolgsmeldung kommt immer. `DocumentService::archiveStudent()` ignoriert beim erneuten Archivieren das Ergebnis von `Store::update()`.
2. **Aufgaben fehlen im Archiv.** `studentArchiveHtml()` liest keine Aufgaben, Rückmeldungen, Schülerfragen und offenen Planungen. `deleteStudent()` setzt aber Notizen, Werke, Planungen und Aufgaben auf gelöscht. Aufgaben eines gelöschten Schülers sind danach nirgends mehr sichtbar.
3. **Kopplung beim Löschen.** `deleteStudent()` behandelt den Kopplungsdatensatz nicht; schlägt das Entfernen des Freigabelinks fehl, kann eine aktive Kopplung ohne Schüler zurückbleiben.
4. **Versehentlich angelegte Mitgliedschaft.** `DataService::endMembership()` entfernt eine weniger als 30 Tage alte Mitgliedschaft samt Planungen, wenn sie keine Notizen und Werke hat. Aufgaben zählen dabei nicht als Inhalt und bleiben mit Verweis auf die gelöschte Mitgliedschaft zurück.
5. **Unlesbare Datenbank.** Wählt man danach „Wiederherstellen“ oder „Übernehmen“, wird nur die Hauptdatei nach `backups/unreadable-*.db` verschoben; `-wal`/`-shm` werden gelöscht (Befund F1 im Prüfbericht vom 15.12.2026).
6. SQLite läuft ohne Fremdschlüssel (`PRAGMA foreign_keys = OFF`); die Zusammenhänge sichert allein `DataService`.

## 6. Testwege und Testdaten

Nur erfundene Daten.

- **Testweg A – Qupil 1.x → Qupil 2 → Umstellung → Archiv:** synthetische 1.x-Datenbank mit echtem 1.4.1-Schema (`LegacyFixture`), Übernahme über `TakeOver`/`LegacyImporter`, Umstellung, vollständiges Archiv.
- **Testweg B – Qupil-2-Beta mit übernommenen 1.x-Daten und späteren Qupil-2-Daten** (der wichtigste, weil er der echten Nutzung entspricht): zusätzlich Notizen, Planungen, Aufgaben mit Hinweisen und Rückmeldungen, Gruppenaufgaben, verbundene Unterrichtstage, Werke, Vorspiele, Aktivitäten, Bibliothek, Erinnerungen, Kopplung mit Fragen, neue Archive.
- **Testdaten:** Langzeitbestand 2014–2026 (mehrere Schüler, Einzel- und Gruppenunterricht, über 200 Notizen, 30 Werke, beendete Mitgliedschaften, zwei alte Archive); Beta-Bestand auf Schema 8; „unsaubere“ Daten aus `LegacyFixture::messyData()`.
- **Abnahme:** Zahlen und Datumsbereiche stimmen; Inhalte und Zuordnungen stimmen (Notiztexte, Werke, Aufgabentexte, Zeiträume, Fragen mit Gelesen-Status); alte Tabellen unverändert; alte und neue Archive getrennt und lesbar; keine fremden Schülerdaten in einem Archiv; nichts erfunden; Umstellung wiederholbar; Sicherung wiederherstellbar; Standard-PDF ohne interne Inhalte; vor dem Löschen ist das Archiv zurückgelesen und abgeglichen.
- **Fehlerfälle:** fehlende Tabellen oder Spalten, unlesbare Daten, verwaiste Datensätze, gleichnamige Schüler und Archive, kaputtes JSON, Schreib-, Kopplungs- und Löschfehler, Abbruch mitten in der Umstellung, doppelte Ausführung.
- **Belastungstest** (eigenes Testlabel, nicht im schnellen `ctest`): 1.000 Schüler, 100.000 Notizen mit Werken, Aufgaben, Planungen und Archiven; geprüft werden vollständige Schlüsselmengen und Prüfsummen, nicht nur Stichproben.
