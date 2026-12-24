# Qupil 2 – Gesamtkonzept „Aufgaben, Stunde, Verlauf“

**Stand:** 08.12.2026, Entscheidungen vom 15.12.2026 eingearbeitet, aufgeräumt am 16.12.2026\
**Status:** Konsolidierter Vorschlag. Die Entscheidungen `D-01` bis `D-29` sind durch den Konsolidierungsauftrag und die ausdrücklichen Zusatzentscheidungen vom 05.12.2026 bestätigt. Die am 06.12.2026 bestätigten fachlichen Festlegungen sind als `D-30` bis `D-36` sowie als Präzisierungen bestehender Entscheidungen eingearbeitet. `D-36` wurde am 08.12.2026 kartenbezogen gefasst; die Kopplung behält Vorrang. Am 20.12.2026 sind `D-17`, `D-28` und der Akzeptanzfall Paul (§7.3) präzisiert (Variante C: „+ Stunde“ öffnet immer leer; die Vorbereitung wird an ihrer Karte angewählt). `D-22` bleibt in seiner übrigen Substanz gültig; sein früherer Schalter-Ausschluss ist durch D-36 ersetzt. `F-01` ist durch `D-35` entschieden. `O-15` ist am 08.12.2026 entschieden: Bei Karte **Aus** und nicht gekoppeltem Schüler ruht die Aufgabenführung; die Kopplung behält Vorrang. Die Vereinfachungsentscheidung vom 08.12.2026 entfernt das Vormerken späterer Aufgabenstatusänderungen vollständig; freie Vorbereitungstexte bleiben möglich. Die frühere O-18-Entscheidung ist dadurch aufgehoben und nur noch historisch dokumentiert. `O-16` (mit der Teilfrage `O-16a`) und `O-17` sind am 15.12.2026 entschieden; für die Kartenverbindung bleibt `O-14` offen.\
**Geltung:** Einzige fachliche Quelle für dieses Thema. Die technische Umsetzung steht in `qupil2-roadmap-aufgaben.md` und `qupil2-datenbewahrung.md`; sie richtet sich nach diesem Dokument, nicht umgekehrt.\
**Grenze:** Fachliches Zielmodell, keine Datenbank-, Migrations-, Sync-, Architektur- oder Implementierungsfreigabe.

## 1. Kernentscheidungen im Überblick

Diese Übersicht ist nur ein Leseeinstieg. Maßgeblich sind ausschließlich die verlinkten Anforderungen in Abschnitt 5.

| ID | Kurzbezeichnung | Maßgebliche Stelle |
|---|---|---|
| D-01 | Qupil bleibt eine einfache Unterrichtsnotiz-App | §5.1 |
| D-02 | Dauerhafte Hauptaufgaben mit vier bewusst gesteuerten Zuständen | §5.2 |
| D-03 | Stabile, einzeln abhakbare Punkte | §5.3 |
| D-04 | Privatheit ist von Planung und Veröffentlichung getrennt | §5.4 |
| D-05 | Neue Vorbereitungspunkte sind vorgesehen, aber unveröffentlicht | §5.5 |
| D-06 | Die konkrete Unterrichtsstunde besitzt eine datumsunabhängige Identität | §5.6 |
| D-07 | Termine bleiben zu Unterrichtskarten verbindbar, Stunden bleiben getrennt | §5.7 |
| D-08 | Vorbereitung bleibt beim Lehrer und funktioniert ohne Aufgaben | §5.8 |
| D-09 | „dran“ ist eine bleibende Behandlungsabsicht | §5.9 |
| D-10 | „Speichern“ und „Stunde abschließen“ wirken unterschiedlich | §5.10 |
| D-11 | Abgeschlossene Stunden begründen Übephasen nur auf der zugehörigen Karte, nicht nach Kalenderwochen | §5.11 |
| D-12 | Gruppen verbinden gemeinsame Vergabe mit individuellem Stand | §5.12 |
| D-13 | Verfügbare dokumentierte Historie bleibt bei nachträglichen Korrekturen erhalten | §5.13 |
| D-14 | Werke bleiben eigenständig und können mehrere Erarbeitungsphasen haben | §5.14 |
| D-15 | Die Schüler-Hauptansicht heißt „Das läuft“ | §5.15 |
| D-16 | Laufende Aufgaben sind beim Öffnen einer Stunde sofort da | §5.16 |
| D-17 | Die Haupteinstiege sind „+ Stunde“ und „Vorbereiten“ | §5.17 |
| D-18 | Rückmeldungen werden kompakt und unaufdringlich dargestellt | §5.18 |
| D-19 | Es gibt keinen zusätzlichen Fortschrittsstatus | §5.19 |
| D-20 | Ein Pausenende löst höchstens einen dezenten Hinweis aus | §5.20 |
| D-21 | Keine neue Mini-Liste „Außerdem“ und keine konkurrierende Erinnerungsstruktur | §5.21 |
| D-22 | Kein Nutzungstyp-Schalter; Aufgaben und Kopplung sind unabhängig; die Kartenpräferenz ist keine Typisierung (Schalter-Ausschluss durch D-36 ersetzt) | §5.22 |
| D-23 | Schülerarchiv und PDF bewahren den vollständigen verfügbaren Verlauf | §5.23 |
| D-24 | Bestehende Funktionen, Daten und Vertraulichkeit bleiben geschützt | §5.24 |
| D-25 | Erstmalige Veröffentlichung neuer Aufgaben und Punkte nur im Stundenabschluss | §5.25 |
| D-26 | Gruppenstunden begründen Phasen nur auf der zugehörigen Gruppenkarte | §5.26 |
| D-27 | Vorbereitung speichert interne Entwürfe ohne auszuführende Statuswechsel | §5.27 |
| D-28 | Bestehende Planung wird integriert; reine Notizen bleiben sofort datiert | §5.28 |
| D-29 | Lehrerarchiv umfasst alle verfügbaren Informationen und bricht bei Fehlern ab | §5.29 |
| D-30 | Unterrichtsbereich und Unterrichtskarte; Verbindung nur innerhalb desselben Bereichs; eine Karteneinstellung | §5.30 |
| D-31 | Statusentscheidungen werden vor der neuen Übephase berücksichtigt | §5.31 |
| D-32 | Inhaltliche Weiterentwicklung durch neuen Punkt, keine rückwirkende Umdeutung | §5.32 |
| D-33 | Sichere Entkopplung bei Archivierung und Löschung | §5.33 |
| D-34 | Zwei auswählbare PDF-Fassungen innerhalb des bestehenden Exports | §5.34 |
| D-35 | Freie Unterrichtsnotizen standardmäßig normal; „Nur für mich“ ausdrücklich privat | §5.35 |
| D-36 | Kartenbezogene Einstellung „Aufgaben verwenden“; Kopplung hat Vorrang | §5.36 |

**Normativer Status:** Die Entscheidungen `D-01` bis `D-36` in Abschnitt 5 sind die verbindlichen fachlichen Regeln. Die Invarianten `I-01` bis `I-29` in Abschnitt 6.3 sind deren verbindliche, abgeleitete Konsistenzbedingungen und keine eigenständigen Zusatzentscheidungen. D- und I-Regeln müssen widerspruchsfrei sein; bei jeder fachlichen Änderung werden betroffene Invarianten im selben Schritt angepasst. Es bleiben keine konkurrierenden Fassungen zurück. Beispiele und Akzeptanzfälle prüfen diese Regeln, ohne neue zu schaffen. `F-01` ist durch `D-35` entschieden. `O-13` ist die aus D-33 folgende technische Architekturfrage. `O-14`, `O-16` (mit der Teilfrage `O-16a`) und `O-17` sind die am 08.12.2026 aus der kartenbezogenen D-36 entstandenen Detailfragen; `O-16`/`O-16a` und `O-17` sind am 15.12.2026 entschieden, `O-14` ist offen. `O-18` ist historisch; die frühere Variante A ist durch die Vereinfachungsentscheidung aufgehoben. Das sind keine offenen Grundsatzfragen zur Kartenbezogenheit oder zum Kopplungsvorrang.

## 2. Motivation und pädagogischer Zweck

Qupil soll die tatsächliche Arbeit im Musikunterricht ohne doppelte Eingaben dokumentieren. Derselbe fachliche Zusammenhang dient drei Zeitperspektiven:

- **Vor der Stunde:** Was möchte die Lehrkraft vorbereiten oder behandeln?
- **In und nach der Stunde:** Was wurde notiert, geändert, erledigt oder für die weitere Arbeit vorgesehen?
- **Zwischen den Stunden:** Was übt der Schüler, und welche Rückmeldung gehört zur gerade geltenden Übephase?

Kleine, rasch erledigte Arbeitsaufträge und lange Erarbeitungsphasen müssen gleichermaßen möglich sein. Der Verlauf entsteht aus der ohnehin geleisteten Arbeit und soll für Lehrkraft, Dokumentation und Archiv belastbar sein. Zugleich darf die erweiterte Aufgaben- und Verlaufsführung die bislang einfache Notizführung nicht verdrängen.

## 3. Geltungsbereich und Nicht-Ziele

### Geltungsbereich

Das Konzept gilt für Lehrer-App, Schüler-App, getrennte Unterrichtsbereiche und Unterrichtskarten, Unterrichtsnotizen, Vorbereitung und Planung, Aufgaben, Werke, Erinnerungen, Einzel- und Gruppenunterricht, Synchronisation, Verlauf, Archivierung, Kopplungsentzug sowie Schülerarchiv und PDF-Ausgabe. Es beschreibt fachliche Entitäten, Beziehungen, Invarianten und prüfbare Beispiele.

### Nicht-Ziele

- Keine Festlegung von Tabellen, Klassen, Datenbankmigrationen oder Sync-Feldern.
- Keine Festlegung von Snapshot-, Ereignis- oder Versions-speicherung.
- Keine neue Exportoberfläche, kein zweiter konkurrierender Exportknopf, keine Statistikseite, Prozentanzeige oder Pflicht zur Aufgaben- beziehungsweise Schüler-App-Nutzung. Die zwei PDF-Fassungen nach D-34 bleiben Teil der bestehenden Archivfunktion.
- Keine Festlegung der konkreten UI, Speicherung oder Filtertechnik für die Markierung „Nur für mich“; diese bleibt `O-01` und `O-11`.
- Keine zusätzliche Lesebestätigung und keine automatische Erkennung von Werken aus freiem Aufgabentext.
- Keine detaillierte Auswahl von UI-Komponenten, Gesten, Symbolen oder Bildschirmlayouts.
- Keine Rekonstruktion nie gespeicherter oder bereits unwiederbringlich überschriebener historischer Aufgabenstände.
- Keine Festlegung der technischen Entkopplungs-, Wiederholungs- oder Löschmechanik; diese bleibt Architekturplanung (`O-13`).
- Keine Implementierungs- oder Release-Reihenfolge.

## 4. Begriffe

| Begriff | Verbindliche Bedeutung |
|---|---|
| **Hauptaufgabe** | Das über eine oder mehrere Stunden bestehende Vorhaben eines Schülers oder einer Gruppe. Sichtbar wird „Aufgabe“ beziehungsweise „Hauptaufgabe“ verwendet. |
| **Punkt** | Ein konkreter Bestandteil einer Hauptaufgabe, zum Beispiel ein Übeziel, Hinweis oder eine private Erinnerung. Sichtbare Bezeichnung: **„Punkte“**; intern darf „Unterpunkt“ verwendet werden. |
| **Konkrete Unterrichtsstunde / Stunde** | Ein einzelnes geplantes oder tatsächlich gehaltenes Unterrichtsereignis mit eigener Identität. Nicht identisch mit einer wiederkehrenden Unterrichtszeit. |
| **Vorbereitung** | Der lehrerseitige Entwurf und die freie private Vorbereitung einer konkreten Stunde. Die Vorbereitung selbst wird nicht an Schüler übertragen. |
| **Privat** | Dauerhaft nur für die Lehrkraft bestimmt. Privatheit ist keine vorläufige Entwurfs- oder Planungseigenschaft. Freie Unterrichtsnotizen sind nicht allein durch ihre Existenz privat; ihre Einordnung folgt D-35. |
| **„Nur für mich“** | Bewusste Kennzeichnung einer freien Unterrichtsnotiz oder eines dafür geeigneten Textbereichs als privat. Solche Inhalte erscheinen nur in der PDF-Privatfassung, nicht in der Standardfassung. |
| **Unveröffentlicht** | Für Schüler vorgesehen, aber noch nicht in deren aktuellen Aufgabenstand freigegeben. |
| **Unterrichtsbereich** | Die fachliche Zuordnung eines Schülers zu einer Lehrkraft, einem Fach beziehungsweise Instrument und einer Unterrichtsform (Einzel, Gruppe, Ensemble); bei Gruppen gehört die konkrete Gruppe dazu. Unterschiedliche Lehrkräfte, Fächer/Instrumente, Unterrichtsformen oder Gruppen bilden unterschiedliche Bereiche. Ein Bereich kann mehrere Unterrichtskarten enthalten. |
| **Unterrichtskarte** | Die eigenständige Zuordnung eines oder mehrerer bewusst verbundener Unterrichtstermine innerhalb eines Unterrichtsbereichs. Eine Karte besitzt ihre eigenen Werke beziehungsweise Werkbezüge, Aufgaben, Punkte, Übephasen, Rückmeldungen und historischen Stunden. Ohne Verbindung bleibt jeder Termin eine eigene Karte; unterschiedliche Bereiche oder Gruppen werden niemals zu einer Karte vermischt. |
| **Veröffentlichter Aufgabenstand / Vergabe** | Der einem Schüler tatsächlich zur Verfügung gestellte Stand von Hauptaufgaben und Punkten einer Unterrichtskarte einschließlich Inhalt, Zustand und Reihenfolge. |
| **Übephase** | Der bei aktiver Aufgabenführung durch eine tatsächlich abgeschlossene Stunde der zugehörigen Unterrichtskarte begründete Zeitraum, zu dem der aktuell veröffentlichte Aufgabenstand und die zugehörige Rückmeldungsrunde gehören. Bei ruhender Aufgabenführung entsteht keine neue Übephase. Eine Kalenderwoche ist dafür keine Identität. |
| **Rückmeldungsrunde** | Die Zuordnung der Schüler-Rückmeldungen einer Hauptaufgabe zu einer bestimmten Übephase. |
| **„Geübt“ / „Klappt“** | Die vorhandenen Rückmeldungen zur gesamten Übe-Hauptaufgabe in einer Übephase, nicht zu einzelnen Punkten. |
| **Erledigt-Häkchen** | Kennzeichnet an einem Punkt, dass dieser erledigt ist oder nicht weiterverfolgt wird. Es ist weder „dran“ noch Schüler-Feedback. |
| **„dran“** | Die Absicht der Lehrkraft, einen Punkt im Unterricht zu besprechen oder zu bearbeiten. |
| **Werk** | Der eigenständige musikalische Eintrag, der optional mit einer Hauptaufgabe verknüpft werden kann. |
| **Verlauf / Historie** | Die nachvollziehbare Entwicklung tatsächlicher Stunden, veröffentlichter Aufgabenstände, Rückmeldungen und späterer Korrekturen, getrennt nach Unterrichtskarte. |
| **Aufgabenverfügbarkeit** | Abgeleitete Sichtbarkeit der Aufgabenoberfläche für einen Schüler auf einer Unterrichtskarte: `card.tasksEnabled || isCoupled(studentId)`. Bei einem gekoppelten Schüler ist sie auf allen Karten immer gegeben; bei einem nicht gekoppelten Schüler folgt sie der Karteneinstellung. Sie ist kein Aufgaben-, Veröffentlichungs- oder Datenzustand. |
| **Aufgabenführung** | Die künftige Aufgabenfortschreibung bei einem ausdrücklichen Stundenabschluss: neue Aufgabenveröffentlichung, neue Übephase und neue Rückmeldungsrunde nach D-10, D-11, D-26 und D-31. Sie ist von der Aufgabenoberfläche und vom echten Aufgabenstatus zu unterscheiden (D-10, D-11, D-26, D-31, D-36). |
| **Ruhende Aufgabenführung / kartenbezogene Aussetzung** | Abgeleiteter Zustand bei gespeicherter Karteneinstellung **Aus** und nicht gekoppeltem Schüler: Aufgabenoberfläche ausgeblendet, künftige Aufgabenführung ausgesetzt. Keine neue Veröffentlichung, Übephase oder Rückmeldungsrunde; kein automatisches Pausieren; kein fünfter Aufgabenstatus; bestehende Daten und echte Status bleiben unverändert. Kopplung überstimmt die Aussetzung (D-10, D-11, D-26, D-31, D-36). |
| **Schülerarchiv** | Die vorhandene Archivfunktion einschließlich PDF-Ausgabe, die künftig auch den verfügbaren Aufgaben- und Rückmeldungsverlauf bewahren muss. Die PDF-Ausgabe bietet eine Standardfassung ohne ausdrücklich private Notizen, aber mit normalen freien Unterrichtsnotizen, und eine ausdrücklich wählbare Privatfassung. Ältere unmarkierte Notizen können beiläufige Erwähnungen anderer Schüler enthalten; der Export weist auf dieses Risiko hin. |
| **Entkopplung ausstehend** | Zustand nach nachweisbar erfolgreicher Archivierung, wenn die serverseitige Schüler-App-Freigabe noch nicht sicher aufgehoben werden konnte. Der Schüler wird nicht endgültig gelöscht; die Entkopplung wird bei verfügbarer Serververbindung wiederholt. |

## 5. Verbindliche Anforderungen

### 5.1 D-01 – Oberstes Prinzip: einfache Unterrichtsnotiz-App

**Status: beschlossen.** Qupil muss vollständig als einfaches, minimalistisches Werkzeug für Unterrichtsnotizen nutzbar bleiben. Eine Lehrkraft kann freie Unterrichtsnotizen und vorhandene Notizblöcke verwenden, frei vorbereiten, Werke ohne Aufgaben verwalten, ohne gekoppelte Schüler-App unterrichten, Aufgaben vollständig ignorieren und bestehende Erinnerungen sowie weitere Funktionen weiterverwenden.

Dafür sind weder eine Aufgabe, eine Kopplung, eine Vergabe noch ein zusätzlicher Stundenabschluss erforderlich. Es gibt keinen verpflichtenden „Einfach-Modus“. Erweiterte Funktionen erscheinen kontextbezogen dort, wo sie benötigt werden; Datenmodellkomplexität darf nicht automatisch zu einer komplexen Oberfläche führen. Pflichtschritte, konkurrierende Hauptaktionen und unnötige Dialoge sind zu vermeiden. Die einfache Notizführung bleibt auch bei ruhender Aufgabenführung und bei bestehender Kopplung ohne tatsächliche Aufgabe möglich.

Drei gleichrangige zentrale Prüfpersonen:

- **Paul:** ausschließlich Unterrichtsnotizen; Qupil muss sich für ihn so einfach wie bisher anfühlen.
- **Jonas:** dauerhaft Aufgaben, Punkte, Rückmeldungen, Vorbereitung und Historie; diese müssen ohne umständliches Suchen erreichbar sein.
- **Gemischt arbeitende Lehrkraft:** verwendet beide Arbeitsweisen dauerhaft nebeneinander, je Unterrichtskarte unterschiedlich. Das ist kein Sonderfall; einfache Karten dürfen nicht durch das Aufgabenmodul verkompliziert werden und Aufgabenkarten nicht durch die einfache Darstellung ihre Funktion verlieren.

### 5.2 D-02 – Dauerhafte Hauptaufgaben

**Status: beschlossen.** Eine Hauptaufgabe besitzt eine stabile Identität und bleibt über Stunden hinweg bestehen. Ihre Zustände sind **geplant**, **aktiv**, **pausiert** und **abgeschlossen**; die Lehrkraft steuert sie bewusst.

- Eine pausierte Aufgabe wird unter derselben Identität wieder aufgenommen. Punkte und deren Zustände bleiben erhalten.
- Eine abgeschlossene Aufgabe wird nicht wieder in dieselbe Erarbeitungsphase zurückverwandelt. Eine spätere längere Beschäftigung mit demselben Werk kann eine neue, mit demselben Werk verknüpfte Hauptaufgabe sein.
- Hauptaufgaben können ohne Werk bestehen.
- Jede Hauptaufgabe gehört fachlich zu genau einer Unterrichtskarte; die Karte liegt in einem Unterrichtsbereich. Die Zuordnung folgt D-30.
- Die Lehrkraft legt die Reihenfolge aktiver Hauptaufgaben fest.
- Langfristige Vorhaben können ohne Werk und ohne festes Datum geplant werden. Eine optionale Zeitangabe oder Notiz aktiviert oder veröffentlicht sie nicht automatisch.
- Das Abhaken aller Punkte schließt die Hauptaufgabe nicht automatisch ab.

### 5.3 D-03 – Punkte innerhalb einer Hauptaufgabe

**Status: beschlossen.** Jeder Punkt besitzt eine eigene stabile Identität, die weder von seinem Text noch von seiner Position abhängt. Die Lehrkraft kann Punkte hinzufügen, textlich korrigieren, sortieren und einzeln abhaken. Jedes Häkchen kann einzeln gesetzt und wieder entfernt werden. Eine fachliche Weiterentwicklung des Übeauftrags ist keine Textkorrektur, sondern folgt D-32.

Ein Häkchen bedeutet **tatsächlich erledigt oder nicht mehr weiterverfolgt**. „Im Unterricht besprochen“ erzeugt kein automatisches Häkchen. Punkte können konkrete Übeziele, Hinweise oder private Erinnerungen sein. Die vorgegebene Reihenfolge gilt auch in der Schüler-App. Umordnen erzeugt weder neue Identitäten noch einen Reset von Häkchen oder Rückmeldungen. Eine inhaltliche Weiterentwicklung wird als neuer Punkt angelegt und folgt D-32; der alte Punkt wird nicht rückwirkend umgedeutet.

Eine Funktion **„Alle abhaken“ ist ausdrücklich verworfen**. Einzelne Punkte und die gesamte Hauptaufgabe bleiben unterschiedliche Abschlussebenen. Bei Gruppen gilt D-12 für individuelle Punkt-Häkchen und Abweichungen.

### 5.4 D-04 – Private Hauptaufgaben und private Punkte

**Status: beschlossen.** Privatheit ist eine eigene Eigenschaft und nicht gleichbedeutend mit „geplant“ oder „noch nicht veröffentlicht“. Möglich sind:

- vollständig private Hauptaufgaben in jedem der vier Zustände;
- einzelne private Punkte in einer ansonsten schülersichtbaren Hauptaufgabe;
- für Schüler vorgesehene, aber in einem offenen Unterrichtsentwurf noch unveröffentlichte Inhalte.

Ausdrücklich lehrerprivate Inhalte dürfen **nicht als Schülerdaten synchronisiert werden**; ein bloßes Ausblenden in der Schüleroberfläche genügt nicht. Bei einer privaten Hauptaufgabe sind alle ihre Punkte ebenfalls privat.

Geplante Aufgaben und noch nicht veröffentlichte Entwürfe werden ebenfalls nicht als neue aktuelle Schülerdaten übertragen; der zuletzt tatsächlich freigegebene Schülerstand bleibt davon unberührt. Diese Übertragungssperre folgt aus ihrer Planung beziehungsweise fehlenden Freigabe, nicht aus Privatheit.

Wird eine private Hauptaufgabe auf schülersichtbar umgestellt, ist eine kleine bewusste Prüfung der enthaltenen Punkte erforderlich: Welche werden veröffentlicht, welche bleiben privat? Historische ausdrücklich private Lehrernotizen dürfen dadurch nicht nachträglich veröffentlicht werden.

