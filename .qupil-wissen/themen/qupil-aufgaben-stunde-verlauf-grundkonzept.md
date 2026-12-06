# Qupil 2 – Grundkonzept „Aufgaben, Stunde, Verlauf“

**Stand:** 4. Dezember 2026  
**Grundlage:** gemeinsame fachliche Abstimmung im Chat; ergänzt durch die unten benannte Quellcodeprüfung der Schüleransicht  
**Zweck:** verständliche und zusammenhängende Arbeitsgrundlage für das Projektgedächtnis und den anschließenden Entwurf des Datenmodells.

## Einordnung

Dieses Dokument hält fest, wie Aufgaben, Unterrichtsvorbereitung, Unterrichtsstunden, Verlauf und Werke künftig zusammenspielen sollen. Die sechs besprochenen Punkte bilden das fachliche Grundkonzept. Wo eine Bedienidee lediglich ein Vorschlag ist oder eine technische Entscheidung noch aussteht, wird das ausdrücklich benannt.

Der bisher besprochene Probierstand der „neuen Idee“ bleibt die Orientierung für den Unterrichtsablauf und die kompakte Darstellung. Er dient als Anschauung; daraus folgt noch keine Zusage über dauerhafte Speicherung, Synchronisation oder den Aufwand des Umbaus.

Der nächste Arbeitsschritt ist ein dazu passendes Ziel-Datenmodell. Die konkrete Umsetzung und ihre Etappen werden anschließend anhand des tatsächlichen Projektstands geplant.

### Die sechs Punkte auf einen Blick

| Punkt | Festgehaltene Richtung |
|---|---|
| 1. Grundlagen | Aufgaben und Unterpunkte bleiben über mehrere Stunden dieselben. Vorbereitung, Unterricht und Verlauf beziehen sich darauf. |
| 2. Zustände und Werke | Aufgaben können geplant, aktiv, pausiert oder abgeschlossen sein. Eine freiwillige Verbindung zum Werkeverzeichnis vermeidet doppelte Pflege. |
| 3. Unterrichtsstunde | Der Lehrer bearbeitet die Aufgaben einmal. Der damalige Aufgabenstand bleibt später nachvollziehbar. |
| 4. Vorbereitung | Langfristige Vorhaben und die Vorbereitung einer bestimmten Stunde bleiben unterscheidbar. Vorbereiten veröffentlicht noch nichts. |
| 5. Verlauf | Der Verlauf zeigt die Entwicklung kompakt. Er entsteht aus der Arbeit mit den Aufgaben und benötigt keine zweite Dokumentation. |
| 6. Weiterführung und Reihenfolge | Aktive Aufgaben laufen weiter. Der Lehrer ordnet Aufgaben und Unterpunkte nach ihrer Bedeutung für die aktuelle Übephase. |

## 1. Grundlagen: Was bleibt über die Stunden hinweg bestehen?

### Eine Aufgabe begleitet die Arbeit des Schülers

Eine Aufgabe kann in einer Stunde entstehen und den Schüler anschließend über mehrere Wochen oder Monate begleiten. Das gilt für ein Musikstück ebenso wie für ein technisches oder musikalisches Lernziel.

Beispiele sind „Mozart: Violinkonzert, erster Satz“, „Vibrato aufbauen“, „Bogenhaltung verbessern“ oder eine einmalig zu erledigende Aufgabe. Ein Werkseintrag ist dafür keine Voraussetzung.

Wird die Aufgabe für die nächste Stunde vorgemerkt oder weitergegeben, bleibt sie dieselbe Aufgabe. Auch eine Pause und die spätere Wiederaufnahme erzeugen keine neue Kopie. Ebenso soll aus einer vorbereiteten Aufgabe bei der Vergabe keine zweite Aufgabe entstehen.

### Unterpunkte machen die Arbeit konkret

Eine Hauptaufgabe kann mehrere Unterpunkte besitzen, etwa „Fingersätze machen“, „Intonation verbessern“ und „Takt 1–10 üben“. Unterpunkte können ergänzt, bearbeitet, erledigt und umgeordnet werden.

Ein Unterpunkt bleibt dabei wiedererkennbar. Sein Platz in der Liste oder sein aktueller Wortlaut darf nicht bestimmen, welcher Unterpunkt er ist. Sonst könnten eine Umordnung oder eine Textkorrektur versehentlich den Erledigt-Stand, eine Zuordnung oder den Verlauf verändern.

Das Erledigen eines einzelnen Unterpunkts schließt die Hauptaufgabe nicht automatisch ab. Ob alle aktuellen Unterpunkte erledigt sind und ob die Arbeit an der gesamten Aufgabe abgeschlossen ist, sind unterschiedliche Aussagen.

### Aufgabe, Stunde, Vorbereitung und Verlauf haben verschiedene Aufgaben

