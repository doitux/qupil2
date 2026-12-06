> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – TestFlight: Regeln für beide Apps (seit 25.11.2026)

Ergänzt `qupil2-testflight.md` (Lehrer-App, Sammelbuild, Unterrichtszeiten) und `qupil2-schueler-app.md`. Geschrieben vom Chat zur Schüler-App; **gilt für alle Qupil-Chats**. Vor einem Build oder einer Änderung am Sammellauf hier nachlesen.

## Ansage vom 25.11.2026: Tempo herausnehmen
- Die Tester kommen bei der Zahl der Builds nicht mehr mit, und sie sollen nicht verloren gehen.
- **Keine Builds von Hand**, weder für die Lehrer-App noch für die Schüler-App. Ausnahme: Der Nutzer sagt es ausdrücklich, weil er etwas sofort testen will.
- Fehler dürfen jederzeit auf main behoben werden. Sie warten auf den nächsten Sammelbuild und müssen nicht sofort hinaus.
- Der Rhythmus bleibt, wie er war (vom Nutzer am 25.11. so gewählt): Sammellauf täglich gegen 22:05 Uhr, Freitag bis Sonntag auch 13:05 Uhr, jeweils nur, wenn sich für die App etwas geändert hat. Die Regel „nie in der Unterrichtszeit“ aus `qupil2-testflight.md` gilt weiter.
- Steht im Repo unter `.github/testflight/README.md`, Abschnitt „No builds by hand“.

## Seit 25.11.2026 sammelt der Sammellauf auch die Schüler-App (Merge a1cb3d2)
- `.github/scripts/testflight-collect.py` startet zu denselben Zeiten und nach denselben Regeln zusätzlich `student.yml` mit Upload, wenn sich seit dem letzten Upload der Schüler-App etwas geändert hat, das in ihre iOS-App geht. Liste `STUDENT_FILES` im Skript: `student/` ohne `student/tests`, ohne `student/web`, ohne Android; dazu `src/shared`, `src/core/Crypto`, Monocypher, QR-Code, die Schriften.
- **Reine Schüler-App-Änderungen lösen keinen Build der Lehrer-App mehr aus** und auch nicht deren nächtliche Tests (`student/` und die Skripte der Schüler-App stehen in `IGNORE` und `TEST_COMMON_IGNORE`). `src/shared` und `src/core/Crypto` zählen für beide Apps.
- Der Teil für die Schüler-App hält die Lehrer-App nie auf: Er wirft keine Fehler, was schiefgeht, steht im Status. Der Lauf wartet erst auf den Build der Lehrer-App, danach auf den der Schüler-App (zusammen höchstens 135 Minuten, der Job endet nach 150).
- Status auf dem Zweig `testflight-status`: `status.md` hat einen Abschnitt „Schüler-App (Qupil Üben): …“, `status.json` den Schlüssel `student` (result, build, since, relevant_files). Die Überschrift und das Ergebnis oben bleiben die der Lehrer-App.
- Von Hand mit „now“ gestartet baut der Sammellauf **beide** Apps, wenn es für sie Neues gibt. Das ist ein Build von Hand im Sinn der Regel oben.

## Testtexte
- Lehrer-App: `.github/testflight/whats-new.txt` (wird dem Workflow übergeben, wie bisher).
- Schüler-App: `.github/testflight/student-whats-new.txt`. `student.yml` liest die Datei nach dem Upload selbst und setzt den Text deutsch und englisch (Schritt „Set "What to Test"“). Niemand trägt mehr von Hand ein.
- Beide werden bei jeder für iOS sichtbaren Änderung mit gepflegt („Neu seit Build N“) und versprechen nichts als geprüft, was nur im Simulator lief.
- Längenprüfung beider Dateien im Desktop-Workflow (Job „TestFlight text length“).
- `asc-whats-new.py` nimmt die App über `ASC_APP_ID` (Lehrer-App, unverändert) oder `ASC_BUNDLE_ID` (Schüler-App, `de.qupil.student`); `ASC_DRY_RUN=1` sieht nur nach und schreibt nichts.
- Workflow „Student app: TestFlight text“ (`student-testflight-text.yml`): Text eines vorhandenen Builds der Schüler-App setzen oder nur prüfen, ohne Bau.

## Stand der Builds (25.11.2026, morgens)
- Lehrer-App: Build 61 (Commit 8afbfc1, Sammellauf vom 24.11. abends).
- Schüler-App: Build 50 (Commit 8ea0845, 24.11., 23:58 Uhr), Text vom Nutzer eingetragen, an die Tester gegeben.
- Geprüft ist der neue Weg bisher im Probelauf (Sammellauf „dry-run“ gegen das echte Repo; Testtext-Probelauf gegen Build 50). Ein vom Sammellauf gestarteter Upload der Schüler-App ist noch nicht gelaufen; das zeigt der erste Abend mit einer Änderung an ihr.