Es gibt keinen zusätzlichen dauerhaft gespeicherten privaten Notiztyp an jeder Aufgabe oder jedem Punkt. Aufgabenbezogene private Gedanken sind private Punkte; freie Gedanken gehören in Unterrichtsnotiz oder Vorbereitung. Für freie Unterrichtsnotizen gilt die eigenständige Einordnung nach D-35: Sie sind standardmäßig normal und werden erst durch eine bewusste Markierung „Nur für mich“ privat. Lehrerinterne Vorbereitungstexte bleiben unabhängig davon privat.

### 5.5 D-05 – Neue Punkte während der Vorbereitung

**Status: beschlossen.** Neue Punkte in der Vorbereitung sind standardmäßig für die spätere Schüleransicht vorgesehen, bleiben aber bis zu ihrer Veröffentlichung durch einen ausdrücklichen Abschluss bei aktiver Aufgabenführung unveröffentlicht. Das Schloss kennzeichnet ausschließlich bewusst dauerhaft private Inhalte.

Eine unveröffentlichte Vorbereitung wird dadurch nicht zur privaten Aufgabe. Die Probierstand-Regel **„Vorbereitung automatisch mit Schloss“ ist als Zielvorgabe verworfen**. Für die Fortführung eines bestehenden Übeauftrags durch einen neuen Punkt gilt zusätzlich D-32.

### 5.6 D-06 – Konkrete Unterrichtsstunde

**Status: beschlossen.** Eine konkrete Stunde besitzt eine stabile Identität unabhängig von ihrem Datum. Sie gehört zu genau einer Unterrichtskarte und damit zu einem Unterrichtsbereich. Sie kann vorbereitet, begonnen, zwischengespeichert, wieder geöffnet und später abgeschlossen werden.

- Eine Terminverschiebung oder Datumskorrektur erhält Identität, Unterrichtskarte, Unterrichtsbereich und Vorbereitung und erzeugt weder allein eine neue Stunde noch eine neue Übephase.
- Zwei tatsächlich stattfindende Stunden desselben Schülers am selben Tag bleiben getrennt dokumentierbar. *Umsetzung (Nutzerentscheidung 20.12.2026):* Ist die Stunde des Tages schon abgeschlossen, fragt „+ Stunde“, ob diese Stunde angesehen oder eine weitere angelegt wird; die weitere Stunde hat eigene Notiz und eigenen Abschluss, und ihr Abschluss beginnt bei aktiver Aufgabenführung eine neue Übephase (Rückmeldungen vom selben Tag werden dann zurückgesetzt; bewusst in Kauf genommen). Gebaut direkt nach dem Merge von PR #29 zusammen mit Variante C (OP-59).
- Eine ausgefallene Stunde erzeugt weder automatisch eine abgeschlossene Stunde noch eine neue Rückmeldungsrunde.
- Eine wiederkehrende Unterrichtszeit und eine konkrete Einzelstunde sind unterschiedliche fachliche Begriffe.

### 5.7 D-07 – Unterricht an mehreren Wochentagen

**Status: beschlossen.** Zwei Termine desselben Unterrichtsbereichs können nach D-30 auf Wunsch zu einer Unterrichtskarte verbunden werden; ohne Verbindung bleiben sie eigenständige Karten. Die Verbindung ist nur innerhalb desselben Bereichs zulässig; unterschiedliche Lehrkräfte, Fächer/Instrumente, Unterrichtsformen oder Gruppen werden nicht vermischt. Eine verbundene Karte verwendet gemeinsame Aufgaben, Werke beziehungsweise Werkbezüge und sonstige schülerbezogene Informationen ohne unnötige Kopien. Das Zusammenfassen darf keine Aufgaben duplizieren und keine historischen Stände verlieren.

Jede tatsächlich gehaltene Stunde bleibt dennoch ein eigenes Ereignis mit eigener Notiz, Vorbereitung und Historie. Nur die zugehörige Karte wird durch den Abschluss in ihrer Übephase fortgeschrieben, soweit die Aufgabenführung nach D-36 aktiv ist; andere Karten bleiben unberührt, auch wenn sie demselben Bereich angehören. Das bestehende Verbinden und Trennen mehrerer Unterrichtstage muss erhalten bleiben.

### 5.8 D-08 – Vorbereitung

**Status: beschlossen; am 08.12.2026 durch die Vereinfachungsentscheidung präzisiert.** Die Vorbereitung kann freie Notizen, Verweise auf laufende Hauptaufgaben, gewünschte Punkte, „dran“-Markierungen sowie neue noch unveröffentlichte Aufgaben oder Punkte enthalten. Sie ist auch ohne jede Aufgabenverwendung vollständig nutzbar.

Die Vorbereitung selbst bleibt vollständig auf der Lehrerseite und wird nicht automatisch in die Schüler-App übertragen. Darin als später schülersichtbar vorgesehene Inhalte bleiben bis zur Veröffentlichung nach D-05 Entwürfe; die Vorbereitung wird dadurch nicht zu Schülerdaten. Ihr Speichern erzeugt keine Rückmeldungsrunde.

Die alte Schülerkarte **„Vorbereitet für …“ ist nicht das Zielverhalten**. Eine ausgefallene Stunde lässt den Plan einen Plan; sie veröffentlicht ihn nicht.

Auch in einer tatsächlich stattgefundenen Stunde bleibt eine lediglich vorbereitete geplante Aufgabe geplant und unveröffentlicht, wenn die Lehrkraft sie nicht tatsächlich als aktuelle Arbeit vergibt – etwa weil die Zeit nicht reicht. Bloßes Auswählen, „dran“ oder der Stundenabschluss allein aktiviert sie nicht. Ein Hinweis in der Vorbereitung, etwa „Tonleiter eventuell pausieren“, ist ein freier privater Text und kein maschinenlesbarer Statusauftrag. Eine Statusänderung wird erst durch eine bewusste Aufgabenbearbeitung wirksam; Vorbereiten, Speichern der Vorbereitung, „dran“ oder ein Hinweistext allein ändern keinen Status.

Die genaue Entwurfs- und Statuslogik der Vorbereitung regelt D-27; die Integration der bisherigen freien Planung regelt D-28.

### 5.9 D-09 – „dran“-Markierungen

**Status: beschlossen.** „dran“ kennzeichnet die Absicht, einen Punkt im Unterricht zu besprechen oder zu bearbeiten. Die Markierung ist vom Erledigt-Häkchen unabhängig.

