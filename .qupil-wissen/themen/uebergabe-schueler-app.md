> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil – Übergabe Schüler-App „Qupil – Musik üben“ (Stand 25.11.2026, mittags)

Geschrieben vom bisherigen Chat zur Schüler-App, der damit ruht. Ergänzt `qupil2-uebergabe.md`; was dort steht (Arbeitsregeln, Umgebung, TestFlight-Regel, allgemeine Fallstricke), wird hier nicht wiederholt. Wer an der Schüler-App oder am Übeheft der Lehrer-App arbeitet, liest danach nur, was zur Aufgabe gehört:

| Wofür | Wo |
|---|---|
| Technik (Heft-Format, Rückweg, Geräte, Tastatur, Ränder, Tests, Builds) | `docs/student-app.md` im Repo |
| Verlauf Tag für Tag, mit Commits und Läufen | `qupil2-schueler-app.md` |
| Konzept, Namen | `qupil-uebeheft-konzept.md`, `qupil2-app-namen.md` |
| Sammelbuild und Testtext beider Apps | `qupil2-testflight-beide-apps.md`, `.github/testflight/README.md` |
| Seite qupil.de/u | `qupil-de-kopplungsseite.md`, Quelle `student/web/` |

Begriffe: „Qupil Üben“ / „Qupil Practice“ steht unter dem Icon, „Qupil – Musik üben“ / „Qupil – Music Practice“ im Store; Kennung `de.qupil.student`; Ordner `student/`. In der Lehrer-App heißt die Funktion „Mit Qupil Üben koppeln“; im Code „booklet“.

---

## 1. Stand

**main = db7e249.** Die App selbst ist seit 8ea0845 (24.11.) unverändert; danach kamen nur Sammelbuild, Testtext und Hilfsskripte.

**Letzter Build**
- **TestFlight Build 50** (Commit 8ea0845, 24.11.2026, 23:58 Uhr). Testtext vom Nutzer eingetragen, an die Tester gegeben (extern „Qupil- Music Practice“, intern „Test“). Öffentlicher Link: [TestFlight-Einladungslink ausgelassen]
- **Android:** `Qupil-Practice-Android-arm64.apk` auf der Nightly-Seite (fester Name, auf den qupil.de/u verweist; wird bei jedem Stand von main neu abgelegt), inhaltlich gleich Build 50.
- Seit Build 50 gibt es nichts für die Schüler-App Neues: Der Sammellauf baut sie erst wieder, wenn sich an ihr etwas ändert. `student-whats-new.txt` beginnt mit „Neu seit Build 50“.

**Was die App kann (alles in Build 50):** Willkommen mit QR-Scanner, Link einfügen und Beispiel; Aufgaben mit Hinweisen, Rückmeldung (geübt/klappt), Erledigt-Haken, Frage an die Lehrkraft, Stücke, Termine; mehrere Lehrkräfte; Einstellungen mit Datenschutztext und Version samt Build-Kennung (Antippen kopiert). Die App meldet der Lehrkraft einmal „dieses Gerät hat das Heft“ und beim Entfernen „hier entfernt“. Vier Sprachen, heller und dunkler Modus.

**Lehrer-Seite (Lehrer-App, seit Build 60/61):** Koppeln mit QR-Code oder Link, Aufgaben-Fenster, Planung als Aufgaben, Rückmeldungen an der Aufgabe, Fragen auf der Stundenkarte mit „Gelesen“, Zeile „1 Gerät verbunden (seit …)“ im Kopplungsfenster. „Kopplungslink in Zwischenablage kopieren“ mit Meldung „Kopplungslink kopiert“ **ist seit 23.11. gebaut** (Fall `booklet-link-copied`); in `qupil2-uebergabe.md` steht es unter Punkt 5 noch als Wunsch.

**Am Gerät bestätigt (iPad, Android-Handy):** Koppeln, Aufgaben, Rückmeldung, Fragen und „Gelesen“; Scanner auf iPad und Android; QR-Code mit der Kamera-App öffnet die App direkt und koppelt (iPad und Android; ohne App kommt die Seite mit dem Download); „Qupil Üben“ unter dem Android-Icon; Android-Tastatur gleitet ruhig; Geräte-Zeile im Kopplungsfenster; Android im hellen Modus ohne schwarze Ränder; Seite qupil.de/u live.

