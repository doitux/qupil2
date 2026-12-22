# Qupil – Stundenplanung („Planung“)

**Stand:** 21.11.2026, Bedienung am 16.12.2026 an das Menü „⋯“ angepasst  
**Status:** Beschreibt gebautes Verhalten und Entscheidungen des Nutzers. Bei Abweichungen gilt der Code. Im Zielmodell „Aufgaben, Stunde, Verlauf“ geht die Planung in der Vorbereitung auf (Gesamtkonzept); bis zur Umstellung gilt das hier Beschriebene.

Idee (02.11.2026): Beim Vorbereiten einer Stunde Notizen schon beim Schüler hinterlegen. Sie sind aber noch keine Unterrichtsnotiz (Dokumentation), sondern eine Planung. Nach der Stunde wird daraus unverändert oder bearbeitet die Notiz bzw. Hausaufgabe; nicht Drangekommenes bleibt Planung.

Ablauf der Abstimmung: Screenshots eines Entwurfs am 02.11. gezeigt, Fragen zu „Abhaken“/„Übernehmen“ und zum späteren Ergänzen geklärt, dann entschieden: „Rahmen ist gut so, erstmal zwei Knöpfe“. Gebaut in Commit 5d51d55, TestFlight Nr. 18. Blöcke: Mockups am 02.11., entschieden für Variante B, beide offenen Fragen „passt so“; gebaut in be93ce0, TestFlight Nr. 20. Einzelne Zeilen eines Blocks abhaken: Wunsch und Entwurfsbilder am 20.11., freigegeben am selben Tag (Branch feature/plan-finish-lines). Knopf „Planung“ / „Planung für alle“ in der Unterrichtsansicht: Frage am 20.11., wo man bei Ensembles plant; Vorschlag mit Bild freigegeben am 21.11. („Ja, so einbauen“), gemergt in dda1b7e.

## Entscheidungen
- Gestrichelter Rahmen (nicht farbig hinterlegt).
- Zwei Knöpfe: „Planung“ (umrandet) über „+ Notiz“.
- Eine Planung pro Stunde und Schüler; eine zweite für dieselbe Stunde wird an die vorhandene angehängt. Übrig gebliebene Punkte werden ebenso an eine Planung der nächsten Stunde angehängt.
- Ein Knopf „Notiz daraus machen“ („Abhaken“ klang zu endgültig; „Abhaken“ und „Übernehmen“ überschnitten sich).
- Eine übernommene oder geschobene Planung lässt sich jederzeit weiter ergänzen (Antippen oder „⋯ › Planung ändern“, oder erneut „Planung“).
- Blöcke (02.11.): Notizen mit Blöcken als eine Zeile pro Block (Variante B, nicht gekürzter Text); „aus Notiz planen“ (heute im Menü „⋯“ der Notiz); dort zunächst nichts angehakt.
- Einzelne Zeilen (20.11.): In „Was war dran?“ und „Nächste Stunde planen“ lassen sich die Zeilen eines aufgeklappten Blocks einzeln anhaken. Die Unterpunkte erscheinen erst nach Tipp auf das Abzeichen „≡ +N“ (so bestätigt). Was von einem Block übrig bleibt, ist wieder ein ausklappbarer Block mit derselben Überschrift, auch wenn er allein übrig bleibt.
- Unterrichtsansicht (21.11.): Neben „+ Notiz“ der Knopf „Planung“, bei Gruppen und Ensembles „Planung für alle“. Er öffnet den Planungs-Editor für alle Schüler des Unterrichts (wie „für alle“ im Editor). Eine gemeinsame Planung steht dann einmal oben als „Geplant für heute · für alle“ bzw. „Geplant für Di, 24.11. · für alle“ statt unter jedem Schüler.

