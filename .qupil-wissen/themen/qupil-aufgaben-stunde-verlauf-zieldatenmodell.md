# Qupil 2 – Ziel-Datenmodell „Aufgaben, Stunde, Verlauf“

**Stand:** 4. Dezember 2026  
**Status:** Fachlicher Entwurf in Alltagssprache – Grundlage für die technische Prüfung, **keine** bereits freigegebene Datenbankarchitektur  
**Bezug:** `qupil-aufgaben-stunde-verlauf-grundkonzept.md` (das zuvor abgestimmte pädagogische Grundkonzept)  
**Zweck:** Festhalten, welche Informationen Qupil dauerhaft benötigt und wie sie zusammengehören, bevor OpenCode Entwicklungsschritte vorschlägt.

## 0. Was in diesem Dokument feststeht – und was nicht

Das pädagogische Grundkonzept ist abgestimmt. Dieses Dokument übersetzt es in ein **fachliches Ziel-Datenmodell**: Es beschreibt, welche Informationen Qupil unterscheiden und behalten können muss. Die genannten Begriffe sind **keine Vorgabe für einzelne Datenbanktabellen, Klassen oder Schnittstellen**. Insbesondere wird noch nicht entschieden, ob frühere Aufgabenstände als vollständige Momentaufnahmen, als nachvollziehbare Änderungen oder kombiniert gespeichert werden.

Kennzeichnungen:

- **Festgelegt:** Fachliche Anforderung aus der gemeinsamen Abstimmung.
- **Abgeleitet:** Daraus folgende Information, die das System braucht; die konkrete technische Ausgestaltung ist offen.
- **Zu prüfen:** Technische oder fachliche Detailfrage, die OpenCode mit dem realen Bestand untersuchen soll, ohne die bereits getroffenen Entscheidungen zu überschreiben.

**Leitgedanke:** Eine länger bestehende Aufgabe bleibt dieselbe. Vorbereitung, einzelne Unterrichtsstunden und die jeweiligen Aufgabenvergaben beziehen sich auf sie. Zugleich muss Qupil auch in Zukunft zuverlässig sagen können, *was dem Schüler damals tatsächlich aufgegeben war*.

## 1. Die Bestandteile des Zielmodells

### 1.1 Aufgabe – das dauerhafte Vorhaben

Eine Aufgabe ist beispielsweise „Mozart: Violinkonzert, 1. Satz“, „Vibrato aufbauen“, „Intonation verbessern“ oder „Noten besorgen“. Sie kann über viele Unterrichtsstunden bestehen und wird beim Weiterführen **nicht neu angelegt oder kopiert**.

Qupil muss zur Aufgabe wissen:

- **Dauerhafte Kennung:** Sie bleibt dieselbe bei Umbenennung, Verschiebung, Pause und Wiederaufnahme.
- **Zuordnung zum Schüler beziehungsweise seinem Unterrichtskontext:** Aufgaben verschiedener Schüler werden nicht wegen desselben Titels miteinander vermischt; Gruppenunterricht bleibt zu berücksichtigen.
- **Titel und Art:** Wie die Aufgabe heißt und ob es sich etwa um eine Übeaufgabe oder eine einmalig abzuhakende Erledigungsaufgabe handelt. Diese Unterscheidung existiert bereits in der regulären Schüler-App.
- **Arbeitszustand:** **geplant**, **aktiv**, **pausiert** oder **geschafft/abgeschlossen**. Eine Pause kann eine unverbindliche Zeitangabe wie „bis Januar“ besitzen; kein Datum ist zwingend.
- **Unterpunkte:** Die zugehörigen konkreten Arbeitsanweisungen, jeweils mit eigener Kennung.
- **Optionale Werkverknüpfung:** Eine Aufgabe kann zur Erarbeitung eines vorhandenen Werks gehören, ohne dass jede Aufgabe zwingend ein Werk sein muss.
- **Aktuelle Reihenfolge:** Wo die Aufgabe für diesen Schüler in seiner aktuellen Übeliste steht; die Reihenfolge kann sich zwischen Vergaben ändern.
- **Bezug zur Unterrichtsgeschichte:** Wann sie begonnen, weitergeführt, pausiert, wieder aufgenommen und abgeschlossen wurde.

