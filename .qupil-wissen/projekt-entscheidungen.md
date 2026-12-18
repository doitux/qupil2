# Projektentscheidungen des Nutzers (Überblick)

**Stand:** 16.12.2026 (Grundlage: Projektgedächtnis bis 25.11.2026, ergänzt um die Entscheidungen bis 16.12.2026)  
**Status:** Nachweis. Hier stehen die übergreifenden Entscheidungen des Nutzers knapp mit Datum, nach Bereich geordnet. Jede Entscheidung bleibt erhalten; überholte sind als „abgelöst“ markiert, mit Verweis auf die neue. Persönliche und administrative Angaben stehen nicht im Repo.

**Wo die Einzelheiten stehen:** Fachliche Regeln für „Aufgaben, Stunde, Verlauf“ (D-01 bis D-36, O-Fragen) im [Gesamtkonzept](themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md); technische Entscheidungen E1–E8 in der [Roadmap](themen/qupil2-roadmap-aufgaben.md) §7; Arbeitsregeln in den [Entwicklungsleitlinien](themen/qupil2-entwicklungsleitlinien.md). Diese Datei wiederholt sie nicht, sondern verweist.

## Produkt und Plattformen

- Qupil 2 ist ein kompletter Neubau von Qupil 1.4.1 (Qt/C++ mit QWidgets, nur Desktop) mit einer Codebasis für Windows, Linux, macOS, iPad, iPhone und Android, weiter auf Qt. Alte Abhängigkeiten (TinyXML, Boost, SDL usw.) werden durch Qt-Bordmittel ersetzt. Repo: github.com/doitux/qupil2; frühere Versuche („Qupil-Qt6“) werden ignoriert. GitHub Actions bauen bei jeder Änderung.
- Sync per WLAN und über Nextcloud, ohne zentralen Server. Externe Backups als Datenbank-Abzug bleiben möglich.
- **16.12.2026, Variante A:** Die eigenen Geräte gleichen über Nextcloud, über WLAN oder beides ab, wie bisher. Qupil Üben setzt die Nextcloud voraus; die App sagt das ausdrücklich („Für Qupil Üben brauchen Sie eine Nextcloud“). Kein eigener Qupil-Server. Weitere Speicher (WebDAV allgemein, Dropbox, OneDrive, Google Drive, iCloud) werden vorerst nicht verfolgt, weil die großen Anbieter das Hochladen der Schüler ohne Konto nicht oder nur mit Firmen-/Schulkonten erlauben; Merkposten: MagentaCLOUD später einmal mit Qupil ausprobieren.
- Englisch ist Standardsprache, Deutsch erste Übersetzung mit dem Wortlaut aus 1.4.1, dazu Französisch und Spanisch. Dark Mode folgt dem System.
- **Qupil wird veröffentlicht** (Store und Website); das bestimmt die Ansprüche an Datensicherheit und Kompatibilität.

## Gestaltung und Bedienung

- Look Pflaume/Limette (Entwurf „A“ hell); neues Logo im Aufbau des alten, in allen App-Paketen (19.10.2026; Einzelheiten `themen/qupil2-logo.md`).
- **03.11.2026, dauerhaft:** Bei jeder neuen Funktion mitdenken, dass die Oberfläche aufgeräumt bleibt und nicht „zerfasert“; die laufende Stunde zeigt Planung oder letzte Notiz, nicht beides (`themen/qupil2-oberflaeche-grundsaetze.md`).
- **09.11.2026, dauerhaft:** Unlesbare oder unsichtbare Einträge (z. B. in Auswahllisten) vor dem Commit prüfen, damit sie nicht beim Nutzer ankommen.
- **20.11.2026, dauerhaft:** Kombinationen mit dem Vorhandenen vor dem Bau durchdenken (Grundsatz 11).
- **23.11.2026:** Ein Tipp auf eine Notiz- oder Aufgabenkarte klappt nur auf; alle Aktionen stehen in einem einheitlichen Menü „⋯“.
- **24.11.2026:** Lange Hinweise brechen in ihren Feldern um; mehrzeilige private Notizen auf Karten ebenso, statt abgeschnitten zu werden.
- **25.11.2026, dauerhaft:** Was antippbar aussieht, reagiert – als Arbeitsprinzip, ohne zusätzliche Tests (`themen/qupil2-regel-antippbar.md`).

