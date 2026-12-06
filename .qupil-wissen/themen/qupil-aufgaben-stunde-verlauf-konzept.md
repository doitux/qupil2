> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil – „Aufgaben, Stunde, Verlauf“ (Idee, nicht entschieden, Stand 23.11.2026)

Status: **Vorschlag zur Diskussion.** Nichts davon ist gebaut. Der Nutzer findet den Grundgedanken gut („grundsätzlich dabei“), braucht aber die Rückmeldung des Testteams (zwei Kollegen, einer nutzt die Planung, einer nur freie Notizen) und evtl. des Chefs. Geplant: Videocall mit Bildschirmteilen. Betrifft Qupil (Lehrer-App) und Qupil Üben (Schüler-App) – vor Arbeiten an Aufgaben, Planung oder Notizkarten hier nachlesen.

## Unterlagen (im Chat vom 23.11.2026 übergeben)
- **Präsentation für den Videocall:** `Qupil-Praesentation-Notizen-Planung-Aufgaben.pdf`, 34 Folien im Querformat (16:9). Aufbau: 1 Was Qupil heute kann (echte Screenshots: Notiz, Blöcke, Planung, „Was war dran?“, Menü, gekoppelte Schüler), 2 Wo es klemmt, 3 Die Idee in Einzelschritten (gezeichnete Bilder), 4 Fragen an die Runde.
- Älteres Papier im Hochformat: `Qupil-Konzept-Aufgaben-Stunde-Verlauf.pdf` (7 Seiten; die Bilder dort sind überholt).
- Quellen liegen nur in der Arbeitsumgebung des Chats, nicht im Repo: Bilder der Idee als QML (mit Qupils Theme gezeichnet, ohne Funktion), echte Screenshots über einen lokalen Durchlauf des UI-Tests mit ausgedachten Daten, Schüler-App über `qupil-student --demo --screenshot`. Wichtig für Screenshots: Im Offscreen-Lauf mit `QT_SCALE_FACTOR=2` fehlen alle Icons – in einfacher Auflösung aufnehmen.

## Anlass
- „+ Aufgaben“ öffnet beim gekoppelten Schüler immer mit den offenen Aufgaben der letzten Stunden („offen seit …“). Wunsch: leeres Blatt, Übernehmen nur ausdrücklich.
- Grundsatzfrage: Wochenblöcke oder durchlaufende Aufgaben? Jüngere Schüler: kleine Aufgaben, nach einer Woche abgehakt. Fortgeschrittene: große Stücke über Wochen.
- Sorge: Notizen, Blöcke, Planung, Aufgaben, gekoppelt/nicht gekoppelt, jung/fortgeschritten – die Oberfläche „zerfleddert“, am Ende nutzt es keiner. Notizen als datierte Verlaufskontrolle (für sich, Eltern, Schulleitung) müssen bleiben. Wer nur Notizen schreibt, darf nicht gestört werden.

## Stand heute (geprüft im Code, 23.11.2026)
- Lehrer-App: eine Karte pro Stunde mit den Aufgaben. Der Aufgaben-Editor lädt offene Aufgaben früherer Stunden mit (`openTasksBefore`); nicht Abgehaktes wandert in die neue Stunde (die alte Karte verschwindet, wenn dort nichts abgehakt war), Abgehaktes bleibt bei seiner Stunde.
- Schüler-App: Aufgaben unter „Aufgaben vom <Datum>“; Abgehaktes verschwindet. Eine Rückmeldung pro Aufgabe und Vergabe. Seit 04.12.2026 hängt die Rückmeldung am Aufgabenfeld `assigned` (der Stunde, für die die Aufgabe gilt): Wird eine offene Aufgabe in eine spätere Stunde übernommen, beginnt eine neue Vergabe, „Geübt“/„Klappt“ starten bei 0, der Erledigt-Haken bleibt, die alte Runde liegt in der Lehrer-App als `history` (nicht im Heft). Das ist ein erster Schritt in Richtung „Stunde/Verlauf“, ohne Kalenderwoche und ohne Schemaänderung.

## Die Idee
Beobachtung: Planung, Notiz und Aufgaben sind dieselbe Liste zu drei Zeitpunkten (vor der Stunde, nach der Stunde, zwischen den Stunden).

- **Aufgaben:** woran der Schüler arbeitet. Überschrift + **Punkte** (wie heute Block + Zeilen). Läuft, bis sie geschafft ist.
- **Stunde:** ein Fenster, in dem man die Liste durchgeht; dazu eine freie Notiz nur für die Lehrkraft, die für die ganze Stunde gilt. Vor der Stunde dasselbe Fenster als „Vorbereiten“.
- **Verlauf:** pro Stunde entsteht von selbst ein datierter Eintrag (neu / geschafft / weiter + Notiz).