| Begriff | Bedeutung im Unterrichtsalltag |
|---|---|
| Aufgabe | Das länger bestehende Vorhaben, an dem gearbeitet wird. |
| Unterpunkt | Eine konkrete Teilaufgabe innerhalb dieses Vorhabens. |
| Unterrichtsstunde | Ein bestimmter Unterrichtstermin mit den dort vorgenommenen Änderungen und Notizen. |
| Vorbereitung | Die Absicht des Lehrers für eine bevorstehende Stunde. Sie kann Aufgaben, private Punkte und freie Notizen enthalten. |
| Vergabe | Der Aufgabenstand, der dem Schüler für eine Übephase tatsächlich aufgegeben wird. |
| Verlauf | Die nachvollziehbare Entwicklung über die Unterrichtsstunden hinweg. |

Diese Begriffe beschreiben fachliche Unterschiede. Daraus wird noch keine feste Zahl von Datenbanktabellen oder neuen Bildschirmseiten abgeleitet.

## 2. Aufgabenzustände und Verbindung zum Werkeverzeichnis

### Vier Zustände für Aufgaben

| Zustand | Bedeutung | Sichtbarkeit beim Schüler |
|---|---|---|
| **Geplant** | Der Lehrer hat das Vorhaben vorgemerkt. Es wurde noch nicht als aktuelle Aufgabe vergeben. | Bleibt beim Lehrer; wird nicht als Aufgabe an die Schüler-App übermittelt. |
| **Aktiv** | Die Aufgabe ist vergeben und gehört zur aktuellen Arbeit des Schülers. | Die freigegebenen Inhalte erscheinen in der aktuellen Aufgabenliste. |
| **Pausiert** | Die Aufgabe war bereits aktiv und ruht vorübergehend. | Im vorhandenen Probierstand ein eigener Bereich unter den aktiven Aufgaben; dort keine Rückmeldungsfelder. Dieser Ablauf ist die Ausgangsbasis. |
| **Abgeschlossen / geschafft** | Die Arbeit an der Aufgabe ist beendet. | Gehört zur bisherigen Arbeit und nicht mehr in die aktuelle Übereihenfolge. Der Probierstand zeigt bereits einen eigenen Bereich mit Aufgabentiteln und Häkchen. |

„Geplant“ und „pausiert“ bleiben fachlich verschieden: Ein noch nie vergebenes Vorhaben ist etwas anderes als eine bereits begonnene Arbeit, die gerade ruht.

In der Lehreransicht sollen beide dennoch in einem gemeinsamen, zunächst eingeklappten Bereich **„Geplant und pausiert“** Platz finden. Am einzelnen Eintrag bleibt erkennbar, welcher Zustand vorliegt.

### Langfristige Planung ist auch ohne Werk und ohne festes Datum möglich

Der Lehrer kann beispielsweise schon festhalten: „Nach dem Vorspiel wieder an der Haltung arbeiten“, „In zwei bis drei Monaten mit Vibrato anfangen“ oder „Mozart als mögliches nächstes Konzertstück“.

Dafür muss er noch keinen bestimmten Unterrichtstermin wählen. Eine Zeitangabe oder eine erklärende Notiz kann das Vorhaben ergänzen. Das Erreichen eines vorgemerkten Zeitpunkts soll die Aufgabe nicht eigenständig an den Schüler vergeben. Die tatsächliche Aktivierung bleibt eine bewusste Entscheidung des Lehrers.

### Werk und Hauptaufgabe können freiwillig miteinander verbunden werden

Das Werkeverzeichnis beschreibt das Stück und seine Verwendung, etwa bei einem Vorspiel. Die Hauptaufgabe beschreibt die laufende Erarbeitung mit ihren konkreten Unterpunkten. Wenn beides dasselbe Vorhaben betrifft, soll eine Verbindung doppelte Eingaben und widersprüchliche Angaben vermeiden.

Drei Nutzungsweisen bleiben möglich:

- Ein Lehrer verwendet das Werkeverzeichnis und führt seine Unterrichtsnotizen anderweitig.
- Ein Lehrer verwendet Aufgaben, ohne ein Werkeverzeichnis zu pflegen.
- Ein Lehrer verwendet beides und verbindet ein Werk mit der passenden Hauptaufgabe.

Die Verbindung soll aus beiden Richtungen möglich sein und auch nachträglich zwischen bereits vorhandenen Einträgen hergestellt werden können.

**Ausgehend von einer Aufgabe:** Der Lehrer legt zunächst eine normale Aufgabe an. Wenn sie die Erarbeitung eines Stücks betrifft, kann er ein vorhandenes Werk auswählen oder aus der Aufgabe heraus einen Werkseintrag anlegen. Bereits eingegebener Text kann dabei als Vorschlag übernommen werden.

**Ausgehend von einem Werk:** Der Lehrer kann zu einem vorhandenen Werk eine Hauptaufgabe zur Erarbeitung anlegen oder eine passende bestehende Aufgabe verbinden. Gibt es bereits eine Verbindung, führt die Aktion zur vorhandenen Aufgabe.

Eine automatische Erkennung aus beliebigem Aufgabentext ist dafür nicht erforderlich. Der Lehrer entscheidet selbst, ob eine Aufgabe zu einem Werk gehört. Mögliche Suchvorschläge oder die genaue Beschriftung der Aktionen sind spätere Bedienentscheidungen.