**Nur im Simulator oder Test gesehen, am Gerät offen:** die hellen Ränder auf iPad/iPhone (Build 50), auch nach dem Drehen und mit Tastatur am Fragefeld; die Build-Kennung in den Einstellungen; der Scanner auf dem iPhone; ob „Qupil Practice“ ganz unter das Icon passt. Steht alles in `qupil-todos-fuer-dich.md`.

---

## 2. Offene Punkte

1. **Erster Sammelbuild der Schüler-App ist noch nicht in echt gelaufen.** Geprüft sind der Probelauf des Sammellaufs und der Probelauf des Testtexts gegen Build 50 (App und Build bei Apple gefunden). Beim ersten echten Lauf in `status.md` (Zweig `testflight-status`, Abschnitt „Schüler-App“) nachsehen: Upload und Testtext „success“. Bei Build 50 steht der Text nur im englischen Feld; der Lauf legt künftig auch das deutsche an.
2. **Testtext mitpflegen:** Jede Änderung, die man in der Schüler-App auf iOS sieht, bekommt im selben Commit ihre Zeile in `.github/testflight/student-whats-new.txt`. Fehlt sie, geht der alte Text hinaus.
3. **Einmal gesehen, nicht geklärt:** Im Simulator schrieb die App einen Absturzbericht, als Safari einen Link an die App im Hintergrund übergab (Lauf 28, 23.11.); danach nie wieder. Der Test legt Absturzberichte seitdem unter `crash/` im Zweig `student-test-ios` ab. Taucht dort einer auf: ansehen.
4. **iOS, Tastatur auf den Seiten:** Dort schiebt das System die Ansicht (wie bei den Seiten der Lehrer-App); nur Android macht selbst Platz. Mit dem Fenster über den ganzen Bildschirm (seit Build 50) ist das am Gerät noch nicht angesehen.
5. **Lehrer-App, schwarze Ränder?** Die Schüler-App hatte auf dem iPad im hellen Modus schwarze Streifen oben und unten, weil Qt das Fenster ohne `Qt::MaximizeUsingFullscreenGeometryHint` im sicheren Bereich hält. Die Lehrer-App setzt das Flag auch nicht. Ob sie dieselben Streifen zeigt, hat niemand geprüft; erst den Nutzer fragen, nichts daraus bauen.
6. **Android-Gerätetest der Lehrer-App:** Die Übeheft-Fälle (`booklet-sheet`, `booklet-questions`, `booklet-devices`, `tasks-enter`, `plan-tasks`) stehen nicht in `PARTS` von `.github/scripts/android-test.sh`, laufen dort also nicht. Auf Desktop und iOS laufen sie. Eintragen verlängert den Lauf: Entscheidung des Nutzers.
7. **Xcode 27 vor April 2027** (Apple-Hinweis ITMS-90725): `student.yml` wählt fest `Xcode_26*`. Zusammen mit `testflight.yml` umstellen, mit Probelauf, ob Qt 6.8.3 damit baut.
8. **Vor dem Einsatz mit echten Schülern:** Nextcloud der Musikschule ausprobieren (Links mit Passwort, Hochladen per Link, erzwungenes Ablaufdatum; ohne Hochladen per Link gibt es weder Rückmeldungen noch die Geräte-Zeile); Datenschutzbeauftragte einbeziehen; eigene Datenschutzerklärung für die Apps entscheiden. Liegt beim Nutzer (`qupil-todos-fuer-dich.md`).
9. **Google Play:** Kommt die App dorthin, braucht `assetlinks.json` auf qupil.de den Fingerabdruck des Play-Schlüssels und die Seite qupil.de/u die Store-Links (`PLAY_STORE`, `APP_STORE` in `student/web/u/index.html`, dann verschwinden die Test-Knöpfe).
10. Kleinigkeit: Der Testtext von Build 39 nennt „Lehrer-App ab Build 59“, gemeint ist 60. Nicht mehr ändern.
11. Rückmeldung der Kollegen zum Konzept steht aus (wie in der Haupt-Übergabe).