## Schüler-App und Übeheft

- **27.10.2026:** Schüler-App als eigene, zweite App (digitales Hausaufgabenheft, eigene Daten des Schülers, Sync ohne Server und ohne gleiches WLAN).
- **27.10.2026, erledigt:** Überlegung, Hausaufgaben in einzelne Aufgaben zu teilen, damit Schüler je Aufgabe zurückmelden können; vorher mit Kollegen besprechen. Umgesetzt mit der Entscheidung vom 06.11.2026.
- **06.11.2026:** Notizen bleiben unverändert und immer privat; Aufgaben sind eigene Datensätze mit Überschrift und Hinweisen. Teilen per Messenger nimmt eine aktiv gewählte Notiz. Private Notizen sind eher selten, Aufgaben der Normalfall.
  - **Teilweise abgelöst** durch das Gesamtkonzept (Dezember 2026): Aufgaben gibt es auch ohne Kopplung (D-22), Punkte können privat sein (D-04), „Aufgaben verwenden“ je Karte (D-36). Die damalige Eingabe „Variante A“ ist bis zur Umstellung gebaut.
- **20.11.2026:** Die Schüler-App heißt „Qupil – Musik üben“ (unter dem Icon „Qupil Üben“ / „Qupil Practice“).
- **24.11.2026:** Was die Lehrkraft über Schülergeräte erfährt, bleibt bewusst wenig (`themen/qupil2-schueler-app.md` §2).
- **25.11.2026:** Die Schüler-App kommt mit in den Sammellauf; ihr Testtext wird automatisch gesetzt.

## Aufgaben, Stunde, Verlauf

- **23.11.2026:** Aufgaben müssen pausieren können („bis etwa …“), sichtbar bleiben, aber nicht wöchentlich abgefragt werden. Aufgaben sollen sich per Einstellung ausblenden lassen, damit „nur Notizen“ parallel möglich bleibt. → Im Gesamtkonzept aufgegangen (Pausieren, D-36).
- **23.11.2026:** Stufe 1 als Probierstand im normalen Testbuild (erfundene Schüler, nichts gespeichert); die Stufen kommen nicht ins Konzeptpapier (`themen/qupil-idee-probierstand.md`).
- **04.–08.12.2026:** Fachliche Entscheidungen D-01 bis D-36 und O-Fragen im Gesamtkonzept.
- **15.12.2026:** Weg B (rein additiv) ist der Entwicklungspfad; O-16/O-16a und O-17 entschieden; technische Entscheidungen E1, E2, E4–E7 (Roadmap §7). Offen: O-14 (vor Phase 7, als E3).
- **16.12.2026:** Schülerfragen gehören nicht in die PDF-Standardfassung, nur ins interne Archiv und die Privatfassung (E8, Ergänzung zu D-34). Auf die Suche nach dem verschwundenen Rückmeldungs-Fix `ca6355a` wird verzichtet (O-09 erledigt).
- **16.12.2026, Variante A:** Scheitert die geprüfte Sicherung vor einer einmaligen Umwandlung alter Daten (z. B. voller Speicher), wird die Umwandlung still übersprungen und beim nächsten Start neu versucht; es steht nur im Protokoll. Ein sichtbarer Hinweis kommt mit den Fehlermeldungen in Phase 8 (Prüfbericht Phase 1, §7).

## Auslieferung und Tests