**Festgelegt:** Eine erledigte Teilaufgabe beendet nicht automatisch die ganze Hauptaufgabe. Eine geplante Aufgabe ist noch keine Schüleraufgabe.

### 1.2 Unterpunkt – ein eigener Bestandteil einer Aufgabe

Beispiele innerhalb der Mozart-Aufgabe: „Fingersätze machen“, „Intonation verbessern“, „Takt 1–10 üben“.

Qupil muss pro Unterpunkt wissen:

- **Eigene dauerhafte Kennung**, unabhängig von Text und Position in der Liste.
- **Zugehörige Hauptaufgabe**.
- **Text und Reihenfolge** innerhalb der Hauptaufgabe.
- **Erledigt-Zustand**: Der Lehrer kann einen Unterpunkt abschließen; andere Unterpunkte bleiben offen.
- **Sichtbarkeit/Freigabe:** Ein Unterpunkt kann öffentlich für den Schüler oder nur für den Lehrer bestimmt sein. Eine vorbereitete Ergänzung ist noch nicht zwangsläufig freigegeben.
- **Entwicklung über die Zeit:** Bei welchem Unterricht oder welcher Freigabe er hinzukam und wann er abgeschlossen wurde, soweit dies dokumentiert werden soll.

**Festgelegt:** Die Schüleransicht des Probierstands zeigt öffentliche Unterpunkte und die vom Lehrer gesetzten Häkchen. Der Schüler vergibt **nicht** eigenständig den abschließenden Lehrerhaken an jedem Unterpunkt. Für die gesamte Übeaufgabe gibt er weiterhin die vorhandenen Rückmeldungen „Geübt“ und „Klappt“ ab.

**Zu prüfen:** Wie reine Schreibkorrekturen von einer *inhaltlich neuen Anweisung* unterschieden und gegebenenfalls historische Fassungen berichtigt werden. Es darf nicht stillschweigend die historische Aufgabenstellung überschrieben werden.

### 1.3 Werk – musikalischer Eintrag, optional mit Hauptaufgabe verknüpft

Das vorhandene Werkeverzeichnis bleibt eigenständig nutzbar. Es enthält beispielsweise Komponist, Werktitel, Stilrichtung, Spieldauer und Informationen zur Erarbeitung und zu Aufführungen. Die **Hauptaufgabe** beschreibt dagegen, *was der Schüler an diesem Werk konkret erarbeitet*.

Festgelegt ist:

- Ein Werk kann **optional** mit einer bestehenden oder neuen Hauptaufgabe verbunden werden, und zwar **von beiden Modulen aus** sowie nachträglich.
- Ein Lehrer darf nur Werke oder nur Aufgaben verwenden, ohne das jeweils andere Modul ausfüllen zu müssen.
- Gemeinsame Angaben wie Komponist und Werktitel werden nicht an zwei unabhängigen Stellen gepflegt.
- Der Arbeitszustand soll bei verknüpften Einträgen nicht zweimal manuell aktualisiert werden müssen.
- **Vorspielreife ist eine zusätzliche Eigenschaft**, kein exklusiver Gegensatz zu „aktiv“. Ein Werk kann vorspielreif sein und weiterhin geübt werden.
- Die Verknüpfung macht private Lehrerinhalte nicht automatisch öffentlich.

**Zu prüfen:** Wo die jeweils maßgeblichen gemeinsamen Angaben liegen, wie bestehende Werkzustände übernommen werden und ob ein Werk im Laufe seiner Geschichte mehr als eine Erarbeitungsphase/Hauptaufgabe besitzen darf. Keine automatische Werk-Erkennung aus beliebigem Aufgabentext voraussetzen.

### 1.4 Eine konkrete Unterrichtsstunde – nicht nur ein Kalendereintrag

Eine einzelne tatsächlich geplante beziehungsweise abgehaltene Stunde muss als **dieselbe Stunde wiedererkennbar** bleiben, auch wenn man ihr Datum nachträglich berichtigt. Sie ist nicht mit der dauerhaft wiederkehrenden Unterrichtszeit (zum Beispiel „dienstags 15:30 Uhr“) gleichzusetzen.

