# Fachliche Entscheidungen aus dem bisherigen Projektgedächtnis

Auswahl aus `gedaechtnis/areas-qupil.md`, Sicherungsstand 25.11.2026. Die Angaben sind historisch, nicht als neue Aufträge zu verstehen. Persönliche Angaben, administrative Informationen und alte Auslieferungsfreigaben sind nicht übernommen. Die Entscheidung über die vollständige Umsetzung des Probierstands bleibt offen. Vorrang haben die [verbindlichen Entwicklungsleitlinien](themen/qupil2-entwicklungsleitlinien.md) und die dort genannte fachliche Quelle D-01 bis D-36; diese Datei ist keine zweite aktuelle Norm.

**Aktueller Hinweis (06.12.2026):** Die verbindliche Einstellung „Aufgaben verwenden“ steht als **D-36** im Gesamtkonzept `themen/qupil-aufgaben-stunde-verlauf-gesamtkonzept.md`. D-36 ersetzt ausschließlich den früheren Ausschluss eines solchen Schalters in D-22. Die historischen Einträge dieser Datei bleiben unverändert und sind keine zweite aktuelle Norm.

**Hinweis (14.12.2026):** Für „Aufgaben, Stunde, Verlauf“ ist der rein additive Weg B der bevorzugte Entwicklungspfad; er ist synthetisch teilweise bestätigt, aber nicht produktionsreif. Das Epoch-Projekt ist eingefroren. Maßgeblich sind die [Entwicklungsleitlinien](themen/qupil2-entwicklungsleitlinien.md).

