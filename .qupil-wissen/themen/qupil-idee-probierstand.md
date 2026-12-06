> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil – Probierstand „Neue Idee ausprobieren“ (gebaut 23./24.11.2026)

Stufe 1 zum Vorschlag „Aufgaben, Stunde, Verlauf“ (Konzept: claude/qupil-aufgaben-stunde-verlauf-konzept.md, Erklärvideo: claude/qupil-erklaervideo.md). Auftrag des Nutzers am 23.11. abends: „bau Stufe 1 jetzt schon ein, mit dem aktuell besprochenen Stand“. Zweck: Das Testteam kann den Ablauf anfassen, bevor irgendetwas am echten Qupil umgebaut wird.

## Stand
- Auf `main` seit 24.11.2026 (Merge 2cb393a), **TestFlight-Build 57** enthält den Probierstand.
- **TestFlight-Build 58** (24.11.2026, 9:24 Uhr, Merge 2f3a0d4) enthält zusätzlich: die Android-Korrekturen (Merge 6551b537) und die beiden Stifte, siehe „Nachträglich ändern“.
- In `main` seit 24.11.2026, 17:00 Uhr (Merge 878c3c4f), noch in keinem TestFlight-Build: Vorbereiten ohne Aufgaben als freie Notiz, und lange einzeilige Texte lassen sich seitlich wischen (siehe unten). Kommt mit dem nächsten Sammel-Build.
- Bei den externen Testern liegt noch Build 53. Die Builds 54 bis 57 wurden nicht an die externe Gruppe gegeben; der Nutzer will selbst freigeben.
- Geprüft im Simulator (Desktop, iOS, Android), nicht am echten Gerät.

## OFFEN (25.11.2026, 13:00): Fix „Wieder aufnehmen beim Vorbereiten“ wartet auf die Tests
- **Meldung des Nutzers (25.11.):** Jonas Beispiel › Vorbereiten: Tonleiter A-Dur „dran“, beim pausierten Bach-Doppelkonzert (2. Satz) „Wieder aufnehmen“ und „dran“, Speichern. Danach war nur die Tonleiter vorbereitet, Bach stand weiter unter „Pausiert“.
- **Ursache:** `savePrepare` übernahm den Zustand der Aufgaben nicht (nur Punkte, „dran“ und „Außerdem“). Kein Speicherproblem des Probierstands.
- **Fix auf Branch `fix/idea-prepare-resume`** (Commits 49d0d86, 7bf6101; noch **nicht** in main):
  - `IdeaModel.setState()` als eine Stelle für Pausieren/Wiederaufnehmen zwischen den Stunden (Seite, Aufgabenfenster, Vorbereiten); `savePrepare` und `saveTask` nutzen sie.
  - „Dran“ gilt nur für laufende Aufgaben.
  - Der Eintrag der nächsten Stunde nennt jetzt auch „Pausiert“ für eine Pause dazwischen (neue Liste `paused` neben `resumed`); wird es vor der Stunde wieder rückgängig gemacht, steht nichts da.
  - UI-Test `idea-demo`: Die pausierte Etüde wird beim Vorbereiten wieder aufgenommen und „dran“ markiert, steht danach unter „Vorbereitet“ und in der Stunde oben.
  - Testtext `whats-new.txt` ergänzt (beim Probierstand-Punkt).
- **Geprüft:** lokal mit Qt 6.4 (`tools/dev/local-test.sh idea-demo`, Handy- und Tablet-Größe grün); in der CI Android-Test und Mobile grün. **Noch nicht fertig:** UI-Test Desktop, iOS-Test, Desktop (gestartet 25.11. ab 12:36 Uhr mit `tools/dev/ci-start.sh`).
- **Was zu tun ist:** `tools/dev/ci-status.sh fix/idea-prepare-resume` ansehen. Wenn alles grün ist: in main zusammenführen (`git merge --no-ff`). **Keinen TestFlight-Build von Hand starten.** Der Wunsch des Nutzers war, den Fix nur für den nächsten Sammellauf bereitzulegen.

## Was es ist
- Einstellungen › Abschnitt „Für das Testteam“ › **„Neue Idee ausprobieren“**.
- Drei erfundene Schüler: Jonas Beispiel (15, große Stücke über Wochen, gekoppelt), Mia Muster (7, viele kleine Aufgaben, gekoppelt), Paul Probe (11, nur Notizen).
- Alles nur im Speicher: nichts wird gespeichert, nichts geht in den Sync, kein echter Schüler wird berührt. Beim Verlassen der Seite beginnt alles von vorn („Von vorn beginnen“ gibt es auch als Knopf).
- Der Stand wandert mit dem normalen Testbuild (TestFlight, APK, Desktop); keine zweite App.