Sie umfasst fachlich:

- Eigene Zuordnung/Kennung unabhängig vom veränderbaren Datum.
- Schüler beziehungsweise Unterrichtsgruppe und Datum, gegebenenfalls weitere Terminangaben.
- Private Stundennotiz und weitere erledigte Unterrichtspunkte.
- Bezüge zu Aufgaben und den **für diese Stunde festgehaltenen Veränderungen** (neu, weiter, Unterpunkt ergänzt/erledigt, pausiert, wieder aufgenommen, abgeschlossen).
- Falls nach dieser Stunde tatsächlich Aufgaben vergeben werden: Bezug zu dieser **Aufgabenvergabe**.

**Festgelegt:** Das Wort **„Weiter“** im Verlauf heißt, dass die Aufgabe weiterläuft – nicht, dass sie in der betreffenden Stunde ausdrücklich besprochen wurde.

**Abgeleitet:** Eine Datumskorrektur allein darf im Zielmodell weder eine neue Stunde noch eine neue Schüler-Rückmeldungsrunde erzeugen.

### 1.5 Vorbereitung – ein noch nicht veröffentlichter Arbeitsstand

Die Vorbereitung einer konkreten Stunde kann enthalten:

- Referenzen auf **bereits vorhandene** aktive, geplante oder pausierte Aufgaben.
- Vorgesehene Unterpunkte, Ergänzungen, Zustandswechsel und eine möglicherweise geänderte Reihenfolge.
- Private Unterrichtspunkte, **freie private Notizen** und Aufgabenunabhängiges.
- Die Kennzeichnung, welche Aufgaben in dieser Stunde behandelt werden sollen – ohne damit zu behaupten, dass sie bereits behandelt oder dem Schüler aufgegeben wurden.

**Festgelegt:** Das Speichern einer Vorbereitung ist **keine Vergabe**. Weder geplante Aufgaben noch neue Unterpunkte, geplante Reihenfolge oder private Notizen dürfen dadurch vorzeitig im Schülerheft auftauchen. Bei ausgefallenem Unterricht bleibt der nicht verwirklichte Plan ein Plan.

**Abgeleitet:** Qupil muss die *vorbereitete Fassung* vom *aktuell tatsächlich freigegebenen Schülerstand* unterscheiden können. Dies soll nicht zu einem zweiten, mühsam manuell gepflegten Aufgabensystem führen.

### 1.6 Aufgabenvergabe / Übephase – was für den Schüler tatsächlich gilt

**Dies ist der wichtigste zusätzliche fachliche Zusammenhang gegenüber der bisherigen datumsbezogenen Ablage.** Eine Vergabe bezeichnet die tatsächlich freigegebene Zusammenstellung der Aufgaben für eine Übephase nach dem Unterricht beziehungsweise nach einer bewussten Vergabeentscheidung.

Sie muss unabhängig vom Kalenderdatum identifizierbar sein und nachvollziehbar machen:

- **Welcher Schüler** welchen Stand erhalten soll.
- **Welche Hauptaufgaben** enthalten sind, auch solche, die aus früheren Stunden automatisch weiterlaufen.
- **Welche öffentlichen Unterpunkte** und konkreten Anweisungen zu diesem Zeitpunkt galten; private Teile sind ausgeschlossen.
- **In welcher Reihenfolge** die Hauptaufgaben und ihre Unterpunkte für diese Übephase standen.
- **Welche Zustände** zu diesem Zeitpunkt galten (beispielsweise aktiv und öffentlich; geplant nicht vergeben).
- **Welche Rückmeldungsrunde** je Übeaufgabe zu dieser tatsächlichen Vergabe gehört.
- **Wann tatsächlich freigegeben** wurde und welcher Unterricht gegebenenfalls damit zusammenhängt – ohne aus einer Datumsänderung eine neue Vergabe abzuleiten.

**Festgelegt:** Der Lehrer schreibt hierfür keine zweite Aufgabenliste. Die damals gültigen Angaben müssen beim Arbeiten mit der normalen Aufgabenansicht automatisch erhalten bleiben. Die vorhandene kompakte Verlaufsoberfläche braucht deshalb nicht um eine dauernd sichtbare doppelte Liste erweitert zu werden.