### Einzelheiten (nach den Rückfragen des Nutzers am 23.11. ausgearbeitet)
- **„Punkte“ statt „Hinweise“:** Es sind oft Teilaufgaben. Jeder Punkt hat ein kleines Häkchen; offene bleiben stehen, erledigte klappen zu „erledigt (n)“ ein. Name noch offen.
- **Neuer Punkt:** Aufgabe aufklappen, in die Zeile „+ Punkt hinzufügen“ tippen, Enter. Er steht dann mit „neu“ da.
- **Schloss = nur für mich:** Schalter an der Plus-Zeile. Beim Vorbereiten von selbst an (Vorhaben für die Stunde, der Schüler sieht es nicht), in der Stunde von selbst aus. Vorhaben werden in der Stunde abgehakt; nicht Abgehaktes bleibt fürs nächste Mal (wie heute „Was war dran?“).
- **Stand an jeder Aufgabe:** „n Punkte offen · letzte Rückmeldung“, dazu kleine Balken für die letzten Wochen (viel/etwas/kaum geübt; nur gekoppelt). Der Nutzer findet die Balken gut.
- **Kleiner Haken** am Punkt = Punkt erledigt. **Großer Haken** an der Aufgabe = geschafft, wandert zu „Geschafft (n)“.
- **Neue Aufgaben** sind Aufgaben, nicht Teil der Notiz; Punkte bekommen sie beim Aufklappen.
- **Vorbereiten:** „dran“ markiert, was in die Stunde soll; „Außerdem · nur für mich“ für Punkte ohne Aufgabe. Auf der Schülerseite steht dann „Vorbereitet für <Datum>“ über den Aufgaben. In der Stunde steht Vorbereitetes oben, der Rest unter „Auch noch offen“.
- **Verlauf:** zugeklappt Kurzfassung; ein Tipp zeigt die Punkte dieser Stunde (+ neu, ✓ erledigt).
- **Junge Schüler:** „Alle abhaken“, einzelne wieder herausnehmen, neue darunter. Kein Umschalter jung/fortgeschritten.
- **Nur Notizen:** „+ Stunde“, Notiz schreiben, speichern. Aufgaben sind freiwillig; der Verlauf sieht dann aus wie heute die Notizliste. Blöcke in der Notiz bleiben.
- **Schüler-App:** „Das läuft“ und „Geschafft“, kein Datum. Jede laufende Aufgabe fragt jede Woche „Wie lief es diese Woche?“; alte Antworten bleiben (daraus die Balken).
- Zwei Knöpfe („+ Stunde“, „Vorbereiten“) statt „+ Notiz“ / „Planung“ / „+ Aufgaben“; eine Oberfläche für gekoppelte und nicht gekoppelte Schüler.

## Offen
- Gruppen und Ensembles (Aufgaben „für alle“ und für Einzelne) sind noch nicht durchdacht.
- Wie ausführlich ein Verlaufseintrag sein soll; ob er als Dokumentation reicht.
- Ob die Notiz auch an einer einzelnen Aufgabe hängen können soll (Frage des Nutzers: „Worauf bezieht sich das?“).
- Fortschritt in wenigen Stufen (keine Prozent) als möglicher zweiter Schritt.
- Wörter: Punkte/Hinweise, Stunde/Notiz, Verlauf.
- Übernahme der bisherigen Notizen und Planungen; Reihenfolge des Umbaus (erst Probestand für das Testteam).
- Bis zur Entscheidung bleibt „+ Aufgaben“ unverändert; im Karten-Menü der Aufgaben fehlt deshalb „Neue Aufgaben daraus (heute)“.

## Karten-Menü (gebaut 23.11.2026, Branch feature/note-menu)
Unabhängig von der Idee oben, vom Nutzer nach Bildern freigegeben. Ersetzt die Beschreibung „dritter Knopf beim Wischen“ in qupil-planung-konzept.md und qupil2-stand-sync-und-funktionen.md.
- Ein Tipp auf eine Notizkarte legt keine neue Notiz mehr an und öffnet bei Aufgaben keinen Editor mehr. Er klappt nur einen Block bzw. die Hinweise einer Aufgabe auf. Grundsatz: Tippen = ansehen, Aktionen stehen im Menü.
- Jede Karte hat „⋯“; lange drücken und Rechtsklick öffnen dasselbe Menü. Das Wischen entfällt.
- Notiz: Neue Notiz daraus (heute), Nächste Stunde planen, Bearbeiten, Als Nachricht teilen, Löschen.
- Aufgaben einer Stunde (gekoppelt): Nächste Stunde planen (Aufgabe = Block, Hinweise = Zeilen), Bearbeiten, Löschen (mit Rückfrage; die private Notiz dieser Stunde geht mit).
- Ein Menü pro Seite, nicht pro Karte. UI-Tests `note-menu`, `tasks-menu` (langes Drücken dort mit Finger-Ereignissen). Neues Icon `newfrom`.
- Nebenbei: Test `booklet-questions` scrollt „Gelesen“ erst unter den schwebenden Knöpfen hervor (war nachts auf main rot).
- Beim Aufnehmen der Screenshots aufgefallen: Im Aufgaben-Editor zeigt das Titelfeld bei langen Titeln das Ende statt den Anfang („…hsel 1.–3. Lage, täglich 5 Min.“). Noch nicht behoben.
