# Qupil – Probierstand „Neue Idee ausprobieren“

**Stand:** 16.12.2026 (gebaut 23.–26.11.2026)  
**Status:** Beschreibt gebautes Verhalten des Probierstands. **Er ist nicht das Zielmodell.** Wie Aufgaben, Stunde und Verlauf künftig funktionieren, regelt das Gesamtkonzept (D-01 bis D-36), umgesetzt nach der Roadmap.

Stufe 1 zum Vorschlag „Aufgaben, Stunde, Verlauf“. Auftrag des Nutzers am 23.11.2026: „bau Stufe 1 jetzt schon ein, mit dem aktuell besprochenen Stand“. Zweck: Das Testteam kann den Ablauf anfassen, bevor am echten Qupil etwas umgebaut wird. Aus den Rückmeldungen dazu sind die Entscheidungen im Gesamtkonzept entstanden.

## Abweichungen vom Zielmodell

Folgendes zeigt der Probierstand, das Gesamtkonzept hat es aber verworfen; es wird **nicht** übernommen (Roadmap §4): „Alle abhaken“ (D-03), das automatische Schloss beim Vorbereiten (D-05), die Liste „Außerdem · nur für mich“ (D-21), die Schülerkarte „Vorbereitet für …“ (D-08), Speichern als Abschluss mit Wochensprung (D-10, D-11) und das rückwirkende Ändern von Verlaufseinträgen (D-13).

## Stand

- Seit TestFlight-Build 57 (24.11.2026) in der App. Seit Build 62 (26.11.2026, Merge `ea506c5`) ist auch die Korrektur „Wieder aufnehmen beim Vorbereiten“ enthalten: Eine pausierte Aufgabe, die beim Vorbereiten wieder aufgenommen und „dran“ markiert wird, bleibt aufgenommen (vorher übernahm `savePrepare` den Zustand nicht).
- Geprüft im Simulator (Desktop, iOS, Android) und im Oberflächentest `idea-demo`.
- Fällt weg, sobald die echte Funktion da ist (Roadmap Phase 3–5); Texte und Dateien sind dafür gebündelt.

## Was es ist
- Einstellungen › Abschnitt „Für das Testteam“ › **„Neue Idee ausprobieren“**.
- Drei erfundene Schüler: Jonas Beispiel (15, große Stücke über Wochen, gekoppelt), Mia Muster (7, viele kleine Aufgaben, gekoppelt), Paul Probe (11, nur Notizen).
- Alles nur im Speicher: nichts wird gespeichert, nichts geht in den Sync, kein echter Schüler wird berührt. Beim Verlassen der Seite beginnt alles von vorn („Von vorn beginnen“ gibt es auch als Knopf).
- Der Stand wandert mit dem normalen Testbuild (TestFlight, APK, Desktop); keine zweite App.

## Was man ausprobieren kann
- **Schülerseite:** laufende Aufgaben mit Stand („2 Punkte offen · etwas geübt, geht so“, Balken der letzten Wochen), eingeklappt „Pausiert (n)“ und „Geschafft (n)“, darunter der Verlauf (ein Eintrag pro Stunde, Tipp klappt die Punkte auf). Knöpfe „Vorbereiten“ und „+ Stunde“.
- **Stunde:** Aufgabe antippen = aufklappen; kleines Kästchen = Punkt erledigt, großer Haken = ganze Aufgabe geschafft; Zeile „Punkt hinzufügen“ (Enter oder Plus), Schloss = nur für mich; „Alle abhaken“ ab drei Aufgaben; neue Aufgabe; „Pausieren“ mit „Bis etwa (freiwillig)“; Notiz zur Stunde. Speichern schreibt den Verlaufseintrag (Neu / Geschafft / Weiter / Pausiert / Wieder aufgenommen) und springt eine Woche weiter; gekoppelte Schüler „antworten“ dann von selbst.
- **Vorbereiten:** dieselbe Liste; „dran“ markiert, was in die Stunde soll; Punkte mit Schloss (Vorhaben) und „Außerdem · nur für mich“; pausierte Aufgaben lassen sich wieder aufnehmen. Auf der Seite steht dann „Vorbereitet für …“, in der Stunde steht es oben; nicht Abgehaktes bleibt.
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