**Zu prüfen:** Ob eine Vergabe als eigener gemeinsamer Stand des Schülers, als einzelne Aufgaben-Zuordnungen oder in einer anderen geeigneten Struktur umgesetzt wird. Ebenso offen ist die genaue Aufbewahrung früherer Fassungen (Momentaufnahme, nachvollziehbare Änderungen oder beides).

**Wichtig:** Ein Aufgabenstand kann **innerhalb derselben Übephase** korrigiert oder umsortiert werden. Das darf keine neue Rückmeldungsrunde auslösen. Dennoch muss Qupil bei Bedarf zwischen dem ursprünglichen Stand und der später tatsächlich freigegebenen Änderung unterscheiden können.

### 1.7 Schülerrückmeldung – je Hauptaufgabe und aktueller Vergabe

Die bereits vorhandene Schüler-App und der Probierstand legen den fachlichen Ausgangspunkt fest:

- Bei **Übeaufgaben**: einmal „**Geübt**“ (viel / etwas / kaum) und „**Klappt**“ (gut / geht so / noch nicht) **für die gesamte Hauptaufgabe**, nicht für einzelne Unterpunkte.
- Bei einer **einmaligen Erledigungsaufgabe**: ein vom Schüler bedienbarer Haken anstelle der beiden Rückmeldungen.
- Vom Lehrer gesetzte **Erledigt-Haken der Unterpunkte** sind etwas anderes als Schüler-Feedback.

Für die Zuordnung braucht Qupil die jeweilige Hauptaufgabe, die **gültige Vergabe beziehungsweise Rückmeldungsrunde**, die gegebenen Werte und die zeitliche Herkunft der Änderung.

**Festgelegt:** Bei tatsächlich neuer Aufgabenvergabe beginnt für die dafür erneut geltenden Übeaufgaben eine neue Rückmeldungsrunde. Normale Synchronisation, Speichern derselben Stunde, bloßes Umordnen und reine Textkorrekturen dürfen die Werte nicht löschen. Der eigenständige Erledigt-Haken einer einmaligen Aufgabe bleibt bei der Weiterführung erhalten, wie für BUG-003 besprochen.

**Bestandsstand sorgfältig unterscheiden:** Zu BUG-003 wurde am 4. Dezember 2026 eine lokal implementierte und getestete Lösung berichtet, bei der `assigned` bisher auf das Unterrichtsdatum bezogen ist, alte Antworten abgewehrt und vorherige Rückmeldungen intern aufbewahrt werden. Diese Änderungen waren laut Bericht **noch nicht committet**. Das hier beschriebene Ziel soll *unabhängig von einem später korrigierbaren Datum* funktionieren. Es ist **kein Auftrag**, den lokalen Fix schon jetzt neu umzubauen.

### 1.8 Verlauf – die verständliche Auswertung derselben Informationen

Der Verlauf zeigt weiterhin die **Entwicklung je Unterrichtsstunde**: Neu, Weiter, Pausiert, Wieder aufgenommen, Geschafft, neu hinzugekommene und erledigte Unterpunkte, private Stundennotizen und weitere erledigte Unterrichtspunkte.

- Keine zweite manuelle Eingabe derselben Arbeitsanweisungen.
- Unverändert gültige Unterpunkte müssen im kompakten Verlauf nicht jede Woche wiederholt werden.
- Dennoch soll ein früherer tatsächlicher **Aufgabenstand nachvollziehbar** bleiben.
- Änderungen zwischen Unterrichtsstunden dürfen für die lesbare Darstellung beim folgenden Stundeneintrag erscheinen, ohne dass ihr tatsächlicher Änderungs- oder Freigabezeitpunkt verloren geht.
- Ein nachträgliches Löschen oder Bearbeiten darf historisch tatsächlich vergebene Informationen nicht versehentlich verfälschen.

Die geplante zusätzliche Ansicht „Aufgabenstand ansehen“ ist **keine beschlossene neue Oberfläche**. Sie war nur ein Anschauungsbeispiel. Das Ziel ist die verlässliche Information im Hintergrund.