## Was man ausprobieren kann
- **Schülerseite:** laufende Aufgaben mit Stand („2 Punkte offen · etwas geübt, geht so“, Balken der letzten Wochen), eingeklappt „Pausiert (n)“ und „Geschafft (n)“, darunter der Verlauf (ein Eintrag pro Stunde, Tipp klappt die Punkte auf). Knöpfe „Vorbereiten“ und „+ Stunde“.
- **Stunde:** Aufgabe antippen = aufklappen; kleines Kästchen = Punkt erledigt, großer Haken = ganze Aufgabe geschafft; Zeile „Punkt hinzufügen“ (Enter oder Plus), Schloss = nur für mich; „Alle abhaken“ ab drei Aufgaben; neue Aufgabe; „Pausieren“ mit „Bis etwa (freiwillig)“; Notiz zur Stunde. Speichern schreibt den Verlaufseintrag (Neu / Geschafft / Weiter / Pausiert / Wieder aufgenommen) und springt eine Woche weiter; gekoppelte Schüler „antworten“ dann von selbst.
- **Vorbereiten:** dieselbe Liste; „dran“ markiert, was in die Stunde soll; Punkte mit Schloss (Vorhaben) und „Außerdem · nur für mich“; pausierte Aufgaben lassen sich wieder aufnehmen (siehe OFFEN oben). Auf der Seite steht dann „Vorbereitet für …“, in der Stunde steht es oben; nicht Abgehaktes bleibt.
- **Pause vorbei:** Ist „bis etwa“ erreicht, steht oben „Pause vorbei: … – Wieder aufnehmen“. Von selbst läuft nichts wieder an.
- **Blick in die Schüler-App** („So sieht es Jonas in der App“): „Das läuft“ mit „Wie lief es diese Woche?“ bei jeder Aufgabe, „Pausiert“ ohne Frage, „Geschafft“. Eine dort angetippte Antwort kommt auf der Lehrerseite an.
- **Schalter „Aufgaben verwenden“** (im Probierstand): aus = die Stunde eines Schülers ohne Aufgaben ist nur ihre Notiz. Schüler mit Aufgaben oder gekoppelte behalten sie (nichts wird still versteckt).

## Ohne Aufgaben: Vorbereiten ist eine freie Notiz (Rückmeldung des Nutzers vom 24.11.)
Was ihn störte: Bei Paul Probe mit ausgeschaltetem Schalter bot „Vorbereiten“ Punkte zum Anlegen an, obwohl es keine Aufgaben gibt. In der Stunde abgehakt, fehlten sie im Verlauf, und die Notiz stand darunter klein und mit Schloss unter nichts.
- **Vorbereiten** ist bei einem Schüler ohne Aufgaben ein freies Notizfeld („Vorbereitung“), keine Punkte.
- Die Karte **„Vorbereitet für …“** auf der Schülerseite zeigt die Notiz.
- **In der Stunde** steht die vorbereitete Notiz schon im Notizfeld; man ändert sie zu dem, was war. Das entspricht dem heutigen „Neue Notiz daraus“.
- **Im Verlauf:** Ein Eintrag ohne Aufgaben zeigt seine Notiz in normaler Größe ohne Schloss; abgehakte eigene Punkte stehen sichtbar darüber (auch wenn ein Schüler bei eingeschalteten Aufgaben keine hat).
- Bei Schülern mit Aufgaben bleibt Vorbereiten, wie es war.

## Nachträglich ändern (Wunsch des Nutzers vom 24.11., ab Build 58)
- **Stift an jeder Aufgabe** („Aufgabe ändern“): Titel, Punkte (erledigt, Text, Schloss, löschen, neuer Punkt), Pausieren mit „Bis etwa“ oder Wieder aufnehmen, „Aufgabe löschen“ mit zweitem Tipp zur Bestätigung. Geht ohne Stunde und ohne Vorbereiten. Was so dazukommt, steht im Eintrag der nächsten Stunde.
- **Stift an jedem Verlaufseintrag** („Eintrag ändern“): Titel der Zeilen und Texte der Punkte korrigieren, falsch Eingetragenes entfernen, Notiz ändern. Ein geänderter Text ändert sich auch bei der Aufgabe; was entfernt wird, wird dort rückgängig gemacht.

## Lange Texte in einzeiligen Feldern (Meldung des Nutzers vom 24.11., Android-Handy)
Gilt für ganz Qupil, nicht nur für den Probierstand; aufgefallen im Fenster „Aufgabe ändern“.
- Ein Finger, der seitlich wischt, verschiebt einen Text, der länger ist als sein Feld. Der Cursor bleibt stehen; danach tippt man an die Stelle, die man ändern will.
- Ohne Cursor zeigt ein Feld den Anfang seines Textes, nicht mehr das Ende.
- Technik: `qml/components/LineScroll.qml`. TextTouch bringt es mit (alle `InputField`); die beiden Felder des echten Aufgaben-Editors (Titel, Hinweis) binden es selbst ein. Auf iPad und iPhone ebenfalls an, obwohl Qupil dort Cursor und Markieren dem System überlässt: am Gerät noch zu prüfen.
- Tests: `text-field-wipe`, `tasks-hint-wipe`.