**Angefangene Zweige:** keine. Alles aus diesem Chat ist in main, die Arbeitszweige sind gelöscht. Übrig auf GitHub: `test/booklet-keyboard` (überholt vom Dialog-Test, ließ sich von hier nicht löschen, kann weg) und die Ergebniszweige `student-test-ios` und `student-test-android` (bleiben, die Tests schreiben dorthin).

---

## 3. Regeln, die nur hier gelten

- **Die Schüler-App duzt** (Kinder und Eltern), anders als die Lehrer-App. Deutsche Sätze ohne „an <Name>“: der Name der Lehrkraft ist frei eingetippt („Deine Frage · <Name>“, „Geschickt · <Name> · heute, 19:21“).
- **Der Kopplungslink ist der Schlüssel.** Nie in ein Log, eine Ausgabe, ein Bild oder den Chat. Tests benutzen erfundene Links auf `cloud.example.org`.
- **Was die Lehrkraft über Geräte erfährt, ist bewusst wenig:** Anzahl und Datum, nie wessen Gerät, kein „zuletzt geöffnet“. Die Lehrer-App beendet eine Kopplung nie von selbst. Eine gelöschte App meldet sich nicht ab. So vom Nutzer entschieden; nicht erweitern ohne Rückfrage.
- **Format bleibt stabil:** Heft-Format 1, Datenbank-Schema 8. Neue Felder nur so, dass ältere Apps sie ignorieren können (Beispiel `uploads`, `since`, `left`). Die Geräte stehen bei der Lehrkraft nur lokal (Tabelle `meta`), nichts davon wird synchronisiert.
- **Der feste Dateiname `Qupil-Practice-Android-arm64.apk`** und der TestFlight-Link stehen auf qupil.de/u. Nicht umbenennen.
- **Ändert sich etwas in `student/web/`,** muss es auf qupil.de: `qupil-de-kopplungsseite.md` aktualisieren und dem Nutzer die Dateien als ZIP für FTP geben. Die Live-Seite entspricht dem Stand vom 24.11.
- **Übersetzungen:** `student/i18n/strings.py` bearbeiten, dann `python3 -I student/i18n/strings.py` (schreibt `strings.json`). Eigener Katalog, nicht `tools/i18n`.

---

## 4. Bauen und testen

- **Lokal in einem Rutsch:** `tools/dev/student-test.sh` baut die Schüler-App (Qt 6.4 reicht ohne Anpassung) und lässt die drei Tests laufen (`tst_booklet`, `tst_teacherside`, `tst_studentapp` gegen eine nachgebaute Nextcloud), etwa zwei Minuten. Ein einzelner Fall: `tools/dev/student-test.sh uiKeepsClearOfTheSystemBars`.
- **Geräte-Tests laufen bei jedem Push von selbst** (Workflow „Student app“, nur wenn `student/` oder der geteilte Code betroffen ist): Android-Emulator (Links, Scanner, echte Bildschirmtastatur) und iOS-Simulator (Start, Links, Scanner, Knopf der Seite qupil.de/u in Safari, Ränder der Bildschirmfotos). Ergebnis mit `tools/dev/ci-status.sh <zweig>` (letzte Zeile „All fine.“ oder „Something failed.“), Bilder auf den Zweigen `student-test-android` und `student-test-ios`. Es gibt hier keinen Start von Hand und keine Sperre wie beim iOS-Test der Lehrer-App.
- **Dauer:** Linux und Android etwa 10 Minuten, Simulator 15–25 Minuten ab dem Moment, in dem ein Mac frei ist.
- **Build-Nummer = Laufnummer von `student.yml`.** Jeder Push-Lauf verbraucht eine Nummer, ohne hochzuladen (deshalb 39 → 50). Hochgeladen wird nur bei einem Start mit `upload`, also vom Sammellauf.
- **Oberfläche der Lehrer-Seite** wird im Oberflächentest der Lehrer-App geprüft (Fälle `booklet-*`, `tasks-*`, `plan-tasks*`), die Daten in `tst_tasks`.