## 2. Wie diese Bestandteile zusammenhängen

```text
Schüler / Unterrichtskontext
  ├─ Werk (optional, eigenständig nutzbar)
  │    └── kann mit einer Hauptaufgabe verknüpft sein
  ├─ Dauerhafte Hauptaufgaben
  │    └── eigene Unterpunkte
  └─ Konkrete Unterrichtsstunden
       ├── Vorbereitung (nur Lehrer, noch nicht vergeben)
       ├── private Notizen und Unterrichtsveränderungen
       └── tatsächliche Vergabe / Übephase, falls freigegeben
            ├── verweist auf bestehende Aufgaben und öffentliche Unterpunkte
            ├── hält den damals gültigen Stand und seine Reihenfolge fest
            └── Rückmeldungen zur Hauptaufgabe in dieser Vergaberunde
```

Das Diagramm zeigt **fachliche Beziehungen**, keine fertige technische Tabellenstruktur. Die langfristige Planung einer Aufgabe kann auch ohne konkrete Unterrichtsstunde existieren.

## 3. Jonas-Beispiel: dieselbe Aufgabe, drei verschiedene Vergaben

Hauptaufgabe: **„Mozart: Violinkonzert D-Dur KV 211, 1. Satz“**. Ihre dauerhafte Identität bleibt in allen drei Wochen erhalten.

| Unterricht | Tätigkeit des Lehrers | Für die nächste Übephase noch offene Unterpunkte | Im Verlauf sichtbar |
|---|---|---|---|
| **03.11.2026** | Mozart neu anlegen, Fingersätze machen, Intonation verbessern, Takt 1–10 üben | Fingersätze; Intonation; Takt 1–10 | **Neu** mit den drei Unterpunkten |
| **10.11.2026** | „Fingersätze machen“ erledigen; andere Punkte weiterführen | Intonation; Takt 1–10 | **Weiter**, Fingersätze **✓** |
| **17.11.2026** | „Takt 1–10“ erledigen; „Takt 11–20“ und „Bogentechnik beachten“ hinzufügen | Intonation; Takt 11–20; Bogentechnik | **Weiter**, Takt 1–10 **✓**, neue Punkte **+** |

**Wichtig:** „Intonation verbessern“ wird nicht jede Woche neu angelegt, nicht doppelt gespeichert und muss nicht im Verlauf zusätzlich unter „Aufgegeben für die nächste Stunde“ stehen.

Wenn der Lehrer nach Monaten den Unterricht vom 10. November anschaut, muss der damalige Vergabestand weiterhin rekonstruierbar sein: Takt 1–10 war noch offen; Takt 11–20 und Bogentechnik waren noch gar nicht vergeben. Der heutige Erledigt-Stand darf nicht unbemerkt auf damals zurückwirken.

Jonas gibt seine Rückmeldung weiterhin **einmal zur Hauptaufgabe Mozart** für die gerade gültige Übephase ab. Die individuellen Unterpunkte besitzen keine neuen eigenen „Geübt/Klappt“-Abfragen.

## 4. Typische Vorgänge und ihre Wirkung

