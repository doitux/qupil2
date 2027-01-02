# Aufräumschritt vor Phase 5: Bestandsaufnahme und Plan

Stand: 02.01.2027, gezählt auf `fix/device-from-a-backup` (PR #34). **Vorschlag, noch nicht vom Nutzer entschieden.** Rahmen und Reihenfolge der Phasen: Roadmap, „Aufräumschritt vor Phase 5“; Regel: Leitlinien §4.8.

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
| 5 | Lesen und Schreiben nur noch gemeinsam möglich; Kommentare auf den Grund kürzen; Regel gegen zu große Dateien | gleich | ½–1 Tag | gering |
| 6 | Gegenproben durchsehen, Vorschlag an den Nutzer | – | ½ Tag | keins: nichts fällt ohne Nachweis weg |

**Summe:** 5–7½ Arbeitstage.

**Reihenfolge:** 1 und 2 zuerst, weil sie Fehler beseitigen. 3 und 4 danach, weil sie nur verschieben und sonst alles andere gleichzeitig umgeschrieben werden müsste. Was nur verschiebt (3 bis 5), kann in einer gemeinsamen Prüfrunde laufen.

**Kürzer geht es so:** Nur 1, 2 und 6 vor Phase 5 (2½–4½ Tage), das Aufteilen der Dateien nach Phase 6. Dann wird Phase 5 in den großen Dateien gebaut.

## 4. Was in diesem Schritt nicht passiert

- keine neue Funktion, keine Änderung an gespeicherten Daten
- `Practice.cpp`, `Database.cpp` und `AppController.cpp` bleiben ganz, solange dort nicht ohnehin gebaut wird
- keine Gegenprobe entfällt nur wegen der Zeit

## 5. Fragen an den Nutzer vor Beginn

1. Gruppen: Variante B jetzt (Empfehlung), oder A nach Phase 6 und bis dahin nichts?
2. Alles vor Phase 5 (Empfehlung), oder die kürzere Fassung?
