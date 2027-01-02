# Aufräumschritt vor Phase 5: Bestandsaufnahme und Plan

Stand: 02.01.2027, gezählt auf `fix/device-from-a-backup` (PR #34). **Vom Nutzer am 02.01.2027 entschieden:** Gruppen Variante B, alles vor Phase 5, dazu die Suche nach Ballast (PR 5). Rahmen und Reihenfolge der Phasen: Roadmap, „Aufräumschritt vor Phase 5“; Regel: Leitlinien §4.8.

## 1. Bestandsaufnahme

**Große Dateien**

| Datei | Zeilen | Was darin steht |
|---|---|---|
| `src/app/DataService*.cpp` | 5.111 in vier Dateien, eine Klasse mit 144 Funktionen für die Oberfläche | 17 Themen: Unterricht, Schüler, Notizen, Stücke, Planungen, Veranstaltungen, Erinnerungen, Bibliothek, Instrumente, CSV, Archiv, Einstellungen, Aufgaben … |
| `qml/pages/StudentDetail.qml` | 2.240 | Schülerseite mit fünf Reitern, acht Menüs und Fenstern |
| `src/app/Practice.cpp` | 2.132 | Kernlogik der neuen Aufgaben |
| `src/core/Database.cpp` | 1.597 | Öffnen, Umstellen, Sicherung, Gerätekennung |
| `src/app/AppController.cpp` | 1.555 | Start, Testmodus, Übernahme, Zurücksetzen |
| `qml/pages/ScheduleOverview.qml` | 1.520 | Übersicht mit fünf Bausteinen in einer Datei |
| `src/core/Store.cpp` | 1.311 | Schreiben und Abgleich |
| `qml/Main.qml` | 1.226 | Rahmen der App |

**Lange Funktionen:** In den elf größten C++-Dateien sind 23 Funktionen länger als 80 Zeilen. Fachlich am wichtigsten: `savePracticeLesson` (174), `Store::bringBack` (159), `saveTasks` (143).

**Gruppen („für alle“):** Notiz, Planung, Stück und Aufgabe haben je Schüler eine eigene Kopie. Der Schritt „welche Kopien gehören dazu, prüfen, schreiben“ steht je Art und je Vorgang einzeln da: an elf Stellen mit demselben Muster (`forAll ? groupCopies(…) : { id }`), dazu an sechs Stellen für neue Einträge. Die meisten Fehler bei Gruppen in PR #33 entstanden, weil eine dieser Stellen anders rechnete als die übrigen.

**Kommentare:** 216 nennen eine Prüfrunde.

**Gegenproben:** 848 in zwei Listen, davon 82 mit Oberfläche. Ein voller Lauf dauert rund sechs Stunden, den größten Teil davon brauchen die mit Oberfläche.

## 2. Vorschlag für die Gruppen (OP-126)

- **Variante A, ein gemeinsamer Eintrag je Gruppe:** fachlich am saubersten, ändert aber gespeicherte Daten. Echte Daten bleiben bis Phase 6 auf Schema 8, und ein älteres Qupil könnte solche Einträge nicht lesen. Also frühestens nach Phase 6.
- **Variante B, ein einziger Schreibweg für alle Kopien (Empfehlung):** Eine Stelle bestimmt die Kopien, prüft und schreibt; Notiz, Planung, Stück und Aufgabe benutzen sie. Die Daten bleiben gleich, ältere Geräte merken nichts. Ein Test je Art prüft, dass die Zahl im Fenster, Speichern und Löschen dieselben Kopien meinen.

## 3. Aufteilung in PRs

Die Dauer rechnet Prüfrunden und die automatischen Prüfungen mit ein. Sie ist geschätzt; zuletzt dauerten Arbeiten an Datenwegen eher länger als gedacht.

| Nr. | PR | Verhalten | Dauer | Risiko |
|---|---|---|---|---|
| 1 | Ein Schreibweg für Gruppen (OP-126, Variante B) | gleich, Fehler fallen weg | 1–2 Tage | mittel: echte Notizen, daher mit DeepSeek und ChatGPT |
| 2 | Angehängte Texte Punkt für Punkt zusammenführen (OP-120), Planung in einem Schritt übernehmen (OP-122) | ändert sich wie entschieden | 1–2 Tage | mittel: Abgleich |
| 3 | `DataService` nach Themen in eigene Klassen und Dateien aufteilen | gleich | 1 Tag | gering: reines Verschieben, alle Tests unverändert |
| 4 | `StudentDetail.qml` und `ScheduleOverview.qml` in Bausteine zerlegen, Fenster einzeln | gleich | 1 Tag | gering: Bilder vorher und nachher müssen gleich sein |
| 5 | Lesen und Schreiben nur noch gemeinsam möglich; Ballast suchen und entfernen (§9); Kommentare auf den Grund kürzen; Regel gegen zu große Dateien | gleich | 1–1½ Tage | gering |
| 6 | Gegenproben durchsehen, Vorschlag an den Nutzer | – | ½ Tag | keins: nichts fällt ohne Nachweis weg |

**Summe:** 5½–8 Arbeitstage.

**Reihenfolge:** 1 und 2 zuerst, weil sie Fehler beseitigen. 3 und 4 danach, weil sie nur verschieben und sonst alles andere gleichzeitig umgeschrieben werden müsste. Was nur verschiebt (3 bis 5), kann in einer gemeinsamen Prüfrunde laufen.

**Kürzer ginge es so (abgelehnt):** Nur 1, 2 und 6 vor Phase 5 (2½–4½ Tage), das Aufteilen der Dateien nach Phase 6. Dann wird Phase 5 in den großen Dateien gebaut.

## 4. Was in diesem Schritt nicht passiert

- keine neue Funktion, keine Änderung an gespeicherten Daten
- `Practice.cpp`, `Database.cpp` und `AppController.cpp` bleiben ganz, solange dort nicht ohnehin gebaut wird
- keine Gegenprobe entfällt nur wegen der Zeit

## 5. Entscheidungen des Nutzers (02.01.2027)

1. Gruppen: Variante B.
2. Umfang: alles vor Phase 5.

## 6. Umriss von PR 1

**Vier Vorgänge, heute je Art einzeln geschrieben:**

| Vorgang | Stellen | Was sich heute unterscheidet |
|---|---|---|
| Neu anlegen (Ziele: alle der Stunde oder nur einer) | `addNote`, `savePlan`, `addPiece`, `saveTasks`, `appendToNote` | Bei zusammengelegten Stunden suchen Notiz, Planung und Aufgabe die Stunde des Wochentags (`membershipOn`), das Stück nicht, das Anhängen nur für einen neuen Eintrag |
| Ändern (Kopien: `groupCopies`) | `updateNote`, `savePlan`, `updatePiece`, `saveTasks`, `postponePlan` | Nur ein Teil prüft, ob der geöffnete Eintrag noch da ist; nur Notiz und Planung schreiben allein das Geänderte |
| Löschen | `deleteNote`, `deletePlan`, `deletePiece`, `deleteTask` | Nur das Stück kümmert sich um Programme |
| Zahl im Fenster | `shared` in vier Listen, `reached` | – |

**Ziel:** Eine Klasse (Arbeitsname `GroupWriter`) mit genau vier Wegen: Ziele bestimmen, anlegen, ändern, löschen. Was eine Art besonders macht (Programme beim Stück, „Nur für mich“ bei der Notiz), hängt sich dort ein und steht nur einmal da. Direkte Aufrufe von `groupCopies` außerhalb meldet die Regelprüfung.

**Vorgehen:**
1. Zuerst ein Test als Tabelle: jede Art × (alle da, einer kam, einer ging, eine Kopie fehlt, zusammengelegte Stunden) × (Zahl im Fenster, Speichern, Löschen). Er zeigt, wo sich die Arten heute unterscheiden.
2. Jeden Unterschied einordnen: gewollt (bleibt, mit Begründung) oder Versehen (Frage an den Nutzer, wenn es sichtbar ist).
3. Dann Art für Art auf den gemeinsamen Weg, je ein Commit, alle bisherigen Tests unverändert grün.

Der Test aus Schritt 1 liegt schon auf dem lokalen Branch `prepare/group-writes` (48 Fälle: vier Arten, sechs Situationen, Speichern und Löschen; zusammengelegte Stunden fehlen noch).

## 7. Umriss von PR 2 (OP-120 und OP-122)

**OP-120, zwei mögliche Wege:**

- **Beim Abgleich zusammenführen (Vorschlag):** Ein angehängter Text ist daran zu erkennen, dass er mit einer früheren Fassung desselben Eintrags beginnt; die steht im Änderungsprotokoll. Trifft er auf eine gleichzeitige Änderung, wird das Angehängte hinter die andere Fassung gesetzt statt sie zu ersetzen. Alle Geräte rechnen aus demselben Protokoll und kommen zum selben Ergebnis. Am Datenformat ändert sich nichts.
- **Getrennt speichern, gemeinsam zeigen:** Angehängtes bliebe ein eigener Eintrag, die Oberfläche zeigt beide als einen. Einfacher beim Abgleich, aber ein älteres Qupil zeigt zwei Planungen, und das hat der Nutzer am 30.12.2026 abgelehnt.

Vor dem Bauen zu klären: Was gilt, wenn jemand gleichzeitig einen Punkt löscht? Was geschieht nach dem Verdichten des Protokolls, und was macht ein älteres Qupil mit dem Ergebnis? Ein neuer Abgleich darf nichts doppelt anhängen. Erst ein Modelltest mit allen Reihenfolgen, dann der Code.

**OP-122:** Notiz, Aufgaben und das Abhaken der Planung in einer Transaktion; bei einem Schreibfehler bleibt das Fenster offen und nichts davon ist gespeichert.

## 8. Umriss von PR 3 (`DataService` aufteilen)

Gezählt: 204 Funktionen, davon 144 für die Oberfläche. Am meisten gemeinsam benutzt werden `rows`, `today`, `groupCopies`, `lessonEnded`, `together` und `membershipOn`.

- `DataService` bleibt als dünne Fassade mit denselben 144 Namen. So ändert sich an QML und an den Tests nichts, und der PR bleibt reines Verschieben.
- Darunter: eine gemeinsame Grundlage (Abfragen, Tag, Zugehörigkeit zu einer Stunde) und je Thema eine Klasse: Unterricht und Schüler, Notizen und Planung (mit dem Schreibweg aus PR 1), Stücke und Veranstaltungen, Aufgaben und Kopplung, Bibliothek und Instrumente, Archiv und CSV.
- Je Thema ein Commit. Geprüft wird, dass verschobener Code bis auf Klassennamen gleich ist.

## 9. Ballast suchen (in PR 5, Nachfrage des Nutzers vom 02.01.2027)

**Erste grobe Zählung** über `src`, `student` und `qml` (308 Dateien, rund 74.000 Zeilen): kein auskommentierter Code, keine „TODO“. Rund ein Dutzend Funktionen ruft die App selbst nicht auf, sondern höchstens ein Test, zum Beispiel `Practice::addGroupTask`, `Practice::linkLessons`, `Practice::movePoint`, `UiTest::editorOpen`. Was Phase 7 braucht (Gruppen, verbundene Karten), bleibt.

**Gezielt suchen:**
- Funktionen, Eigenschaften und Signale, die niemand benutzt; ungenutzte QML-Dateien, Texte und Bilder
- fast gleicher Code an mehreren Stellen
- doppelte Absicherungen: eine Prüfung, die an der einen gemeinsamen Stelle schon gemacht wird
- Umwege für ältere Zwischenstände, die nie ausgeliefert wurden
- Kommentare, die nur den Code wiederholen oder auf eine Prüfrunde verweisen (216)

**Regel:** Weg kommt nur, was nachweislich niemand braucht, mit Nachweis je Stelle im Prüfbericht. Eine Absicherung zu S1 bis S5 fällt nur weg, wenn ein Sabotagefall zeigt, dass die gemeinsame Stelle denselben Fehler fängt. Alle Tests bleiben inhaltlich gleich und grün.