| Vorgang | Dauerhafte Aufgabe | Vorbereitung / Vergabe | Rückmeldung |
|---|---|---|---|
| Lehrer notiert langfristig „Vibrato beginnen“ | Neue **geplante** Aufgabe | Nicht vergeben, Schüler sieht nichts | Keine Schüler-Rückmeldung |
| Lehrer wählt Mozart für die nächste Vorbereitung | **Dieselbe** Aufgabe | Vorbereitet; bisheriger Schülerstand bleibt unverändert | Bleibt erhalten |
| Vorbereitete Stunde fällt aus | Aufgabe bleibt bestehen | Keine automatische Veröffentlichung | Bleibt erhalten |
| Lehrer beginnt erstmals eine geplante Aufgabe und gibt sie auf | Dieselbe Aufgabe wird **aktiv** | Wird Bestandteil einer tatsächlichen Vergabe | Neue Rückmeldungsrunde für diese Aufgabe |
| Aktive Tonleiter wird in einer Stunde nicht besprochen | **Dieselbe** aktive Aufgabe | Läuft automatisch weiter | Neue Runde erst bei der entsprechend neuen Aufgabenvergabe, nicht wegen bloßem Sync |
| Lehrer verändert eine Reihenfolge innerhalb der aktuellen Vergabe | Dieselben Aufgaben und Unterpunkte | Neue freigegebene Reihenfolge, historische Reihenfolgen bleiben nachvollziehbar | **Kein Reset** |
| Lehrer ergänzt am Freitag einen freigegebenen Hinweis | Derselbe Unterpunkt oder neue Unterpunkt-Kennung je nach Änderung | Tatsächlicher Freigabezeitpunkt bleibt nachvollziehbar | **Kein automatischer Reset** nur wegen der Ergänzung |
| Lehrer korrigiert das Datum einer Stunde | Dieselbe Stunde | Dieselbe Vergabe | **Kein Reset** allein wegen des Datums |
| Schüler meldet „Geübt: viel“, „Klappt: geht so“ | Dieselbe Hauptaufgabe | Antwort gehört zur konkreten Rückmeldungsrunde | Andere Geräte dürfen sie nicht unberechtigt überschreiben |
| Lehrer schließt einen Unterpunkt ab | Hauptaufgabe kann weiter aktiv sein | Erledigung erscheint im Verlauf und in freigegebenen Punkten | Kein eigenständiger Schüler-Feedbackbogen pro Unterpunkt |
| Lehrer pausiert ein Werk mit verbundener Aufgabe | Werk und Aufgabe bleiben identisch | Pause muss konsistent angezeigt werden | Im Probierstand keine aktive Rückmeldungsabfrage in der Pause |

## 5. Schüler-App: Datenregeln, keine zusätzliche Neugestaltung

Die existierende Schüler-App bleibt Ausgangsbasis, ergänzt um das aus dem Probierstand bekannte Verhalten.

- Sie erhält nur **freigegebene** Aufgaben und öffentliche Unterpunkte – **keine geplanten Aufgaben, privaten Unterpunkte oder Lehrernotizen**, auch nicht als versteckte Daten im Heft.
- Aktive Aufgaben bleiben erhalten, bis sie ausdrücklich pausiert oder abgeschlossen werden.
- Aufgaben und Unterpunkte erscheinen in der vom Lehrer für die **aktuelle Vergabe freigegebenen Reihenfolge**; das Wichtigste steht oben.
- Für Übeaufgaben erscheinen „Geübt“ und „Klappt“ **einmal pro Hauptaufgabe**.
- Für einmalige Erledigungsaufgaben bleibt der Schüler-Haken getrennt.
- Der Probierstand zeigt erledigte öffentliche Unterpunkte mit Häkchen; pausierte und abgeschlossene Aufgaben in eigenen Bereichen. Die Übernahme in die reale Schüler-App und eventuelle Details werden technisch/gestalterisch geprüft, nicht ohne erneute Abstimmung umgedeutet.
- Eine optional mit einem Werk verbundene Hauptaufgabe soll nicht wie ein zweites, unabhängiges Stück wirken. Wie Werkebereich und Aufgabe visuell zusammengeführt werden, ist noch keine abgeschlossene Bildschirmentscheidung.

## 6. Bestandsaufnahme: was Qupil schon besitzt (Prüfstand 04.12.2026)

Die folgende Abgrenzung bezieht sich auf den am 4. Dezember geprüften GitHub-Stand `main` (`6cdb034`). Das vollständige **lokale** Projekt, insbesondere die noch uncommitteten BUG-003-Änderungen, muss OpenCode selbst prüfen.