Die Verbindung betrifft die Arbeit des jeweiligen Schülers. Dass mehrere Schüler dasselbe Mozart-Konzert spielen, macht ihre Aufgaben, Unterpunkte oder Rückmeldungen nicht zu gemeinsamen Einträgen.

### Gemeinsame Angaben werden einmal gepflegt

Komponist und Werktitel sollen nicht in zwei unabhängig zu pflegenden Fassungen auseinanderlaufen. Für solche Angaben braucht es eine maßgebliche Stelle, auf die die verknüpfte Hauptaufgabe Bezug nimmt. Eigene Arbeitsanweisungen und Unterpunkte bleiben Bestandteil der Aufgabe.

Auch der Arbeitszustand soll bei verbundenen Einträgen zusammenpassen: Eine gemeinsame Erarbeitungsphase soll sich beispielsweise pausieren lassen, ohne dass derselbe Vorgang zusätzlich im Werkeverzeichnis nachgetragen werden muss. Wie vorhandene Werkzustände auf die neuen Aufgabenzustände abgebildet werden und wo der gemeinsame Zustand gespeichert wird, klärt das Datenmodell.

**Vorspielreife bleibt eine zusätzliche Eigenschaft.** Ein Stück kann vorspielreif sein und zugleich weiterhin aktiv geübt werden. Vorspielreife ist deshalb nicht einfach ein weiterer gegenseitig ausschließender Aufgabenzustand. Ebenso macht ein erledigter Unterpunkt noch nicht das ganze Werk vorspielreif oder abgeschlossen.

Eine Werkverknüpfung veröffentlicht keine geplante Aufgabe und keine privaten Notizen. Diese Grenze muss auch bei der Übertragung von Werken und Vorspieldaten berücksichtigt werden. Ein Werk kann eigene freigegebene Angaben besitzen; daraus folgt keine Freigabe sämtlicher damit verknüpfter Lehrerinhalte.

## 3. Die Unterrichtsstunde: einmal bearbeiten und zuverlässig festhalten

### Die Aufgabenliste bleibt der Ort der Arbeit

In der Stunde kann der Lehrer bestehende Unterpunkte abhaken, neue ergänzen, Aufgaben pausieren oder wieder aufnehmen und Notizen machen. Ein neu ergänzter Punkt steht unmittelbar bei der zugehörigen Aufgabe.

Es ist keine zusätzliche, von Hand gepflegte Liste „Aufgegeben für die nächste Stunde“ erforderlich, in die dieselben Punkte noch einmal eingetragen werden. Die gespeicherten Angaben sollen aus der tatsächlichen Arbeit an den Aufgaben entstehen.

### Der damalige Aufgabenstand bleibt nachvollziehbar

Für eine vergangene Vergabe muss später erkennbar sein, welche Aufgaben und Unterpunkte damals bestanden, welche noch offen oder bereits erledigt waren und in welcher Reihenfolge sie dem Schüler aufgegeben wurden.

Spätere Ergänzungen dürfen nicht nachträglich in einer früheren Vergabe auftauchen. Ebenso darf ein heute erledigter Unterpunkt nicht so wirken, als sei er bereits vor zwei Wochen erledigt gewesen. Das Umordnen einer aktuellen Liste verändert deren frühere Reihenfolge nicht.

Das verlangt verlässliche gespeicherte Informationen. Ob dafür vollständige damalige Stände, ausreichend genaue Änderungen oder eine Kombination verwendet werden, ist eine technische Entscheidung. Die fachliche Anforderung bleibt unabhängig davon gleich.

Eine bereits vorhandene Historie von Rückmeldungen allein beantwortet noch nicht, welchen Text, welche Unterpunkte und welche Reihenfolge eine Aufgabe damals hatte.

### Textkorrektur und inhaltliche Weiterentwicklung werden unterschieden

Ein korrigierter Tippfehler soll nachvollziehbar berichtigt werden können. Eine inhaltliche Veränderung ist etwas anderes: Aus „Takt 1–10“ wird beispielsweise ein neuer Arbeitsauftrag „Takt 11–20“.

Die spätere Umsetzung muss verhindern, dass solche inhaltlichen Veränderungen stillschweigend den früheren Auftrag ersetzen. Wie der Lehrer eine reine Korrektur kenntlich macht und ob sie auch in alten Ansichten angezeigt wird, wird beim Datenmodell und der zugehörigen Bedienung präzisiert. Eine automatische Erkennung der Bedeutung einer Textänderung wird nicht vorausgesetzt.

### Eine Stunde bleibt bei einer Datumskorrektur dieselbe Stunde

Im Zielkonzept soll eine bereits bestehende Unterrichtsstunde unabhängig von ihrem bearbeitbaren Datum wiedererkennbar sein. Eine nachträgliche Datumskorrektur allein darf daraus keine neue Aufgabenvergabe machen.

Für die bisherige Rückmeldungsreparatur wurde eine datumsbezogene Zwischenlösung beschrieben. Dieses Dokument legt die Richtung für das Ziel fest; eine gesonderte sofortige Überarbeitung dieser Zwischenlösung ist damit nicht beauftragt.