## Technik
- `qml/idea/`: IdeaModel (Daten und Regeln, `saveLesson`, `savePrepare`, `saveTask`, `deleteTask`, `saveEntry`, `resume`, `answer`, ab fix/idea-prepare-resume `setState`), IdeaPage, IdeaStudentPage, IdeaLessonSheet (+ IdeaTaskEdit), IdeaTaskSheet, IdeaEntrySheet, IdeaPupilSheet, IdeaTask, IdeaPoint, IdeaEntry, IdeaLink, IdeaFold. Eingehängt in SettingsPage/MorePage. Neue Icons `pause`, `play`.
- Vorbereitung ohne Aufgaben: `prepared.note` im Modell; im Fenster `noteOnly` (Notizfeld statt Punkte) und `fromPrepared` (die Stunde beginnt mit der Notiz).
- Texte in vier Sprachen (`idea.*` im Katalog); die erfundenen Daten sind deutsch. Der i18n-Lauf schneidet Doppelpunkte am Ende ab – sie stehen deshalb im QML.
- UI-Test `idea-demo` (src/app/UiTestIdea.cpp): eine ganze Stunde, Verlauf, Eintrag ändern, Aufgabe ändern, Vorbereiten (mit Wiederaufnehmen einer pausierten Aufgabe), Pausieren/Wiederaufnehmen, Schüler-App, nur Notizen samt Vorbereiten als Notiz; prüft am Ende, dass die echten Daten unverändert sind (`Data.revision`). Im Android-Test in Teil 3.
- Lokal prüfen: `tools/dev/local-test.sh idea-demo` (Qt-6.4-Pakete laut `tools/dev/README.md`; in einer frischen Umgebung erst `apt-get update`).
- Fällt wieder weg, sobald über die Idee entschieden ist (Texte und Dateien sind dafür gebündelt).

## Was die Tests auf den Geräten gelehrt haben
- Knöpfe in einem Fenster mit Eingabefeldern brauchen `focusPolicy: Qt.TabFocus` (wie in den anderen Editoren): Sonst nimmt ein Tipp den Cursor aus dem Feld, die iOS-Tastatur geht zu, das Fenster verschiebt sich und der Tipp geht verloren.
- Ein mehrzeiliges Feld nicht von außen leeren, wenn dasselbe Fenster wieder aufgeht (iOS: Schleifen-Warnung, die Tastatur hält noch das letzte Wort). Das Notizfeld wird bei jedem Öffnen neu angelegt (Loader).
- Dasselbe Fenster nicht öffnen, solange es noch schließt (`closing`/`leaving` der Sheet-Komponente): die Anfrage merken und nach `closed` mit kurzer Verzögerung öffnen. Anfragen bei offenem Fenster ignorieren (Android: Tipps erreichen teils die Seite dahinter).
- Im Test Kästchen mit `checkbox:`-Muster antippen, wenn derselbe Text auch als Lesetext auf der Seite steht.
- Text in einer Karte, die selbst ein Knopf ist, findet der Test (und ein Screenreader) nur, wenn der Text eine eigene `Accessible`-Rolle hat.
- Der iOS-Test läuft immer nur einmal zugleich: Ein neu gestarteter Lauf bricht den laufenden ab. Sind bei GitHub keine Mac-Rechner frei, werden die Läufe nach etwa 20 Minuten Wartezeit abgebrochen; das ist kein fehlgeschlagener Test, man startet ihn neu.

## TestFlight: Testtext und Englisch als Hauptsprache
- Seit Englisch die Hauptsprache der App ist, zeigt App Store Connect zuerst die englische Fassung. Bis Build 57 wurde der Testtext nur in die deutsche geschrieben und sah deshalb aus, als fehle er.
- Ab Build 58 schreibt `.github/scripts/asc-whats-new.py` den Text in Deutsch und Englisch (USA) und ergänzt die englischen Testinformationen der App (Beschreibung, Feedback-Adresse) aus den deutschen, wo sie leer sind. Bei Build 58 laut Protokoll: Text deutsch gesetzt, englisch neu angelegt, englische Testinformationen aus den deutschen angelegt.
- Der Text bleibt deutsch, auch in der englischen Fassung: Die Tester sind deutschsprachig.

## Noch nicht im Probierstand
- Gruppen und Ensembles, PDF des Verlaufs, Erinnerung am „bis etwa“-Datum außerhalb der Schülerseite, Fortschritt in Stufen.