- **03.11.2026:** Windows nur noch als Setup, kein ZIP. Codesignatur über die SignPath Foundation gewünscht – **abgelöst am 04.11.2026:** SignPath hat abgelehnt; Windows-Programme kommen über den Microsoft Store (MSIX, von Microsoft signiert), das unsignierte Setup bleibt für die Nightlys (Technik: `docs/microsoft-store.md`).
- **06.11.2026:** Dateien auf der Nightly-Seite einheitlich mit „nightly“ und Commit im Namen; keine unsignierte iOS-IPA mehr (iPad/iPhone nur über TestFlight).
- **06.11.2026:** Automatische Oberflächentests auf allen Plattformen (Desktop, iOS-Simulator, Android-Emulator); der ausführende Agent wertet die Bilder aus. Jede neue Funktion bekommt einen Testfall für ihren Ablauf. Stabile Android-Oberflächentests sind „extrem wichtig“.
  - **Präzisiert 25.11.2026:** keine zusätzlichen Tests nur zum Absichern einzelner Bedienelemente (Leitlinien §4.6).
- **25.11.2026, dauerhaft:** Weniger Builds, Tempo aus den Releases; keine Builds von Hand außer auf ausdrückliche Ansage; Fehler dürfen zwischendurch auf main behoben werden. Gilt für beide Apps (`themen/qupil2-testflight-regeln.md`).

## Arbeitsweise und Datenschutz