## 4. Vorbereitung: Vorhaben sammeln und eine konkrete Stunde vorbereiten

### Langfristige Vorhaben und konkrete Vorbereitung bleiben unterscheidbar

Eine geplante Aufgabe wie „Vibrato beginnen“ kann längere Zeit im Blick bleiben. Erst wenn der Lehrer sie für eine bestimmte Stunde berücksichtigen möchte, nimmt er sie in deren Vorbereitung auf.

Dabei wird die vorhandene Aufgabe verwendet. Die Auswahl für die Vorbereitung erzeugt weder eine Aufgabenkopie noch eine Vergabe an den Schüler.

Für die konkrete Vorbereitung sollen weiterhin möglich sein:

- aktive Aufgaben für die kommende Stunde vormerken;
- geplante oder pausierte Aufgaben zur vorgesehenen Behandlung auswählen;
- private Unterpunkte zu einer Aufgabe vorbereiten;
- zusätzliche, noch keiner Aufgabe zugeordnete Unterrichtspunkte festhalten;
- eine freie private Notiz schreiben, auch allein oder zusammen mit Aufgaben.

Damit bleibt die Vorbereitung auch für einen Lehrer brauchbar, der nicht jeden Gedanken als Aufgabe formulieren möchte.

### Vorbereitung bleibt zunächst beim Lehrer

Beispiel: Der Lehrer möchte in der nächsten Stunde erstmals Vibrato behandeln und wählt die geplante Aufgabe dafür aus. Fällt die Stunde aus oder reicht die Zeit dafür nicht, ist Vibrato dadurch noch nicht vergeben. Die Aufgabe bleibt geplant.

Erst wenn der Lehrer sie tatsächlich als aktuelle Arbeit vergibt, wird sie aktiv und die freigegebenen Inhalte können in das Schülerheft gelangen. Private Unterpunkte und Lehrernotizen bleiben auch bei einer aktiven Hauptaufgabe privat, solange sie nicht ausdrücklich freigegeben werden.

Dasselbe gilt für eine in der Vorbereitung geänderte Reihenfolge: Sie beschreibt zunächst den beabsichtigten nächsten Stand. Sie darf nicht vorzeitig die aktuelle Aufgabenliste beim Schüler umordnen.

Der tatsächlich vergebene Stand und eine noch vorbereitete Fassung müssen deshalb unterscheidbar sein. Die genaue Bedienung für Speichern, Vergeben und spätere Änderungen wird anschließend festgelegt. Daraus soll möglichst wenig zusätzliche Arbeit für den Lehrer entstehen.

### Sichtbarkeit bedeutet auch richtige Übertragung

Bei geplanten Aufgaben und privaten Inhalten genügt es nicht, sie in der Schüleroberfläche auszublenden. Sie sollen gar nicht erst als Schülerdaten übertragen werden. Das gilt ebenso für Inhalte, die über eine Werkverknüpfung oder andere Ansichten erreichbar wären.

## 5. Verlauf: die Entwicklung verständlich zeigen

### Der sichtbare Verlauf bleibt kompakt

Der Verlauf soll weiterhin die Entwicklung je Stunde zeigen: eine neue Aufgabe, erledigte oder hinzugekommene Unterpunkte, Weiterführung, Pause, Wiederaufnahme und Abschluss sowie die zugehörigen Notizen.

Unverändert weiterlaufende Unterpunkte müssen nicht jede Stunde erneut vollständig aufgeführt werden. Der Lehrer trägt eine Ergänzung oder Erledigung bei der Aufgabe ein; daraus entsteht die passende Verlaufsinformation.

**„Weiter“ bedeutet, dass die Aufgabe weiterläuft.** Es ist keine Bestätigung, dass sie in dieser Stunde besprochen, vorgespielt oder geprüft wurde. Diese Unterscheidung ist wichtig, weil auch unbesprochene aktive Aufgaben weitergelten.

Die bekannten Darstellungen mit etwa „Neu“, „Weiter“, Häkchen für erledigte Punkte und Pluszeichen für Ergänzungen dienen als Orientierung. Die endgültige Wahl von Symbolen und Beschriftungen kann später erfolgen.

### Beispiel: Jonas arbeitet drei Wochen am Violinkonzert

Das folgende Beispiel verwendet erfundene Unterrichtsdaten und zeigt das vereinbarte Verhalten. Es beschreibt keine bereits ausgeführte Prüfung der Anwendung.

Die Hauptaufgabe bleibt über alle drei Stunden **„Mozart: Violinkonzert D-Dur KV 211, erster Satz“**.

| Stunde | Was der Lehrer einmal bei der Aufgabe einträgt | Was danach noch offen ist | Was der kompakte Verlauf ausdrückt |
|---|---|---|---|
| **03.11.2026** | Aufgabe anlegen; „Fingersätze machen“, „Intonation verbessern“ und „Takt 1–10 üben“ hinzufügen. | Fingersätze; Intonation; Takt 1–10. | Neue Aufgabe mit ihren anfänglichen Unterpunkten. |
| **10.11.2026** | „Fingersätze machen“ abhaken. Die beiden anderen Punkte bleiben bestehen. | Intonation; Takt 1–10. | Aufgabe läuft weiter; Fingersätze sind jetzt erledigt. |
| **17.11.2026** | „Takt 1–10 üben“ abhaken; „Takt 11–20 üben“ und „Bogentechnik beachten“ ergänzen. | Intonation; Takt 11–20; Bogentechnik. | Aufgabe läuft weiter; Takt 1–10 erledigt; Takt 11–20 und Bogentechnik neu hinzugekommen. |