- [stated] Arbeitet an einer neuen Version von Qupil (bisher 1.4.1, Qt/C++ mit QWidgets, nur Desktop Win/Linux/macOS)
- [stated] Neue Version soll zusätzlich auf iOS (iPad, iPhone) und Android laufen; Desktop-Versionen für Win, Linux, macOS sollen bleiben
- [stated] Idealerweise kompletter Rewrite, eine Codebasis für Desktop und Mobile, weiterhin auf Qt (qt.io) basierend
- [stated] Möchte Sync sowohl per WLAN als auch über Nextcloud ermöglichen
- [stated] Externe Backups als DB-Snapshot sollen im Rewrite weiterhin möglich sein (Ansatz bestätigt)
- [stated] Entscheidung: alte Abhängigkeiten (TinyXML, Boost, SDL usw.) im Rewrite durch Qt-Bordmittel ersetzen
- [stated] Entscheidung: Englisch wird Standardsprache, Deutsch erste Übersetzung mit seinem Wortlaut aus 1.4.1, dazu Französisch und Spanisch; Dark Mode soll dem System-Dark-Mode folgen
- [stated] Auf GitHub gibt es bereits ein Qupil-Repo und ein „Qupil-Qt6“ (früherer Versuch mit ChatGPT, soll ignoriert werden); für den Rewrite soll ein neues Repo (z. B. „Qupil 2“) angelegt werden, mit GitHub Actions, die bei jeder Änderung bauen
- [stated] Repo für den Rewrite: github.com/doitux/qupil2
- [stated] Relaunch von qupil.de als eigenes PHP/MySQL-Portal (statt Joomla), im Backend pflegbar: Downloads/Releases und News; Website soll schon zeigen, dass Qupil 2.0 in Arbeit ist
- [stated] Entscheidung Design: Look der neuen App (Pflaume/Limette, Entwurf „A“ hell); Logo im Aufbau des bisherigen (zwei Figuren hintereinander, verschränkt), nur mit mehr Abstand zwischen den Köpfen und gleichem Abstand Kopf–Rumpf – freigegeben; soll auch in allen App-Paketen aller Plattformen das alte blaue Icon ersetzen
- [stated] Keine Facebook-Präsenz mehr nutzen – Facebook soll von der Website raus
- [stated] Plant eventuell langfristig eine Schüler-App oder einen Schülermodus: Unterrichtsnotizen als digitales Hausaufgabenheft, Schüler sehen ihre eigenen Daten (Werke usw.), Sync ohne zentralen Server und ohne gleiches WLAN (ähnliches wurde vorher mit Moodle versucht); Entscheidung (27.10.2026): Schüler-App als eigene, zweite App
- [stated] Überlegt (27.10.2026), Hausaufgaben im Übeheft in einzelne Aufgabenblöcke zu teilen, damit Schüler pro Aufgabe Rückmeldung geben können (z. B. lief gut / noch nicht so doll, geübt / kaum geübt); will das vorher mit Kollegen besprechen und deren Feedback einholen
- [stated] Entscheidung (06.11.2026) zum Übeheft: Notizen bleiben unverändert und immer privat; nur bei mit dem Übeheft gekoppelten Schülern gibt es zusätzlich „Aufgaben“ – jede Aufgabe eigener Datensatz mit Überschrift plus ausklappbaren Hinweisen (Weg 2); Eingabe als Variante A (ein Eintrag pro Stunde: Aufgaben oben, private Notiz zuklappbar, kein eigener Reiter); Teilen per Messenger nimmt eine aktiv gewählte Notiz; private Notizen erwartet er eher selten, Aufgaben sind der Normalfall
- [stated] Standing (03.11.2026): bei neuen Funktionen künftig immer mitdenken, dass die Oberfläche aufgeräumt bleibt und das Layout nicht „zerfasert“ (Sorge, dass Kollegen neue Features sonst als unübersichtlich erleben); laufende Stunde soll entweder die Planung oder die letzte Notiz zeigen, nicht beides
- [stated] (03.11.2026): sein Vorname soll nicht in den Projektdokumenten stehen – Formulierungen neutral („wurde entschieden“, „ist die Präferenz“); PDF-Fußzeilen ohne seinen Namen, Copyright Qupil reicht
- [stated] Standing (03.11.2026): bei Fragen/Hinweisen zu Qupil erst antworten, bevor etwas gebaut wird – bauen erst nach seiner Freigabe
- [stated] Entscheidung (03.11.2026): Windows nur noch als Setup ausliefern, kein ZIP mehr (machte Ärger wegen Parallel-Installationen); Windows-Codesignatur über die kostenlose SignPath Foundation gewünscht
- [stated] (05.11.2026): Screenshots und Bildschirmaufnahmen für Qupil-Fehlerberichte will er künftig nur noch mit dem Testmodus (Testdaten) machen, nicht mehr mit echten Schülerdaten
- [stated] (06.11.2026): Dateien auf der Nightly-Release-Seite sollen einheitlich benannt sein – überall „nightly“ plus Commit im Namen (kein „test“, keine Namen ohne Commit)
- [stated] Entscheidung (06.11.2026): unsignierte iOS-IPA kommt nicht mehr auf die Nightly-Seite (iPad/iPhone nur über TestFlight)
- [stated] (06.11.2026): wants automated UI tests on all platforms (Desktop Linux/Windows/macOS, iOS simulator incl. idb for tapping, Android emulator) covering the important flows so new features don't break anything; Claude evaluates the screenshots
- [stated] Standing rule (06.11.2026): with every new feature, also add UI test cases for it (src/app/UiTest.cpp)
- [stated] (06.11.2026): reliable regular Android UI tests (the full in-app UI test in the emulator, not only the outside scenarios) are "extremely important" to him – keep at it until they run stable
- [stated] Standing (09.11.2026): UI problems like unreadable/invisible entries (e.g. in selection lists) should always be checked and tested before committing, so they don't reach him
- [stated] Entscheidung (20.11.2026): Die Schüler-App heißt „Qupil – Musik üben“
- [stated] (23.11.2026) Entscheidung Karten-Menü: Ein Tipp auf eine Notiz- oder Aufgabenkarte legt nichts Neues mehr an, sondern klappt nur auf; alle Aktionen stehen in einem einheitlichen Menü „⋯“ (auch bei Aufgaben gekoppelter Schüler)
- [stated] (23.11.2026) Anforderung an das Konzept „Aufgaben, Stunde, Verlauf“: Aufgaben müssen pausieren können (z. B. für 3–4 Monate liegen lassen) – nicht fertig, nicht wöchentlich beim Schüler abgefragt, aber weiter auf der Aufgabenliste sichtbar; muss auch ins Konzeptpapier; er hat noch 1–2 weitere Punkte dafür, mit der Überarbeitung des Papiers bis dahin warten
- [stated] (23.11.2026) Weitere Wünsche zum Konzept „Aufgaben, Stunde, Verlauf“: „pausieren bis etwa …“ als Option fände er super; Idee von ihm: den Weg mit durchlaufenden Aufgaben parallel zu „nur Notizen“ anbieten, indem sich die Aufgaben im Stunden-Fenster per Option in den Einstellungen ausblenden lassen
- [stated] (23.11.2026) Going with Stufe 1 zum Konzept „Aufgaben, Stunde, Verlauf“: ein Probierstand im normalen Testbuild (erfundene Schüler, nichts wird gespeichert), auf seinen Wunsch sofort gebaut und per TestFlight verteilt; die zwei Stufen zum Ausprobieren sollen nicht ins Konzeptpapier
- [stated] (24.11.2026) Entscheidung: lange Hinweise sollen in ihren Eingabefeldern umbrechen – im Aufgaben-Editor und im Probierstand; mehrzeilige private Notizen auf den Karten ebenfalls umbrechen statt abschneiden
- [stated] Standing (25.11.2026): will weniger Builds von Hand und das Tempo aus den Releases nehmen – die Tester kommen sonst nicht mit, und er will sie nicht verlieren; Bugs dürfen zwischendurch gefixt werden, müssen aber nicht sofort released werden, außer er sagt es ausdrücklich, weil er etwas sofort testen will; gilt für beide Apps; Rhythmus der Sammelbuilds bleibt wie bisher (täglich abends, nur bei Änderungen)
- [stated] Entscheidung (25.11.2026): Die Schüler-App (Qupil Üben) kommt mit in den Sammelbuild, und ihr Testtext für die Tester soll automatisch gesetzt werden wie bei der Lehrer-App (nicht mehr von ihm selbst eingetragen)
