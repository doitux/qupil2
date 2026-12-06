> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Arbeitsprinzipien: Was antippbar aussieht, reagiert (25.11.2026)

Gilt für alle Qupil-Chats, für neue Funktionen, Korrekturen und Umbauten. Ergänzt `qupil2-oberflaeche-grundsaetze.md` (dort Grundsatz 11: Kombinationen vorher durchdenken).

## Anlass
Im Probierstand („Neue Idee ausprobieren“) stand im Fenster „Vorbereiten“/„Stunde“ am Ende jeder Aufgabe ein Pfeil zum Aufklappen. Er war nur ein Bild: Die Tippfläche lag auf dem Titel daneben. Der Nutzer tippte auf den Pfeil, nichts geschah (25.11.2026, Build 61). Seine Frage: Wie kann so etwas durchgehen, und wie wird es künftig verhindert?

## Warum es durchging
- Dieselbe Zeile (Aufgabe mit Pfeil) gab es schon auf der Schülerseite, dort mit der ganzen Zeile als Tippfläche. Im Fenster wurde sie neu zusammengesetzt statt wiederverwendet, mit der Tippfläche nur auf dem Titel.
- Die UI-Tests tippen Elemente über ihren Namen an (hier: den Titel). Den Pfeil selbst hat kein Test angetippt.
- Bilder aus den Testläufen wurden nur darauf angesehen, ob sie richtig aussehen.

## Entscheidung des Nutzers (25.11.2026)
**Keine zusätzlichen Tests dafür.** Mehr Tests machen jeden Lauf länger. Gewünscht sind Prinzipien, denen Claude beim Arbeiten folgt. Eine automatische Prüfung aller Symbole war vorgeschlagen und ist abgelehnt.

## Prinzipien beim Bauen
1. **Vor dem Bauen jedes Bedienelement benennen:** Für jedes Symbol und jede Zeile steht fest, was ein Tipp darauf tut. Was nichts tut, sieht nicht wie ein Knopf aus oder kommt nicht hinein.
2. **Ein Symbol, das eine Handlung verspricht, liegt in einer Tippfläche:** Pfeil zum Auf- und Zuklappen, Stift, Papierkorb, Plus, Kreuz, Haken, drei Punkte. Entweder ist es selbst ein Knopf, oder die Tippfläche der Zeile schließt es ein.
3. **Bei einer aufklappbaren Zeile ist die ganze Zeile die Tippfläche**, samt Pfeil, nicht nur der Text.
4. **Gleiches wird gleich gebaut:** Gibt es eine Zeile oder ein Bauteil schon an anderer Stelle, wird es wiederverwendet oder genauso aufgebaut, nicht neu zusammengesetzt.
5. **Reine Hinweis-Symbole** (Schloss, Glocke, Heft, Torte) dürfen ohne Funktion sein. Sie sehen dann nicht wie ein Knopf aus (kein Kreis, kein Rahmen).

## Prinzipien beim Prüfen (ohne zusätzliche Testfälle)
1. **Durchgang am Bild:** Bei jedem neuen oder geänderten Fenster wird jedes sichtbare Bedienelement einzeln durchgegangen: Was passiert beim Tipp genau hier? Nicht nur ansehen, ob das Bild stimmt.
2. **Im ohnehin vorhandenen Test das Symbol selbst antippen**, wo es eines gibt, statt den Namen daneben. Das kostet keine Laufzeit.
3. **Nachbarstellen mit ansehen:** Bei Korrekturen und Umbauten alle Stellen prüfen, die dieselbe Bedienung oder dieselbe Information zeigen.
4. **Offen sagen, was nicht geprüft ist** (nur Simulator, nur eine Plattform, Lauf ohne Ergebnis).

## Stand
- Der Pfeil ist korrigiert (Zweig `fix/idea-fold-arrow`, 25.11.2026). Der dafür angelegte kleine Testfall `idea-fold-arrow` soll bei nächster Gelegenheit in den vorhandenen Fall `idea-demo` aufgehen (dort den Pfeil statt des Titels antippen), damit kein Fall dazukommt.
- Durchsicht des Lehrer-Programms am 25.11.: Vier Pfeile lagen nicht direkt in einem Knopf. Drei reagieren, weil die Zeile die Tippfläche ist (Aufgaben auf der Schülerseite des Probierstands, Verlaufseinträge, das „+3“-Schild an Notiz-Blöcken); der vierte war der Fehler.

## Nebenbefund für die Arbeit am Rechner
`(Build | tail -1) && Testlauf` verdeckt einen fehlgeschlagenen Build: Der Test läuft dann mit dem alten Programm und scheint grün. Vor jedem lokalen Ergebnis auf „build exit 0“ achten.