„Intonation verbessern“ wird nicht jede Woche neu angelegt und nicht zusätzlich in eine zweite Liste eingetragen. Der Unterpunkt bleibt offen, bis der Lehrer seinen Zustand verändert.

Erledigte Punkte dürfen weiterhin mit einem Häkchen sichtbar sein. Die Spalte „noch offen“ bedeutet daher nicht, dass die erledigten Punkte gelöscht werden.

Beim späteren Blick auf den 10. November muss nachvollziehbar bleiben: Fingersätze waren erledigt, Intonation und Takt 1–10 waren offen, Takt 11–20 und Bogentechnik gehörten noch nicht zur Vergabe.

Die im Gespräch verwendeten Vergleichsbilder veranschaulichten diesen Unterschied. Eine dort gezeigte zusätzliche Ansicht für den vollständigen damaligen Aufgabenstand ist keine verbindliche neue Bildschirmseite. Die Anforderung an die gespeicherten Informationen besteht unabhängig von einer solchen Zusatzansicht.

### Änderungen zwischen zwei Stunden

Auch zwischen Unterrichtsterminen kann der Lehrer etwas ergänzen oder einen Auftrag verändern. Für die kompakte Darstellung dürfen solche Änderungen beim nächsten Stundeneintrag zusammengeführt werden.

Der tatsächliche Zeitpunkt der Änderung beziehungsweise der Vergabe muss dabei erhalten bleiben. Ein am Freitag freigegebener Hinweis darf durch die Gruppierung unter der nächsten Dienstagsstunde nicht nachträglich so behandelt werden, als wäre er erst am Dienstag aufgegeben worden.

Die Freigabe eines Inhalts und das Lesen durch den Schüler sind verschiedene Vorgänge. Dieses Konzept setzt keine Lesebestätigung voraus.

### Grenzen der rückwirkenden Darstellung

Für alte Daten darf nur dargestellt werden, was aus den vorhandenen Informationen verlässlich hervorgeht. Ein genauer damaliger Aufgabenstand lässt sich nicht nachträglich versprechen, wenn entsprechende Angaben nie gespeichert wurden.

Der Umfang einer möglichen Übernahme alter Daten wird deshalb bei der technischen Bestandsaufnahme geklärt. Neue verlässliche Verlaufsinformationen beginnen ab einem ausdrücklich festgelegten Umstellungsstand.

## 6. Weiterführung und Reihenfolge im Schülerheft

### Bereits vorhandene Schüleransicht als Ausgangspunkt

Am 4. Dezember 2026 wurde der über GitHub verfügbare Stand `main` bei Commit `6cdb034ed8b5cd91457e6a92b68765ce41c5fe3c` gezielt gelesen: die eigenständige Schüler-App und die Schüleransicht des Probierstands „Neue Idee“. Die folgenden Befunde beschreiben vorhandenen Code; sie sind keine neuen Funktionsvorschläge. Es wurde dafür kein Build oder Testlauf ausgeführt.

**Eigenständige Schüler-App:** Eine Übeaufgabe besitzt genau eine gemeinsame Rückmeldung „Geübt“ und „Klappt“. Die Auswahlmöglichkeiten sind „viel / etwas / kaum“ beziehungsweise „gut / geht so / noch nicht“. In der Oberfläche werden diese beiden Rückmeldungen einmal an der Aufgabenkarte angeboten. Im Programm werden sie unter der Kennung der gesamten Aufgabe gespeichert. Die bisherigen Hinweise sind aufklappbare Texte und haben keine eigenen Rückmeldungen.

Einmalige Erledigungsaufgaben sind bereits davon unterschieden: Eine Aufgabe wie „Noten besorgen“ hat einen vom Schüler bedienbaren Erledigt-Haken anstelle der beiden Rückmeldungszeilen. In der geprüften Schüler-App stehen die Aufgaben unter „Aufgaben vom …“, gruppiert nach ihrem Unterrichtsdatum. Die Anzeige des Datums allein ist noch kein Nachweis einer intern abgesicherten Zuordnung von Rückmeldungen zu einer neuen Vergabe.