Wird ein so markierter Punkt nicht behandelt, bleibt die Markierung bestehen, bis die Lehrkraft sie selbst entfernt – auch über einen Stundenabschluss hinweg. Es gibt keine verpflichtende Aufräum- oder Bestätigungsmaske am Stundenende. „dran“, Auswahl und Anzeige sind keine Statusänderung im Sinne von D-31. *(Umsetzung: Seit dem PR nach PR #29 (OP-60) steht die Markierung über den Abschluss hinweg. Mit „geschafft“ verschwindet sie und ist wieder da, wenn „geschafft“ zurückgenommen wird; Entscheidung des Nutzers am 22.12.2026.)*

### 5.10 D-10 – Speichern und Stunde abschließen

**Status: beschlossen; am 08.12.2026 um die ruhende Aufgabenführung ergänzt und durch die Vereinfachungsentscheidung präzisiert.** Für den verwendeten Aufgaben- und Stundenablauf gibt es zwei klar unterscheidbare Aktionen:

**Speichern**

- sichert den aktuellen Entwurf und erlaubt späteres Weiterarbeiten;
- veröffentlicht keine neuen Aufgabenstände;
- startet keine neue Rückmeldungsrunde.

**Stunde abschließen**

- bezeichnet den bewussten Abschluss einer tatsächlich gehaltenen Stunde;
- berücksichtigt die bis zum Abschluss bewusst getroffenen Statusentscheidungen nach D-31;
- veröffentlicht den dafür vorgesehenen aktuellen Aufgabenstand, soweit die Aufgabenführung nach D-36 aktiv ist;
- sichert den zugehörigen historischen Stand der Stunde; Aufgabenstände nur bei aktiver Aufgabenführung;
- beginnt genau einmal die nächste Rückmeldungsrunde, soweit die Aufgabenführung nach D-36 aktiv ist: bei einer Einzelstunde nach D-11, bei einer Gruppenstunde nach D-26.

Eine Stunde darf mehrfach gespeichert, abgeschlossen und später wieder geöffnet werden. Wiederholtes Anklicken, Wiederöffnen oder Korrigieren darf weder eine eigenständige neue Veröffentlichung noch zusätzliche Rückmeldungsrunden oder einen zweiten Feedback-Reset erzeugen. Eine nicht abgeschlossene Stunde wird nicht automatisch abgeschlossen; ein dezenter Hinweis auf einen offenbar vergessenen Abschluss ist zulässig. Die Einstellung „Aufgaben verwenden“ nach D-36 ändert die Bedeutung von „Speichern“ nicht: Auch bei eingeschalteter Aufgabenoberfläche veröffentlicht „Speichern“ keine Aufgaben. Bei Karte **Aus** und nicht gekoppeltem Schüler bleibt „Stunde abschließen“ als Abschluss der tatsächlichen Stunde möglich, erzeugt aber keine Aufgabenveröffentlichung, keine Aufgaben-Übephase und keine Rückmeldungsrunde; eine zusätzliche Warnung oder Bestätigung ist dafür nicht erforderlich. *(Umsetzung nach Variante 3A, Nutzerentscheidung 17.12.2026: Bei ausgeschalteter Aufgabenoberfläche hat das Notizfenster keinen Knopf „Stunde abschließen“; die Stunde ist mit dem Speichern der datierten Notiz dokumentiert, D-28.)* Bei Karte **Ein** oder bestehender Kopplung gelten D-11 und D-26 unverändert. Für reine Notizführung gilt ausdrücklich D-28: Das Speichern einer Unterrichtsnotiz genügt ohne zusätzliche Abschlusspflicht und erzeugt sofort den datierten Notizverlauf; das Speichern einer freien Planung bleibt ein interner Vorbereitungsentwurf.

### 5.11 D-11 – Rückmeldungsrunden und Übephasen

**Status: beschlossen; am 08.12.2026 um die ruhende Aufgabenführung ergänzt und durch die Vereinfachungsentscheidung präzisiert.** „Geübt“ und „Klappt“ gehören zur Hauptaufgabe und zur jeweiligen Übephase, nicht zu einzelnen Punkten.

**Nach jeder tatsächlich abgeschlossenen Einzelstunde beginnt für alle aktiven, schülersichtbaren Hauptaufgaben der zugehörigen Unterrichtskarte eine neue Übephase, soweit die Aufgabenführung nach D-36 aktiv ist.** Das gilt auch für weiterlaufende Aufgaben dieser Karte, die in dieser Stunde nicht ausdrücklich besprochen wurden. Andere Unterrichtskarten bleiben unberührt, auch wenn sie demselben Unterrichtsbereich angehören. Für Gruppenstunden gilt ausschließlich die Zuordnung zur zugehörigen Gruppenkarte nach D-26; unabhängige Aufgaben aus dem Einzelunterricht und andere Karten bleiben unberührt. Frühere Rückmeldungen bleiben historisch erhalten.

**Ruhende Aufgabenführung:** Bei gespeicherter Karteneinstellung **Aus** und nicht gekoppeltem Schüler entsteht beim ausdrücklichen Stundenabschluss keine neue Aufgaben-Übephase. *(Umsetzung nach Variante 3A, Nutzerentscheidung 17.12.2026: Bei einer Karte, deren Aufgabenoberfläche aus ist, hat das Notizfenster keinen Knopf „Stunde abschließen“; die Stunde ist mit dem Speichern der datierten Notiz dokumentiert, D-28.)* Bestehende Aufgaben werden dadurch nicht automatisch pausiert; ihr echter Status bleibt erhalten. Ausgefallene Übephasen werden nicht rückwirkend nachgeholt. Bei gekoppelten Schülern bleibt die Aufgabenführung auch bei Karte **Aus** aktiv.

Welche Aufgaben aktiv und schülersichtbar sind, wird nach D-31 erst nach den bewusst getroffenen Statusentscheidungen ermittelt. Eine dabei pausierte oder abgeschlossene Aufgabe erhält keine neue Übephase; eine ausdrücklich wieder aufgenommene aktive Aufgabe erhält eine.

Keine neue Runde entsteht durch:

- Entwürfe, bloßes Speichern oder Vorbereiten;
- Verschieben, Datumsänderung oder Korrigieren;
- Umordnen oder Synchronisation;
- einen ausgefallenen individuellen Unterrichtstermin;
- nachträgliche Korrekturen nach D-13;
- erneutes Öffnen oder Korrigieren einer bereits abgeschlossenen Stunde.

Soweit Hauptaufgaben nach den Statusänderungen nach D-31 geplant, pausiert oder vollständig privat bleiben, erhalten sie keine neue Schüler-Rückmeldungsrunde. Punkt-Häkchen bleiben von „Geübt“ und „Klappt“ unabhängig. Zwei tatsächlich abgeschlossene Einzelstunden in einer Kalenderwoche erzeugen daher zwei Übephasen; die Kalenderwoche ist weder fachliche noch technische Pflichtidentität.

Bei einmaligen Erledigungsaufgaben bleibt der vorhandene eigenständige Schüler-Haken anstelle der beiden Übe-Rückmeldungen erhalten. Er ist weder ein Lehrerhaken an einem Punkt noch eine neue Feedbackform.

### 5.12 D-12 – Gruppenunterricht und Abwesenheit

**Status: beschlossen.** Eine gemeinsame Hauptaufgabe kann mehreren Mitgliedern innerhalb der zugehörigen Gruppenkarte vergeben werden. Jedes Mitglied besitzt eigene Rückmeldungen, Punkt-Häkchen, individuelle Stände und gegebenenfalls gezielte Abweichungen. „Individuelle Stände“ sind keine zusätzlichen Fortschrittsstufen im Sinne von D-19. Gruppenweite Bearbeitung und individuelle Anpassung müssen unterscheidbar bleiben.

Beim Abschluss einer tatsächlich stattgefundenen Gruppenstunde erhalten auch abwesende Mitglieder die in der zugehörigen Gruppenkarte gemeinsam neu vergebenen Aufgaben, soweit ihre Aufgabenführung nach D-36 aktiv ist. **Beispiel:** Emma fehlt, erhält aber die neuen gemeinsamen Aufgaben, damit die Gruppe anschließend zusammen weiterarbeiten kann. Abwesenheit ist von der gemeinsamen Aufgabenvergabe getrennt und von einem ausgefallenen Einzelunterricht zu unterscheiden. Umfang und Auslösung der neuen Übephase einschließlich individuell angepasster Kopien regelt D-26.

### 5.13 D-13 – Historie und nachträgliche Korrekturen

**Status: beschlossen.** Der Verlauf muss die **verfügbaren dokumentierten** historischen Aufgabenstände rekonstruierbar machen:

- welche Stunde tatsächlich stattgefunden hat;
- welche Hauptaufgaben und Punkte damals in welcher Reihenfolge und mit welchem Inhalt ausgegeben wurden;
- welcher Aufgabenstatus, Punktestand und welche einzelnen Häkchen damals galten;
- welche Rückmeldungen zu welcher Übephase eingingen;
- welche späteren Korrekturen mit welchem tatsächlichen Änderungszeitpunkt vorgenommen wurden.

Nicht dokumentierte oder bereits vor der Umstellung unwiederbringlich überschriebene Stände werden **nicht erfunden**. Alte Aufgabenstände dürfen nicht stillschweigend durch heutige Texte, Status, Reihenfolgen, Häkchen oder Rückmeldungen überschrieben werden. Auch Pausieren, Wiederaufnehmen, Abschließen, Zurückziehen oder Löschen ganzer Aufgaben darf frühere historische Stände nicht beseitigen. „Weiter“ bedeutet nur, dass eine Aufgabe weiterläuft, nicht dass sie in einer bestimmten Stunde besprochen oder geprüft wurde.

Nach einem Abschluss sind nachvollziehbare Korrekturen möglich:

- Tippfehler und andere Dokumentationsfehler berichtigen;
- falsch gesetzte Häkchen berichtigen;
- einen tatsächlich in der Stunde vergebenen, aber versehentlich nicht dokumentierten Punkt oder eine entsprechende ganze Aufgabe nachtragen;
- einen irrtümlich ausgegebenen Punkt oder eine entsprechende Aufgabe zurückziehen.

Eine inhaltliche Weiterentwicklung ist **kein Nachtrag**, sondern ein neuer Punkt nach D-32. Eine später erst entstandene neue Aufgabenidee ist ausdrücklich **kein Nachtrag** und darf nicht nachträglich als angeblich vergessener Unterrichtsinhalt veröffentlicht werden. Für echte Nachträge gilt weder eine künstliche Frist noch eine Pflicht, frühere Vorbereitungseinträge als Beweis vorzulegen. Maßgeblich ist die tatsächlich erfolgte Vergabe in der abgeschlossenen Stunde, nicht das Vorhandensein eines alten Entwurfs. Es wird keine zusätzliche Beweispflicht eingeführt.

Jede Korrektur bewahrt den verfügbaren dokumentierten Originalstand und ihren tatsächlichen Änderungszeitpunkt. Sie kann den aktuellen Schülerstand aktualisieren, erzeugt aber keine neue Übephase und keinen zweiten Feedback-Reset; künftige Änderungen dürfen dabei nicht verloren gehen. Erneutes Öffnen oder Korrigieren einer abgeschlossenen Stunde darf außerdem weder eine zweite neue Vergabe noch einen zusätzlichen Übephasen-Reset auslösen; für erstmalige neue Vergaben gilt ausschließlich D-25. Das Entfernen oder Zurückziehen einzelner Punkte und ganzer Aufgaben erhält ebenfalls die historischen Originalstände.

Für die lesbare Verlaufssicht dürfen unverändert weiterlaufende Punkte zusammengefasst werden; damit darf kein tatsächlicher Änderungs- oder Veröffentlichungszeitpunkt verloren gehen. Eine Lesebestätigung ist nicht erforderlich. Die Speicherungsstrategie bleibt `O-03`.

### 5.14 D-14 – Werke und Aufgaben

**Status: beschlossen.** Werke und Aufgaben bleiben fachlich eigenständige Datenobjekte und können jeweils ohne das andere gepflegt werden. Eine Hauptaufgabe kann optional mit einem Werk verknüpft sein; die Verknüpfung kann von beiden Bereichen aus und nachträglich zwischen vorhandenen Einträgen entstehen.

Ein Werk kann im Laufe der Zeit und auch gleichzeitig mehrere Hauptaufgaben in unterschiedlichen Zuständen besitzen. Werk- und Aufgabenstatus werden **nicht zwangsweise gleichgeschaltet**. Eine pausierte Hauptaufgabe wird unter derselben Identität fortgesetzt; eine spätere neue Erarbeitung nach Abschluss kann dagegen eine neue Hauptaufgabe mit demselben Werk verknüpfen, ohne das Werk zu duplizieren.

Gemeinsam verwendete Werkangaben wie Komponist und Werktitel brauchen eine **eindeutige maßgebliche Datenquelle**, sodass keine auseinanderlaufenden Doppelfassungen entstehen. Arbeitsanweisungen und Punkte werden nicht mit dem Werk verschmolzen. Werk und Aufgabe bleiben in ihren Zuständen unabhängig. Die frühere Formel eines „abgestimmten Arbeitszustands“ ist damit präzisiert: gemeinsame Werkangaben werden konsistent aus einer maßgeblichen Quelle geführt; die Zustände von Werk und Aufgabe bleiben eigenständig, ohne automatische Gleichschaltung. Vorspielreife bleibt ein eigenes fachliches Merkmal des Werks und **kein zusätzlicher Aufgabenstatus**. Ein vorspielreifes Werk kann aktiv weitergeübt werden. Die heutige Vorspielreife, bestehende Werkzustände und das Verhalten beim Abschluss eines Vorspiels müssen erhalten bleiben. Eine Werkverknüpfung veröffentlicht weder geplante noch private Lehrerinhalte.

Die technische Abbildung der maßgeblichen Werkangaben, der bestehenden Werkzustände und ihrer Verknüpfung bleibt `O-08`.

### 5.15 D-15 – Schüler-App: „Das läuft“

**Status: beschlossen.** Die Hauptansicht der Schüler-App ist eine nach den Unterrichtskarten nach D-30 gegliederte, durchgehende Liste der aktuell laufenden Hauptaufgaben. Sie wird nicht primär nach früheren Ausgabedaten gruppiert; die Lehrkraft bestimmt die Reihenfolge innerhalb der jeweiligen Karte.

Der Schüler erkennt, was auf welcher Unterrichtskarte läuft, welche Punkte dazugehören, was erledigt ist und welche Rückmeldung zur aktuellen Übephase gehört. Aufgaben, Punkte, Rückmeldungen und Verlauf verschiedener Karten werden nicht vermischt. Geplante und private Inhalte werden weder angezeigt noch nach D-04 übertragen. Pausierte, abgeschlossene und zurückliegende Inhalte dürfen unaufdringlich und nachrangig auffindbar sein, ohne die laufenden Aufgaben zu verdrängen. Die konkrete Detailgestaltung gehört zu `O-11`.

### 5.16 D-16 – Laufende Aufgaben beim Öffnen einer Stunde

**Status: beschlossen.** Soweit die Aufgabenoberfläche nach D-36 verfügbar ist, sind beim Öffnen einer Stunde die laufenden Aufgaben der zugehörigen Unterrichtskarte sofort sichtbar und erreichbar. Aufgaben anderer Unterrichtskarten werden nicht eingeblendet, auch wenn sie demselben Unterrichtsbereich angehören. Eingabefelder für neue Aufgaben oder Punkte bleiben leer. Bestehende Aufgaben werden weder unnötig dupliziert noch automatisch als „heute besprochen“ markiert.

Die Lehrkraft kann laufende Aufgaben direkt bearbeiten, erweitern oder abschließen. Die frühere Leeres-Blatt-Idee mit ausdrücklicher Übernahme wird dadurch ersetzt. Bei Paul ohne Aufgaben steht die freie Notiz im Vordergrund.

### 5.17 D-17 – Zwei Haupteinstiege

**Status: beschlossen.** Die Hauptbedienung verwendet **„+ Stunde“** und **„Vorbereiten“**:

- „+ Stunde“ öffnet die vertraute freie Unterrichtsnotiz und, soweit die Aufgabenverfügbarkeit nach D-36 gegeben ist, bei Bedarf die Aufgaben. Das Notizfeld ist **immer leer**; die freie Vorbereitung wird nicht von selbst übernommen (präzisiert am 20.12.2026, Variante C). Bestätigt am 20.12.2026: Eine am selben Tag schon gespeicherte, noch nicht abgeschlossene Stunde öffnet weiter zum Weiterarbeiten mit ihrer Notiz (dieselbe Stunde, D-06, D-10; OP-58); „leer“ heißt, die Vorbereitung kommt nicht von selbst hinein.
- „Vorbereiten“ öffnet die private Vorbereitung.
- Wer auf der Vorbereitung aufbauen will, wählt sie an ihrer Karte an: bei verfügbarer Aufgabenoberfläche **„Stunde daraus machen“** (öffnet das Stundenfenster mit dem übernommenen Vorbereitungstext und den „dran“-Markierungen; Speichern und Abschließen wie bei „+ Stunde“), sonst wie bisher **„Notiz daraus machen“** (D-28). In beiden Fällen geht der Weg über „Was war dran?“: Übernommenes ist verbraucht, nicht Übernommenes bleibt Vorbereitung. *Präzisiert am 22.12.2026:* „Was war dran?“ kommt nur bei geschriebenem Text; die ausgewählten Aufgaben kommen von selbst mit und stehen schon auf der Karte, mit aufklappbaren Punkten. Hat die Stunde schon eine Notiz, kommt der Text unten daran. Ist sie abgeschlossen, bietet die Karte „Auf nächste Stunde schieben“.

Notizen, die nach D-28 integrierte bestehende Planung, Aufgabenverwaltung und das vorhandene Kartenmenü müssen sinnvoll integriert und erhalten bleiben. Es gibt weder eine zusätzliche Reihe konkurrierender Hauptaktionen noch eine zweite konkurrierende Planungsfunktion. Platzierung und Umgestaltung vorhandener Funktionen bleiben `O-11`.

### 5.18 D-18 – Unaufdringliche Darstellung der Rückmeldungen

**Status:** beschlossen. Soweit die Aufgabenoberfläche nach D-36 verfügbar ist, zeigt die Lehreransicht an laufenden Aufgaben kompakt die Anzahl offener Punkte, die letzte Rückmeldung und kleine Balken vergangener **Übephasen**. Diese Balken sind **keine Kalenderwochen**; sie dürfen nicht als Wochen beschriftet, skaliert oder verstanden werden. Eine Übephase entsteht bei aktiver Aufgabenführung durch einen Stundenabschluss, nicht durch einen Wochenwechsel.

Es gibt keine unnötigen Statistikseiten oder Prozentwerte. Ohne Rückmeldungen wird nichts Künstliches angezeigt. „Geplant“, „Pausiert“ und „Geschafft“ können standardmäßig eingeklappt sein und dezente Zähler tragen; aktive Aufgaben stehen im Vordergrund.

### 5.19 D-19 – Kein zusätzlicher Fortschrittsstatus

**Status: beschlossen.** Zusätzliche Stufen wie „Anfang“, „Auf gutem Weg“ oder „Fast geschafft“ sind verworfen. Ausreichend sind Aufgabenstatus, Punkte und Häkchen, „Geübt“, „Klappt“ und Rückmeldungsbalken. Auch die „individuellen Stände“ in D-12 sind keine solchen Fortschrittsstufen.

### 5.20 D-20 – Pausenende

**Status: beschlossen; am 08.12.2026 mit D-36 abgeglichen.** Soweit die Aufgabe nach D-36 sichtbar ist, kann nach einem vermerkten Pausenende der dezente Hinweis **„Pause vorbei – Wieder aufnehmen“** erscheinen. Die Aufgabe startet niemals automatisch wieder. Es gibt dafür kein Popup, keinen Ton und keine zusätzliche aktive Erinnerungsfunktion; die Wiederaufnahme ist eine bewusste Lehreraktion.

### 5.21 D-21 – Keine zusätzliche Funktion „Außerdem“

**Status: beschlossen.** Die private Mini-Liste **„Außerdem · nur für mich“** wird nicht als eigenständige neue Funktion übernommen. Die vorhandenen Schüler-Erinnerungen bleiben erhalten und können unaufdringlich in den Stundenablauf eingebunden werden.

Aufgabenbezogene persönliche Erinnerungen können private Punkte sein; allgemeine Gedanken gehören in freie Notiz oder Vorbereitung. Es wird keine konkurrierende neue Erinnerungsdatenstruktur geschaffen.

### 5.22 D-22 – Kein Nutzungstyp-Schalter; Aufgaben und Kopplung sind unabhängig

**Status: beschlossen; der Ausschluss eines Schalters „Aufgaben verwenden“ ist durch D-36 ersetzt; mit der kartenbezogenen D-36 vom 08.12.2026 präzisiert. Die übrigen Aussagen von D-22 bleiben gültig.** Es gibt keine künstliche Umschaltung zwischen Nutzungstypen wie „einfach“ und „erweitert“. Die Einstellung „Aufgaben verwenden“ nach D-36 steuert je Unterrichtskarte die Aufgabenverfügbarkeit und die künftige Aufgabenführung, ist aber keine Typisierung des Schülers, des Bereichs oder der Lehrkraft. Ohne Aufgabenverwendung bleibt die Oberfläche schlicht; bei tatsächlicher Verwendung erscheinen die benötigten Funktionen.

Schüler-App-Kopplung und Aufgabenmodul sind unabhängig: Bei Karteneinstellung „Aufgaben verwenden: Ein“ müssen Aufgaben auch ohne gekoppelte Schüler-App nutzbar sein. Umgekehrt zwingt eine Kopplung das Aufgabenmodul für den gekoppelten Schüler auf allen zugehörigen Karten verfügbar zu machen, unabhängig von der Karteneinstellung; sie veröffentlicht aber keine Aufgabe und startet keine Übephase. **Der frühere Satz, der Probierstand-Schalter „Aufgaben verwenden“ sei als Zielkonzept insgesamt verworfen, ist durch D-36 ersetzt.** Die historische Aussage von D-22 bleibt als frühere Entscheidung nachvollziehbar; maßgeblich für die Einstellung ist §5.36.

### 5.23 D-23 – Bestehendes Schülerarchiv und PDF-Verlauf

**Status: beschlossen; Umfang und Sicherung durch D-29, PDF-Fassungen durch D-34, Notiz-Einordnung durch D-35, Archivunabhängigkeit der Einstellung durch D-36 präzisiert.** Das bestehende Schülerarchiv muss den vollständigen verfügbaren dokumentierten Unterrichtsverlauf bewahren und als PDF ausgeben können – **ohne zusätzliche Exportoberfläche und ohne zweiten Exportknopf**. Die PDF-Ausgabe bietet innerhalb derselben Archivfunktion zwei Fassungen nach D-34: standardmäßig ohne ausdrücklich private Notizen, aber mit normalen freien Unterrichtsnotizen nach D-35; ausdrücklich wählbar mit privaten Notizen. Auch ein Schüler ausschließlich mit Aufgaben und ohne freie Unterrichtsnotizen erhält einen sinnvollen vollständigen Verlauf. Zwei tatsächliche Stunden an verschiedenen Wochentagen bleiben getrennt nachvollziehbar und fallen nicht künstlich zu einer Kalenderwoche zusammen. Die bestehende PDF-Funktion und ihre Inhalte bleiben erhalten; die Fassungsauswahl nach D-34 ersetzt keine Archivinhalte.

Lehrerarchiv und eine zur Weitergabe bestimmte PDF sind hinsichtlich vertraulicher Inhalte zu unterscheiden. Freie Unterrichtsnotizen erscheinen nach D-35 standardmäßig in der PDF-Standardfassung, soweit sie nicht ausdrücklich als „Nur für mich“ markiert sind. Die Standardfassung kann ältere unmarkierte Notizen mit beiläufigen Erwähnungen anderer Schüler enthalten; der Export weist darauf hin, ohne eine Einzelprüfung zu verlangen. Bereits früher überschriebene oder nie gespeicherte Stände werden nicht rückwirkend erfunden. Der vollständige lehrerinterne Umfang einschließlich Schülerfragen, Antworten, Gelesen-Status, offener Planung und Leihinstrument-Informationen, die Kennzeichnung von Zusatzinhalten, der Schutz von Kopplungsgeheimnissen und die harte Abbruchregel beim Löschen stehen in D-29, D-34 und D-35. Die Einstellung „Aufgaben verwenden“ nach D-36 kürzt weder das interne Archiv noch die PDF-Fassungen um Aufgaben.

### 5.24 D-24 – Schutz bestehender Funktionen, Daten und Sync

**Status: beschlossen.** Folgende bestehende Funktionen und Daten sind ausdrücklich schützenswert, auch wenn sie im Probierstand nicht vorkommen:

- freie Unterrichtsnotizen, mehrteilige Notizblöcke und die bestehende freie Planung einschließlich sofortigem datiertem Notizverlauf beim Speichern;
- bestehende Werkverwaltung auch ohne Aufgaben;
- Schüler-Erinnerungen;
- Einzel- und Gruppenunterricht;
- mehrere Unterrichtstage desselben Schülers sowie Verbinden und Trennen gemeinsamer Schüleransichten;
- bestehender Aufgabenbetrieb und vorhandenes Kartenmenü;
- Schüler-App-Kopplung und Synchronisation;
- bestehende Schülerarchive und PDF-Ausgaben;
- vorhandene Schülerfragen samt Gelesen-Status und vorhandene „offen seit“-Informationen;
- relevante Leihinstrument-Informationen;
- vorhandene Daten und bisherige Historien.

Neue Abläufe dürfen alte Nutzungsvarianten nicht unnötig erschweren oder beschädigen. Das Ziel verlangt außerdem Schutz vor versehentlichem Überschreiben durch ältere Lehrer- oder Schüler-Apps und vor unberechtigtem Überschreiben verspäteter Rückmeldungen. Die technische Kompatibilitätsstrategie steht in der Roadmap (§5, Weg B); ein zusätzliches Datenfeld allein ist kein ausreichender Nachweis, deshalb sind die Fälle als Mehrgeräte-Tests vorgeschrieben (Roadmap Phase 2 und 6).

Das Ausblenden der Aufgabenoberfläche nach D-36 ist ausdrücklich keine Löschung und keine Zustandsänderung. Es darf keine der oben geschützten Aufgaben-, Punkt-, Rückmeldungs-, Verlaufs- oder Archivdaten verändern; beim Wiedereinschalten bleiben die bisherigen Zustände und Historien erhalten.

### 5.25 D-25 – Erstmalige Veröffentlichung nur im Stundenabschluss

**Status: beschlossen; beantwortet O-12.** Die erstmalige neue Aufgabenvergabe einschließlich neuer Aufgaben und Punkte ist **ausschließlich durch den bewussten Abschluss einer tatsächlich gehaltenen Unterrichtsstunde bei aktiver Aufgabenführung** zulässig. Eine eigenständige neue Aufgabenvergabe zwischen zwei abgeschlossenen Stunden ist nicht vorgesehen.

Bestehende Aufgabenbearbeitungen außerhalb der Stunde bleiben nutzbar. Dabei neu entstehende Inhalte bleiben unveröffentlichte Entwürfe bis zum nächsten bewussten Stundenabschluss bei aktiver Aufgabenführung. Eine inhaltliche Weiterentwicklung eines Übeauftrags wird als neuer Punkt nach D-32 angelegt. Korrekturen bereits veröffentlichter Inhalte sowie echte, tatsächlich in einer abgeschlossenen Stunde vergebene, aber nicht dokumentierte Nachträge folgen ausschließlich D-13; eine später erst entstandene neue Aufgabenidee ist keine solche Korrektur.

Erneutes Öffnen oder Korrigieren einer abgeschlossenen Stunde darf weder zur eigenständigen neuen Veröffentlichung noch zu einer neuen Übephase oder einem zweiten Feedback-Reset führen. O-12 bleibt entschieden und wird nicht erneut als offene Frage geführt.

### 5.26 D-26 – Übephasen im Gruppenunterricht

**Status: beschlossen; am 08.12.2026 um die ruhende Aufgabenführung nach D-36 ergänzt.** Beim ausdrücklichen Abschluss einer tatsächlich gehaltenen Gruppenstunde beginnt für jedes Gruppenmitglied, dessen Aufgabenführung nach D-36 aktiv ist, eine neue Übephase bei allen aktiven, schülersichtbaren Aufgaben der **zugehörigen Gruppenkarte**. Zwei Termine derselben konkreten Gruppe können auf Wunsch eine gemeinsame Karte bilden; ohne Verbindung sind es getrennte Karten, und nur die abgeschlossene Karte wird fortgeschrieben. Das gilt auch für abwesende Mitglieder mit aktiver Aufgabenführung und für individuell angepasste Kopien von Gruppenaufgaben. Statusentscheidungen werden vorher nach D-31 berücksichtigt; bei ruhender Aufgabenführung werden keine Aufgabenstatus geändert und keine Phasen erzeugt.

Bei einer Gruppenkarte mit gespeicherter Einstellung **Aus** und gemischter Kopplung wird die Aufgabenführung für jedes Mitglied getrennt bestimmt: Gekoppelte Mitglieder nehmen normal an der Fortschreibung teil; bei nicht gekoppelten Mitgliedern ruht sie. Für ruhende Mitglieder entstehen keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde. Individuelle Häkchen, Rückmeldungen und Historien bleiben unverändert. Veröffentlichung und Rückmeldungsrunde werden je Mitglied getrennt gebildet (`O-16a`, entschieden am 15.12.2026); schlafende Mitglieder dürfen nicht in eine neue Aufgabenrunde hineingezogen werden.

Unabhängige Aufgaben aus dem Einzelunterricht dieses Schülers, andere Karten, andere Gruppen und andere Unterrichtsbereiche bleiben davon unberührt. Die nach D-12 individuell getrennten Erledigtstände und Rückmeldungen bleiben pro Schüler getrennt. Die Gruppenzuordnung ist fachlich verbindlich; unterschiedliche Gruppen dürfen niemals zu einer Karte vermischt werden oder Aufgaben untereinander austauschen. Ihre technische Abbildung bleibt `O-04`. Für Einzelstunden gilt D-11.

### 5.27 D-27 – Vorbereitung als gesicherter interner Entwurf

**Status: beschlossen; am 08.12.2026 durch die Vereinfachungsentscheidung präzisiert.** Vorbereiten darf bestehende geplante, aktive und pausierte Aufgaben berücksichtigen sowie neue Punkte, Reihenfolge, freie Notizen und „dran“-Markierungen erfassen. Eine spätere Statusänderung wird nicht im Vorbereitungsentwurf gespeichert; sie ist kein auszuführender Statuswechsel.

Das Speichern der Vorbereitung speichert ausschließlich den lehrerinternen Entwurf. Private Vorbereitungstexte und „dran“-Markierungen nach D-09 werden dabei bereits gesichert und bleiben intern. Neue oder geänderte schülerseitige Aufgabeninhalte werden erst durch den ausdrücklichen Abschluss der tatsächlich gehaltenen Stunde bei aktiver Aufgabenführung veröffentlicht. Statusänderungen werden nicht durch die Vorbereitung, das Speichern der Vorbereitung, „dran“ oder einen Hinweistext ausgelöst. Eine bewusste direkte Aufgabenbearbeitung außerhalb der Stunde bleibt nach D-25 möglich; sie ist keine Vormerkung in der Vorbereitung. Beim Abschluss werden die tatsächlich getroffenen Statusentscheidungen berücksichtigt. Die Reihenfolge „Statusentscheidungen zuerst, danach Ermittlung der aktiven sichtbaren Aufgaben, danach neue Übephase“ regelt D-31.

Eine lediglich vorbereitete Aufgabe wird bei Zeitmangel nach D-08 nicht automatisch vergeben. „dran“ bleibt nach D-09 erhalten, bis die Lehrkraft es bewusst entfernt. Pausierte Aufgaben werden niemals automatisch wieder aufgenommen; eine Wiederaufnahme erfordert eine bewusste Lehreraktion; sie kann auch außerhalb der Stunde durch direkte Aufgabenbearbeitung erfolgen. Das Speichern der Vorbereitung allein veröffentlicht und aktiviert nichts. Die Einstellung „Aufgaben verwenden“ nach D-36 lässt den internen Vorbereitungsentwurf unverändert. Bei Karte Aus und nicht gekoppeltem Schüler setzt sie zusätzlich die künftige Aufgabenführung aus; beim Abschluss entstehen dann keine Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde. Es gibt keine gespeicherte Statusvormerkung und keinen späteren Übernehmen- oder Verwerfen-Schritt.

### 5.28 D-28 – Bestehende Planung und reine Notizführung

**Status: beschlossen.** Die vorhandene einfache Notizführung und die freie Planungsfunktion bleiben vollständig erhalten. Die freie Planung wird fachlich in „Vorbereiten“ integriert, ohne eine konkurrierende zweite Planungsfunktion einzuführen. Alte Planungstexte, deren Blöcke und die bisherigen Funktionen einschließlich der Übernahme in eine Unterrichtsnotiz oder Aufgaben bleiben erhalten – auch bei Schülern ohne Aufgaben und ohne Kopplung. Die konkrete Datenmigration und technische Zuordnung bleibt `O-01`, `O-07` und `O-10`.

Bei reiner Notizführung bewirkt „Speichern“ einer Unterrichtsnotiz wie bisher **sofort** einen datierten Notizverlaufseintrag. Ein ausdrücklicher Stundenabschluss ist dafür nicht nötig; Aufgaben- oder Kopplungszwang entsteht nicht. Das gilt unabhängig von der Einstellung „Aufgaben verwenden“ nach D-36, auch bei ruhender Aufgabenführung und auch dann, wenn die Aufgabenoberfläche eingeschaltet ist; reine Notizführung bleibt ohne Aufgabe möglich. Bestehende Notizblöcke und freie Planungstexte bleiben unverändert nutzbar. Das Speichern einer freien Planung bleibt ein interner Vorbereitungsentwurf und erzeugt keinen solchen Notizverlaufseintrag; die Entwurfslogik nach D-27 gilt dafür. Ob eine freie Unterrichtsnotiz normal oder ausdrücklich „Nur für mich“ ist, folgt D-35.

### 5.29 D-29 – Lehrerarchiv, Vertraulichkeit und harter Löschschutz

**Status: beschlossen.** Das lehrerinterne Schülerarchiv enthält alle verfügbaren relevanten Unterrichtsinformationen:

- Schülerstammdaten und Kontakte;
- dokumentierte Unterrichtstermine und Aktivitäten;
- Notizen, Notizblöcke und Notizverläufe einschließlich ausdrücklich als „Nur für mich“ markierter Inhalte;
- Werke, Aufgaben und Punkte einschließlich damaliger Zustände und Reihenfolgen;
- Übephasen und Rückmeldungen;
- dokumentierte Korrekturen einschließlich Originalstand und Änderungszeitpunkt;
- vorhandene Schülerfragen und Antworten samt verfügbarem Gelesen-Status sowie vorhandene „offen seit“-Informationen der Aufgaben;
- noch offene Planungstexte und lehrerinterne Vorbereitungstexte;
- relevante Leihinstrument-Informationen.

Die über den bisherigen Archivumfang hinausgehenden Inhalte sind angemessen als solche zu kennzeichnen. Das interne Archiv ist unabhängig von der PDF-Fassung nach D-34 und behält alle verfügbaren relevanten Daten. Ausdrücklich lehrerprivate Inhalte dürfen nicht versehentlich in eine zur Weitergabe an Schüler bestimmte PDF-Fassung gelangen. Technische Kopplungsgeheimnisse gehören nicht in PDF-Ausgaben. Es bleibt bei der bestehenden Archivfunktion ohne neuen Export-Knopf. Fehlende alte Daten dürfen nicht erfunden werden.

**Harte Sicherheitsregel:** Scheitert die Archivierung oder kann ihr Erfolg nicht bestätigt werden, wird der Schüler nicht gelöscht. Der Löschablauf muss abbrechen. Es darf keine irreführende Erfolgsmeldung erscheinen. Ist das Archiv erfolgreich, kann die Schüler-App-Kopplung aber serverseitig nicht sicher beendet werden, gilt D-33: Zustand „Entkopplung ausstehend“, kein endgültiges Löschen, späterer Wiederholungsversuch.

### 5.30 D-30 – Unterrichtsbereich und Unterrichtskarte

**Status: beschlossen; am 08.12.2026 um die kartenbezogene Einstellung „Aufgaben verwenden“ ergänzt.** Ein Schüler kann mehrere Unterrichtsbereiche haben. Der **Unterrichtsbereich** ist die fachliche Zugehörigkeit nach Lehrkraft, Fach beziehungsweise Instrument, Unterrichtsform und bei Gruppen konkreter Gruppe. Eine **Unterrichtskarte** ist die eigenständige Zuordnung eines oder mehrerer bewusst verbundener Unterrichtstermine innerhalb dieses Bereichs. Ohne Verbindung bleibt jeder Termin eine eigene Karte.

- Jede Unterrichtskarte besitzt genau eine Einstellung „Aufgaben verwenden“ nach D-36. Bewusst verbundene Termine teilen diese Einstellung; eine Karte kann nicht gleichzeitig zwei verschiedene Werte für dieselbe Karteneinstellung besitzen.
- Werden zwei Karten mit unterschiedlichen Einstellungen verbunden, ist eine ausdrückliche, sichere Entscheidung erforderlich. Es darf nicht stillschweigend eine Einstellung gewinnen, wenn dadurch wichtige Aufgabenfunktionen unerwartet verschwinden. Die Detailregel bleibt `O-14`.
- Beim späteren Trennen einer verbundenen Karte dürfen keine Aufgaben, Werke, Notizen oder historischen Zuordnungen verloren gehen. Wie die Karteneinstellung auf die getrennten Karten fortgeführt wird, bleibt `O-14`; bis zur Entscheidung ist keine automatische Zusammenführung oder stille Rückabwicklung umzusetzen.

- Zwei Einzeltermine bei derselben Lehrkraft im selben Unterrichtsbereich dürfen auf Wunsch zu einer Karte verbunden werden; ohne Verbindung bleiben sie getrennte Karten.
- Zwei Termine derselben konkreten Gruppe dürfen auf Wunsch zu einer Karte verbunden werden; ohne Verbindung bleiben sie getrennte Karten.
- Verschiedene Gruppen, verschiedene Lehrkräfte, verschiedene Fächer/Instrumente sowie Einzel- und Gruppenunterricht dürfen nicht zu einer Karte vermischt werden.
- Eine Karte besitzt ihre eigenen Aufgaben, Punkte, Werke beziehungsweise Werkbezüge, Übephasen, Rückmeldungen und historischen Stunden.
- Nur die zugehörige Karte wird durch den Abschluss einer Unterrichtsstunde in ihrer Übephase fortgeschrieben, soweit die Aufgabenführung nach D-36 aktiv ist. Andere Karten bleiben unberührt, selbst wenn sie demselben Unterrichtsbereich angehören.
- Ein Zusammenfassen darf keine Aufgaben duplizieren und keine historischen Stände verlieren.

Beispiel: Geigenunterricht bei Frau Rau und Klavierunterricht bei Herrn Badde sind verschiedene Bereiche und niemals eine gemeinsame Karte; Einzel- und Gruppenunterricht bei Frau Rau ebenso.

Beim Abschluss einer Einzelstunde beginnt eine neue Übephase ausschließlich für die aktiven, schülersichtbaren Aufgaben der zugehörigen Unterrichtskarte, soweit die Aufgabenführung nach D-36 aktiv ist. Beim Abschluss einer Gruppenstunde gilt dasselbe für die Aufgaben der zugehörigen Gruppenkarte der Mitglieder mit aktiver Aufgabenführung, einschließlich Abwesender; für Mitglieder mit ruhender Aufgabenführung entsteht keine neue Übephase. Individuelle Stände bleiben pro Schüler getrennt. Aufgaben, Punkte, Rückmeldungen, Übephasen, historische Stunden und die zugehörigen Schüler werden der jeweiligen Karte zugeordnet. Die konkrete technische Zuordnung bleibt `O-04`.

### 5.31 D-31 – Statusentscheidungen vor der neuen Übephase

**Status: beschlossen; am 08.12.2026 durch die Vereinfachungsentscheidung präzisiert.** Beim ausdrücklichen Stundenabschluss gilt fachlich diese Reihenfolge:

1. Die bewusst getroffenen Statusentscheidungen werden berücksichtigt; dazu gehören direkte Aufgabenbearbeitungen sowie Entscheidungen während der tatsächlichen Stunde oder unmittelbar beim Abschluss.
2. Danach wird ermittelt, welche Aufgaben auf der zugehörigen Unterrichtskarte aktiv und schülersichtbar sind.
3. Nur diese Aufgaben erhalten ihre neue Übephase.

Eine Aufgabe, die dabei pausiert oder abgeschlossen wird, erhält keine neue Übephase. Eine ausdrücklich wieder aufgenommene und damit aktive Aufgabe erhält eine neue Übephase. Eine geplante Aufgabe wird nur dann aktiv, wenn die Lehrkraft sie bewusst als aktuelle Arbeit vergibt; Vorbereiten, „dran“, ein Hinweistext oder der Stundenabschluss allein aktivieren sie nicht.

Bloßes Auswählen, Anzeigen oder Markieren mit „dran“ ist keine Statusänderung. Pausieren und Wiederaufnehmen erfordern eine bewusste Lehreraktion; sie kann durch direkte Aufgabenbearbeitung oder während der tatsächlichen Stunde beziehungsweise beim Abschluss erfolgen. Pausierte Aufgaben werden nie automatisch reaktiviert. Das Speichern der Vorbereitung allein veröffentlicht und aktiviert nichts. Diese Reihenfolge präzisiert D-08, D-11, D-26 und D-27; sie begründet keine zusätzliche Veröffentlichung. Die technische Abbildung bleibt `O-02` und `O-03`.

**Ruhende Aufgabenführung:** Vor der Ermittlung nach Schritt 2 wird je Schüler und Karte geprüft, ob die Aufgabenführung nach D-36 aktiv ist. Ist sie es nicht, entstehen keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde; die Schritte 2 und 3 entfallen für diese Karte und diesen Schüler. Es werden keine Statusänderungen aus einer früheren Vorbereitung ausgeführt; es gibt keine gespeicherte Statusvormerkung. Das Umschalten, das Speichern der Vorbereitung, der Abschluss, das Wiedereinschalten, Koppeln/Entkoppeln und die Synchronisation ändern keinen Aufgabenstatus und pausieren keine Aufgabe automatisch.

### 5.32 D-32 – Inhaltliche Weiterentwicklung eines Übepunkts

**Status: beschlossen.** Wenn sich ein Übeauftrag fachlich weiterentwickelt, wird ein neuer Punkt unter der bestehenden Hauptaufgabe angelegt. Der alte Punkt bleibt mit seiner Historie erhalten und kann abgehakt werden. Der neue Punkt wird erst beim nächsten ausdrücklichen Stundenabschluss bei aktiver Aufgabenführung veröffentlicht. Beispiel: Aus „Takt 1–10 langsam üben“ wird nicht rückwirkend „Takt 11–20 langsam üben“; stattdessen bleibt der alte Punkt bestehen und „Takt 11–20 langsam üben“ kommt als neuer Punkt hinzu.

Echte Tippfehler, falsch gesetzte Häkchen oder die vergessene Dokumentation einer tatsächlich gehaltenen Stunde dürfen gemäß D-13 nachvollziehbar korrigiert werden, ohne eine neue Übephase auszulösen. Eine neue Idee darf nicht nachträglich als angeblich vergessener Unterrichtsinhalt veröffentlicht werden. Eine bereits abgeschlossene Stunde erneut zu öffnen oder zu korrigieren darf keine zweite neue Vergabe und keinen zusätzlichen Übephasen-Reset auslösen. Auch das Entfernen oder Zurückziehen einzelner Punkte und ganzer Aufgaben muss historische Originalstände erhalten. Es wird keine zusätzliche Beweispflicht und keine künstliche Frist eingeführt. Die Speicherungsstrategie bleibt `O-03`.

### 5.33 D-33 – Sichere Entkopplung bei Archivierung und Löschung

**Status: beschlossen.** Eine fehlgeschlagene oder nicht bestätigte Archivierung verhindert das Löschen zwingend. Ist das Archiv nachweisbar erfolgreich erstellt, kann die Schüler-App-Kopplung aber serverseitig nicht sicher beendet werden, zeigt Qupil den Zustand **„Entkopplung ausstehend“**. Die Entkopplung wird automatisch erneut versucht, sobald die benötigte Serververbindung wieder zur Verfügung steht.

Solange eine möglicherweise noch aktive Freigabe nicht sicher aufgehoben wurde, darf der Schüler nicht endgültig gelöscht werden. Das erfolgreich erstellte Archiv bleibt erhalten. Der Nutzer sieht den tatsächlichen Zustand und keine irreführende Erfolgsmeldung. Das Schülerhandy muss dafür nicht erreichbar sein; maßgeblich ist die sichere Aufhebung der Serverfreigabe. Die technische Umsetzung und Fehlerbehandlung bleiben `O-13`.

### 5.34 D-34 – Zwei auswählbare PDF-Fassungen

**Status: beschlossen.** Beim bestehenden PDF-Export ist eine Auswahl zwischen zwei Fassungen möglich. Es entsteht kein zusätzlicher konkurrierender Exportknopf; die Auswahl gehört zur bestehenden Archivfunktion.

**PDF ohne private Notizen – Standardauswahl:**

- Dokumentierter Unterrichtsverlauf mit den für die Weitergabe geeigneten Stunden, Werken, Aufgaben, Punkten, Rückmeldungen und freien Unterrichtsnotizen, soweit diese nicht ausdrücklich als „Nur für mich“ markiert sind.
- Keine ausdrücklich privaten Inhalte und keine lehrerinternen Vorbereitungstexte.
- Keine Schülerfragen und Antworten (Entscheidung vom 16.12.2026); sie stehen im internen Archiv und in der Privatfassung.
- Keine automatische Aufnahme fremder Schülerdatensätze, fremder Aufgaben, Rückmeldungen, Gruppenunterlagen oder Kopplungsinformationen.
- Freie Notiztexte können beiläufige Erwähnungen anderer Schüler enthalten; ein vollständiger Ausschluss ist ohne Einzelprüfung nicht garantiert.
- Keine besondere Privat-Kennzeichnung.
- Beim Export der Standardfassung erscheint ein verständlicher Hinweis, dass ältere unmarkierte Unterrichtsnotizen enthalten sein können, auch wenn sie möglicherweise vertrauliche Aussagen oder beiläufige Erwähnungen anderer Schüler enthalten. Ohne inhaltliche Prüfung ist das Standard-PDF nicht pauschal als bedenkenlos weitergebbar zu bezeichnen; eine verpflichtende Einzelprüfung aller historischen Notizen ist nicht erforderlich.

**PDF mit privaten Notizen – ausdrücklich auswählbar:**

- Zusätzlich die privaten Lehrerinformationen zum betreffenden Schüler, insbesondere ausdrücklich als „Nur für mich“ markierte Notizen/Textbereiche, lehrerinterne Vorbereitungstexte sowie Schülerfragen mit Antworten und Gelesen-Status, soweit sie zum betreffenden Schüler gehören.
- Deutliche Kennzeichnung **„LEHRERINTERN – MIT PRIVATEN NOTIZEN“** auf der Titelseite und jeder Seite.
- Privatfassung auch am Dateinamen erkennbar.
- Jede einzelne private Textstelle zusätzlich klar mit **„Private Lehrernotiz“** gekennzeichnet.
- Fremde Schülerdatensätze, fremde Aufgaben/Rückmeldungen/Gruppenunterlagen und technische Kopplungsgeheimnisse werden auch hier nicht automatisch aufgenommen; beiläufige Erwähnungen in freien Texten bleiben möglich.

Das interne Archiv ist unabhängig von der PDF-Auswahl und behält alle verfügbaren relevanten Daten. Bestehende Archivinhalte dürfen nicht verloren gehen. Dazu gehören Schülerstammdaten, Kontakte, dokumentierte Unterrichtstermine, Aktivitäten, Notizen und Notizblöcke, Werke, Aufgaben, Punkte, Rückmeldungen, vorhandene Schülerfragen/Antworten samt Gelesen-Status der Fragen und „offen seit“ der Aufgaben, offene Planungen, lehrerinterne Vorbereitungstexte und relevante Leihinstrument-Informationen. Nie gespeicherte oder bereits vor der Umstellung unwiederbringlich überschriebene Daten werden nicht erfunden.

Die Einordnung freier Unterrichtsnotizen als normal oder ausdrücklich privat, einschließlich der Behandlung bisheriger unmarkierter Notizen und des Exporthinweises, regelt D-35.

### 5.35 D-35 – Freie Unterrichtsnotizen: normal oder „Nur für mich“

**Status: beschlossen; beantwortet und schließt F-01 (Variante B: Standard normal, ausdrückliche Privatmarkierung).** Freie Unterrichtsnotizen sind standardmäßig **normal, nicht privat**. Sie erscheinen in der PDF-Standardfassung nach D-34. Das gilt auch für alle bisherigen Unterrichtsnotizen, die nicht ausdrücklich als privat gekennzeichnet sind; eine nachträgliche Einzelfreigabe ist nicht erforderlich. Die frühere pauschale Annahme, sämtliche freien Unterrichtsnotizen seien privat, ist damit ersetzt.

Neue Unterrichtsnotizen sind ebenfalls standardmäßig normal. Einzelne Notizen beziehungsweise dafür geeignete Textbereiche können von der Lehrkraft bewusst als **„Nur für mich“** markiert werden. Ausdrücklich private Inhalte und lehrerinterne Vorbereitungstexte werden nicht in die normale PDF-Fassung übernommen. Echte private Vorbereitungen bleiben weiterhin geschützt.

Die ausdrücklich wählbare PDF-Fassung „Mit privaten Notizen“ enthält zusätzlich die privaten Inhalte zum betreffenden Schüler, einschließlich der als „Nur für mich“ markierten Notizen/Textbereiche und der lehrerinternen Vorbereitungstexte, soweit sie zum betreffenden Schüler gehören, mit den Kennzeichnungen nach D-34. Fremde Schülerdatensätze, fremde Aufgaben, Rückmeldungen, Gruppenunterlagen und technische Kopplungsgeheimnisse werden nicht automatisch in die PDF-Fassungen aufgenommen. Freie Notiztexte können beiläufige Erwähnungen anderer Schüler enthalten; ein vollständiger Ausschluss ist ohne Einzelprüfung nicht garantiert. Es gibt keine automatische Inhaltserkennung und keine garantierte Anonymisierung.

Beim Export der normalen Fassung erscheint ein verständlicher Hinweis darauf, dass ältere unmarkierte Unterrichtsnotizen enthalten sein können, auch wenn sie möglicherweise vertrauliche Aussagen oder beiläufige Erwähnungen anderer Schüler enthalten. Ohne inhaltliche Prüfung ist das Standard-PDF nicht pauschal als bedenkenlos weitergebbar zu bezeichnen. Eine verpflichtende Einzelprüfung aller historischen Notizen wird nicht eingeführt.

Das vollständige interne Lehrerarchiv bleibt unabhängig vom PDF-Export erhalten. Die Einordnung „normal“ betrifft die PDF-Weitergabe; über eine Übertragung freier Notizen in die Schüler-App sagt sie nichts aus. Die konkrete Markierungs-, Speicher- und Filtertechnik bleibt `O-01` und `O-11`.

### 5.36 D-36 – Kartenbezogene Einstellung „Aufgaben verwenden“

**Status: überarbeitet und bestätigt am 08.12.2026; durch die Vereinfachungsentscheidung präzisiert; bleibt D-36. D-22 wird präzisiert; D-01, D-10, D-11, D-25, D-26, D-28, D-30 und D-31 bleiben in ihrer fachlichen Substanz erhalten. O-15 ist am 08.12.2026 durch diese Präzisierung entschieden.** Jede Unterrichtskarte erhält eine eigene Einstellung **„Aufgaben verwenden“** mit den Stellungen **Ein** und **Aus**. Eine Karte kann ausschließlich für einfache Unterrichtsnotizen genutzt werden; eine andere Karte desselben Schülers oder desselben Unterrichtsbereichs kann gleichzeitig das vollständige Aufgabenmodul nutzen. Bewusst verbundene Unterrichtstermine gehören zu einer gemeinsamen Karte und teilen deshalb dieselbe Karteneinstellung. Es gibt weiterhin keinen zusätzlichen Schalter bei jeder einzelnen Unterrichtsstunde.

Die Einstellung wird an der **Unterrichtskarte** gespeichert, nicht am Schüler, nicht am gesamten Unterrichtsbereich und nicht an einer konkreten Einzelstunde. Eine allgemeine Voreinstellung für **neu angelegte** Karten kann erhalten bleiben; sie darf bereits vorhandene individuelle Karteneinstellungen nicht nachträglich überschreiben. Der bisherige Standardwert **Ein** bleibt grundsätzlich erhalten. Es entsteht **kein zusätzliches gespeichertes Pausierungskennzeichen** und keine neue Aufgabenstatusart. Das Aussetzen ist ausschließlich abgeleitet; es wird kein Aufgabenstatus zusätzlich gespeichert oder synchronisiert.

Die Einstellung steuert zwei getrennte, abgeleitete Folgen:

1. **Aufgabenverfügbarkeit:** ob die Aufgabenoberfläche für diesen Schüler auf dieser Karte angeboten wird.
2. **Aufgabenführung:** ob ein späterer ausdrücklicher Stundenabschluss die Aufgaben dieser Karte fortschreiben darf, also eine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde erzeugen darf.

Sie ist kein Aufgabenstatus, keine Privatheitsmarkierung, kein Vertraulichkeitsfilter und kein Ersatz für D-10, D-11, D-26 oder D-31. Der echte Status einer Aufgabe bleibt geplant, aktiv, pausiert oder abgeschlossen; „ruhende Aufgabenführung“ ist **kein fünfter Status**.

| Situation | Aufgabenoberfläche auf dieser Karte | Künftige Aufgabenführung bei einem Stundenabschluss |
|---|---|---|
| Karteneinstellung **Ein**, Schüler **nicht gekoppelt** | verfügbar | aktiv; D-10, D-11, D-26 und D-31 gelten unverändert |
| Karteneinstellung **Aus**, Schüler **nicht gekoppelt** | **vollständig ausgeblendet**, auch bei vorhandenen laufenden, pausierten oder abgeschlossenen Aufgaben, Punkten, Rückmeldungen oder früheren Verläufen | **ruht**; keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde; vorhandene Aufgaben und echte Status bleiben ohne automatische Statusänderung unverändert; es gibt keine gespeicherte Statusvormerkung |
| Schüler **gekoppelt** | **immer verfügbar**, unabhängig von der Karteneinstellung | **aktiv**, unabhängig von der Karteneinstellung; eine ausstehende Entkopplung nach D-33 zählt als Kopplung |
| Nach **sicher abgeschlossener Entkopplung** | es gilt wieder die gespeicherte Karteneinstellung | es gilt wieder die gespeicherte Karteneinstellung |

**Fachliche Zielregeln:**

- `Aufgabenverfügbarkeit(studentId, cardId) = card.tasksEnabled || isCoupled(studentId)`
- `AufgabenführungAktiv(studentId, cardId) = card.tasksEnabled || isCoupled(studentId)`

Beide Regeln haben derzeit denselben Wahrheitswert, bleiben aber **getrennte Begriffe und getrennte Aufrufstellen**: Die Verfügbarkeit steuert die Oberfläche und alle Aufgaben-Einstiege; die Aufgabenführung steuert ausschließlich die Fortschreibung bei einem ausdrücklichen Stundenabschluss. Keine der beiden Regeln darf aus der anderen abgeleitet oder als Ersatz für den echten Aufgabenstatus verwendet werden.

**Gekoppelte Schüler haben Vorrang.** Die gespeicherte Karteneinstellung wird durch die Kopplung **nicht überschrieben**. Wird die Einstellung bei einem gekoppelten Schüler angezeigt, muss die wirksame Stellung **Ein** erkennbar sein; eine Abschaltung ist während der Kopplung nicht zulässig und wird verständlich erklärt. Die Anzeige leitet sich aus der Kopplung ab; der Kartenwert bleibt unverändert. Nach sicherer Entkopplung gilt wieder der gespeicherte Kartenwert. Die Kopplung ist der Vorrang für Verfügbarkeit **und** Aufgabenführung, nicht für die Nutzung: Eine gekoppelte Schülerin oder ein gekoppelter Schüler benötigt nicht zwingend tatsächliche Aufgaben. Die Lehrkraft darf auch bei bestehender Kopplung ausschließlich freie Unterrichtsnotizen schreiben und den einfachen Notizablauf verwenden.

**Neu koppeln veröffentlicht nichts.** Die Kopplung selbst legt keine Aufgabe an, veröffentlicht keine Aufgabe, startet keine neue Übephase, beginnt keine Rückmeldungsrunde, aktiviert keine vorhandene Aufgabe und verändert keine historischen Aufgaben. Ein bei der Kopplung geschriebenes Schülerheft enthält ausschließlich den letzten bereits veröffentlichten Stand; ohne einen solchen Stand bleibt es aufgabenfrei. Eine zuvor ausgeblendete Aufgabe bleibt in ihrem bisherigen Zustand. Wird eine Kopplung beendet, ändern sich dadurch ebenfalls keine Aufgabendaten.

**Ausblenden und Aussetzen sind keine Datenänderung.** Bei nicht gekoppelten Schülern werden bei Karteneinstellung **Aus** alle aufgabenbezogenen Bedienelemente und Aufgabenabschnitte nicht angeboten, insbesondere Aufgabenlisten und Aufgabenkarten, Aufgaben-Einstiege und -Knöpfe, Aufgabenzähler, Aufgabenaktionen, Aufgabenrückmeldungen, aufgabenbezogene Pausenhinweise, aufgabenbezogene Filter sowie aufgabenbezogene Verlaufszeilen und -aktionen. Nicht betroffen sind freie Unterrichtsnotizen, Notizblöcke, Vorbereitung, Werke, Erinnerungen, das Datum eines Stundenverlaufs sowie Archiv und PDF. Das Umschalten ändert keinen Aufgabenstatus und pausiert keine Aufgabe automatisch. Alle Aufgaben behalten ihren echten fachlichen Status; das Umschalten erzeugt keine automatische Statusänderung. Es gibt keine gespeicherte Statusvormerkung, die beim Wiedereinschalten sichtbar würde; das Umschalten selbst ändert keinen Aufgabenstatus. Die historischen Stände bleiben nach D-13 gespeichert und werden beim Wiedereinschalten wieder sichtbar. Das interne Archiv und die PDF-Fassungen nach D-29 und D-34 bleiben vollständig und werden durch die Einstellung nicht um Aufgaben gekürzt; die Einstellung macht umgekehrt keine privaten Inhalte sichtbar.

**Stundenabschluss bei ruhender Aufgabenführung.** Ein ausdrücklicher Stundenabschluss bleibt möglich und dokumentiert die tatsächliche Stunde einschließlich Notizen und Verlauf. *Umsetzung (Nutzerentscheidung 17.12.2026, Variante 3A):* Bei einer Karte, deren Aufgabenoberfläche aus ist, ist „+ Stunde“ das bisherige Notizfenster ohne Knopf „Stunde abschließen“; die Stunde ist mit dem Speichern der datierten Notiz dokumentiert (D-28). Der ausdrückliche Abschluss steht dort zur Verfügung, wo die Aufgabenoberfläche verfügbar ist, die Führung aber ruht (gemischte Gruppen, O-16). Für die ruhende Aufgabenführung entstehen dabei **keine** neue Aufgabenveröffentlichung, **keine** neue Übephase und **keine** neue Rückmeldungsrunde. Aufgabenstatus werden nicht geändert. Eine zusätzliche Warnung oder Bestätigung bei jedem Stundenabschluss ist nicht erforderlich. Vorhandene Veröffentlichungen, Rückmeldungen, Häkchen, Verläufe und Archive bleiben unverändert. Wiederholtes Abschließen, Synchronisation oder erneutes Öffnen erzeugt keine doppelte oder nachgeholte Phase.

**Mehrgerätefall.** Die Aussetzung wirkt auf dem umstellenden Gerät sofort. Ein anderes Gerät kann die Änderung bis zur Synchronisation noch nicht kennen und unter dem alten Kartenwert eine Aufgabenveröffentlichung oder Rückmeldungsrunde erzeugt haben. Die bloße deterministische Feldauflösung des Kartenwerts gilt nicht als Nachweis, dass auch die Aufgabenveröffentlichung konfliktfrei ist. Veröffentlichungen dürfen nicht stillschweigend gelöscht, überschrieben oder als konfliktfrei bestätigt werden. Technische Lösung: Roadmap §5.2 („Abschluss-Kette“) – ein solcher Abschluss bleibt unveränderlich gültig und sichtbar.

**Wiedereinschalten.** Wird die Karteneinstellung wieder auf **Ein** gestellt, erscheinen die vorherigen Aufgaben mit genau ihren bisherigen IDs, Inhalten und Zuständen. Es findet keine automatische Wiederaufnahme zuvor ausdrücklich pausierter Aufgaben statt. Ausgefallene Übephasen werden nicht rückwirkend nachgeholt. Das Einschalten allein erzeugt keine neue Veröffentlichung oder Rückmeldungsrunde. Erst ein späterer ausdrücklicher Stundenabschluss kann nach den geltenden Regeln wieder eine neue Übephase für die dann aktiven Aufgaben erzeugen.

**Verbindung und Trennung von Karten.** Verbundene Termine bilden eine Karte und haben genau eine Karteneinstellung. Werden zwei Karten mit unterschiedlichen Einstellungen verbunden, darf nicht stillschweigend eine Einstellung gewinnen, wenn dadurch wichtige Funktionen unerwartet verschwinden. Die sichere Detailregel für die Auswahl und für die spätere Trennung ist **O-14**; dabei dürfen keine Aufgaben, Werke, Notizen oder historischen Zuordnungen verloren gehen. Bis zur Entscheidung ist keine automatische Zusammenführung der Einstellungen umzusetzen.

**Gruppenunterricht.** Bei einer Gruppenkarte kann die Karteneinstellung **Aus** sein, während einzelne Gruppenmitglieder gekoppelt und andere nicht gekoppelt sind. Verfügbarkeit und Aufgabenführung werden für jedes Mitglied getrennt nach den Zielregeln bestimmt; die gespeicherte Karteneinstellung bleibt eine gemeinsame Kartenpräferenz. Für gekoppelte Mitglieder bleibt die Aufgabenführung aktiv; für nicht gekoppelte Mitglieder ruht sie. Die gemeinsame Lehreroberfläche darf Aufgaben nicht vollständig verbergen, die für ein gekoppeltes Mitglied zwingend verfügbar sein müssen. Kopplung und Kartenpräferenz dürfen keine individuellen Rückmeldungen, Historien oder Rechte verändern. Die gemischte Verfügbarkeit wird mit dem Hinweis „aktiv wegen Kopplung“ dargestellt, Veröffentlichung und Runde entstehen je Mitglied getrennt (**O-16**/**O-16a**, entschieden am 15.12.2026); schlafende Mitglieder dürfen nicht in eine neue Aufgabenrunde hineingezogen werden.

**Der einfache Freihandnotiz-Ablauf bleibt vollständig erhalten.** Bei Karteneinstellung **Aus** kann eine Lehrkraft weiterhin „Vorbereiten“ öffnen, eine freie Unterrichtsnotiz als Vorbereitung schreiben und speichern. Später wählt sie die Vorbereitung an ihrer Karte an („Notiz daraus machen“ nach D-17; „+ Stunde“ bleibt leer), die vorbereitete Notiz steht im Notizeditor bereit, sie ergänzt oder ändert den Text und drückt „Speichern“. Die datierte Unterrichtsnotiz erscheint im bisherigen Unterrichtsverlauf; die verbrauchte Vorbereitung verschwindet aus den offenen Vorbereitungen, ohne dass ihr übernommener Inhalt verloren geht. Dafür sind weder eine Aufgabe noch eine Schülerkopplung noch ein zusätzlicher Stundenabschluss erforderlich. Dieser Ablauf bleibt auch bei Karteneinstellung **Ein**, bei ruhender Aufgabenführung und bei gekoppelten Schülern ohne Aufgabe möglich; bei verfügbarer Aufgabenoberfläche heißt der Einstieg „Stunde daraus machen“, und „Speichern“ ohne Abschluss ergibt dieselbe datierte Notiz. „Speichern“ veröffentlicht weiterhin keine neuen Aufgaben; die Veröffentlichung erfolgt ausschließlich über den ausdrücklichen Abschluss der tatsächlichen Unterrichtsstunde nach D-10 und D-25 und nur bei aktiver Aufgabenführung.

## 6. Fachliches Ziel-Datenmodell

Dieses Modell beschreibt benötigte Informationen und Beziehungen, **keine Tabellen oder Klassen**. Verhaltensregeln stehen nur in Abschnitt 5; hier werden ihre fachlichen Träger benannt.

### 6.1 Entitäten und Beziehungen

| Entität | Fachlich benötigte Informationen und Beziehungen | Regelbezug |
|---|---|---|
| **Unterrichtsbereich** | Fachliche Zugehörigkeit aus Lehrkraft, Fach beziehungsweise Instrument, Unterrichtsform und bei Gruppen konkreter Gruppe; kann mehrere Unterrichtskarten enthalten; keine eigenen Aufgaben, Phasen oder Rückmeldungen. | D-30 |
| **Unterrichtskarte** | Eigenständige Zuordnung eines oder mehrerer bewusst verbundener Termine innerhalb eines Unterrichtsbereichs; eigene Werke beziehungsweise Werkbezüge, Aufgaben, Punkte, Übephasen, Rückmeldungen und historische Stunden; genau eine Einstellung „Aufgaben verwenden“ (Standard Ein, für neue Karten aus der allgemeinen Voreinstellung), die Aufgabenverfügbarkeit und künftige Aufgabenführung steuert; Verbindung nur von Terminen desselben Bereichs beziehungsweise derselben konkreten Gruppe; keine Duplizierung oder Historienverluste. | D-07, D-11, D-26, D-30, D-36 |
| **Schüler / Gruppe** | Identität des Schülers oder der Gruppe; bewusst verbindbare Termine innerhalb eines Unterrichtsbereichs; gemeinsame schülerbezogene Aufgaben, Werke und Informationen der jeweiligen Karte; Gruppenmitgliedschaft, verbindliche Gruppenzuordnung und individuelle Empfänger. | D-07, D-12, D-24, D-26, D-30 |
| **Werk** | Eigene Identität und bestehende Werkangaben mit eindeutiger maßgeblicher Datenquelle; Beziehungen zu mehreren Hauptaufgaben auch in unterschiedlichen Zuständen; eigenes Merkmal Vorspielreife; keine zwangsweise Statusgleichschaltung. | D-14 |
| **Hauptaufgabe** | Stabile Identität; Zuordnung zu genau einer Unterrichtskarte; Titel und vorhandene Aufgabenart; vier echte Zustände (geplant, aktiv, pausiert, abgeschlossen); Privatheit; Lehrer-Reihenfolge; optionales Pausenende; optionale Werkverknüpfung; Bezüge zu Stunden und Verlauf. Die kartenbezogene Aussetzung ist kein Aufgabenstatus und verändert keinen dieser Zustände. | D-02, D-04, D-11, D-12, D-14, D-26, D-27, D-30, D-31, D-36 |
| **Punkt** | Eigene stabile Identität; zugehörige Hauptaufgabe; Text; Lehrer-Reihenfolge; Privatheit beziehungsweise spätere Schülersichtbarkeit; einzeln setz- und entfernbare Häkchen beziehungsweise individuell abweichende Zustände; Bezüge zu Veröffentlichung und Historie; inhaltliche Weiterentwicklung als neuer Punkt ohne rückwirkende Umdeutung. | D-03 bis D-05, D-12, D-13, D-32 |
| **Unterrichtsnotiz / Notizverlauf** | Freie Unterrichtsnotiz mit vorhandenen Blöcken und Datum; standardmäßig normal, einzelne Notizen beziehungsweise geeignete Textbereiche können bewusst „Nur für mich“ sein; beim einfachen Speichern sofort datierter Verlaufseintrag ohne Aufgaben- oder Abschlusspflicht, unabhängig von der Einstellung „Aufgaben verwenden“. | D-01, D-24, D-28, D-35, D-36 |
| **Konkrete Stunde** | Stabile, datumsunabhängige Identität; Zuordnung zu genau einer Unterrichtskarte; veränderbarer Termin; vorbereitet/begonnen/abgeschlossen; eigene Notiz, Vorbereitung und Historie; Bezug zum veröffentlichten Stand. | D-06, D-07, D-10, D-30 |
| **Vorbereitung / bestehende Planung** | Bezug zur konkreten Stunde; freie private Notiz; alte Planungstexte und Blöcke; Verweise auf vorhandene Aufgaben und Punkte; beabsichtigte Inhalte und Reihenfolge; „dran“; neue unveröffentlichte Aufgaben oder Punkte. Keine auszuführenden Statuswechsel. Interner Entwurf, kein Schülerdatenbestandteil; Speichern erzeugt keinen Notizverlaufseintrag. | D-05, D-08, D-09, D-27, D-28, D-31 |
| **Veröffentlichter Aufgabenstand / Vergabe** | Empfänger; Bezug zur abschließenden Stunde und zur Unterrichtskarte; damalige Aufgaben und öffentliche Punkte; Inhalt, Status, Punktestand, Häkchen und Reihenfolge; tatsächlicher Veröffentlichungszeitpunkt; Bezug zu späteren Korrekturen. | D-10, D-12, D-13, D-25, D-30 |
| **Übephase / Rückmeldungsrunde** | Schüler und Hauptaufgabe; auslösende tatsächlich abgeschlossene Stunde der zugehörigen Unterrichtskarte; Zuordnung zur Karte; Zuordnung des veröffentlichten Stands; zeitliche Folge; vorhandene Rückmeldungen dieser Runde. Keine Kalenderwochenidentität. | D-11, D-26, D-30, D-31 |
| **Schüler-Rückmeldung** | Schüler, Hauptaufgabe und Übephase; „Geübt“ und „Klappt“ bei Übeaufgaben beziehungsweise vorhandener Haken bei einmaliger Erledigungsaufgabe; zeitliche Herkunft und erhaltene frühere Werte; Zuordnung zur richtigen Unterrichtskarte. | D-11, D-12, D-26, D-30 |
| **Korrektur / historischer Stand** | Ursprünglich veröffentlichter Inhalt, Status, Punktestand, Häkchen und Reihenfolge der jeweiligen Unterrichtskarte; spätere echte Korrektur; tatsächlicher Änderungszeitpunkt; Bezug zum aktuellen Schülerstand ohne neue Runde oder zweiten Reset; Erhalt des alten Punkts bei inhaltlicher Weiterentwicklung. | D-13, D-25, D-32 |
| **Schülerfrage / Antwort** | Vorhandene Frage- und Antwortstände sowie der Gelesen-Status der Fragen bleiben erhalten und werden dem betreffenden Schüler zugeordnet. | D-24, D-29 |
| **Schülerarchiv / PDF** | Vorhandene Archivdaten plus verfügbare Stunden-, Notiz-, Werk-, Aufgaben-, Punkt-, Phasen-, Rückmeldungs-, Fragen- und Korrekturhistorie sowie offene Planung, Vorbereitungstexte und Leihinstrument-Informationen; gekennzeichnete Zusatzinhalte; zwei PDF-Fassungen; fremde Schülerdatensätze, fremde Aufgaben/Rückmeldungen/Gruppenunterlagen und Kopplungsgeheimnisse werden nicht automatisch aufgenommen; freie Notizen standardmäßig normal, markierte Inhalte nur in der Privatfassung; beiläufige Erwähnungen in freien Notiztexten sind ohne Einzelprüfung nicht garantiert ausgeschlossen, der Export weist darauf hin; nachweisbare Ablage vor Löschung. | D-23, D-29, D-34, D-35 |
| **Kopplung / Entkopplungszustand** | Aktive oder beendete Schüler-App-Freigabe; Zustand „Entkopplung ausstehend“ nach erfolgreicher Archivierung; Wiederholung bei verfügbarer Serververbindung; Sperre gegen endgültiges Löschen bis zur sicheren Aufhebung. | D-24, D-29, D-33 |
| **Schüler-Erinnerung** | Die bestehende eigenständige Funktion bleibt erhalten; keine zweite neue Erinnerungsstruktur. | D-21, D-24 |
| **Einstellung „Aufgaben verwenden“** | Dauerhafte Präferenz **je Unterrichtskarte** mit Standard Ein für neu angelegte Karten; steuert die Aufgabenverfügbarkeit und die künftige Aufgabenführung für nicht gekoppelte Schüler auf dieser Karte; verbundene Termine teilen eine Einstellung; kein Aufgabenstatus und keine Veröffentlichungs-, Rückmeldungs- oder Archivdaten; bei gekoppelten Schülern durch die Kopplung überstimmt; keine schülerspezifische Übersteuerung. Eine allgemeine Voreinstellung kann den Startwert neuer Karten liefern, überschreibt aber keine bestehenden Kartenwerte. | D-22, D-30, D-36 |
| **Aufgabenführung / ruhende Aufgabenführung** | Abgeleitete Beziehung je (Schüler, Karte): „aktiv“ oder „ruhend“. Ruhend bei gespeicherter Karte Aus und nicht gekoppeltem Schüler; gekoppelte Schüler und Karte Ein sind aktiv. Keine eigene gespeicherte Pausierung, kein zusätzlicher Aufgabenstatus und keine eigene Synchronisation von Aufgabenstatus; vorhandene Aufgaben, Veröffentlichungen, Rückmeldungen und Historien bleiben unverändert. | D-10, D-11, D-26, D-31, D-36 |

### 6.2 Beziehungsübersicht

```text
Schüler
  ├─ Unterrichtsbereich A (Lehrkraft, Fach/Instrument, Form; ggf. konkrete Gruppe)
  │    ├─ Unterrichtskarte A1 (ein oder mehrere bewusst verbundene Termine; genau eine Einstellung „Aufgaben verwenden“)
  │    │    ├─ Werke beziehungsweise Werkbezüge (eigenständig)
  │    │    ├─ Hauptaufgaben (stabil; gemeinsam oder individuell)
  │    │    │    └─ Punkte (stabil; privat oder später schülersichtbar; Weiterentwicklung als neuer Punkt)
  │    │    │         └─ individuelle Häkchen / Abweichungen je Gruppenmitglied
  │    │    └─ konkrete Stunden (jeweils eigene Identität)
  │    │         ├─ Vorbereitung / alte Planung (nur Lehrer; Entwurf, „dran“, freie Notizen, keine auszuführenden Statuswechsel)
  │    │         ├─ freie Unterrichtsnotiz (standardmäßig normal; „Nur für mich“ möglich; sofort datiert beim Speichern)
  │    │         └─ veröffentlichter Aufgabenstand beim tatsächlichen Abschluss
  │    │              ├─ damalige Aufgaben, Punkte, Zustände, Häkchen und Reihenfolge
  │    │              ├─ Übephasen / Rückmeldungsrunden je Schüler und zugeordneter Aufgabe
  │    │              └─ spätere echte Korrekturen mit Originalstand und Änderungszeitpunkt
  │    └─ Unterrichtskarte A2 (nicht verbunden; eigene Einstellung, Werke, Aufgaben, Phasen und Historien)
  └─ Unterrichtsbereich B (getrennt; keine Vermischung)

Termine desselben Bereichs können auf Wunsch zu einer Karte verbunden werden; ohne Verbindung bleiben sie getrennte Karten.
Der Abschluss einer Stunde schreibt nur die zugehörige Karte in ihrer Übephase fort; andere Karten bleiben unberührt.
Die Aufgabenverfügbarkeit gilt je (Schüler, Karte): Karteneinstellung Ein oder Kopplung; die Kopplung überschreibt den gespeicherten Kartenwert nicht.
Die Aufgabenführung gilt ebenfalls je (Schüler, Karte): Karte Aus und nicht gekoppelt = ruhend; Karte Ein oder gekoppelt = aktiv.
Ruhende Aufgabenführung erzeugt beim Stundenabschluss keine neue Veröffentlichung, Übephase oder Rückmeldungsrunde und ändert keinen Aufgabenstatus.
Schülerarchiv / PDF bewahrt zusätzlich verfügbare Fragen, Gelesen-Status, offene Planung und Leihinstrument-Informationen;
die Standardfassung enthält normale freie Notizen, aber keine „Nur für mich“-Inhalte;
die Privatfassung ist deutlich gekennzeichnet;
fremde Schülerdatensätze, fremde Aufgaben/Rückmeldungen/Gruppenunterlagen und Kopplungsgeheimnisse werden nicht automatisch aufgenommen;
beiläufige Erwähnungen anderer Schüler in freien Notiztexten sind ohne Einzelprüfung nicht garantiert ausgeschlossen.
```

### 6.3 Fachliche Invarianten

| ID | Invariante | Regelbezug |
|---|---|---|
| I-01 | Hauptaufgaben, Punkte und konkrete Stunden bleiben über Text-, Positions- beziehungsweise Datumsänderungen identisch. | D-02, D-03, D-06 |
| I-02 | Weiterführung, Vorbereitung, Pause, bewusste Wiederaufnahme und Datumskorrektur erzeugen weder Aufgaben- oder Stundenkopien noch automatische Zustandswechsel. | D-02, D-06, D-08, D-16, D-27 |
| I-03 | Eine neue Erarbeitung nach Abschluss verwendet eine neue Hauptaufgabe; eine Pause verwendet dieselbe. | D-02, D-14 |
| I-04 | Privatheit, Planung und Entwurfsveröffentlichung sind getrennte Eigenschaften. | D-04, D-05 |
| I-05 | Ausdrücklich lehrerprivate Aufgaben, Punkte, Notizen und Vorbereitungen sowie geplante oder noch unveröffentlichte Entwürfe werden nicht als neue aktuelle Schülerdaten übertragen; ein bereits freigegebener Stand bleibt erhalten. | D-04, D-05, D-08, D-15, D-27 |
| I-06 | Eine private Hauptaufgabe macht alle ihre Punkte privat; eine Sichtbarkeitsumstellung erfordert die bewusste Punktprüfung. | D-04 |
| I-07 | Speichern einer Vorbereitung sichert den internen Vorbereitungsentwurf einschließlich privater Vorbereitungstexte und „dran“-Markierungen; es verändert weder Aufgabenstatus noch veröffentlichten Aufgabenstand noch Rückmeldungsrunde. Der einfache Notizverlauf nach D-28 ist davon getrennt. | D-08, D-09, D-10, D-27, D-28 |
| I-08 | Erstmalige neue Aufgabenvergaben erfolgen ausschließlich durch den bewussten Abschluss einer tatsächlich gehaltenen Stunde bei aktiver Aufgabenführung. Neue Inhalte außerhalb der Stunde bleiben Entwürfe; echte nachträgliche Korrekturen folgen I-17. | D-06, D-10, D-11, D-13, D-25 |
| I-09 | Wiederholtes Abschließen, Öffnen oder Korrigieren erzeugt weder eine eigenständige neue Veröffentlichung noch eine zweite Übephase oder einen zweiten Feedback-Reset. | D-10, D-11, D-25 |
| I-10 | Eine abgeschlossene Einzelstunde begründet für jede aktive schülersichtbare Hauptaufgabe der zugehörigen Unterrichtskarte genau eine neue Übephase, auch ohne Behandlung in dieser Stunde, **soweit die Aufgabenführung aktiv ist**; andere Karten bleiben unberührt, auch wenn sie demselben Unterrichtsbereich angehören; Gruppenstunden folgen I-16. Bei gespeicherter Karte Aus und nicht gekoppeltem Schüler ruht die Aufgabenführung: keine neue Übephase, keine automatische Pausierung und keine rückwirkende Phase. | D-11, D-26, D-30, D-36 |
| I-11 | Zum Zeitpunkt der Ermittlung nach den Statusentscheidungen erhalten geplante, pausierte und vollständig private Hauptaufgaben sowie ausgefallener Einzelunterricht keine neue Schüler-Rückmeldungsrunde; Entwürfe, Speichern, Verschieben oder Korrigieren lösen ebenfalls keine aus. | D-06, D-10, D-11, D-27, D-31 |
| I-12 | „Geübt“ und „Klappt“ sind je Schüler, Hauptaufgabe und Übephase zugeordnet, niemals je einzelnem Punkt. | D-11, D-12, D-26 |
| I-13 | „dran“, einzeln setz- und entfernbare Erledigt-Häkchen, Aufgabenstatus und Schüler-Rückmeldung bleiben verschiedene Informationen. | D-02, D-03, D-09, D-11, D-27 |
| I-14 | Die vom Lehrer festgelegte Reihenfolge von Aufgaben und Punkten gilt im Schülerstand und bleibt zusammen mit Status, Punktestand, Häkchen und vorhandenen Rückmeldungen historisch rekonstruierbar. | D-02, D-03, D-13, D-15 |
| I-15 | Jede tatsächliche Stunde besitzt eigene Notiz, Vorbereitung und Historie, auch bei gemeinsam genutzten Aufgaben und mehreren Stunden am selben Tag. | D-06, D-07 |
| I-16 | Eine abgeschlossene Gruppenstunde begründet für jedes Mitglied mit aktiver Aufgabenführung, einschließlich Abwesender, neue Phasen nur bei den aktiven schülersichtbaren Aufgaben der zugehörigen Gruppenkarte und ihren individuellen Kopien; andere Karten, auch derselben Gruppe beziehungsweise desselben Bereichs, unabhängige Einzelaufgaben und individuelle Rückmeldungen/Häkchen bleiben getrennt. Bei gespeicherter Karte Aus und gemischter Kopplung ruht die Aufgabenführung nur für nicht gekoppelte Mitglieder; gekoppelte Mitglieder werden normal fortgeschrieben. Gemischte Darstellung mit Hinweis „aktiv wegen Kopplung“, Veröffentlichung und Runde je Mitglied getrennt (`O-16`/`O-16a`, entschieden). | D-12, D-26, D-30, D-36 |
| I-17 | Echte nachträgliche Korrekturen bewahren den verfügbaren dokumentierten Originalstand und den Änderungszeitpunkt und erzeugen keine neue Übephase oder zweiten Reset. Eine später erst entstandene neue Aufgabenidee ist kein Nachtrag; eine Frist oder ein alter Vorbereitungsbeweis ist nicht erforderlich. | D-13, D-25, D-32 |
| I-18 | Werk und Aufgabe bleiben eigenständig; ein Werk kann mehrere Hauptaufgaben in unterschiedlichen Zuständen haben, ohne zwangsweise Statusgleichschaltung. Gemeinsame Werkangaben haben eine eindeutige maßgebliche Datenquelle; Vorspielreife ist Werkmerkmal, und eine Verknüpfung veröffentlicht keine privaten Lehrerinhalte. | D-14 |
| I-19 | Nur das Speichern einer Unterrichtsnotiz erzeugt sofort einen datierten Notizverlaufseintrag mit erhaltenen Blöcken; reine Notiznutzung benötigt weder Aufgaben noch Kopplung noch Stundenabschluss. Die freie Planung bleibt ein interner Vorbereitungsentwurf und erzeugt keinen solchen Notizverlaufseintrag. | D-01, D-08, D-10, D-22, D-27, D-28, D-36 |
| I-20 | Vor „Archivieren und löschen“ muss die Archivierung nachweisbar erfolgreich sein. Scheitert sie oder bleibt ihr Erfolg unbestätigt, bricht der Ablauf ohne Löschung und ohne irreführende Erfolgsmeldung ab. Ist das Archiv erfolgreich, die Entkopplung aber nicht sicher beendet, bleibt der Zustand „Entkopplung ausstehend“; der Schüler wird nicht endgültig gelöscht, und die Entkopplung wird bei verfügbarer Serververbindung wiederholt. | D-23, D-29, D-33 |
| I-21 | Nicht dokumentierte oder bereits unwiederbringlich überschriebene Detailhistorie wird nicht ergänzt oder erfunden; verfügbare dokumentierte historische Stände bleiben ohne Verlust künftiger Änderungen erhalten. | D-13, D-23, D-29, D-32 |
| I-22 | Bestehende Funktionen und Daten einschließlich alter Planungstexte, Blöcke, Notizverläufe, Gelesen-Status von Schülerfragen, „offen seit“-Angaben, PDF-Inhalte und vertraulicher Grenzen bleiben erhalten. Vertraulichkeit richtet sich nach D-34/D-35: ausdrücklich private Notizen und Vorbereitungstexte erscheinen nur in der Privatfassung; normale freie Notizen erscheinen in der Standardfassung; fremde Schülerdatensätze, fremde Aufgaben/Rückmeldungen/Gruppenunterlagen und Kopplungsgeheimnisse werden nicht automatisch aufgenommen; beiläufige Erwähnungen anderer Schüler in freien Notiztexten sind ohne Einzelprüfung nicht garantiert ausgeschlossen; das interne Archiv bleibt vollständig. | D-24, D-28, D-29, D-34, D-35, D-36 |
| I-23 | Der Unterrichtsbereich ist die fachliche Zugehörigkeit nach Lehrkraft, Fach/Instrument, Unterrichtsform und gegebenenfalls konkreter Gruppe. Innerhalb eines Bereichs bleibt ein Termin ohne Verbindung eine eigene Unterrichtskarte oder bildet mit bewusst verbundenen Terminen eine gemeinsame Karte. Nur tatsächlich verbundene Termine teilen eine Karte; eine Karte besitzt genau eine Einstellung „Aufgaben verwenden“ sowie eigene Werke/Werkbezüge, Aufgaben, Punkte, Übephasen, Rückmeldungen und historische Stunden. Der Abschluss schreibt nur die zugehörige Karte fort, soweit die Aufgabenführung nach D-36 aktiv ist; andere Karten bleiben unberührt, auch wenn sie demselben Bereich angehören. Zusammenfassen dupliziert keine Aufgaben und verliert keine historischen Stände; unterschiedliche Einstellungen werden nicht stillschweigend zusammengeführt (`O-14`); unterschiedliche Lehrkräfte, Bereiche, Fächer, Formen oder Gruppen werden nicht vermischt. | D-07, D-11, D-26, D-30, D-36 |
| I-24 | Beim ausdrücklichen Stundenabschluss werden bei aktiver Aufgabenführung zuerst die bis dahin bewusst getroffenen Statusentscheidungen berücksichtigt; danach wird je Schüler und Karte geprüft, ob die Aufgabenführung aktiv ist. Nur bei aktiver Aufgabenführung werden die aktiven schülersichtbaren Aufgaben der zugehörigen Unterrichtskarte ermittelt und erhalten eine neue Übephase. Bei ruhender Aufgabenführung entstehen keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde; es werden keine Statusänderungen aus einer früheren Vorbereitung ausgeführt und keine Aufgabe automatisch pausiert. Pausierte oder abgeschlossene Aufgaben erhalten keine, ausdrücklich wieder aufgenommene aktive Aufgaben erhalten eine neue Übephase. Auswählen, Anzeigen, „dran“, ein Hinweistext oder bloßes Speichern der Vorbereitung sind keine Statusänderung; pausierte Aufgaben werden nie automatisch reaktiviert. | D-08, D-11, D-26, D-27, D-31, D-36 |
| I-25 | Eine inhaltliche Weiterentwicklung eines Übeauftrags wird als neuer Punkt unter der bestehenden Hauptaufgabe angelegt; der alte Punkt bleibt mit seiner Historie erhalten und kann abgehakt werden. Der neue Punkt wird erst beim nächsten ausdrücklichen Stundenabschluss bei aktiver Aufgabenführung veröffentlicht; eine rückwirkende Umdeutung des alten Punkts ist unzulässig. | D-03, D-13, D-25, D-32 |
| I-26 | Die PDF-Ausgabe bietet innerhalb der bestehenden Archivfunktion zwei Fassungen: die Standardfassung enthält normale freie Notizen, aber keine ausdrücklich privaten Inhalte; die Privatfassung ist ausdrücklich wählbar und enthält zusätzlich die privaten Inhalte. Die Privatfassung ist auf Titelseite und jeder Seite sowie am Dateinamen und an jeder privaten Textstelle zu kennzeichnen. Fremde Schülerdatensätze, fremde Aufgaben/Rückmeldungen/Gruppenunterlagen und Kopplungsgeheimnisse werden nicht automatisch aufgenommen; beiläufige Erwähnungen anderer Schüler in freien Notiztexten sind ohne Einzelprüfung nicht garantiert ausgeschlossen. Der Export weist auf dieses Risiko hin; das interne Archiv bleibt davon unabhängig vollständig. | D-23, D-29, D-34, D-35 |
| I-27 | Freie Unterrichtsnotizen sind standardmäßig normal und erscheinen in der PDF-Standardfassung; die Einordnung betrifft die PDF-Behandlung und überträgt die Notiz nicht automatisch in die Schüler-App. Ausdrücklich als „Nur für mich“ markierte Notizen/Textbereiche sowie lehrerinterne Vorbereitungstexte erscheinen nur in der Privatfassung. Auch bisherige unmarkierte Notizen gelten als normal, ohne nachträgliche Einzelfreigabe. Beim Standardexport erscheint der Hinweis auf mögliche ältere unmarkierte Notizen und auf beiläufige Erwähnungen anderer Schüler; ohne Einzelprüfung ist deren vollständiger Ausschluss nicht garantiert. Eine Pflichtprüfung, automatische Inhaltserkennung oder garantierte Anonymisierung besteht nicht. Fremde Schülerdatensätze, fremde Aufgaben/Rückmeldungen/Gruppenunterlagen und Kopplungsgeheimnisse werden nicht automatisch aufgenommen; das interne Archiv bleibt vollständig. | D-04, D-24, D-29, D-34, D-35 |
| I-28 | Die Aufgabenverfügbarkeit wird für jeden Schüler auf jeder Unterrichtskarte getrennt abgeleitet: `card.tasksEnabled || isCoupled(studentId)`. Ist die Karte **Ein**, ist die Aufgabenoberfläche für nicht gekoppelte Schüler verfügbar; ist sie **Aus**, ist sie für nicht gekoppelte Schüler vollständig ausgeblendet, auch bei vorhandenen laufenden, pausierten oder abgeschlossenen Aufgaben, Punkten, Rückmeldungen oder früheren Verläufen. Bei gekoppelten Schülern ist sie unabhängig von der Karteneinstellung auf allen zugehörigen Karten verfügbar; eine ausstehende Entkopplung zählt als gekoppelt. Die gespeicherte Karteneinstellung wird durch die Kopplung nicht überschrieben; eine Anzeige zeigt für gekoppelte Schüler wirksam Ein, gesperrt und mit Hinweis. **Verfügbarkeit und Aufgabenführung sind getrennte Begriffe und Aufrufstellen; sie haben derzeit denselben Wahrheitswert, dürfen aber nicht als Ersatz füreinander verwendet werden.** Es gibt keinen zusätzlichen Schalter pro Unterrichtsstunde und keine schülerspezifische Übersteuerung. Verbundene Termine teilen eine Karteneinstellung; die sichere Behandlung unterschiedlicher Ausgangswerte beim Verbinden/Trennen bleibt `O-14`; die gemischte Gruppenanzeige ist durch `O-16` entschieden. | D-22, D-30, D-36 |
| I-29 | Die kartenbezogene Einstellung „Aufgaben verwenden“ steuert Aufgabenverfügbarkeit und künftige Aufgabenführung, ist aber kein Aufgabenstatus. Bei Karte **Aus** und nicht gekoppeltem Schüler ruht die Aufgabenführung; das Umschalten, Koppeln oder Entkoppeln darf keine Aufgaben, Punkte, Zustände, Häkchen, Reihenfolgen, Rückmeldungen, Veröffentlichungen, Übephasen, Notizen, Vorbereitungen, Verläufe, Archiv- oder PDF-Daten verändern oder löschen. Es pausiert keine Aufgabe automatisch, erzeugt keine Veröffentlichung, keine neue Übephase und keinen Feedback-Reset und holt keine ausgefallene Phase nach. Es gibt keine gespeicherte Statusvormerkung; beim Wiedereinschalten erscheinen dieselben IDs, Inhalte und Zustände. Erst ein späterer ausdrücklicher Stundenabschluss kann bei aktiver Aufgabenführung wieder eine Phase erzeugen. Verbinden und Trennen von Karten dürfen keine Aufgaben, Werke, Notizen oder historischen Zuordnungen verlieren; die Einstellungsfortführung bleibt `O-14`. Der einfache Notiz- und Vorbereitungsablauf nach D-28 bleibt unabhängig von Karteneinstellung, Aufgabenführung und Kopplung ohne Aufgabe oder zusätzlichen Pflichtabschluss nutzbar; „Speichern“ veröffentlicht keine Aufgaben. | D-10, D-24, D-25, D-28, D-29, D-30, D-34, D-36 |

## 7. Beispiele und Akzeptanzfälle

Alle Namen und Daten sind erfunden. Dies sind fachliche Prüffälle für spätere Architektur, automatisierte Tests, Sichtprüfungen und Gerätetests – keine Aussage über bereits erfolgreiche Tests.

### 7.1 Jonas: lang laufende Hauptaufgabe und drei Übephasen

Jonas’ Unterrichtskarte steht auf **„Aufgaben verwenden: Ein“**. Hauptaufgabe: **„Mozart: Violinkonzert D-Dur KV 211, 1. Satz“**, optional mit dem vorhandenen Werk verknüpft. Jede Zeile setzt eine tatsächlich gehaltene und abgeschlossene Stunde voraus.

| Stunde | Einmalige Arbeit der Lehrkraft | Veröffentlichter Stand für die neue Übephase | Historie und Rückmeldung |
|---|---|---|---|
| 03.11.2026 | Aufgabe anlegen; „Fingersätze machen“, „Intonation verbessern“, „Takt 1–10 üben“ hinzufügen. | Dieselbe neue Aufgabe mit drei offenen Punkten. | Erste Übephase und Rückmeldungsrunde; ursprünglicher Stand bleibt gespeichert. |
| 10.11.2026 | „Fingersätze machen“ abhaken; andere Punkte unverändert weiterführen. | Intonation und Takt 1–10 offen; Fingersätze erledigt. | Zweite Übephase; frühere Rückmeldung bleibt der ersten zugeordnet. |
| 17.11.2026 | „Takt 1–10 üben“ abhaken; „Takt 11–20 üben“ und „Bogentechnik beachten“ ergänzen. | Intonation, Takt 11–20 und Bogentechnik offen; erledigte Punkte bleiben nachvollziehbar. | Dritte Übephase; keine neuen „Geübt/Klappt“-Abfragen an einzelnen Punkten. |

**Erwartung:** „Intonation verbessern“ wird nicht kopiert oder wöchentlich neu eingegeben. Beim Blick auf den 10.11. sind Takt 11–20 und Bogentechnik noch nicht vergeben; ein heutiger Haken wirkt nicht rückwirkend. „Takt 1–10 üben“ wird am 17.11. abgehakt und bleibt als eigener Punkt mit Historie bestehen; „Takt 11–20 üben“ ist ein neuer Punkt und wird nicht durch rückwirkende Umdeutung des alten Punkts erzeugt. Eine spätere Korrektur erhält diesen ursprünglichen Stand. Nach Abschluss der Erarbeitung kann dasselbe Werk später mit einer neuen Hauptaufgabe erneut geübt werden. **Prüft:** D-02, D-03, D-10, D-11, D-13, D-14, D-32.

### 7.2 Mia: viele kleinere Punkte und einfache Bedienung

Mias Unterrichtskarte steht auf **„Aufgaben verwenden: Ein“**. Sie erhält mehrere kurze Hauptaufgaben mit wenigen Punkten. Die Lehrkraft hakt Punkte einzeln ab, sortiert sie und schließt nur bewusst eine ganze Aufgabe. Es gibt weder „Alle abhaken“ noch einen Jung-/Fortgeschritten-Schalter oder zusätzlichen Fortschrittsstatus. „Geübt/Klappt“ erscheint je Hauptaufgabe und Übephase. **Prüft:** D-01 bis D-03, D-11, D-15, D-18, D-19, D-22, D-36.

### 7.3 Paul: nur freie Unterrichtsnotizen

Paul ist nicht gekoppelt; seine Unterrichtskarte steht auf **„Aufgaben verwenden: Aus“**. Seine andere Unterrichtskarte kann unabhängig davon **Ein** sein. Sein Ablauf auf der Aus-Karte bleibt vollständig erhalten:

1. Paul öffnet „Vorbereiten“.
2. Er schreibt eine freie Unterrichtsnotiz als Vorbereitung.
3. Er speichert die Vorbereitung.
4. Später tippt er auf der Vorbereitungskarte „Notiz daraus machen“ (bei eingeschalteter Karte hieße der Knopf „Stunde daraus machen“; „+ Stunde“ öffnet dagegen immer leer, D-17).
5. In „Was war dran?“ hakt er ab, was dran war, und wählt „Vor dem Speichern noch bearbeiten“; die vorbereitete Freihandnotiz steht im Notizeditor bereit.
6. Er ergänzt oder ändert den Text.
7. Er drückt „Speichern“.
8. Die datierte Unterrichtsnotiz erscheint im bisherigen Unterrichtsverlauf.
9. Die verbrauchte Vorbereitung verschwindet aus den offenen Vorbereitungen; ihr übernommener Inhalt bleibt in der Unterrichtsnotiz erhalten.

Dafür sind weder eine Aufgabe noch eine Schülerkopplung noch ein zusätzlicher Stundenabschluss erforderlich. Auch bei eingeschalteter Kartenfunktion oder bestehender Kopplung bleibt reine Notizführung ohne Aufgabe möglich. „Speichern“ veröffentlicht keine Aufgabe; die Veröffentlichung erfolgt weiterhin ausschließlich über den ausdrücklichen Abschluss der tatsächlichen Unterrichtsstunde. Seine Notizen sind standardmäßig normal und erscheinen in der PDF-Standardfassung; markiert er eine Notiz oder einen geeigneten Textbereich als „Nur für mich“, erscheint dieser Teil nur in der Privatfassung. Notizverlauf, Werke und Erinnerungen bleiben nutzbar, ohne dass ausgeblendete oder erweiterte Aufgabenbedienelemente die Notiz verdrängen. **Prüft:** D-01, D-08, D-10, D-16, D-17, D-22, D-24, D-28, D-35, D-36.

### 7.4 Montag und Donnerstag: verbundene und nicht verbundene Karten

Derselbe Schüler hat bei derselben Lehrkraft im selben Unterrichtsbereich montags und donnerstags Einzelunterricht. Es gibt zwei fachlich zulässige Varianten:

- **Variante A – verbunden:** Die beiden Termine werden bewusst zu einer Unterrichtskarte verbunden. Beide Termine verwenden gemeinsame Aufgaben und Werke ohne Kopien. Nach den beiden tatsächlich abgeschlossenen Stunden existieren zwei getrennte Stunden mit eigener Notiz, Vorbereitung und Historie; die gemeinsame Karte wird durch jeden Abschluss in ihrer Übephase fortgeschrieben. Eine nicht besprochene aktive Aufgabe der Karte erhält dennoch nach jeder abgeschlossenen Stunde ihre neue Phase.
- **Variante B – nicht verbunden:** Dieselben beiden Termine bleiben eigenständige Unterrichtskarten. Jede Karte besitzt eigene Aufgaben, Werke, Übephasen und Historien. Der Abschluss am Montag schreibt nur die Montagskarte fort; die Donnerstagkarte bleibt unberührt, obwohl beide zum selben Unterrichtsbereich gehören. Auch hier bleiben die beiden realen Stunden getrennt dokumentiert.

Das Verbinden erzeugt keine Aufgabenkopien; in beiden Varianten gehen keine historischen Stände verloren. Jede Karte hat genau eine Einstellung „Aufgaben verwenden“. Haben die beiden Ausgangskarten unterschiedliche Einstellungen, muss die Verbindung eine ausdrückliche sichere Entscheidung verlangen; keine Einstellung darf stillschweigend gewinnen (`O-14`). Beim Trennen bleiben Aufgaben und Historien erhalten; die Fortführung der Einstellung ist ebenfalls `O-14`. Ein anderer Unterrichtsbereich desselben Schülers bleibt in jedem Fall eine eigene Karte und wird nicht mitverbunden. **Prüft:** D-06, D-07, D-10, D-11, D-23, D-30, D-36.

### 7.5 Gruppenunterricht: Emma ist abwesend

Emma hat bei Frau Rau Einzelunterricht und Gruppenunterricht. Beide Bereiche bilden getrennte Unterrichtskarten. Eine Gruppenstunde der konkreten Gruppe findet statt; Emma fehlt. Beim Abschluss erhält nur die zugehörige Gruppenkarte die gemeinsam neu vergebenen Aufgaben und eine neue Rückmeldungsrunde; Emmas Einzelkarte bleibt unberührt. Ihre Rückmeldungen, Punkt-Häkchen und gezielten Abweichungen bleiben individuell.

Für zwei Termine derselben konkreten Gruppe gilt:

- **Verbunden:** Beide Termine bilden eine gemeinsame Gruppenkarte. Der Abschluss eines Termins schreibt diese Karte für alle Gruppenmitglieder einschließlich Abwesender fort.
- **Nicht verbunden:** Beide Termine bleiben eigenständige Gruppenkarten. Der Abschluss eines Termins schreibt nur dessen Karte fort; die andere Karte derselben Gruppe bleibt unberührt.

Zwei verschiedene Gruppen bei Frau Rau bleiben in jedem Fall getrennt, auch bei gleichem Instrument; Geigenunterricht bei Frau Rau und Klavierunterricht bei Herrn Badde wären ohnehin getrennte Karten. Emmas Abwesenheit wird nicht mit einem ausgefallenen Einzelunterricht verwechselt. **Prüft:** D-11, D-12, D-26, D-30.

### 7.6 Datumskorrektur und ausgefallene Stunde

Eine vorbereitete Stunde wird auf einen anderen Termin verschoben. Identität und Vorbereitung bleiben erhalten; weder Verschieben noch Speichern erzeugt eine neue Runde. Fällt eine Einzelstunde aus, entstehen weder abgeschlossene Stunde noch neue Rückmeldungsrunde. Findet sie statt, reicht die Zeit aber für eine lediglich vorbereitete geplante Aufgabe nicht, bleibt diese geplant und unveröffentlicht, sofern die Lehrkraft sie nicht bewusst vergibt. Zwei reale Stunden am selben Ersatzdatum bleiben getrennt dokumentierbar. **Prüft:** D-06, D-08, D-10, D-11.

### 7.7 Vertraulichkeit und spätere Sichtbarkeitsumstellung

Eine aktive Hauptaufgabe enthält öffentliche und private Punkte; zusätzlich existieren eine vollständig private Aufgabe und eine private Vorbereitung. Nur tatsächlich freigegebene Inhalte werden Schülerdaten. Vorbereitete, später für Schüler vorgesehene Punkte sind unveröffentlicht, aber nicht automatisch mit Schloss markiert. Beim Umstellen der privaten Hauptaufgabe prüft die Lehrkraft bewusst jeden enthaltenen Punkt; historische ausdrücklich private Notizen bleiben unveröffentlicht. Bei der PDF-Weitergabe bleiben ausdrücklich private Notizen aus der Standardfassung ausgeschlossen; freie Notiztexte können beiläufige Erwähnungen anderer Schüler enthalten, worauf der Export hinweist. **Prüft:** D-04, D-05, D-08, D-13, D-15, D-34, D-35.

### 7.8 Nachträgliche Korrektur

Nach dem Stundenabschluss ergänzt die Lehrkraft einen versehentlich vergessenen Punkt, korrigiert einen Tippfehler und zieht einen irrtümlich ausgegebenen Punkt zurück. Der aktuelle Schülerstand kann aktualisiert werden. Jede Änderung erhält ihren tatsächlichen Zeitpunkt; der ursprünglich ausgegebene Stand bleibt rekonstruierbar; es entsteht keine zusätzliche Rückmeldungsrunde. Eine später erst entstandene neue Idee darf dagegen nicht als angeblich vergessener Unterrichtsinhalt nachgetragen werden. Erneutes Öffnen oder Korrigieren der abgeschlossenen Stunde löst weder eine zweite Vergabe noch einen weiteren Übephasen-Reset aus. **Prüft:** D-10, D-11, D-13, D-23, D-25, D-32.

### 7.9 Pause und Wiederaufnahme

Jonas pausiert eine Aufgabe und nimmt eine andere ausdrücklich wieder auf. Beim ausdrücklichen Stundenabschluss werden zuerst diese bewussten Statusänderungen wirksam; danach werden die aktiven, schülersichtbaren Aufgaben der zugehörigen Unterrichtskarte ermittelt. Die pausierte Aufgabe erhält keine neue Übephase, die wieder aufgenommene aktive Aufgabe erhält eine neue. Bloßes Anzeigen, Auswählen oder „dran“ wäre keine Statusänderung; das Speichern der Vorbereitung allein aktiviert ebenfalls nichts. Eine pausierte Aufgabe behält Identität, Punkte und Häkchen. Nach dem optionalen Pausenende erscheint höchstens „Pause vorbei – Wieder aufnehmen“. Erst eine bewusste Lehreraktion nimmt dieselbe Aufgabe wieder auf. Kein Popup, Ton oder automatischer Start erfolgt. **Prüft:** D-02, D-08, D-11, D-20, D-27, D-31.

### 7.10 Archiv, ausstehende Entkopplung und Löschschutz

Ein gekoppelter Schüler hat keine freien Unterrichtsnotizen, aber Stunden, Aufgaben, Punkte, Werke, Rückmeldungen, Übephasen und spätere Korrekturen. Das vorhandene Archiv enthält den vollständigen verfügbaren Verlauf und kann ihn ohne neue Exportoberfläche als PDF ausgeben. Zwei Wochentage bleiben getrennt. Ausdrücklich private Inhalte gelangen nicht unbeabsichtigt in eine Schülerausgabe. Bei einem Archivfehler wird der Schüler nicht stillschweigend gelöscht.

Das Archiv wird erfolgreich erstellt, die serverseitige Entkopplung der Schüler-App scheitert jedoch. Qupil zeigt „Entkopplung ausstehend“, löscht den Schüler nicht endgültig, behält das Archiv und versucht die Entkopplung automatisch erneut, sobald die Serververbindung wieder verfügbar ist. Das Schülerhandy muss dafür nicht erreichbar sein; maßgeblich ist die sichere Aufhebung der Serverfreigabe. Es erscheint keine irreführende Erfolgsmeldung. **Prüft:** D-07, D-13, D-23, D-24, D-29, D-33.

### 7.11 Mehrgeräte-Synchronisation und alte Apps

Eine neue Rückmeldungsrunde und verspätete Antworten mehrerer Geräte dürfen nicht durch alte Antworten oder ältere App-Versionen unberechtigt überschrieben werden. Ausdrücklich private neue Inhalte dürfen durch alte Versionen weder veröffentlicht noch verloren gehen. **Erwartung ist das Schutzziel, nicht eine bereits gewählte technische Lösung.** Kompatibilitätsgrenzen müssen später dokumentiert und getestet werden. **Prüft:** D-04, D-11, D-24; offen: O-05, O-06.

### 7.12 Kein Rückschritt

Bestehende Notizen, Notizblöcke, Planung, Werke, Vorspielverhalten, Erinnerungen, Aufgaben, Einzel- und Gruppenbetrieb, verknüpfte Unterrichtstage, Kartenmenü, Kopplung, Sync, Schüleransichten, Archive und PDF-Inhalte funktionieren nach der späteren Umstellung weiter. Pauls Ablauf wird nicht komplizierter; Jonas' erweiterte Funktionen bleiben direkt erreichbar. **Prüft:** D-01, D-14, D-17, D-21 bis D-24, D-30 bis D-36.

### 7.13 Zwei PDF-Fassungen

Ein gekoppelter Schüler besitzt einen dokumentierten Unterrichtsverlauf mit Stunden, Werken, Aufgaben, Punkten, Rückmeldungen, einer normalen freien Stundennotiz, einer älteren unmarkierten Notiz, einer ausdrücklich als „Nur für mich“ markierten Notiz beziehungsweise einem so markierten Textbereich, Schülerfragen samt Gelesen-Status, offener Planung, lehrerinternen Vorbereitungstexten und Leihinstrument-Informationen. Der bestehende PDF-Export bietet zwei Fassungen, ohne einen zweiten Exportknopf:

- Die **Standardfassung** enthält den für die Weitergabe geeigneten Verlauf einschließlich der normalen und der älteren unmarkierten freien Notizen, aber ohne ausdrücklich private Inhalte und ohne lehrerinterne Vorbereitungstexte; fremde Schülerdatensätze, fremde Aufgaben/Rückmeldungen/Gruppenunterlagen und Kopplungsinformationen werden nicht automatisch aufgenommen. Freie Notiztexte können beiläufige Erwähnungen anderer Schüler enthalten; ein vollständiger Ausschluss ist ohne Einzelprüfung nicht garantiert. Beim Export erscheint der verständliche Hinweis auf ältere unmarkierte Notizen und auf dieses Risiko; ohne inhaltliche Prüfung ist das Standard-PDF nicht pauschal als bedenkenlos weitergebbar zu bezeichnen. Eine verpflichtende Einzelprüfung aller historischen Notizen ist nicht erforderlich.
- Die ausdrücklich gewählte **Privatfassung** enthält zusätzlich die privaten Lehrerinformationen zum betreffenden Schüler, insbesondere die als „Nur für mich“ markierten Notizen/Textbereiche und die lehrerinternen Vorbereitungstexte, soweit sie zum betreffenden Schüler gehören. Sie trägt „LEHRERINTERN – MIT PRIVATEN NOTIZEN“ auf der Titelseite und jeder Seite, ist am Dateinamen erkennbar, und jede einzelne private Textstelle ist zusätzlich mit „Private Lehrernotiz“ gekennzeichnet. Fremde Schülerdatensätze, fremde Aufgaben/Rückmeldungen/Gruppenunterlagen und Kopplungsinformationen werden auch hier nicht automatisch aufgenommen; beiläufige Erwähnungen in freien Texten bleiben möglich.

Das interne Archiv bleibt unabhängig von der PDF-Auswahl vollständig und bewahrt Schülerstammdaten, Kontakte, dokumentierte Unterrichtstermine, Aktivitäten, Notizen und Notizblöcke, Werke, Aufgaben, Punkte, Rückmeldungen, Schülerfragen/Antworten samt verfügbaren Zuständen, offene Planungen, lehrerinterne Vorbereitungstexte und relevante Leihinstrument-Informationen. Nie gespeicherte oder bereits unwiederbringlich überschriebene Daten werden nicht erfunden. **Prüft:** D-23, D-24, D-29, D-34, D-35.

### 7.14 „Aufgaben verwenden“: Karte Aus, vorhandene Aufgaben und Kopplung

**A – nicht gekoppelter Schüler, Karte Aus, vorhandene Aufgaben:** Ein nicht gekoppelter Schüler besitzt auf einer Unterrichtskarte laufende, pausierte und abgeschlossene Aufgaben, Punkte, einzelne Häkchen, Rückmeldungen und frühere Aufgabenverläufe. Die Karteneinstellung „Aufgaben verwenden“ steht auf **Aus**. Sämtliche aufgabenbezogenen Bedienelemente und Aufgabenabschnitte dieser Karte werden sofort ausgeblendet, auch die laufenden und pausierten Aufgaben. Die Aufgabenführung ruht: Ein späterer ausdrücklicher Stundenabschluss erzeugt für diese Karte keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde. Das Umschalten ändert keinen Aufgabenstatus automatisch. Es gibt keine gespeicherte Statusvormerkung; der Abschluss führt keine Statusänderung aus und verwirft keine Absicht. Es werden keine Aufgaben gelöscht, automatisch pausiert, abgeschlossen, wieder aufgenommen, neu veröffentlicht, mit einer neuen Übephase versehen oder zurückgesetzt. Aufgaben-IDs, Texte, echte Status, Häkchen, Reihenfolgen, Rückmeldungen, veröffentlichte Stände und Verläufe bleiben unverändert. Unterrichtsnotizen, Vorbereitung, Werke und Erinnerungen bleiben nutzbar; normales Speichern einer Unterrichtsnotiz erzeugt weiterhin den datierten Notizverlauf.

**B – gekoppelter Schüler, gespeicherte Karte Aus:** Die Karteneinstellung bleibt gespeichert **Aus**, aber für den gekoppelten Schüler sind Aufgabenoberfläche **und Aufgabenführung** auf dieser und allen seinen zugehörigen Karten zwingend aktiv. Wird die Karteneinstellung im Kontext des gekoppelten Schülers angezeigt, ist die wirksame Stellung **Ein** erkennbar, die Abschaltung ist gesperrt und wird verständlich erklärt. Die gespeicherte Karteneinstellung wird nicht überschrieben. Aktive Aufgaben folgen weiterhin den normalen Regeln für einen ausdrücklichen Stundenabschluss. Eine ausstehende Entkopplung zählt als gekoppelt. Nach sicher abgeschlossener Entkopplung ruht die Aufgabenführung bei Karte **Aus**.

**C – neue Kopplung bei Karte Aus:** Ein nicht gekoppelter Schüler hat eine ausgeblendete und ruhende Aufgabe. Er wird neu gekoppelt. Aufgabenoberfläche und Aufgabenführung sind für ihn nun zwingend aktiv. Die Kopplung selbst veröffentlicht die Aufgabe nicht und startet keine neue Übephase oder Rückmeldungsrunde. Die Aufgabe bleibt in ihrem bisherigen Zustand; erst ein ausdrücklicher Stundenabschluss kann sie nach den bestehenden Regeln neu veröffentlichen oder mit einer neuen Übephase versehen.

**D – zwei Karten desselben Schülers:** Derselbe Schüler hat zwei unabhängige Unterrichtskarten. Karte 1 steht auf **Aus** und dient nur freien Notizen; ihre Aufgabenführung ruht. Karte 2 steht auf **Ein** und nutzt Aufgaben, Punkte und Übephasen; ihre Aufgabenführung ist aktiv. Beide Einstellungen bleiben getrennt; der Abschluss einer Stunde schreibt nur die zugehörige Karte fort. Ein Wechsel der einen Karte verändert die andere nicht.

**E – Gruppenkarte mit gemischter Kopplung:** Eine Gruppenkarte steht auf **Aus**; ein Gruppenmitglied ist gekoppelt, ein anderes nicht. Für das gekoppelte Mitglied bleiben Aufgabenoberfläche und Aufgabenführung aktiv; für das nicht gekoppelte Mitglied ruht die Aufgabenführung. Bei einem Stundenabschluss entstehen für das ruhende Mitglied keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde; das gekoppelte Mitglied wird nach D-26 normal fortgeschrieben. Die gemeinsame Lehreroberfläche darf die Aufgaben nicht vollständig verbergen, die für das gekoppelte Mitglied erforderlich sind. Individuelle Häkchen, Rückmeldungen und Historien bleiben unverändert. Die Aufgaben bleiben mit dem Hinweis „aktiv wegen Kopplung“ sichtbar; Veröffentlichung und Runde entstehen je Mitglied getrennt (`O-16`/`O-16a`, entschieden am 15.12.2026).

**F – Notizführung, Archiv und Vertraulichkeit:** Der Paul-Ablauf nach §7.3 funktioniert mit Karte **Aus**, Karte **Ein**, bei ruhender Aufgabenführung und bei bestehender Kopplung ohne Aufgabe. Das interne Archiv und die bestehenden PDF-Fassungen bleiben vollständig und werden durch die Einstellung nicht um Aufgaben gekürzt; umgekehrt werden private Inhalte durch die Einstellung nicht sichtbar. Beim Umschalten geht kein historischer Eintrag und kein Archivinhalt verloren.

**G – Stundenabschluss bei Karte Aus:** Eine Karte steht auf **Aus**, besitzt aber noch aktive, schülersichtbare Aufgaben aus einer früheren Zeit. Ein ausdrücklicher Stundenabschluss bleibt für die tatsächliche Stunde und ihre Notizen möglich, erzeugt aber keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde. *(Umsetzung nach Variante 3A, Nutzerentscheidung 17.12.2026: Bei einer Karte, deren Aufgabenoberfläche aus ist, hat das Notizfenster keinen Knopf „Stunde abschließen“; die Stunde ist mit dem Speichern der datierten Notiz dokumentiert, D-28.)* Es gibt keine zusätzliche Warnung oder Bestätigung. Vorhandene Veröffentlichungen, Rückmeldungen, Häkchen, Verläufe und Archive bleiben unverändert. Es gibt keine gespeicherte Statusvormerkung; der Abschluss ändert keinen Aufgabenstatus und pausiert keine Aufgabe automatisch. Wird die Karte wieder eingeschaltet, erscheinen dieselben Aufgaben und Zustände. Wiederholtes Abschließen erzeugt keine doppelte Phase.

**H – Wiedereinschalten:** Wird die Karteneinstellung wieder auf **Ein** gestellt, erscheinen die vorherigen Aufgaben mit genau ihren bisherigen IDs, Inhalten und Zuständen. Es findet keine automatische Wiederaufnahme zuvor ausdrücklich pausierter Aufgaben statt. Ausgefallene Übephasen werden nicht rückwirkend nachgeholt. Das Einschalten allein erzeugt keine neue Veröffentlichung oder Rückmeldungsrunde. Erst ein späterer ausdrücklicher Stundenabschluss kann bei aktiver Aufgabenführung wieder eine neue Übephase erzeugen. **Prüft:** D-01, D-04, D-10, D-11, D-13, D-22, D-24, D-25, D-26, D-28, D-29, D-30, D-31, D-34, D-36; entschieden: O-15, O-16/O-16a; O-18 historisch aufgehoben.

### 7.15 Gemischt arbeitende Lehrkraft: vier Karten, zwei Arbeitsweisen

Eine Lehrkraft verwendet Qupil dauerhaft gemischt. Alle Namen und Daten sind erfunden.

- **Karte A – Aus:** kurze freie Stichpunkte pro Stunde; keine Aufgabenoberfläche, keine Aufgabenpflicht. Der Notizablauf nach §7.3 funktioniert vollständig.
- **Karte B – Ein:** langfristige Arbeit an einem komplexen Werk mit Hauptaufgaben, Punkten, Übephasen und Rückmeldungen. Die Aufgabenoberfläche ist verfügbar; der einfache Notizablauf bleibt daneben möglich.
- **Karte C – Aus:** wieder ausschließlich freie Unterrichtsnotizen, ohne dass vorhandene Daten der Karten A oder B sichtbar oder verändert werden.
- **Karte D – Ein, zwei bewusst verbundene Unterrichtstage:** beide Termine bilden eine Karte und teilen dieselbe Einstellung sowie denselben Aufgabenverlauf. Der Abschluss eines der beiden Termine schreibt nur diese verbundene Karte fort.

Derselbe Schüler kann zusätzlich zwei getrennte Karten besitzen: eine Aus-Karte für freie Notizen und eine Ein-Karte für Aufgaben. Die Karten bleiben in Navigation, Vorbereitung, Stundenabschluss, Historie, Archiv und PDF getrennt. Das komplexe Aufgabenmodul darf den einfachen Ablauf der Aus-Karten nicht verkomplizieren; umgekehrt darf die einfache Karte keine Aufgabenfunktionen der Ein-Karte ausblenden oder verändern.

Bei einer Aus-Karte mit vorhandenen Aufgaben ruht die Aufgabenführung: Der Abschluss einer Stunde erzeugt dort keine neue Aufgabenphase; vorhandene Aufgaben und Status bleiben unverändert. Es gibt keine gespeicherte Statusvormerkung. Wird die Karte später auf Ein gestellt, erscheinen dieselben Aufgaben und Zustände; ausgefallene Phasen werden nicht nachgeholt. Erst beim nächsten ausdrücklichen Stundenabschluss entstehen für die dann aktiven, schülersichtbaren Aufgaben wieder neue Übephasen – auch wenn keine Aufgabenstatus geändert wurden. Ausgefallene Übephasen werden nicht rückwirkend nachgeholt.

Wird einer der beteiligten Schüler gekoppelt, erzwingt die Kopplung Aufgabenverfügbarkeit und Aufgabenführung auf allen seinen Karten, ohne die gespeicherten Kartenwerte zu überschreiben. Die Lehrkraft kann auf einer Aus-Karte weiterhin ausschließlich freie Notizen schreiben. **Prüft:** D-01, D-10, D-11, D-17, D-22, D-24, D-28, D-30, D-31, D-36; entschieden: O-15, O-16/O-16a; O-18 historisch aufgehoben; offen: O-14.

## 8. Offene Fragen und entschiedene Rückfragen

`O-01` bis `O-11` waren die elf offengehaltenen Architektur- beziehungsweise UI-Themen; sie sind inzwischen durch die Roadmap technisch beantwortet, eingeplant oder (O-09) erledigt. `O-12` war eine bei der Konsolidierung sichtbar gewordene fachliche Mehrdeutigkeit der älteren Quellen und ist durch D-25 entschieden; die Rückfrage bleibt mit ihrem ursprünglichen Anlass als abgeschlossen dokumentiert. `O-13` war die aus D-33 folgende technische Architekturfrage (jetzt beantwortet). `O-16` (mit der Teilfrage `O-16a`) und `O-17` sind am 15.12.2026 entschieden; `O-14` ist weiterhin offen. `O-15` ist am 08.12.2026 entschieden. `O-18` ist historisch und durch die Vereinfachungsentscheidung aufgehoben. `F-01` ist durch D-35 (Variante B) entschieden. Kartenbezogenheit und Kopplungsvorrang sind **keine** offenen Grundsatzfragen; offen sind nur die genannten Detailfälle.

| ID | Status und Frage | Bezug | Wieder aufzugreifen |
|---|---|---|---|
| **O-01** | **Technisch beantwortet:** Roadmap §5.3 (Datenmodell) und `qupil2-datenbewahrung.md` §3 (Umstellung). Ursprüngliche Frage: Welche Tabellen, Objekte und Migrationen werden benötigt? Wie werden Korrektur-, Lösch- und Zusammenführungsbezüge migriert? Keine Schemaableitung aus diesem Dokument ohne gesonderten Entwurf. | D-02 bis D-14, D-23, D-28 | Vor Schemaentwurf und jeder Migration |
| **O-02** | **Technisch beantwortet:** Roadmap §5.2/§5.3 – Abschluss `lesson_close` je Schüler, Runde = ID des Abschlusses. Ursprüngliche Frage: Wie werden Vergabe, veröffentlichter Stand, Übephase und einzelne Rückmeldungsrunde technisch identifiziert und voneinander getrennt? | D-10 bis D-13 | Vor Daten- und Sync-Vertrag |
| **O-03** | **Technisch beantwortet:** Roadmap §5.2/§5.3 – unveränderliche Abschlüsse mit öffentlichem und internem Stand, Korrektur als neuer Abschluss. Ursprüngliche Frage: Welche Kombination aus Snapshots, Ereignissen oder Versionen bewahrt ursprüngliche Stände, Korrekturen, Löschungen und Zeitpunkte? | D-13, D-23 | Vor Historien- und Archiventwurf |
| **O-04** | **Technisch beantwortet:** Roadmap §5.3 – `lesson_card`, individuelle Kopien mit `group_key` und `own_fields`. Ursprüngliche Frage: Wie werden gemeinsame Gruppeninhalte und individuelle Häkchen, Rückmeldungen und Abweichungen technisch abgebildet? Wie werden Unterrichtsbereiche, Unterrichtskarten, konkrete Gruppen und bewusst verbundene Termine abgegrenzt, sodass keine Aufgaben zwischen Karten oder Gruppen wandern? | D-07, D-12, D-26, D-30 | Vor Gruppen- und Sync-Entwurf |
| **O-05** | **Technisch beantwortet:** Roadmap §5.1/§5.2 (Weg B, `task_feedback` je Runde). Ursprüngliche Frage: Wie werden alte Lehrer-/Schüler-Apps, verspätete Antworten und Mehrgeräteänderungen behandelt, ohne neue Daten oder Vertraulichkeit zu beschädigen? | D-04, D-11, D-24 | Vor Sync- und Kompatibilitätsentscheidung |
| **O-06** | **Beantwortet:** Keine Mindestversion nötig, weil das alte Schülerheft weiter geschrieben wird (Roadmap §11). Ursprüngliche Frage: Welche Mindestversionen der Schüler-App und gegebenenfalls der Lehrer-App werden benötigt? | D-15, D-24 | Nach Sync-Optionen, vor verbindlichem Rollout |
| **O-07** | **Technisch beantwortet:** Roadmap Phase 6 – Beta-Aufgaben werden übernommen, Beta-Rückmeldungen bleiben Rohdaten. Ursprüngliche Frage: Wie werden bisherige datumsbezogene `assigned`-Daten und ihre vorhandene Historie übernommen? Welche Altdaten sind belastbar, welche nicht? | D-06, D-11, D-13, D-23, D-28 | Vor Migrationsentscheidung; mit Bestandsprüfung |
| **O-08** | **Technisch eingeplant:** Roadmap Phase 2 (`piece_id`, Werkzustände bleiben unverändert). Ursprüngliche Frage: Wie werden heutige Werkzustände, Vorspielreife, Vorspielabschluss und gemeinsame Zustände im Zielmodell abgebildet? | D-14 | Vor Werk-/Migrationsentwurf |
| **O-09** | **Erledigt (16.12.2026):** Der Commit `ca6355a` ist auf GitHub nicht vorhanden; der Nutzer verzichtet auf die Klärung, weil das Zielmodell (Rückmeldung je Aufgabe und Runde, Roadmap §5.3 `task_feedback`) den Fix ersetzt. Ursprüngliche Frage: Wie wird mit dem lokalen BUG-003-Commit `ca6355a` und seiner datumsbezogenen Zwischenlösung umgegangen? Der Bestand wird dadurch nicht zum Zielmodell erklärt. | D-06, D-10, D-11 | Vor Architektur- und Branch-/Umsetzungsplanung |
| **O-10** | **Beantwortet:** Roadmap §9 (Phasen 0–8). Ursprüngliche Frage: Welche einzeln nutzbaren, zielkonformen Schritte und Übergänge sind tragfähig? | D-24, D-28 | Erst nach Architektur- und Migrationsentscheidungen |
| **O-11** | **Laufend:** entsteht in Roadmap Phase 3–5, jeweils mit Bildern vorab. Ursprüngliche Frage: Welche konkreten Komponenten, Sortieraktionen, Symbole, Platzierungen und Vertraulichkeitsauswahlen werden verwendet? Wie werden vorhandene Funktionen, die Einstellung „Aufgaben verwenden“ und die Auswahl der zwei PDF-Fassungen genau integriert? | D-01, D-15 bis D-18, D-20, D-23, D-34, D-36 | Bei UI-Konzept und Detailplanung |
| **O-12** | **Entschieden durch D-25 (05.12.2026):** Neue, nicht nur korrekturbedürftige Inhalte dürfen nicht zusätzlich eigenständig zwischen zwei abgeschlossenen Stunden veröffentlicht werden. Maßgeblich ist §5.25; nachträgliche Korrekturen und Ergänzungen bleiben §5.13 (D-13). | D-10, D-13, D-25 | Abgeschlossen am 05.12.2026 |
| **O-13** | **Technisch beantwortet:** `qupil2-datenbewahrung.md` §4 und `coupling.end_state` (Roadmap §5.3). Ursprüngliche Frage: Wie werden Archivierung, Zustand „Entkopplung ausstehend“, automatischer Wiederholungsversuch und endgültige Löschsperre technisch abgebildet und fehlerbehandelt? | D-29, D-33 | Vor Archiv-/Kopplungsarchitektur und Löschablauf |
| **O-14** | **Offen – fachliche Detailentscheidung:** Wie wird beim Verbinden zweier Unterrichtskarten mit unterschiedlichen Einstellungen „Aufgaben verwenden“ entschieden, ohne dass eine Einstellung stillschweigend gewinnt? Wie wird die Einstellung beim späteren Trennen fortgeführt, ohne Aufgaben, Werke, Notizen oder Historien zu verlieren? Empfehlung: ausdrückliche Lehrerentscheidung beim Verbinden, keine stille Auswahl; beim Trennen den gemeinsamen Wert auf beide Karten übernehmen. | D-30, D-36 | Vor Kartenverbindung/Trennung |
| **O-15** | **Entschieden am 08.12.2026 (Präzisierung von D-36, keine neue D-Nummer):** Bei gespeicherter Karte **Aus** und nicht gekoppeltem Schüler ruht die Aufgabenführung sofort. Die Aufgabenoberfläche wird ausgeblendet; ein späterer ausdrücklicher Stundenabschluss erzeugt keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde. Aufgaben werden nicht automatisch pausiert und behalten ihren echten Status; es gibt keine gespeicherte Statusvormerkung und keine automatische Pausierung. Vorhandene Veröffentlichungen, Rückmeldungen, Häkchen, Verläufe und Archive bleiben unverändert. Beim Wiedereinschalten erscheinen dieselben IDs, Inhalte und Zustände; ausgefallene Phasen werden nicht nachgeholt, erst der nächste ausdrückliche Abschluss kann wieder eine Phase erzeugen. Kopplung überstimmt die Aussetzung; ausstehende Entkopplung zählt als Kopplung. Begründung: Eine reine Notizkarte darf nicht unbemerkt Aufgabenfortschreibung erzwingen, ohne Aufgabenstatus zu verändern. | D-10, D-11, D-25, D-26, D-31, D-36 | Abgeschlossen am 08.12.2026 |
| **O-16** | **Entschieden am 15.12.2026 (O-16/O-16a): Der Aufgabenbereich der Gruppenkarte bleibt sichtbar, sobald mindestens ein Mitglied ihn wegen Kopplung benötigt, mit dem Hinweis „aktiv wegen Kopplung“ und der Zahl der betroffenen Mitglieder; Veröffentlichung und Rückmeldungsrunde werden je Mitglied getrennt gebildet, nur für Mitglieder mit aktiver Aufgabenführung.** Ursprüngliche Frage: Wie wird eine Gruppenkarte dargestellt, wenn die Karteneinstellung Aus ist und einzelne Mitglieder gekoppelt, andere nicht gekoppelt sind? Die Aufgaben müssen für gekoppelte Mitglieder erreichbar bleiben; nicht gekoppelte Mitglieder dürfen keinen falschen Verfügbarkeitsindikator erhalten. **Teilfrage O-16a:** Wie werden bei einem Gruppenabschluss Veröffentlichung und Rückmeldungsrunde je Mitglied so gebildet, dass gekoppelte Mitglieder normal fortgeschrieben und nicht gekoppelte Mitglieder nicht in eine neue Aufgabenrunde hineingezogen werden? Empfehlung: Aufgabenbereich zeigen, wenn mindestens ein Mitglied ihn zwingend benötigt; pro Mitglied wirksame Verfügbarkeit und Aufgabenführung kennzeichnen; getrennte Veröffentlichungen/Runden je Mitglied prüfen. | D-12, D-26, D-30, D-36 | Vor UI-Konzept Gruppenkarte und vor Gruppen-Veröffentlichungslogik |
| **O-17** | **Entschieden am 15.12.2026 (O-17): Bei der erstmaligen Umstellung starten alle Karten mit „Aufgaben verwenden: Ein“. Ein einmaliger Hinweis erklärt, dass die Aufgaben je Unterrichtskarte abschaltbar sind, und bietet den Knopf „Bei allen nicht gekoppelten Karten ausschalten“. Derselbe Knopf steht dauerhaft in den Einstellungen; er ist eine einmalige Aktion, kein Schalter. Gekoppelte Schüler sind ausgenommen (Kopplungsvorrang). Der Knopf ist eine bewusste Handlung der Lehrkraft, keine Voreinstellung; die Regel aus D-36, dass eine Voreinstellung bestehende Kartenwerte nicht überschreibt, bleibt davon unberührt.** Ursprüngliche Frage: Welchen Anfangswert erhalten Karten bei der erstmaligen Migration? Empfehlung: aktuellen allgemeinen Standard für neue Karten übernehmen (Fallback Ein), vorhandene individuelle Kartenwerte nie überschreiben; Karten mit bestehenden Aufgaben nicht stillschweigend anders behandeln. | D-30, D-36 | Vor der Migration |
| **O-18** | **Historisch – durch die Vereinfachungsentscheidung vom 08.12.2026 aufgehoben; keine aktuelle Anforderung.** Die frühere Variante A (Vormerkungen erhalten, späteres Übernehmen/Verwerfen) ist nicht mehr gültig. Die Vorbereitung enthält keine auszuführenden Statuswechsel; Statusentscheidungen werden durch eine bewusste Aufgabenbearbeitung getroffen. | D-10, D-27, D-31 (historisch) | Historisch; nicht wieder aufnehmen |
| **F-01** | **Entschieden durch D-35 (Variante B, 06.12.2026):** Freie Unterrichtsnotizen sind standardmäßig normal und erscheinen in der PDF-Standardfassung; auch bisherige unmarkierte Notizen gelten als normal, ohne nachträgliche Einzelfreigabe. Einzelne Notizen/Textbereiche können bewusst als „Nur für mich“ markiert werden und erscheinen nur in der Privatfassung. Beim Standardexport erscheint ein Hinweis auf mögliche ältere unmarkierte Notizen und auf beiläufige Erwähnungen anderer Schüler; keine verpflichtende Einzelprüfung, keine garantierte Anonymisierung. | D-04, D-24, D-29, D-34, D-35 | Abgeschlossen am 06.12.2026 |

### 8.1 O-15 ist entschieden; O-18 ist historisch; Detailprüfung der Fragen O-14 (offen), O-16 und O-17 (entschieden am 15.12.2026)

`O-15` ist am 08.12.2026 entschieden und kein offener Punkt mehr. `O-18` ist durch die Vereinfachungsentscheidung vom 08.12.2026 historisch aufgehoben; die frühere Variante A ist keine aktuelle Anforderung. Die folgenden Detailfragen sind keine offenen Grundsatzfragen. Kartenbezogenheit und Kopplungsvorrang bleiben verbindlich; entschieden werden muss nur die konkrete Behandlung der genannten Übergänge.

**O-14 – Verbinden und Trennen von Karten mit unterschiedlichen Einstellungen.** Szenario: Karte A steht auf **Ein** und enthält laufende Aufgaben; Karte B steht auf **Aus** und wird nur für freie Notizen genutzt; beide gehören zum selben Bereich und sollen verbunden werden.

- **Option 1 – ausdrückliche Lehrerentscheidung:** Beim Verbinden werden beide Werte und ihre Folge erklärt; die Lehrkraft wählt den gemeinsamen Wert. Beim Trennen wird der gemeinsame Wert auf beide Karten übernommen.
- **Option 2 – automatisch Ein, sobald eine Karte Ein ist:** Aufgaben bleiben sichtbar, aber die Nur-Notizen-Absicht von Karte B wird stillschweigend verändert.
- **Option 3 – automatisch Aus, sobald eine Karte Aus ist:** Die Notizabsicht bleibt erhalten, aber vorhandene Aufgaben von Karte A verschwinden unerwartet aus der Oberfläche.

**Risiken:** Eine automatische Auswahl kann wichtige Aufgabenfunktionen verbergen oder eine reine Notizkarte mit Aufgaben überziehen; beim Trennen können Aufgaben, Werke oder Historien falsch zugeordnet werden. **Empfehlung:** Option 1. Beim Verbinden keine stillschweigende Auswahl, keine Datenänderung an Aufgaben, Werken, Notizen oder Historien; beim Trennen den gemeinsamen Wert fortsetzen und die Auswirkung anzeigen.

**O-15 – entschieden am 08.12.2026: ruhende Aufgabenführung.** Steht eine Karte auf **Aus** und ist der Schüler nicht gekoppelt, ruht die Aufgabenführung sofort. Die Aufgabenoberfläche wird ausgeblendet; ein späterer ausdrücklicher Stundenabschluss erzeugt keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde. O-15 ist entschieden. Es gibt keine gespeicherte Statusvormerkung; das Umschalten selbst ist keine automatische Pausierung und der Abschluss führt keine Statusänderung aus einer früheren Vorbereitung aus. Vorhandene Veröffentlichungen, Rückmeldungen, Häkchen, Verläufe und Archive bleiben unverändert. Beim Wiedereinschalten erscheinen dieselben IDs, Inhalte und Zustände; ausgefallene Phasen werden nicht nachgeholt, erst der nächste ausdrückliche Abschluss kann wieder eine Phase erzeugen. Kopplung überstimmt die Aussetzung. Eine zusätzliche Warnung oder Bestätigung bei jedem Stundenabschluss ist nicht erforderlich. **Begründung:** Eine reine Notizkarte darf nicht unbemerkt eine Aufgabenfortschreibung erzwingen; die Aufgabenführung wird ausgesetzt, nicht gelöscht und nicht individuell pausiert.

**O-16 – Gruppenkarte mit gemischter Kopplung.** Szenario: Eine Gruppenkarte steht auf **Aus**; ein Mitglied ist gekoppelt, ein anderes nicht. Es gibt gemeinsame Aufgaben und individuelle Zustände.

- **Option 1 – Aufgabenbereich zeigen, sobald mindestens ein Mitglied ihn zwingend benötigt:** Die Verfügbarkeit wird pro Mitglied ausgewiesen; die gemeinsame Lehreroberfläche bleibt zusammenhängend.
- **Option 2 – getrennte Aufgabenbereiche je Mitglied:** Klarere individuelle Zuordnung, aber mehr Bedienschritte und eine zersplitterte Gruppenansicht.
- **Option 3 – Aufgaben erst zeigen, wenn alle gekoppelt sind oder die Karte Ein ist:** Einfach, verletzt aber den zwingenden Kopplungsvorrang.

**Risiken:** Eine gemeinsame Anzeige kann bei nicht gekoppelten Mitgliedern einen falschen Eindruck erwecken; getrennte Ansichten können Gruppenaufgaben und individuelle Stände vermischen. **Empfehlung:** Option 1 mit klarer, pro Mitglied abgeleiteter Kennzeichnung; keine Änderung individueller Rückmeldungen, Häkchen oder Historien durch die Anzeige.

**Teilfrage O-16a – gemeinsame oder individuelle Veröffentlichung/Runde:** Bei einem Gruppenabschluss müssen gekoppelte Mitglieder normal fortgeschrieben werden, während nicht gekoppelte Mitglieder bei Karte Aus keine neue Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde erhalten. Optionen: (1) getrennte Veröffentlichungen und Runden je Mitglied, (2) eine gemeinsame Gruppenveröffentlichung mit einer Empfängermenge und je Mitglied getrennten Runden, (3) gemischte Gruppenabschlüsse sperren. Option 3 verletzt den Kopplungsvorrang und ist nicht zulässig. Option 1 ist am klarsten, erzeugt aber mehr Einzelstände; Option 2 ist kompakter, darf aber kein schlafendes Mitglied in eine Runde hineinziehen.

Eine echte gemeinsame Gruppenveröffentlichung mit einem gemeinsamen öffentlichen Snapshot wäre mit dem bestehenden Pro-Schüler-Snapshot-, Datenschutz- und Konfliktmodell nicht ohne grundlegende Änderung vereinbar. Verträglich bleibt eine Gruppenaktion, die je Schüler getrennte Veröffentlichungen und Runden erzeugt; eine gemeinsame Hülle mit getrennten Schüler-Payloads wäre allenfalls eine technische Bündelung, kein gemeinsamer Snapshot. **Entschieden am 15.12.2026 (O-16/O-16a): Der Aufgabenbereich der Gruppenkarte bleibt sichtbar, sobald mindestens ein Mitglied ihn wegen Kopplung benötigt, mit dem Hinweis „aktiv wegen Kopplung“ und der Zahl der betroffenen Mitglieder; Veröffentlichung und Rückmeldungsrunde werden je Mitglied getrennt gebildet, nur für Mitglieder mit aktiver Aufgabenführung.** Das entspricht Option 1 zu O-16 und Option 1 zu O-16a; bestehende Schutzanforderungen werden nicht aufgeweicht.

**O-17 – Anfangswerte bei der Migration.** Szenario: Bestehende Unterrichtsbereiche und Termine werden zu Karten; es gibt noch keine individuellen Kartenwerte.

- **Option 1 – alle Karten Ein:** Einfach und erhält die bisherige Sichtbarkeit vorhandener Aufgaben; reine Notizlehrkräfte sehen zunächst mehr Aufgabenoberfläche als gewünscht.
- **Option 2 – allgemeine Voreinstellung beziehungsweise Fallback Ein:** Nutzt eine vorhandene allgemeine Präferenz, sonst Ein; kein Raten aus Aufgabendaten.
- **Option 3 – aus vorhandenen Aufgaben ableiten:** Karten mit Aufgaben Ein, andere Aus; wirkt intuitiv, erfindet aber eine nicht bestätigte Absicht und kann Aufgaben unerwartet ausblenden.

**Risiken:** Eine Ableitung aus Daten kann falsche Kartenwerte erzeugen; ein pauschales Aus kann vorhandene Aufgaben verbergen. **Empfehlung:** Option 2: vorhandene allgemeine Präferenz nur als Startwert, sonst Fallback Ein; keine Kartenwerte aus Aufgabeninhalten erfinden und keine bestehenden individuellen Werte überschreiben. **Entschieden am 15.12.2026 (O-17): Bei der erstmaligen Umstellung starten alle Karten mit „Aufgaben verwenden: Ein“. Ein einmaliger Hinweis erklärt, dass die Aufgaben je Unterrichtskarte abschaltbar sind, und bietet den Knopf „Bei allen nicht gekoppelten Karten ausschalten“. Derselbe Knopf steht dauerhaft in den Einstellungen; er ist eine einmalige Aktion, kein Schalter. Gekoppelte Schüler sind ausgenommen (Kopplungsvorrang).** Das entspricht Option 1 mit einem ausdrücklichen Weg zum Abschalten.

**O-18** ist historisch (siehe Tabelle) und wird nicht wieder aufgenommen.
## 9. Entscheidungs- und Änderungsprotokoll

**Datum der Bestätigungen:** 05.12.2026 durch den ausdrücklichen Konsolidierungsauftrag; D-25 wurde am selben Tag durch die ausdrückliche Zusatzentscheidung zu O-12 bestätigt. Die Festlegungen und Präzisierungen vom 06.12.2026 wurden im anschließenden fachlichen Nachbesserungsauftrag ausdrücklich bestätigt; D-35 wurde am 06.12.2026 als Entscheidung der früheren Fachfrage F-01 bestätigt. D-36 wurde am 06.12.2026 als ausdrückliche Nutzerentscheidung bestätigt, am 08.12.2026 von einer globalen auf eine kartenbezogene Regel überarbeitet und um die Entscheidung zu O-15 ergänzt. O-18 wurde am 08.12.2026 zunächst als Variante A entschieden und noch am selben Tag durch die Vereinfachungsentscheidung aufgehoben; die frühere globale Fassung bleibt nur als historischer Stand in diesem Protokoll erhalten. Die früher verwendeten Kürzel „1A“ bis „4A“ waren nur Optionsbezeichnungen des damaligen Konsolidierungsauftrags und sind keine fachlichen IDs; sie werden nicht weitergeführt. Ältere Quellen liefern Herkunft und technische Befunde, keine zweite aktuelle Norm. Bei einer späteren Änderung wird die jeweilige Formulierung in Abschnitt 5 ersetzt und dieses Protokoll fortgeschrieben; es entstehen keine zwei aktuellen Fassungen.

**15.12.2026:** O-16/O-16a (Anzeige mit Hinweis „aktiv wegen Kopplung“, Veröffentlichung und Runde je Mitglied getrennt) und O-17 (alle Karten starten mit Ein, Einmal-Knopf zum Abschalten im Hinweis und dauerhaft in den Einstellungen) wurden als Nutzerentscheidungen getroffen; die getrennte Bildung je Mitglied (O-16a) ist die technische Umsetzung der bestehenden Regel, dass ruhende Mitglieder in keine neue Runde gezogen werden. O-14 bleibt offen.

**16.12.2026:** Schülerfragen mit Antworten gehören nicht in die PDF-Standardfassung, sondern nur ins interne Archiv und in die Privatfassung (Ergänzung zu D-34, in der Roadmap als E8 geführt). O-09 ist erledigt (Zielmodell ersetzt den Fix).

| ID | Status | Herkunft und wesentliche Änderung gegenüber historischen Quellen |
|---|---|---|
| D-01 | beschlossen | Einfachheit und Nur-Notizen-Betrieb zum obersten Prinzip präzisiert; freie Notizführung und freie Planung bleiben vollständig erhalten, auch bei ruhender Aufgabenführung. |
| D-02 | beschlossen | Vier Zustände bestätigt; Pause und erneute Erarbeitung nach Abschluss eindeutig unterschieden; Zuordnung zur Unterrichtskarte ergänzt. |
| D-03 | beschlossen | Punktidentität bestätigt; „Alle abhaken“ aus dem Probierstand verworfen; inhaltliche Weiterentwicklung als neuer Punkt nach D-32. |
| D-04 | beschlossen | Privatheit von geplant/unveröffentlicht getrennt; Sichtbarkeitsprüfung ergänzt; zusätzliche private Notiztypen verworfen. |
| D-05 | beschlossen | Automatisches Schloss in der Vorbereitung durch „später schülersichtbar, zunächst unveröffentlicht“ ersetzt; Fortführung nach D-32. |
| D-06 | beschlossen | Konkrete Stunde erhält datumsunabhängige Identität und Zuordnung zu einer Unterrichtskarte; Kalenderdatum allein erzeugt keine Phase. |
| D-07 | beschlossen | Verbundene Unterrichtstage und getrennte reale Stunden ausdrücklich zusammengeführt; Termine desselben Bereichs können zu einer Unterrichtskarte verbunden werden, andere Karten bleiben unberührt. |
| D-08 | beschlossen | Vorbereitung bleibt lehrerseitig; Schülerkarte „Vorbereitet für …“ als Ziel verworfen; freie Hinweise und „dran“ sind keine Statusänderung; Statusentscheidungen werden erst durch eine bewusste Aufgabenbearbeitung getroffen; O-18 historisch aufgehoben. |
| D-09 | beschlossen | „dran“ bleibt bis zur bewussten Entfernung; keine Abschlussmaske; „dran“ ist keine Statusänderung nach D-31. |
| D-10 | beschlossen | Probierstand-„Speichern“ mit Verlaufsschritt durch eindeutiges Speichern/Abschließen und idempotente Runde ersetzt; Statusänderungen vor der Phase nach D-31; bei ruhender Aufgabenführung bleibt der Stundenabschluss möglich, erzeugt aber keine Aufgabenveröffentlichung, Übephase oder Rückmeldungsrunde; bei ausgeschalteter Aufgabenoberfläche ohne Knopf, die Notiz dokumentiert die Stunde (Variante 3A, 17.12.2026). |
| D-11 | beschlossen | Wochenlogik durch neue Phase nach jeder tatsächlich abgeschlossenen Stunde ersetzt; seit 06.12.2026 auf die zugehörige Unterrichtskarte begrenzt, andere Karten bleiben unberührt, auch wenn sie demselben Bereich angehören; seit 08.12.2026 nur bei aktiver Aufgabenführung, bei Karte Aus und nicht gekoppeltem Schüler ruht sie. |
| D-12 | beschlossen | Früher offenes Gruppenthema entschieden; gemeinsame Vergabe innerhalb der zugehörigen Gruppenkarte gilt auch für abwesende Mitglieder mit aktiver Aufgabenführung; individuelle Stände sind keine zusätzlichen Fortschrittsstufen. |
| D-13 | beschlossen | Rückwirkendes Verfälschen im Probierstand durch verfügbare dokumentierte Historie mit nachvollziehbaren Korrekturen ersetzt; seit 06.12.2026 keine Erfindung alter Zustände, kein Verlust künftiger Änderungen. |
| D-14 | beschlossen | Frühere offene Mehrfach-Erarbeitung eines Werks entschieden; Bestand und Vorspielverhalten geschützt; gemeinsame Werkangaben mit eindeutiger maßgeblicher Datenquelle. |
| D-15 | beschlossen | Datumsgruppierung und wöchentliche Frage durch „Das läuft“ und phasenbezogene Rückmeldung ersetzt; Aufgaben nach Unterrichtskarten getrennt. |
| D-16 | beschlossen | Leeres-Blatt-/explizite-Übernahme-Idee durch sofort sichtbare laufende Aufgaben ohne Duplikate ersetzt; Sichtbarkeit auf die zugehörige Unterrichtskarte begrenzt. |
| D-17 | beschlossen; präzisiert am 20.12.2026 | Zwei Haupteinstiege bestätigt; Integration des Bestands verbindlich, Detailplatzierung offen. „+ Stunde“ immer leer; die Vorbereitung wird an ihrer Karte angewählt („Stunde daraus machen“ bzw. „Notiz daraus machen“, Variante C). |
| D-18 | beschlossen | Wochenbalken durch Übephasenbalken präzisiert; kompakte Darstellung bestätigt; Balken sind keine Kalenderwochen. |
| D-19 | beschlossen | Früher offener zusätzlicher Fortschrittsstatus verworfen; gilt auch für „individuelle Stände“. |
| D-20 | beschlossen | Pausenhinweis bestätigt und auf dezenten Hinweis ohne automatische Wiederaufnahme begrenzt, soweit die Aufgabe nach D-36 sichtbar ist. |
| D-21 | beschlossen | „Außerdem · nur für mich“ verworfen; bestehende Erinnerungen bleiben maßgeblich. |
| D-22 | teilweise ersetzt durch D-36 | Kein Nutzungstyp-Schalter und Aufgaben ohne Kopplung ausdrücklich bestätigt. Der frühere Ausschluss eines Schalters „Aufgaben verwenden“ ist durch D-36 ersetzt; die Kartenpräferenz ist keine Typisierung. Die übrigen Aussagen bleiben gültig. |
| D-23 | beschlossen | Früher fehlende PDF-/Archivanforderung ergänzt; vollständiger verfügbarer Aufgabenverlauf und Löschschutz verbindlich; zwei PDF-Fassungen nach D-34; freie Notizen nach D-35 standardmäßig in der Standardfassung; Exporthinweis auf ältere unmarkierte Notizen und beiläufige Erwähnungen anderer Schüler. |
| D-24 | beschlossen | Bestandsschutz einschließlich alter Daten, PDFs, Kopplung und Mehrgeräteverhalten bestätigt; Gelesen-Status, „offen seit“ und Leihinstrument-Informationen ausdrücklich eingeschlossen. |
| D-25 | beschlossen | Beantwortet O-12: erstmalige Veröffentlichung neuer Aufgaben und Punkte nur im Stundenabschluss bei aktiver Aufgabenführung; nachträgliche Korrekturen nach D-13 und Punktfortführung nach D-32 bleiben unverändert. |
| D-26 | beschlossen | Gruppenphasen: Der Abschluss einer tatsächlich gehaltenen Gruppenstunde begründet für alle Gruppenmitglieder mit aktiver Aufgabenführung, auch Abwesende, eine neue Übephase nur bei den Aufgaben der zugehörigen Gruppenkarte und ihren individuellen Kopien; bei gemischter Kopplung ruht sie nur für nicht gekoppelte Mitglieder; andere Karten, auch derselben Gruppe beziehungsweise desselben Bereichs, sowie unabhängige Einzelaufgaben bleiben unberührt; O-16a am 15.12.2026 entschieden (Veröffentlichung und Runde je Mitglied getrennt). |
| D-27 | beschlossen | Vorbereitung ist ein gesicherter interner Entwurf: private Vorbereitungstexte und „dran“ werden sofort gespeichert und bleiben intern; schülerseitige Inhalte werden bei aktiver Aufgabenführung durch den bewussten Stundenabschluss veröffentlicht; die Vorbereitung enthält keine auszuführenden Statuswechsel; Statusentscheidungen erfolgen durch eine bewusste Aufgabenbearbeitung; Reihenfolge nach D-31. |
| D-28 | beschlossen | Bestehende einfache Notizführung und freie Planung bleiben vollständig erhalten und werden in „Vorbereiten“ integriert; bei reiner Notizführung erzeugt Speichern sofort einen datierten Notizverlaufseintrag ohne Abschlusspflicht, auch bei ruhender Aufgabenführung. |
| D-29 | beschlossen | Lehrerinternes Archiv umfasst alle verfügbaren relevanten Informationen einschließlich Schülerstammdaten, Kontakten, Aktivitäten, Schülerfragen/Antworten samt Gelesen-Status, „offen seit“-Informationen der Aufgaben, offener Planung, Vorbereitungstexten und Leihinstrument-Informationen; ausdrücklich „Nur für mich“-Inhalte bleiben archiviert; vertrauliche Inhalte sind zwischen interner und PDF-Fassung getrennt zu schützen; bei fehlgeschlagener oder unbestätigter Archivierung bricht der Löschablauf ab; Entkopplung nach D-33. |
| D-30 | neu beschlossen am 06.12.2026; am 08.12.2026 ergänzt | Unterrichtsbereich als fachliche Zugehörigkeit und Unterrichtskarte als eigenständige Zuordnung eines oder mehrerer bewusst verbundener Termine; Verbindung nur innerhalb desselben Bereichs beziehungsweise derselben konkreten Gruppe; jede Karte besitzt genau eine Einstellung „Aufgaben verwenden“; unterschiedliche Ausgangseinstellungen beim Verbinden und ihre Fortführung beim Trennen bleiben O-14; eine Karte besitzt eigene Aufgaben, Werke, Phasen, Rückmeldungen und Historien; andere Karten bleiben unberührt, auch wenn sie demselben Bereich angehören. |
| D-31 | neu beschlossen am 06.12.2026; am 08.12.2026 um die ruhende Aufgabenführung und die Vereinfachung ergänzt | Die bis zum Abschluss bewusst getroffenen Statusentscheidungen werden bei aktiver Aufgabenführung vor der Ermittlung der aktiven sichtbaren Aufgaben und vor der neuen Übephase berücksichtigt; pausierte/abgeschlossene Aufgaben erhalten keine, ausdrücklich wieder aufgenommene aktive Aufgaben erhalten eine neue Übephase. Bei ruhender Aufgabenführung entstehen keine neue Veröffentlichung, Übephase oder Rückmeldungsrunde; es werden keine Statusänderungen aus einer früheren Vorbereitung ausgeführt und keine Aufgabe automatisch pausiert. |
| D-32 | neu beschlossen am 06.12.2026 | Inhaltliche Weiterentwicklung als neuer Punkt unter der bestehenden Hauptaufgabe; alter Punkt bleibt mit Historie, keine rückwirkende Umdeutung; Veröffentlichung erst im nächsten ausdrücklichen Stundenabschluss bei aktiver Aufgabenführung; echte Korrekturen nach D-13. |
| D-33 | neu beschlossen am 06.12.2026 | Nach erfolgreicher Archivierung kann bei nicht sicher beendeter serverseitiger Entkopplung der Zustand „Entkopplung ausstehend“ entstehen; kein endgültiges Löschen bis zur sicheren Aufhebung, automatische Wiederholung bei Serververbindung, Archiv bleibt erhalten. |
| D-34 | neu beschlossen am 06.12.2026 | Zwei PDF-Fassungen innerhalb des bestehenden Exports: Standard mit normalen freien Notizen, aber ohne ausdrücklich private Inhalte/Vorbereitungstexte; fremde Datensätze/Kopplungsgeheimnisse nicht automatisch, beiläufige Erwähnungen anderer Schüler nicht garantiert ausgeschlossen, Exporthinweis; Schülerfragen nur in der Privatfassung (16.12.2026); ausdrücklich wählbare Privatfassung mit Kennzeichnung auf Titelseite, jeder Seite, Dateiname und jeder privaten Textstelle; interner Archivinhalt bleibt unabhängig und vollständig. |
| D-35 | neu beschlossen am 06.12.2026 | Beantwortet und schließt F-01 (Variante B): Freie Unterrichtsnotizen standardmäßig normal und in der Standard-PDF; die Einordnung betrifft die PDF-Behandlung, nicht automatisch die Schüler-App; auch bisherige unmarkierte Notizen ohne Einzelfreigabe normal; bewusste Markierung „Nur für mich“ für einzelne Notizen/Textbereiche; private Inhalte und Vorbereitungstexte nur in der Privatfassung; fremde Datensätze/Kopplungsgeheimnisse nicht automatisch; beiläufige Erwähnungen anderer Schüler in freien Notizen nicht garantiert ausgeschlossen; Exporthinweis ohne verpflichtende Einzelprüfung und ohne garantierte Anonymisierung; internes Archiv vollständig. |
| D-36 | neu beschlossen am 06.12.2026; am 08.12.2026 kartenbezogen überarbeitet und um O-15 ergänzt | Kartenbezogene Einstellung „Aufgaben verwenden“ mit Standard Ein für neue Karten und allgemeiner Voreinstellung; eine Karte kann unabhängig von anderen Karten desselben Schülers oder Bereichs Ein oder Aus sein; Kopplung hat Vorrang und überschreibt den gespeicherten Kartenwert nicht; Verfügbarkeit = Karte Ein ODER gekoppelt; bei Karte Aus und nicht gekoppeltem Schüler ruht die Aufgabenführung, ohne Aufgabenstatus zu ändern oder Phasen nachzuholen; Umschalten/Koppeln verändert keine Aufgaben-, Veröffentlichungs-, Übephasen-, Rückmeldungs- oder Archivdaten; keine Schalterleiste pro Stunde; Notiz- und Vorbereitungsablauf bleibt unverändert. Die frühere globale Fassung und die Probierstand-Regel `useTasks || s.coupled || s.tasks.some(t => t.state !== "done")` sind ersetzt und bleiben nur als historischer Stand in diesem Protokoll dokumentiert. |


Die sechs am 06.12.2026 aus dem fachlichen Nachbesserungsauftrag bestätigten Festlegungen sind wie folgt abgebildet: Die Festlegungen 1 (Unterrichtsbereich und Unterrichtskarte) und 4 (Zusammenfassung von Gruppenterminen) sind in D-30 gebündelt, weil sie dieselbe Karten- und Zuordnungsregel betreffen; Festlegung 2 (Statusänderungen vor der Übephase) steht in D-31, Festlegung 3 (inhaltliche Weiterentwicklung) in D-32, Festlegung 5 (sichere Entkopplung) in D-33 und Festlegung 6 (zwei PDF-Fassungen) in D-34. Die frühere offene Fachfrage F-01 ist zusätzlich durch D-35 (Variante B) entschieden. Die Bündelung vermeidet eine doppelte, potenziell widersprüchliche Kartenregel. D-36 wurde am 08.12.2026 kartenbezogen überarbeitet; die frühere globale Einstellung und ihre pauschale Sichtbarkeitsregel sind ersetzt. Die übrigen Aussagen von D-22 bleiben gültig. Gemischte Gruppenkarten (O-16/O-16a) und Migrationsstartwerte (O-17) sind am 15.12.2026 entschieden; die Kartenverbindung bleibt als O-14 offen; O-15 ist entschieden, O-18 historisch aufgehoben.

**Herkunft:** Dieses Dokument wurde am 05./06.12.2026 aus vier Vorgängerdateien konsolidiert (Grundkonzept und Ziel-Datenmodell vom 04.12., ursprüngliches Konzept vom 23.11., Konzeptteil des Probierstands); eine Herkunftsmatrix wies Abschnitt für Abschnitt nach, dass jeder fachlich gültige Inhalt hier steht oder bewusst verworfen wurde. Vorgängerdateien und Matrix wurden am 16.12.2026 entfernt und sind im Git-Verlauf einsehbar.

**Nächster Schritt:** Fachlich offen ist nur `O-14` (vor der Kartenverbindung, Roadmap Phase 7). Die Umsetzung folgt der Roadmap; aus diesem Dokument folgt keine Implementierung, Schemaentscheidung oder Migration automatisch.