---

## 5. Fallstricke (nur Schüler-App und Übeheft)

- **Qt liefert auf Android keine Links von außen** (die App ging auf, sonst nichts). Dafür gibt es die eigene `StudentActivity`. Auf iOS kommt der Link, mit dem die App gestartet wird, über `IncomingLinks_ios.mm`.
- **„Dieses Gerät hat das Heft“ ist kein „Geschickt“:** Das Anmelden läuft über das eigene Merkmal `said`, nicht über den Stand der Rückmeldung; sonst sah der Schüler „Geschickt“, ohne etwas geschickt zu haben. Ein zweiter Abruf, während der erste Upload noch läuft, darf nicht noch einmal senden (`sending`).
- **iOS-Ränder:** Das Fenster über den ganzen Bildschirm gibt es nur auf iOS (`Main.qml`), die Ränder liest `SafeArea_ios.mm` vom UIWindow. Beim Start gibt es das UIWindow noch nicht; gelesen wird, wenn es erscheint. Android bleibt ohne Flag (Leistenfarben im Theme). Mit Qt 6.9 kann `SafeArea.h` weg.
- **Simulator-Test:** idb sieht weder Safaris Seite noch dessen Meldungen; beides wird im Bildschirmfoto gesucht (Hilfsskripte `ios-find-*.py`, `ios-edges.py`, brauchen Pillow). Eine Prüfung, die nicht hinsehen kann, muss fehlschlagen: Eine lief wegen fehlendem Pillow ins Leere und galt als bestanden. Der Simulator läuft unter Rosetta und startet langsam (bis 300 s warten ist Absicht).
- **Emulator:** Das Abbild `aosp_atd` hat keine Bildschirmtastatur; der Test braucht `target: default`.
- **Android-Bau:** Maven antwortet gelegentlich mit 429 oder findet `kotlin-stdlib` nicht. Kein Fehler im Code: `gh run rerun <id> --failed`.
- **Upload-Protokoll:** Bei einem Upload schreibt der Export keine `DistributionSummary.plist`. Die Meldung dazu ist ein Hinweis, kein Fehler; die App-Links funktionieren (am iPad bestätigt).
- **`assetlinks.json` auf qupil.de passt zum öffentlichen Testschlüssel der APK.** Eine anders signierte APK öffnet Links nicht mehr direkt.
- **„Adresse ungültig“ in Safari** nach dem Knopf auf qupil.de/u heißt nur: Die App ist nicht installiert.
- **Zwischenablage:** Die App liest sie nur beim Tipp auf „Einfügen“. iOS fragt dann nach, das ist richtig so. Schreiben (Version kopieren) fragt nicht.
- **Sammellauf:** `src/shared` und `src/core/Crypto` zählen für beide Apps. Was in die iOS-App der Schüler geht, steht in `STUDENT_FILES` in `testflight-collect.py`; kommt ein neuer geteilter Ordner dazu, dort eintragen, sonst baut der Sammellauf nicht.
- **Oberflächentest der Lehrer-App:** Die Muster von `see` sehen Namen mit Leerzeichen statt Zeilenumbrüchen (`\s` statt `\n`).

---

## 6. Was nur in diesem Chat lag

- **Ins Repo gelegt (25.11., db7e249):** `tools/dev/student-test.sh`; `tools/dev/ci-status.sh` zeigt auch die Geräte-Tests der Schüler-App.
- **Als ZIP beim Nutzer** (`Qupil-Schueler-App-Chat-Dateien.zip`, 25.11.2026): die drei Konzept-PDFs vom 6./7.11. (Aufgaben: Entscheidung und Tastatur; Schüler und Eltern), die Konzeptbilder zum Übeheft (p1–p10) und zur Ideensammlung (i01–i08), die Entwurfsbilder aus dem Chat (Geräte-Zeile, Schloss, Planung). Alle mit erfundenen Daten; nichts davon gehört ins Repo.
- Sonst nichts: Protokolle und Testbilder der Sitzung sind Wegwerfmaterial und aus den Zweigen der Tests jederzeit neu zu holen.