## So funktioniert es
- **Anlegen:** Beim Schüler der Knopf „Planung“, in der Unterrichtsansicht „Planung“ bzw. „Planung für alle“. Gleicher Editor wie für Notizen (Format, „für alle“ bei Gruppen), Titel „Neue Planung“, Feld „Für die Stunde am“ (vorbelegt: nächste Stunde dieses Unterrichts; hat die heutige schon begonnen, die nächste Woche), Hinweis „Jede Zeile ist ein Punkt; nach einer Leerzeile beginnt ein Block …“. Gibt es für die Stunde schon eine Planung, öffnet der Knopf diese.
- **Anzeige:**
  - Beim Schüler oben im Reiter „Notizen“ als Karte „Planung für heute, 14:00“ bzw. „Planung für Di, 03.11.2026, 14:00“ mit gestricheltem Rahmen, Klemmbrett-Symbol, Punkte als Liste; bei Gruppen das Personen-Symbol.
  - Laufende Stunde (Handy, „Heute“): Kasten „Geplant für heute“ unter der Schülerkarte, höchstens 4 Punkte bzw. Blocküberschriften, dann „+ N weitere Punkte“; Tipp öffnet den Schüler.
  - Stundenplan: Klemmbrett am Unterricht (Handy-Liste) bzw. am Schüler (Tagesspalte Tablet/Desktop), immer in einer festen Spalte rechts; bei Ensembles auch im Kopf der Karte. Seit 20.11.2026 (Wunsch aus dem Kollegium, Variante „aktuelle Woche bleibt, Icon solange eine Planung für die Zukunft vorliegt“ statt Vorblättern): Das Klemmbrett steht an jedem Tag der angezeigten Woche, wenn es für den Schüler eine Planung für diesen Tag oder für heute bzw. später gibt (`plannedOn`, UI-Test `plan-icon-coming`).
  - Unterrichtsansicht: „Geplant: …“ bzw. „Geplant für …“ unter dem Schüler (heutige Planung, sonst die nächste kommende); gemeinsame Planung einmal oben „· für alle“.
- **Nach der Stunde** (sobald die geplante Stunde begonnen hat, also auch schon während der Stunde):
  - Auf der Karte „Was davon war dran? Daraus wird die Notiz zur Stunde.“ und der Knopf **„Notiz daraus machen“**. Bei einer Karte mit Aufgaben heißt er künftig **„Stunde daraus machen“** und öffnet nach „Was war dran?“ das Stundenfenster mit dem Angehakten und den „dran“-Markierungen; „+ Stunde“ bleibt immer leer (Entscheidung 20.12.2026, Variante C, OP-58).
  - Er öffnet „Was war dran?“: alle Punkte bzw. Blöcke sind angehakt, man nimmt weg, was nicht dran war. „Als Notiz speichern“ speichert sofort; „Vor dem Speichern noch bearbeiten“ öffnet den Notiz-Editor mit dem Angehakten (Hinweis „Aus der Planung …“).
  - Die Notiz bekommt das Datum der geplanten Stunde. Nicht Angehaktes bleibt als Planung für die nächste Stunde; bei einem Block mit einzeln abgehakten Zeilen gehen die angehakten Zeilen mit der Überschrift in die Notiz, die übrigen mit derselben Überschrift in die Planung.
  - Menü „⋯“: Planung ändern, Auf nächste Stunde schieben, Planung verwerfen (mit Rückfrage).
- **Hausaufgabe:** Die fertige Notiz kann später über das Übeheft (`qupil2-schueler-app.md`) bzw. „Hausaufgaben teilen“ an den Schüler gehen. Planungen selbst sind nie für Schüler sichtbar.
- **Nicht in:** Archiveintrag, Notiz-PDFs, Notizzählung – nur echte Notizen. Schüler löschen oder Unterricht beenden (mit Entfernen) löscht die Planungen mit.