Quellen: [Aufgabenkarte und Bedienelemente](https://github.com/doitux/qupil2/blob/6cdb034ed8b5cd91457e6a92b68765ce41c5fe3c/student/qml/components/TaskCard.qml), [Speicherung und Zuordnung der Rückmeldungen](https://github.com/doitux/qupil2/blob/6cdb034ed8b5cd91457e6a92b68765ce41c5fe3c/student/src/StudentApp.cpp), [Gruppierung auf der Schülerseite](https://github.com/doitux/qupil2/blob/6cdb034ed8b5cd91457e6a92b68765ce41c5fe3c/student/qml/HomePage.qml). Die zugehörigen [vorhandenen Tests](https://github.com/doitux/qupil2/blob/6cdb034ed8b5cd91457e6a92b68765ce41c5fe3c/student/tests/tst_studentapp.cpp) prüfen die Rückmeldung je Aufgabenkennung sowie den eigenen Haken für Erledigungsaufgaben.

**Probierstand „Neue Idee“:** Auch dort liegen die beiden Rückmeldungen an der gesamten Hauptaufgabe. Einzelne öffentliche Unterpunkte sind bereits sichtbar; erledigte Punkte werden bei der Aufgabe mit einem Häkchen angezeigt. Der Schüler kann diese Unterpunkte in dieser Ansicht nicht selbst umschalten. Private Punkte werden ausgefiltert. Unter den aktiven Aufgaben stehen getrennte Bereiche für pausierte und abgeschlossene Aufgaben. Die pausierten Aufgaben besitzen dort keine Rückmeldungsfelder. Diese Schüleransicht ist eine Simulation innerhalb des Probierstands, noch keine entsprechende dauerhafte Umsetzung in der eigenständigen Schüler-App.

Quellen: [Schüleransicht des Probierstands](https://github.com/doitux/qupil2/blob/6cdb034ed8b5cd91457e6a92b68765ce41c5fe3c/qml/idea/IdeaPupilSheet.qml), [Anzeige eines Unterpunkts](https://github.com/doitux/qupil2/blob/6cdb034ed8b5cd91457e6a92b68765ce41c5fe3c/qml/idea/IdeaPoint.qml), [Rückmeldung an die Aufgabe im Probiermodell](https://github.com/doitux/qupil2/blob/6cdb034ed8b5cd91457e6a92b68765ce41c5fe3c/qml/idea/IdeaModel.qml).

**Folgerung für die weitere Planung:** Rückmeldungen je Hauptaufgabe und die vorhandene Unterscheidung zwischen Übe- und Erledigungsaufgaben sind die Ausgangsbasis. Eine zusätzliche Einzelbewertung jedes Unterpunkts wäre eine gesonderte Erweiterung; sie wurde bisher nicht vereinbart. Auch die bereits sichtbare Darstellung der Unterpunkte sowie der pausierten und abgeschlossenen Aufgaben soll zunächst am Probierstand erklärt werden, bevor abweichende Bedienideen vorgeschlagen werden.

**Stand der Vergabezuordnung:** Der Nutzer hat anschließend eine lokal umgesetzte und getestete Reparatur mitgeteilt: `assigned` ordnet Rückmeldungen der aktuellen Aufgabenvergabe zu; bei einer neuen Vergabe werden „Geübt“ und „Klappt“ zurückgesetzt, der Erledigt-Haken bleibt erhalten. Normales Speichern, reine Textkorrekturen und normaler Sync setzen nicht zurück. Diese Änderungen lagen laut Abschlussbericht noch uncommitted im lokalen Arbeitsbaum und sind im hier geprüften GitHub-Commit nicht enthalten. Die Aussage über den lokalen Fix stammt daher aus diesem Bericht. Der folgende Datenentwurf muss diese vorhandene fachliche Absicht berücksichtigen; eine erneute Grundsatzentscheidung über eine Rückmeldung je Unterpunkt ergibt sich daraus nicht.

### Aktive Aufgaben laufen automatisch weiter

Alle aktiven Aufgaben bleiben für den Schüler aktuell, solange sie nicht ausdrücklich pausiert oder abgeschlossen werden. Das gilt auch, wenn der Lehrer eine Aufgabe in einer bestimmten Stunde nicht besprochen hat.

Der Lehrer muss deshalb nicht jede Woche sämtliche weiterhin gültigen Aufgaben erneut auswählen. Geplante und pausierte Aufgaben werden durch diesen Mechanismus nicht aktiv.

### Die Reihenfolge drückt die Übepriorität aus

Der Lehrer muss festlegen können, was in der aktuellen Aufgabenliste des jeweiligen Schülers oben steht. Das Wichtigste soll auch dann im Blick sein, wenn der Schüler nur einen Teil seiner Aufgaben übt.

Diese Reihenfolge betrifft sowohl die Hauptaufgaben als auch deren Unterpunkte. Sie gilt für die aktuelle Vergabe beziehungsweise Übephase; sie ist keine unveränderliche Rangfolge eines Werkes oder eine allgemeine Sortierung des Werkeverzeichnisses.

Eine zusätzliche Skala wie „hoch, mittel, niedrig“ wird dafür nicht benötigt. Maßgeblich ist die vom Lehrer festgelegte Reihenfolge in der Liste.

Die letzte Reihenfolge bleibt zunächst erhalten. Sie muss nur verändert werden, wenn der Lehrer einen anderen Schwerpunkt setzen möchte. Die Schüler-App übernimmt die freigegebene Reihenfolge, statt sie durch eine eigene alphabetische oder zeitliche Sortierung zu ersetzen.

### Wo sich die Reihenfolge bearbeiten lässt

Die Reihenfolge soll im Zusammenhang mit der Arbeit an den Aufgaben erreichbar sein: in der Aufgabenübersicht, bei der Vorbereitung und beim Festlegen der Aufgaben nach einer Stunde. Diese Zugänge beziehen sich auf dieselbe beabsichtigte beziehungsweise tatsächlich vergebene Reihenfolge.

Eine Vorbereitung kann eine abweichende nächste Reihenfolge enthalten. Bis zur tatsächlichen Vergabe bleibt beim Schüler die bisherige Reihenfolge bestehen. Der Lehrer soll dafür keine drei voneinander unabhängigen Sortierungen pflegen müssen.

Ob die Bedienung durch Ziehen, Auf-/Ab-Aktionen oder eine andere gut bedienbare Lösung erfolgt, bleibt offen. Als sinnvoller Standard ist vorgeschlagen, neue Aufgaben zunächst am Ende einzufügen; eine ausdrückliche Umordnung muss jederzeit möglich sein.

### Umordnen verändert den Auftrag nicht inhaltlich

Eine geänderte Position erzeugt weder eine neue Aufgabe noch einen neuen Unterpunkt. Sie setzt keine Erledigt-Markierung und keine Rückmeldung zurück. Auch die gespeicherte Reihenfolge einer früheren Vergabe bleibt erhalten.

Für die gemeinsame Rückmeldung „Geübt“ und „Klappt“ zu einer Übeaufgabe bleibt die Unterscheidung wichtig: Eine echte neue Vergabe beginnt eine neue Rückmeldungsrunde; bloßes Speichern, Umordnen, eine normale Synchronisation oder eine reine Textkorrektur dürfen das nicht auslösen. Eine Erledigt-Markierung ist davon getrennt zu behandeln.

Das Zielmodell muss die Zuordnung zur Aufgabe und zur tatsächlichen Vergabe einschließlich der automatisch weitergeführten Aufgaben ausdrücklich abbilden. Dabei müssen eine neue Unterrichtsstunde, eine Änderung während derselben Übephase und eine reine Datumskorrektur unterscheidbar bleiben. Diese technische Fortführung setzt auf dem beschriebenen Verhalten auf.

## Was im nächsten Schritt im Datenmodell geklärt wird

Die fachliche Richtung steht. Für ihre Umsetzung braucht es jetzt eine gemeinsame Beschreibung der benötigten Informationen und ihrer Beziehungen. Diese Beschreibung soll zunächst in verständlicher Sprache zeigen, was eine Aufgabe, ein Unterpunkt, eine Stunde, eine Vorbereitung und eine Vergabe jeweils wissen müssen.

| Zu klärender Bereich | Konkrete Frage |
|---|---|
| Wiedererkennbarkeit | Wie bleiben Aufgaben, Unterpunkte und einzelne Unterrichtsstunden bei Text-, Datums- und Reihenfolgeänderungen eindeutig dieselben? |
| Vergabe und Rückmeldung | Wie wird die vorhandene Rückmeldung je Hauptaufgabe der tatsächlichen Vergabe zuverlässig zugeordnet, auch bei Weiterführung, Datumskorrekturen und verspätetem Sync? |
| Vorbereitung und Freigabe | Wie werden vorbereitete Inhalte von bereits vergebenen Inhalten getrennt? Was passiert bei Absage, Teilbehandlung oder Änderungen zwischen Stunden? |
| Historische Stände | Welche Angaben müssen erhalten bleiben, damit Inhalt, Zustand und Reihenfolge einer früheren Vergabe zuverlässig nachvollziehbar sind? |
| Korrekturen und Entfernen | Wie werden Tippfehler, echte inhaltliche Änderungen und das Entfernen von Aufgaben oder Unterpunkten behandelt, ohne frühere Vergaben unbemerkt umzuschreiben? |
| Werkverbindung | Wo werden gemeinsame Angaben und Zustände geführt? Wie werden vorhandene Werkzustände, Vorspielreife und spätere neue Erarbeitungsphasen abgebildet? |
| Synchronisation | Wie bleiben Zuordnungen, Sichtbarkeit und Reihenfolge bei mehreren Geräten und unterschiedlichen App-Versionen verlässlich? |
| Übergang vom Bestand | Welche bestehenden Daten lassen sich übernehmen, welche historischen Informationen fehlen, und welche Reihenfolge der Umstellung ist tatsächlich tragfähig? |

Diese Fragen verlangen keine erneute Grundsatzdiskussion über die sechs Punkte. Sie sollen den Entwickler in die Lage versetzen, genau diese Anforderungen belastbar umzusetzen.

## Maßstab für saubere Zwischenschritte

Der bevorzugte Weg sind einzeln nutzbare Schritte, die bereits auf das vereinbarte Ziel-Datenmodell hinführen. Ob und in welcher Reihenfolge das möglich ist, muss anhand des bestehenden Codes, der gespeicherten Daten und des Austauschs mit der Schüler-App beurteilt werden.

Für jeden vorgeschlagenen Schritt soll erkennbar sein:

1. Welcher konkrete Nutzen entsteht im Unterrichtsalltag?
2. Welche dabei gespeicherten Informationen gehören bereits zum Zielmodell?
3. Welche Auswirkungen hat der Schritt auf bestehende Daten, die Schüler-App und die Synchronisation?
4. Welche Übergangslösung wird eventuell benötigt, und wann entfällt sie wieder?
5. Woran lässt sich prüfen, dass der Schritt vollständig funktioniert?

Eine neue Anzeige allein liefert noch keine fehlenden historischen Daten. Ebenso ist noch nicht belegt, dass alte App-Versionen neue Angaben schadlos erhalten oder dass der abschließende Wechsel nur klein ausfällt. Solche Aussagen brauchen eine technische Prüfung.

Damit bleibt das Ziel klar: möglichst wenig doppelte Arbeit und möglichst viel weiterverwendbare Vorarbeit, mit einer ehrlichen Einschätzung der nötigen Umstellung.

## Beispiele, an denen die spätere Umsetzung überprüft werden kann

Die folgenden Situationen ergeben sich unmittelbar aus dem Konzept und dienen als Verständigung über das erwartete Verhalten:

- **Geplantes Lernziel:** „Vibrato nach dem Vorspiel“ lässt sich ohne festes Datum vormerken und ist beim Schüler weder sichtbar noch als private Aufgabe übertragen.
- **Ausgefallene Vorbereitung:** Eine geplante Aufgabe wird für Dienstag vorbereitet. Die Stunde fällt aus. Die Aufgabe bleibt geplant und wird nicht automatisch vergeben.
- **Werkverbindung:** Eine bestehende Mozart-Aufgabe lässt sich mit dem vorhandenen Werk verbinden. Es entsteht keine zweite Hauptaufgabe und keine zweite unabhängig zu pflegende Werkbeschreibung.
- **Vorspielreifes Stück:** Ein Stück kann vorspielreif sein und zugleich mit weiteren Unterpunkten aktiv geübt werden.
- **Drei-Wochen-Verlauf:** Das Jonas-Beispiel zeigt am 10. November weiterhin den damaligen Stand, auch nachdem am 17. November andere Punkte erledigt und ergänzt wurden.
- **Nicht besprochene Aufgabe:** Eine aktive Aufgabe bleibt nach der nächsten Stunde beim Schüler bestehen, ohne dass daraus eine Behauptung über ihre Behandlung im Unterricht entsteht.
- **Priorität:** Eine Aufgabe und ein Unterpunkt werden nach oben verschoben. Die Schüler-App zeigt diese freigegebene Reihenfolge; Erledigt-Stand und Rückmeldung bleiben erhalten.
- **Private Inhalte:** Eine aktive Aufgabe besitzt einen privaten vorbereiteten Unterpunkt. Der Schüler erhält den öffentlichen Auftrag, aber nicht diesen privaten Inhalt.
- **Datumskorrektur:** Das Datum einer vorhandenen Stunde wird berichtigt. Ihre Identität bleibt erhalten; allein die Berichtigung erzeugt keine neue Vergabe.
- **Änderung zwischen Stunden:** Ein Freitagshinweis darf im nächsten Stundeneintrag zusammengefasst werden, bleibt aber dem tatsächlichen Freigabezeitpunkt zugeordnet.

Die konkrete Auswahl von automatisierten Tests, Sichtprüfungen und Gerätetests gehört zum jeweiligen Umsetzungsschritt. Bereits erfolgreiche Tests anderer Änderungen belegen diese neuen Anforderungen noch nicht.

## Ablage und Weiterarbeit

Dieses Dokument ist für einen eigenen Themeneintrag im vorhandenen Projektgedächtnis vorgesehen, beispielsweise unter:

`.qupil-wissen/themen/qupil-aufgaben-stunde-verlauf-grundkonzept.md`

Der Einstieg in `.qupil-wissen/README.md` soll auf diesen aktuellen Konzeptstand verweisen. Vorhandene Konzepttexte werden bei der späteren Einordnung auf Überschneidungen geprüft, damit keine widersprüchlichen parallelen Grundkonzepte entstehen. In die allgemeine `AGENTS.md` gehört bei Bedarf ein Hinweis auf die maßgebliche Konzeptdatei; der vollständige Inhalt bleibt in diesem Themendokument.

Die Grundlage dieses Dokuments ist die gemeinsame Abstimmung bis zum 4. Dezember 2026 einschließlich des Jonas-Beispiels und der besprochenen Vergleichsbilder. Abschnitt 6 wurde durch die dort bezeichnete gezielte Quellcodelektüre ergänzt. Der überprüfte GitHub-Stand, der Probierstand und die vom Nutzer berichteten unveröffentlichten lokalen Änderungen sind dabei getrennt gekennzeichnet. Eine vollständige Funktionsprüfung wurde für dieses Dokument nicht durchgeführt.

**Nächster Arbeitsschritt:** Das Ziel-Datenmodell aus diesen Anforderungen ableiten, seine offenen Zuordnungen erklären und am vorhandenen Projekt prüfen. Erst danach wird eine konkrete, begründete Reihenfolge der Umsetzung festgelegt.
