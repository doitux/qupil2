# Qupil 2 – TestFlight: Regeln für beide Apps und den Testtext

**Stand:** 16.12.2026 (zusammengeführt aus den Regeln vom 05./06.11., 11.11. und 25.11.2026)  
**Status:** Verbindlich. Gilt für die Lehrer-App und die Schüler-App. Vor jedem Build und jeder Änderung am Sammellauf lesen. Technik im Repo: `.github/testflight/README.md`, `.github/scripts/testflight-collect.py`.

Ablaufprotokoll, Kontodaten bei Apple und Unterrichtszeiten stehen bewusst **nicht** im öffentlichen Repo, sondern im claude.ai-Projekt des Nutzers.

## 1. Wann gebaut wird

- **Nur der Sammellauf baut** (Ansage des Nutzers vom 25.11.2026: Die Tester kommen bei der Zahl der Builds nicht mit und sollen nicht verloren gehen). Keine Builds von Hand, weder für die Lehrer- noch für die Schüler-App – außer der Nutzer sagt es ausdrücklich, weil er etwas sofort testen will.
- **Rhythmus** (vom Nutzer gewählt): täglich gegen 22:05 Uhr, Freitag bis Sonntag auch gegen 13:05 Uhr; jeweils nur, wenn sich für die App etwas geändert hat. GitHub startet zeitgesteuerte Läufe oft Stunden zu spät; deshalb baut der 13:05-Lauf nur bei pünktlichem Start und der 22:05-Lauf nur bis 06:30 Uhr.
- **Nie in der Unterrichtszeit.** Ein Build, der während des Dienstes bei den Testern ankommt, ist ausgeschlossen. Darum gibt es mittags nur am Wochenende einen Lauf. Die Zeiten selbst stehen nicht im Repo.
- **Nur bei Neuem:** Verglichen wird mit dem letzten Build, der wirklich bei TestFlight angekommen ist. Änderungen nur an Dokumentation, TestFlight-Texten oder Ordnern anderer Plattformen lösen nichts aus.
- Fehler dürfen jederzeit auf main behoben werden; sie warten auf den nächsten Sammellauf.
- Von Hand mit „now“ gestartet, baut der Sammellauf **beide** Apps, wenn es für sie Neues gibt. Das zählt als Build von Hand.
- Ergebnis auf dem Zweig `testflight-status` (`status.md`, `status.json`), mit einem Abschnitt für die Schüler-App.
- **An die externe Testgruppe** gibt nur der Nutzer selbst Builds weiter, in größeren Abständen.

## 2. Beide Apps im Sammellauf (seit 25.11.2026)

- Der Sammellauf startet zusätzlich `student.yml` mit Upload, wenn sich etwas geändert hat, das in die iOS-App der Schüler geht (`STUDENT_FILES` im Skript: `student/` ohne Tests, Webseite und Android; dazu `src/shared`, `src/core/Crypto`, Monocypher, QR-Code, Schriften).
- Reine Schüler-App-Änderungen lösen keinen Build und keine nächtlichen Tests der Lehrer-App aus. `src/shared` und `src/core/Crypto` zählen für beide.
- Der Teil für die Schüler-App hält die Lehrer-App nie auf; was schiefgeht, steht im Status.
- Kommt ein neuer geteilter Ordner dazu, muss er in `STUDENT_FILES` eingetragen werden.

## 3. Der Testtext

- Dateien: `.github/testflight/whats-new.txt` (Lehrer-App) und `.github/testflight/student-whats-new.txt` (Schüler-App). Beide werden bei jeder für iOS sichtbaren Änderung mit gepflegt und nach dem Upload automatisch gesetzt (`asc-whats-new.py`). Längenprüfung im Desktop-Workflow (Job „TestFlight text length“, Grenze 4000 Zeichen).
- „Neu seit Build N“ – N ist der zuletzt an die externe Gruppe verteilte Build. Nach dem Verteilen wird N umgestellt.
- **Nur versprechen, was dort geprüft ist, wo die Tester es benutzen (Regel seit 11.11.2026).** „Funktioniert“ oder „behoben“ steht nur da, wenn es am echten Gerät geprüft ist oder reine Logik ist, die der Oberflächentest auf iOS abdeckt. Alles, was vom Gerät abhängt (Ton, Hintergrund, Sperrbildschirm, Stumm-Schalter, Tastatur, Mitteilungen, Leistung) und nur im Simulator lief, wird so benannt und mit „bitte am Gerät prüfen“ versehen. Die erste Zeile sagt das.
  - Anlass: Build 44 versprach, das Metronom spiele im Hintergrund weiter; am iPad stimmte das nicht, und der Nutzer stand vor seinen Kolleginnen und Kollegen schlecht da. (Ursache und Lösung: `qupil2-lautstaerke-ios.md`.)
- Ein neuer Test für einen solchen Fehler muss gegen den alten Code scheitern (Gegenprobe), sonst beweist er nichts.
- Wird etwas zurückgenommen (z. B. eine Funktion auf einer Plattform abgeschaltet), steht das ausdrücklich im Text.
- Rein optische Kleinigkeiten kommen nicht in den Text.
- **Sprache:** Seit Englisch die Hauptsprache der App ist, zeigt App Store Connect zuerst die englische Fassung. Der Text wird deshalb in Deutsch und Englisch (USA) gesetzt, bleibt aber in beiden deutsch, weil die Tester deutschsprachig sind. Fehlende englische Testinformationen werden aus den deutschen ergänzt.
- Grundteil des Textes: Bitte auf Screenshots keine echten Schülerdaten zeigen (Feedback-Screenshots sehen alle Admins des Teams); für Bildschirmaufnahmen gibt es den Testmodus.

## 4. Bekannte Störungen

- „The job was not acquired by Runner“: kein Mac frei, kein Codefehler; nur diesen Job neu starten. Den iOS-Job der Schüler-App mit Upload **nicht** neu starten, weil er hochlädt.
- `403 FORBIDDEN.REQUIRED_AGREEMENTS_MISSING_OR_EXPIRED`: Bei Apple wartet ein Vertrag auf Zustimmung des Account Holders; das Archiv ist in Ordnung.
- Auch Prüfläufe und abgebrochene Läufe verbrauchen eine Laufnummer (= Build-Nummer).
