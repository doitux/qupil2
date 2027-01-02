# Qupil – Projektwissen

**Stand:** 16.12.2026 (aufgeräumt: Widersprüche beseitigt, Doppelungen zusammengeführt, überholte Planungen entfernt)

Dieses Verzeichnis sichert die Entscheidungen und das Wissen, das sonst in Chats und Sitzungen verloren ginge. Es richtet sich an Entwicklungsagenten (jedes Modell) und an Menschen ohne Vorwissen. Es liegt im **öffentlichen** Repository `doitux/qupil2`: keine echten Schülerdaten, Zugangsdaten, Kopplungslinks, Unterrichtszeiten oder privaten Archive aufnehmen.

## Das Projekt in fünf Sätzen

Qupil 2 ist der Neubau von Qupil 1.4.1 (Unterrichtsverwaltung für Musiklehrkräfte) mit Qt 6, C++ und QML – eine Codebasis für Windows, Linux, macOS, iPad, iPhone und Android. Dazu kommt eine zweite App für Schülerinnen und Schüler, „Qupil – Musik üben“, im selben Repository. Die Daten liegen lokal in SQLite und werden per WLAN oder über die eigene Nextcloud synchronisiert, verschlüsselt und ohne zentralen Server. Private Unterrichtsnotizen gehen nie an Schüler. Die große laufende Arbeit ist „Aufgaben, Stunde, Verlauf“: Übeaufgaben über mehrere Stunden führen, mit Rückmeldung der Schüler und einem unveränderlichen Verlauf.

## Womit anfangen

1. [Entwicklungsleitlinien](themen/qupil2-entwicklungsleitlinien.md) – **verbindlich**: Leitsatz, Sicherheitsgrenzen S1–S5, Rollen, Arbeitsweise bei jeder Änderung (§4.6), Prüfberichte (§4.7), was ohne Rückfrage behoben wird (§4.8), Freigabegrenzen (§5.3).
2. [Roadmap „Aufgaben, Stunde, Verlauf“](themen/qupil2-roadmap-aufgaben.md) – **verbindlicher Arbeitsplan**: Kurzfassung, Stand der Branches, Architektur Weg B, Datenmodell, Entscheidungen E1–E8, Phasen 0–8, Verhältnis zu früheren Planungen (§11).
3. [Gesamtkonzept „Aufgaben, Stunde, Verlauf“](themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md) – **fachlich maßgeblich**: Entscheidungen D-01 bis D-36, Akzeptanzfälle. Die Technik richtet sich nach ihm.
4. [Projektentscheidungen](projekt-entscheidungen.md) – übergreifende Entscheidungen des Nutzers mit Datum.

Rangfolge bei Widerspruch: fachliche Entscheidungen des Nutzers (Gesamtkonzept, Projektentscheidungen) → Leitlinien → Roadmap → übrige Dateien. Für gebautes Verhalten ist der Code maßgeblich. Ein gefundener Widerspruch wird nicht still aufgelöst, sondern dem Nutzer vorgelegt (Leitlinien §4.5).

## Stand der Arbeit (16.12.2026)

- `main` enthält Phase 0 der Roadmap (Arbeitsregeln, Regelprüfung, Sanitizer-Lauf). Als Nächstes kommt Phase 1: Datenbewahrung.
- `Schema::Version` ist produktiv 8 und bleibt es bis Phase 6. Es gibt keine produktive Migration echter Daten ohne ausdrücklichen Auftrag.
- Ausführender Agent ist Claude; OpenCode ist pausiert.
- Welche Branches es gibt und was mit ihnen geschieht: Roadmap §2.

## Statusangaben in den Dateien

Jede Datei nennt oben **Stand** und **Status**:

- **Verbindlich:** eine Regel, an die sich jede Änderung hält.
- **Beschreibt gebautes Verhalten:** so ist es umgesetzt; bei Abweichungen gilt der Code.
- **Nachweis:** Prüfbericht oder Überblick ohne eigene Regeln.

## Alle Dateien

**Verbindlich**
- [Entwicklungsleitlinien](themen/qupil2-entwicklungsleitlinien.md)
- [Roadmap „Aufgaben, Stunde, Verlauf“](themen/qupil2-roadmap-aufgaben.md)
- [Aufräumschritt vor Phase 5: Bestandsaufnahme und Plan](themen/qupil2-aufraeumschritt-plan.md)
- [Gesamtkonzept „Aufgaben, Stunde, Verlauf“](themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md)
- [Datenbewahrung: Sicherung, Archiv, Löschschutz, Altdaten](themen/qupil2-datenbewahrung.md)
- [TestFlight: Regeln für beide Apps und den Testtext](themen/qupil2-testflight-regeln.md)
- [Grundsätze für eine aufgeräumte Oberfläche](themen/qupil2-oberflaeche-grundsaetze.md)
- [Was antippbar aussieht, reagiert](themen/qupil2-regel-antippbar.md)
- [Textbearbeitung per Finger](themen/qupil2-editor-touch-plan.md)
- [Tastatur und Eingabefenster](themen/qupil2-tastatur-und-eingabefenster.md)
- [Automatische Tests](themen/qupil2-tests.md)