| Vorhandene Grundlage | Bedeutung für den Umbau |
|---|---|
| Aufgaben bereits mit eigener Kennung, Typ `practice`/`todo`, Titel, Hinweisen, Reihenfolge und Feedback | Bestehende Datensätze möglicherweise weiterverwenden statt neue Kopien anzulegen |
| `date` der Aufgabe ist bislang zugleich Zuordnung zur Unterrichtsstunde; offene Aufgaben wandern bei neuer Stunde | Für eigenständige Vergaben und unveränderte Historie noch nicht ausreichend |
| Hinweise bislang als Textzeilen ohne eigene dauerhafte Kennung | Eigenständige Unterpunkte mit Identität/Erledigung müssen ergänzt werden |
| Vorbereitungen bislang als Textblöcke; beim Überführen entstehen neue Aufgaben | Die neue Vorbereitung muss vorhandene Aufgaben direkt referenzieren können |
| Werke mit eigenem Datensatz, fünf Zuständen und Aufführungsbezug | Freiwillige Verknüpfung und gemeinsame Angaben sind auf vorhandenes Modul abzustimmen |
| Probierstand besitzt Aufgaben, Punkte, Pause, Verlauf, Vorbereitung und eine simulierte Schüleransicht | Fachliches Verhalten als Vorlage, aber noch keine persistente Daten- und Sync-Lösung |
| Reguläre Schüler-App hat Aufgabenrückmeldung je Aufgabenkennung und To-do-Haken | Vorhandenes Bedienprinzip nicht unnötig neu entwerfen |
| Lokal berichteter BUG-003-Fix mit datumsbezogenem `assigned` und History | Auf seine tatsächliche Implementierung Rücksicht nehmen, noch nicht als gemergten Stand behandeln |

Code-Einstiegspunkte für OpenCode: `src/core/Schema.cpp`, `src/app/DataServiceTasks.cpp`, `src/app/DataService.cpp`, `qml/idea/IdeaModel.qml`, `qml/idea/IdeaLessonSheet.qml`, `qml/idea/IdeaPupilSheet.qml`, `student/src/StudentApp.cpp`, `student/qml/components/TaskCard.qml` und vorhandene Tests. Diese Liste ist ein Einstieg, keine Aufforderung, sofort das gesamte Repository ungefiltert einzulesen.

## 7. Offene technische Fragen – noch nicht als Entscheidung ausgeben

1. **Aufbau der dauerhaften Historie:** Vollständige Vergabe-Momentaufnahmen, Änderungsverlauf oder Kombination? Wie können reine Tippfehler korrekt berichtigt werden, ohne echte frühere Anweisungen zu verfälschen?
2. **Identität einer Vergabe:** Welche Struktur trennt eine einzelne Unterrichtsstunde, eine Vergaberunde und einzelne Aufgaben-/Rückmeldungsrunden? Was geschieht bei zwei Stunden in einer Kalenderwoche, mehrfacher Vergabe am selben Tag oder einer Datumskorrektur?
3. **Freigabe aus der Vorbereitung:** Wie werden geplante und bereits aktive Aufgaben samt neuen öffentlichen/privaten Punkten bearbeitet, ohne dass die Vorbereitung ungewollt veröffentlicht wird?
4. **Rückmeldung und Mehrgeräte-Sync:** Wie werden verzögerte Antworten, mehrere Schüler- und Lehrergeräte, alte App-Versionen sowie zurückgespielte alte Antworten sicher behandelt? Was ist beim bestehenden lokalen BUG-003-Fix bereits erledigt?
5. **Werkeintegration:** Wie werden heutige Werkzustände und das getrennte Merkmal „vorspielreif“ migriert? Wie werden Gruppenunterricht, wiederholte Erarbeitungsphasen und eine nachträgliche Verknüpfung abgebildet?
6. **Übernahme früherer Daten:** Welche Vergangenheitsinformationen existieren verlässlich, welche lassen sich nicht rekonstruieren, und wie wird die Grenze transparent gemacht?
7. **Korrektur, Löschen, Zusammenlegen:** Was passiert mit Verweisen und historisch dokumentierten Vergaben, wenn ein Lehrer eine Aufgabe entfernt oder einen Eintrag berichtigt?
8. **Rückwärtskompatibilität:** Wie verhindern wir, dass ältere Schüler- oder Lehrer-Apps unbekannte neue Inhalte überschreiben oder freigeben? Ein zusätzliches Feld allein garantiert keine sichere Kompatibilität.
9. **Technische Etappen:** Welche Änderungen sind einzeln benutzbare, dauerhaft passende Bestandteile des Zielmodells, und welche erfordern gemeinsame Umstellung von Daten und Synchronisationsformat?