## Blöcke (gebaut in be93ce0, einzelne Zeilen 20.11.2026)
Anlass (02.11.): Manche Notizen sind „episch lang“ (ganzes Übeprogramm mit Abschnitten wie Haltung, Technik, Mozart, Jazz, Bach). Ein großer Block, der in einer Stunde nicht drankam, soll mit Abhaken in die nächste Stunde übertragen werden können; Blöcke einzeilig mit einem Symbol, dass mehr Text drin ist. Später wichtig für die Schüler-App: Der Schüler soll blockweise reagieren und Feedback geben.
- **Erkennung:** Eine Leerzeile trennt Blöcke, die erste Zeile ist die Überschrift (Doppelpunkt am Ende wird in der einzeiligen Anzeige weggelassen). Ohne Leerzeilen bleibt jede Zeile ein eigener Punkt, außer die erste Zeile ist als Ganzes fett und darunter folgen Zeilen: Das ist ein einzelner Block (seit 20.11., damit ein allein übrig gebliebener Teilblock ein Block bleibt; „**Etüde** Nr. 8“ oder eine fette Zeile mitten in der Liste bleiben Punkte). Ein einzeiliger Absatz zwischen Blöcken ist ein normaler Punkt. Kein neues Datenbankfeld.
- **Anzeige (Notiz und Planung):** Ein Block = eine Zeile (fette Überschrift, Punkt) mit Abzeichen „≡ +4 ⌄“; Tipp klappt nur diesen Block auf. Lange Notizen ohne Blöcke bleiben gekürzt mit „Mehr anzeigen“ (seit 17de295).
- **„Was war dran?“:** Ein Haken pro Block; das Abzeichen klappt den Block auf, ohne den Haken zu ändern. Aufgeklappt hat jede Zeile ein eigenes Häkchen. Sind nur manche Zeilen angehakt, zeigt der Haken des Blocks einen Strich; ein Tipp auf die Überschrift hakt den ganzen Block an bzw. ab. Hinweis: „Was angehakt ist, wird zur Notiz vom … Weiter geplant für die nächste Stunde (…): „Sonatine G-Dur, 1. Satz“ (1 von 2 Zeilen).“ Die Überschrift eines geteilten Blocks wird ganz fett geschrieben, damit beide Teile Blöcke bleiben.
- **Aus einer Notiz planen:** Menü „⋯“ einer Notiz (auch Gedrückthalten, Rechtsklick) → „Nächste Stunde planen“: Blöcke der Notiz, zunächst keiner angehakt; auch hier lassen sich Zeilen eines aufgeklappten Blocks einzeln anhaken (sie kommen mit der Überschrift in die Planung). Die angehakten kommen zur Planung der nächsten Stunde dazu („Neu in der Planung für …“) bzw. werden sie. Gruppen folgen „Für alle Schüler speichern“. Die Notiz bleibt unverändert.
- **Zusammenführen:** Planungen werden blockweise zusammengeführt (NoteFormat::joined); eine einfache Liste wird dabei zu einzelnen Punkten.
- **Schüler-App:** Die damals erwogene Rückmeldung je Block ist überholt. Rückmeldungen hängen im Zielmodell an Aufgaben (Gesamtkonzept, Roadmap `task_feedback`).

## Technik
- Eigene Datensatzart `plan` (membership_id, group_key, date, content), Datenbankschema 5. Bewusst kein Feld „Art“ an der Notiz: Ältere Builds verwerfen unbekannte Felder bekannter Datensätze, Änderungen unbekannter Datensatzarten behalten sie dagegen im Protokoll und reichen sie weiter.
- Folge: Ältere Builds syncen weiter mit neuen, zeigen Planungen aber nicht. Beim ersten Öffnen mit dem neuen Build wird die Tabelle angelegt und `Store::catchUp()` trägt die inzwischen angekommenen Planungen aus dem Protokoll nach (feldweise, die neueste gewinnt). Test `catchesUpNewEntities` in tst_core. Beschrieben in docs/sync.md.
- Aus der Planung wird eine normale Notiz (neuer Datensatz, bei Gruppen für alle Kopien); die Planung wird gelöscht oder mit dem Rest auf die nächste Stunde verschoben. Ältere Builds sehen die Notiz also sofort. Ältere Builds zeigen einen allein stehenden Teilblock (fette Überschrift ohne Leerzeile) als einzelne Punkte.
- DataService: `plans` (mit `blocks` und `points` = Überschriften), `blocks`, `plannedOn`, `nextLessonDate`, `savePlan`, `deletePlan`, `postponePlan`, `planToNote`. NoteFormat: `blocks`, `hasBlocks`, `joined` (Test `blocks` in tst_notes). Oberfläche: PlanCard und BlockList in StudentDetail.qml, PlanFinish.qml („Was war dran?“ und „Nächste Stunde planen“; `checks` je Block, `lineChecks` je Zeile, `blockState`), MoreBadge.qml, Planungsmodus in NoteEditor.qml, Knopf `lessonPlanButton` und Eigenschaft `shared` in LessonDetail.qml.
- UI-Tests: `plan-finish-lines` (Zeile abhaken, wieder anhaken, Überschrift hakt alles; Inhalt von Notiz und Rest-Planung), `plan-from-note-lines` (eine Zeile eines Blocks in die nächste Planung, Notiz unverändert), `lesson-plan-for-all` (Ensemble „Planung für alle“: alle Mitglieder teilen eine Planung, Anzeige einmal „für alle“).
- Screenshot-Tour: Beispielplanungen für Lenas laufende Stunde und die Gruppe Jonas/Mia, Bilder `-6b-plan-editor` und `-6c-plan-finish`; Emmas lange Notiz und Planung in Blöcken, Bilder `-7b` bis `-7e`, einzelne Zeilen `-7d2-plan-finish-lines`.

## Mögliche nächste Schritte (nicht beauftragt)
- Planung für mehrere Stunden im Voraus (aktuell: jede Stunde einzeln über das Datum).
- Feste Kennungen für Blöcke, wenn die Schüler-App kommt.