## Lange Texte in einzeiligen Feldern
Aufgefallen im Fenster „Aufgabe ändern“ (24.11.), gilt für ganz Qupil: siehe `qupil2-editor-touch-plan.md`.

## Technik
- `qml/idea/`: IdeaModel (Daten und Regeln, `saveLesson`, `savePrepare`, `saveTask`, `deleteTask`, `saveEntry`, `resume`, `answer`, `setState`), IdeaPage, IdeaStudentPage, IdeaLessonSheet (+ IdeaTaskEdit), IdeaTaskSheet, IdeaEntrySheet, IdeaPupilSheet, IdeaTask, IdeaPoint, IdeaEntry, IdeaLink, IdeaFold. Eingehängt in SettingsPage/MorePage. Neue Icons `pause`, `play`.
- Vorbereitung ohne Aufgaben: `prepared.note` im Modell; im Fenster `noteOnly` (Notizfeld statt Punkte) und `fromPrepared` (die Stunde beginnt mit der Notiz).
- Texte in vier Sprachen (`idea.*` im Katalog); die erfundenen Daten sind deutsch. Der i18n-Lauf schneidet Doppelpunkte am Ende ab – sie stehen deshalb im QML.
- UI-Test `idea-demo` (src/app/UiTestIdea.cpp): eine ganze Stunde, Verlauf, Eintrag ändern, Aufgabe ändern, Vorbereiten (mit Wiederaufnehmen einer pausierten Aufgabe), Pausieren/Wiederaufnehmen, Schüler-App, nur Notizen samt Vorbereiten als Notiz; prüft am Ende, dass die echten Daten unverändert sind (`Data.revision`). Im Android-Test in Teil 3.
- Lokal prüfen: `tools/dev/local-test.sh idea-demo` (Qt-6.4-Pakete laut `tools/dev/README.md`; in einer frischen Umgebung erst `apt-get update`).

## Was die Tests auf den Geräten gelehrt haben
- Knöpfe in einem Fenster mit Eingabefeldern brauchen `focusPolicy: Qt.TabFocus` (wie in den anderen Editoren): Sonst nimmt ein Tipp den Cursor aus dem Feld, die iOS-Tastatur geht zu, das Fenster verschiebt sich und der Tipp geht verloren.
- Ein mehrzeiliges Feld nicht von außen leeren, wenn dasselbe Fenster wieder aufgeht (iOS: Schleifen-Warnung, die Tastatur hält noch das letzte Wort). Das Notizfeld wird bei jedem Öffnen neu angelegt (Loader).
- Dasselbe Fenster nicht öffnen, solange es noch schließt (`closing`/`leaving` der Sheet-Komponente): die Anfrage merken und nach `closed` mit kurzer Verzögerung öffnen. Anfragen bei offenem Fenster ignorieren (Android: Tipps erreichen teils die Seite dahinter).
- Im Test Kästchen mit `checkbox:`-Muster antippen, wenn derselbe Text auch als Lesetext auf der Seite steht.
- Text in einer Karte, die selbst ein Knopf ist, findet der Test (und ein Screenreader) nur, wenn der Text eine eigene `Accessible`-Rolle hat.
- Der iOS-Test läuft immer nur einmal zugleich: Ein neu gestarteter Lauf bricht den laufenden ab. Sind bei GitHub keine Mac-Rechner frei, werden die Läufe nach etwa 20 Minuten Wartezeit abgebrochen; das ist kein fehlgeschlagener Test, man startet ihn neu.

## Noch nicht im Probierstand
- Gruppen und Ensembles, PDF des Verlaufs, Erinnerung am „bis etwa“-Datum außerhalb der Schülerseite, Fortschritt in Stufen.