Diese Punkte soll OpenCode **untersuchen und mit begründeten Optionen beantworten**. Sie sind keine Aufforderung, sofort neue technische Entscheidungen zu treffen oder Code zu ändern.

## 8. Akzeptanzfälle für die spätere Prüfung

- **Jonas über drei Wochen:** Vergaben vom 03., 10. und 17. November sind unterscheidbar; die Hauptaufgabe bleibt dieselbe; frühere Texte, Unterpunkte, Reihenfolgen und damalige Erledigt-Stände lassen sich korrekt nachvollziehen.
- **Nur Vorbereitung:** Ein vorbereiteter Mozart-Unterpunkt, eine freie private Notiz oder eine geplante neue Reihenfolge gelangen nicht vorzeitig ins Schülerheft.
- **Privat bleibt privat:** Weder private Notizen noch private Unterpunkte erscheinen in der übertragenen Datei – auch nicht durch Werkverknüpfungen.
- **Weiterführung:** Nicht besprochene aktive Aufgaben bleiben im Hausaufgabenheft und müssen nicht wöchentlich neu erstellt werden.
- **Priorisierung:** Eine umsortierte öffentliche Liste wird in dieser Reihenfolge sichtbar; Rückmeldungen und Häkchen bleiben erhalten.
- **Rückmeldungsrunde:** Nach tatsächlicher neuer Vergabe sind „Geübt“ und „Klappt“ für die neue Runde wieder offen. Speichern/Sync/Textkorrektur/Umordnen lösen keinen falschen Reset aus.
- **Datumskorrektur:** Ein berichtigtes Unterrichtsdatum lässt dieselbe Stunde und dieselbe Vergabe bestehen.
- **Werkverknüpfung:** Die Verbindung einer Mozart-Aufgabe mit einem bestehenden Werk erzeugt keine Dublette; dieselben Werkangaben müssen nicht doppelt gepflegt werden; Vorspielreife ist mit fortgesetzter Arbeit vereinbar.
- **Unterpunkte:** Ein Lehrerhaken schließt nur den jeweiligen Unterpunkt ab; er erzeugt keine neue Schüler-Feedbackfrage und beendet nicht automatisch die Hauptaufgabe.
- **Historische Grenze:** Für Daten aus der Zeit vor dem Umbau werden keine früheren Arbeitsanweisungen erfunden, die damals nicht gespeichert wurden.
- **Mehrere Geräte/alte Versionen:** Neue Zuordnungen gehen bei verzögertem Austausch nicht verloren; eine alte Antwort kann die neue Runde nicht zurücksetzen. Tatsächliche Kompatibilitätsgrenzen werden dokumentiert und getestet.

## 9. Welche Arbeit jetzt als Nächstes folgt

1. **Dieses Dokument als fachliches Zieldatenmodell verwenden**, gemeinsam mit `qupil-aufgaben-stunde-verlauf-grundkonzept.md`. Bei Widersprüchen zunächst zurückmelden, nicht stillschweigend eine neue Anforderung erfinden.
2. **OpenCode im Plan-Modus:** Aktuellen lokalen Arbeitsbaum einschließlich BUG-003 lesen, Bestandsdaten und Synchronisation mit den hier genannten Beziehungen abgleichen, Risiken und Alternativen konkret benennen.
3. **Entscheidungsvorlage:** Direkter vollständiger Umbau versus mehrere einzeln nützliche, wirklich zielkonforme Schritte. Für jeden Schritt Nutzen, dauerhafte Daten, Altgeräte-Risiko, Tests und verbleibende Übergangsmaßnahmen erklären.
4. **Erst nach ausdrücklicher Freigabe:** Ersten Entwicklungsschritt implementieren und regressionssicher prüfen. Keine Migration und kein Push im Rahmen einer reinen Planung.

**Vorgesehene Ablage im Projekt:** `.qupil-wissen/themen/qupil-aufgaben-stunde-verlauf-zieldatenmodell.md`  
**Wichtig:** Das Ablegen auf dem Laptop und der Verweis im Inhaltsverzeichnis erfolgen nicht automatisch durch diesen Chat. Die lokale Datei muss vor dem OpenCode-Planauftrag ins Projekt übernommen werden.