- **03.11.2026, dauerhaft:** Bei Fragen zu Qupil erst antworten, gebaut wird erst nach Freigabe.
- **03.11.2026, dauerhaft:** Kein Vorname des Nutzers in Projektdateien; neutrale Formulierungen. PDF-Fußzeilen ohne Namen.
- **05.11.2026, dauerhaft:** Bildschirmfotos und -aufnahmen für Fehlerberichte nur mit dem Testmodus, nie mit echten Schülerdaten.
- **15.12.2026:** Nur Claude führt aus; OpenCode ist pausiert. Entscheidungen werden dem Nutzer als einfache Situation mit Varianten vorgelegt. Vor größeren Aufgaben wird die ungefähre Fertigzeit genannt. An kritischen Stellen gibt es Prüfberichte (Leitlinien §4.1, §4.6, §4.7).
- **16.12.2026, dauerhaft:** `.qupil-wissen` wird bei jeder Entscheidung auf Widersprüche und Doppelungen geprüft; Obsoletes kommt heraus und wird nur kurz als Historie erwähnt; fachliche Entscheidungen des Nutzers bleiben immer erhalten (Leitlinien §4.5).
- **16.12.2026, dauerhaft:** Aufteilung `docs/` und `.qupil-wissen` nach Variante C: `docs/` (Englisch) ist die technische Referenz und wird mit dem Code geändert; `.qupil-wissen` hält Entscheidungen, Regeln und kurze Zusammenfassungen mit Verweis (Leitlinien §4.5).
- **17.12.2026, Terminwechsel (Variante A):** Tag oder Uhrzeit eines Unterrichts zu ändern ändert nur den Termin; der Schüler bleibt drin, alles hängt weiter daran (wie in Qupil 1.4). Wird ein Schüler aus einem Einzeltermin in einen anderen, schon bestehenden Einzeltermin gesetzt, gehen Aufgaben, Punkte und Verlauf mit (die Unterrichtskarte geht mit). Ein Wechsel von einer Gruppe in eine andere nimmt keine Gruppenaufgaben mit (Gruppen werden nie vermischt, I-23).
- **17.12.2026, Terminwechsel in einen Termin mit eigener Karte:** Der Wechsel im Stundenplan ist immer möglich. Hat der neue Termin schon eine eigene Unterrichtskarte mit Aufgaben oder Verlauf, werden beide Karten zusammengelegt; nichts verschwindet. Nutzt eine Karte Aufgaben und die andere nicht, fragt Qupil, welche Einstellung gilt. Eine feste Frist gibt es nicht: Die Übephase läuft bis zur nächsten abgeschlossenen Stunde.
- **17.12.2026, Korrektur nach der Stunde (A1):** Beim Korrigieren hakt die Lehrkraft an, was in der Stunde wirklich vergeben wurde, auch ganze vergessene Aufgaben. Alles andere Neue bleibt Entwurf bis zur nächsten Stunde.
- **17.12.2026, abgeschlossene Aufgabe wieder öffnen (B1):** Rückgängig nur, solange danach noch keine Stunde abgeschlossen wurde (also nur bei einem Versehen); danach eine neue Hauptaufgabe.
- **17.12.2026, beschädigte Abschlusskette (C1):** Der Schüler sieht den letzten eindeutig gültigen Stand; die Lehrkraft bekommt einen Konflikt zur Auswahl. Nichts geht verloren.
- **17.12.2026, späte Altänderungen (E1, Variante A):** Ändert ein Gerät, das die Umstellung noch nicht kennt, offline eine alte Aufgabe, gewinnt wie überall die spätere Änderung. An der Aufgabe erscheint ein Hinweis mit beiden Werten; nichts geht verloren (Roadmap §5.1, „bewusst akzeptiert"). Umsetzung in Phase 6.
- **17.12.2026, Phase 3 – Einstiege:** Aus „+ Notiz" wird „+ Stunde", aus „Planung" wird „Vorbereiten" (keine zusätzlichen Knöpfe). Im Stunden-Fenster steht „Speichern" oben (sichert nur) und „Stunde abschließen" unten in Lime (veröffentlicht). Bei einer Karte ohne Aufgaben ist „+ Stunde" das bisherige Notizfenster ohne „Stunde abschließen" (3A).
- **17.12.2026, Phase 3 – wenig Platz (Tastatur B):** Ohne Tastatur stehen am Handy „Speichern" und „Abschließen" nebeneinander unten. Mit Bildschirmtastatur wandert „Speichern" wie überall nach oben, und ein kleines „Abschließen" bleibt rechts in der Leiste über der Tastatur (neben B/I/U). Die Knöpfe liegen fest am Fensterrand und scrollen nie mit; der Tastatur-Test aller Eingabefenster prüft das.
- **17.12.2026, Rückmeldung „Geübt":** vier Stufen – gar nicht, kaum, etwas, viel („gar nicht" neu; alte Schüler-Apps schicken weiter drei Stufen). Pause „bis etwa": 2 Wochen, 4 Wochen, Datum, offen (erweiterbar). Übetage pro Woche eventuell später (Entscheidung mit den Bildern der Schüler-App in Phase 4).
- **17.12.2026, Phase 3 – Verlauf, Korrektur, Konflikt, „Nur für mich":** Korrigieren nur bei der neuesten Stunde. Der Hinweis auf einen Konflikt zweier Geräte steht nur auf der Aufgabenkarte. „Nur für mich" gilt für ganze Notizen und für markierte Textstellen. Der Verlauf übernimmt die Darstellung des Probierstands: je Stunde, was neu kam, was erledigt wurde (auch einzelne Punkte) und was weiterläuft, dazu die Rückmeldung.
- **17.12.2026, Phase 3 – erledigte Punkte auf der Aufgabenkarte (Variante A):** Bei einer laufenden Aufgabe stehen nur die offenen Punkte sichtbar da; die erledigten schrumpfen auf eine graue Zeile „✓ N Punkte erledigt", die sich per Antippen aufklappt. Die Karte zeigt den Stand jetzt, der Verlauf die Geschichte.
- **18.12.2026, Phase 3 – Rückmeldung als Füllstand-Balken (Variante B):** Statt Wörtern zeigen Aufgabenkarte und Verlauf die Rückmeldung als kleine Kästchen in einer Farbe: „geübt" 3 Kästchen (leer = gar nicht … voll = viel), „klappt" 2 Kästchen (leer = noch nicht … voll = gut). Keine Ampel. Antippen zeigt die Wörter, Screenreader lesen immer den Text. Ohne Rückmeldung steht weiter „noch keine Rückmeldung". Auf der Karte ersetzen die Kästchen den bisherigen kleinen Verlaufsbalken.
- **18.12.2026, Phase 3 – „Nur für mich“ und ältere Geräte (Variante A):** Ältere Qupil-Versionen kennen weder ganze Notizen „Nur für mich“ (`note.visibility`) noch markierte Stellen (`%%…%%`) und würden sie zeigen und teilen. Deshalb wird „Nur für mich“ erst freigeschaltet, wenn alle Geräte neu sind – zusammen mit den Aufgaben in Phase 6 (Freischaltung wie `tasksV2Ready()`). Bis dahin gibt es es nur im Testmodus.
- **18.12.2026, Phase 3 – beendeter Unterricht (Variante A):** Nach dem Ende einer Unterrichtszuordnung (das Enddatum ist der erste Tag ohne den Schüler) wird ihre Aufgabenkarte zur Akte. Für eine Stunde vor dem Ende kann die Lehrkraft noch Häkchen setzen, die Notiz schreiben und die Stunde abschließen. Neue Aufgaben, neue Punkte, Korrekturen und sonstige Änderungen an den Aufgaben gehen über diese Zuordnung nicht mehr; der Rest ist nur zum Ansehen. Hat der Schüler eine zweite, laufende Zuordnung mit derselben Karte, geht über diese weiter alles. Wer doch etwas Neues braucht, nimmt das Ende kurz zurück.
- **18.12.2026, Phase 3 – „Stunde nachtragen“ (Variante A):** Auf der Aufgabenkarte eines beendeten Unterrichts steht „+ Stunde nachtragen“. Es öffnet das Stundenfenster für die letzte Unterrichtszeit vor dem Ende; ein anderer Tag vor dem Ende ist wählbar, ein Tag ab dem Ende nicht. Im Fenster gehen nur Häkchen, „geschafft“, Notiz und Abschluss (wie Entscheidung A zum beendeten Unterricht). So lässt sich auch eine nie gespeicherte Stunde nachtragen.
- **18.12.2026, Phase 3 – erst reparieren, dann B:** PR #29 behält seinen Umfang; bis zum Merge nur Reparaturen, keine neue Funktion. Danach kommt als eigener kleiner PR (eigene Tests, Sabotage, Review): Eine nachgetragene Stunde (Tag vor der neuesten abgeschlossenen) wird im Verlauf nach ihrem Datum einsortiert und beginnt keine neue Übephase (Variante B). Bis dahin gilt im Testmodus die Reihenfolge der Abschlüsse (OP-40).
- **16.12.2026, dauerhaft:** Review-Runden haben ein festes Ende (erste Runde, kurze Runde auf die Reparaturen, höchstens eine Mini-Runde nur mit Blockern, dann Merge). Vor dem Review prüft der Agent Daten-, Lösch- und Sicherungswege gegen fünf Fälle (der fünfte: jeder Zustand, in dem die Daten sein können) und legt gleichartige Wege nebeneinander; Befunde zu S1–S5 werden nie selbst herabgestuft, sondern vorgelegt (Leitlinien §4.7).
- **17.12.2026, dauerhaft (ergänzt 16.12.):** Gemergt wird erst, wenn mindestens eine Review-Runde mit einem Reviewer keinen Freigabeblocker mehr findet (Leitlinien §4.7, Punkt 5).
- **17.12.2026, dauerhaft:** Alle Prinzipien gelten von Anfang an und für jede Reparatur, auch die kleinste. Jede Reparatur bekommt außer dem gemeldeten Fall Gegenproben zum Zeitpunkt (vorher, währenddessen, nachher) und bei Schutzfunktionen aus Gegner-Sicht (Leitlinien §4.7).
- **16.12.2026, dauerhaft:** Sprache auf GitHub nach Variante A: PR-Titel und -Beschreibungen, PR-Vorlage, Commits, Issues und Code-Kommentare auf Englisch; `.qupil-wissen`, Prüfberichte und alles für den Nutzer im Chat bleiben Deutsch (Leitlinien §4.5).

## Website (eigenes Projekt)

- Relaunch von qupil.de als eigenes PHP/MySQL-Portal statt Joomla, im Backend pflegbar (Downloads, Releases, News); die Seite zeigt, dass Qupil 2.0 in Arbeit ist. Keine Facebook-Präsenz mehr.