**Beschreibt gebautes Verhalten**
- [Sync und Funktionen](themen/qupil2-stand-sync-und-funktionen.md) – Überblick über die ganze Lehrer-App
- [Schüler-App „Qupil – Musik üben“ und Übeheft](themen/qupil2-schueler-app.md)
- [Stundenplanung („Planung“)](themen/qupil-planung-konzept.md)
- [Zweimal Einzelunterricht pro Woche](themen/qupil2-doppelstunde.md)
- [Erinnerungen für einen Unterricht](themen/qupil2-erinnerungen.md)
- [Geräte nennen ihre Version; Geräteliste](themen/qupil2-geraeteversionen.md)
- [Zurücksetzen auf einem Gerät; Mac-App](themen/qupil2-zuruecksetzen.md)
- [Ältere Kopie auf neueren Daten](themen/qupil2-aeltere-kopie.md)
- [Android: Fenster, Systemleisten, Neustart, Entwürfe](themen/qupil2-android-fenster.md)
- [Klänge, Metronom und Lautstärke auf iPad/iPhone](themen/qupil2-lautstaerke-ios.md)
- [Sprachen und Dark Mode](themen/qupil2-i18n-darkmode.md)
- [Logo und App-Icon](themen/qupil2-logo.md)
- [Probierstand „Neue Idee ausprobieren“](themen/qupil-idee-probierstand.md) – nicht das Zielmodell
- [Lokale Build- und Testumgebung mit Qt 6.8.3](themen/qupil2-lokale-qt683-umgebung.md)

**Nachweis**
- [Projektentscheidungen](projekt-entscheidungen.md)
- [Prüfberichte](pruefberichte/) – nach Leitlinien §4.7

## Wo weitere Technik steht

Die englische technische Referenz liegt unter `docs/`: `sync.md` (Sync, Verschlüsselung, Schema-Stufen, Geräteversionen), `student-app.md` (Schüler-App und Übeheft), `text-touch.md` (Textauswahl), `testing.md` (Tests und Plattformläufe), `i18n.md` (Sprachen, Dark Mode), `microsoft-store.md` (Windows-Store-Paket). Dazu `tools/dev/README.md` (lokale Hilfsprogramme, `check-all.sh`). Aufteilung: `docs/` sagt, wie der Code funktioniert, und wird mit dem Code geändert; dieses Verzeichnis hält Entscheidungen, Regeln und kurze Zusammenfassungen (Leitlinien §4.5). Der Machbarkeitstest für Weg B liegt nur auf dem Branch `experiment/additive-tasks-feasibility` (`docs/feasibility-additive-tasks-2026-12-14.md`).

## Gelernt aus früheren Änderungen

- Den Exit-Code des Builds immer prüfen; sonst testet man versehentlich den alten Stand.
- Touch, Bildschirmtastatur und physische Tastatur verhalten sich auf Android, iOS und Desktop verschieden (Dateien oben).
- Auf iOS löst schon das Lesen von `canPaste` eine Rückfrage zur Zwischenablage aus.
- Auf Android nie `QAccessible::setActive(true)` aufrufen; der Start hängt.
- Tests und Testdaten lösen nie eine echte Synchronisation aus.
- Modulübergreifende Änderungen brauchen eine kurze Auswirkungsprüfung: Was hängt daran, was muss unverändert bleiben, welcher Test beweist das.

## Historie in Kürze

- Okt.–Nov. 2026: Aufbau von Qupil 2 und der Schüler-App, zwei Claude-Sicherungen vom 25.11.2026 als Grundlage dieses Verzeichnisses.
- Ende Nov. bis 08.12.2026: Konzept „Aufgaben, Stunde, Verlauf“ in mehreren Fassungen, am 05./06.12. zum Gesamtkonzept zusammengeführt.
- 06.–14.12.2026: ein schwerer Architekturentwurf (vier Datenbank-Stufen, harte Sync-Sperre, koordinierte Updates) und das „Epoch-Projekt“, beide von OpenCode. Am 14./15.12.2026 durch den einfacheren Weg B ersetzt; die Branches bleiben als Archiv (Roadmap §11).
- 16.12.2026: Aufräumen dieses Verzeichnisses. Entfernte Dateien (Vorgängerkonzepte, Architekturentwurf, Herkunftsmatrix, technischer Bestand, alte Übergaben, Protokolle) sind im Git-Verlauf einsehbar.
