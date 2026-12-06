> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Grundsätze für eine aufgeräumte Oberfläche (Stand 20.11.2026)

Anlass (03.11.2026): Mit Planung, Geburtstagshinweisen und weiteren geplanten Funktionen droht das Layout zu „zerfasern“; schon die Mockups wirkten teils unübersichtlich. Kolleginnen und Kollegen sollen neue Funktionen nicht als „mehr Durcheinander“ erleben. Diese Grundsätze gelten für jede neue Funktion; Mockups zeigen vorher, wo sie hingehört. Die aufgeräumte Fassung ist die Präferenz („deutlich besser“), umgesetzt in Commit 0a2df04.

## Grundsätze
1. **Was jetzt zählt:** Die laufende Stunde (angeheftete lila Karte am Handy) zeigt pro Schüler genau eine Information: die Planung für heute, sonst die letzte Notiz – nicht beides (für eine Kurzübersicht zu viel).
2. **Nichts doppelt:** Was groß dasteht, steht nicht noch klein daneben (großes Geburtstagsband → keine Torte daneben). Gemeinsame Notizen oder Planungen einer Gruppe/eines Ensembles stehen einmal „für alle“, nicht unter jedem Schüler. Unterscheiden sie sich, pro Schüler eine Zeile.
3. **Listen bleiben ruhig, das Klemmbrett hat seine Spalte (geändert 20.11.2026):** Im Stundenplan steht das Klemmbrett (Planung) immer ganz rechts in einer festen Spalte, sein Platz bleibt ohne Planung frei – so sieht man untereinander auf einen Blick, ob alle Stunden geplant sind. Geburtstag und Erinnerung stehen links daneben; kein Zeichen verdeckt ein anderes. Der Kopf eines Unterrichts (Tablet) hält diese Spalte frei; Ensembles (ohne Schülerzeilen) zeigen ihr Klemmbrett dort. Vorher galt „höchstens ein Zeichen pro Zeile, Geburtstag › Erinnerung › Planung“ – dabei verdeckte der Geburtstag die Planung (Anlass: Foto vom iPad, 20.11.). Einzelheiten weiterhin erst beim Antippen (beim Schüler).
4. **Farben sparsam:** Lime nur für „heute / jetzt / Aktion“. Alles andere in Pflaume oder grau. Keine neue Signalfarbe pro Funktion (kein Orange).
5. **Abhaken räumt auf:** Hinweise, die man erledigen kann, haben einen Haken und verschwinden danach (auf allen Geräten), z. B. „Gratuliert“.
6. **Gruppen kompakt:** In der laufenden Stunde Schüler als kleine Chips (Initialen, Vorname, ggf. Torte) statt einzelner Karten; Tipp öffnet den Schüler.
7. **Neutrale Sprache:** Hinweise beschreiben, sie schreiben nichts vor („nachträglich gratulieren“ kann übergriffig wirken → „Hatte Geburtstag“).
8. **Hinweise = was heute noch kommt** (03.11. abends, ergänzt 05.11.): Oben im Stundenplan steht, was heute noch ansteht, bevor es dran ist – Geburtstage von Schülern, die heute noch kommen, Erinnerungen für einen Schüler, der heute noch kommt (mit der Uhrzeit seiner Stunde, bis sie beginnt; dann kommt wie bisher die Meldung zum Stundenbeginn), und Erinnerungen „beim Start“ (stehen jeden Tag, bis sie erledigt sind). Als eine Karte mit einer Zeile pro Hinweis (keine Kacheln nebeneinander, dort blieb am Handy die Hälfte unsichtbar), höchstens 4 Zeilen, der Rest unter „+ N weitere Hinweise“. Was gerade läuft, steht nicht zusätzlich oben (Band der laufenden Stunde). Vorspielkandidaten werden aktiv angesehen. Erinnerungen „bei jedem Unterricht“ stehen nicht oben (sie gälten für jede Stunde).
9. **Neue Funktion = vorhandener Platz:** Vor dem Bau klären, wo sie hingehört und was dafür wegfällt; zuerst Mockup mit vorher/nachher.
10. **Eingabefenster:** „Speichern“ ist immer gefüllt (Pflaume, weiße Schrift), „Abbrechen“ schlicht (seit edaee27).
11. **Kombinationen vorher durchdenken (20.11.2026, ausdrücklicher Wunsch):** Bei jeder neuen oder geänderten Anzeige vor dem Bau alle Kombinationen mit dem Vorhandenen durchgehen und gleich mit umsetzen und testen: Geburtstag heute/seit der letzten Stunde, Erinnerung, Planung (heute, kommend, überfällig), Einzel/Gruppe/Ensemble, Handy/Tablet/Desktop, hell/dunkel, und jede andere Stelle, die dieselbe Information zeigt (z. B. Stundenplan und Unterrichtsansicht).

## Erinnerungen für einen Schüler in den Hinweisen (gebaut in 0d57e5e)
- Anlass (05.11.2026): Eine neue Erinnerung für einen Schüler (z. B. Fotos für einen Wettbewerb machen) stand nicht oben bei den Hinweisen; erwartet war, dass sie am Tag der Stunde dort schon vorher zu sehen ist.
- Zeile: Glocke, „Karl: Probe mit der Klavierbegleitung absprechen“, rechts die Uhrzeit der Stunde. Tipp öffnet den Schüler (dort steht die Erinnerung über den Reitern zum Bearbeiten und Abhaken).
- Nur heute, nur bis die Stunde beginnt; Schüler mehrerer Stunden zählen mit der ersten. Reihenfolge der Hinweise: Geburtstag heute, Geburtstage seit der letzten Stunde, Erinnerungen für Schüler (nach Uhrzeit), Erinnerungen „beim Start“.
- Code: `ScheduleOverview.qml` (`lessonReminders`, Zeilenart `lessonReminder`).

## Planung im Stundenplan (20.11.2026)
- Das Klemmbrett steht, solange es für den Schüler eine Planung für den angezeigten Tag oder für heute bzw. später gibt (`plannedOn`); eine am Montag für die nächste Woche angelegte Planung ist also schon in dieser Woche zu sehen (statt Vorblättern; Wunsch aus dem Kollegium).
- Feste rechte Spalte, Geburtstag und Glocke links daneben (Grundsatz 3).
- Unterrichtsansicht: „Geplant: …“ für die Planung des Tages, sonst „Geplant für Di, 24.11.2026: …“ für die nächste kommende.
- UI-Test `plan-icon-coming`: Schüler mit Geburtstag heute, Planung für nächste Woche → Klemmbrett in seiner Zeile (Gegenprobe: mit dem alten Stundenplan schlägt der Test fehl).

## Geburtstage (gebaut in 0a2df04, Hinweise und Liste in 25de4d3)
- **Wann:** „Heute Geburtstag“ oder „Hatte Geburtstag“ seit der letzten Stunde des Schülers (Tag nach seiner letzten Notiz), mindestens die letzte Woche, höchstens 8 Wochen zurück (Sommerferien: Geburtstag am Ferienanfang liegt bei der ersten Stunde danach etwa 7 Wochen zurück; entschieden: 8 Wochen). Kein Ferienkalender nötig. Code: `Qupil::Birthday` (src/core/Birthday.*), Test `birthdays` in tst_core.
- **Beim Schüler:** großes limefarbenes Band, Torte schwarz direkt auf Lime (kein schwarzer Kreis), „Heute Geburtstag – Lena wird heute 11 Jahre alt.“ bzw. „Hatte Geburtstag – Sophie hatte am Samstag Geburtstag und ist 12 geworden.“; Haken „Gratuliert“ (schwarzer Kreis, Haken in Lime) räumt es bis zum nächsten Geburtstag weg, auf allen Geräten (Einstellung `birthday_greeted:<Schüler>` = Datum des Geburtstags).
- **Laufende Stunde:** ein limefarbenes Band für alle Geburtstage der Stunde (Gruppen: „Geburtstage – heute Lena (11) · seit der letzten Stunde: Paul (14), Hannah (13)“), ein Haken für alle.
- **Hinweise oben (seit 25de4d3):** nur Schüler, die heute noch kommen (nicht in der laufenden Stunde, nicht in einer vorbeigegangenen); verschwinden mit „Gratuliert“.
  - Heute: „Heute Geburtstag: Lena wird 11“, Torte auf Lime, rechts die Uhrzeit der Stunde; Tipp öffnet den Schüler.
  - Ein Schüler seit der letzten Stunde: „Geburtstag: Paul (Samstag, 14)“ ohne „hatte“ (sonst abgeschnitten), Uhrzeit rechts; Tipp öffnet den Schüler.
  - Mehrere: „Hatten Geburtstag: Sophie, Paul, Hannah“ in einer Zeile; Tipp öffnet Mehr › Geburtstage, die drei dort mit einem Streifen links markiert (bleibt stehen, solange die Seite offen ist; gewählt statt kurz aufleuchtender Fläche, die zu kräftig wirkte).
  - Reihenfolge: heute, seit der letzten Stunde, dann Erinnerungen für Schüler, dann Erinnerungen „beim Start“ (mit Schülername davor, falls zugeordnet).
- **Mehr › Geburtstage (seit 25de4d3):** durch die Zeit: „Hatten Geburtstag“ (letzte 8 Wochen, älteste oben), „Heute“, „Demnächst“ (60 Tage). Zeile: Name, darunter „13 geworden · Do, 29.10.2026 · vor 5 Tagen“ bzw. „wird 14 · …“; rechts „heute 14:45“ für Schüler mit Stunde heute; Gratulierte blasser mit Haken. `Data.birthdays(ahead, back)`.
- **Listen:** kleine Torte (lime = heute, Pflaume = seit der letzten Stunde) im Stundenplan, in der Tagesspalte, in der Schülerliste (am Avatar) und in der Unterrichtsansicht (Avatar + eine Zeile Text); Ensembles in der Tagesspalte: Torte mit Anzahl statt „5 Schüler“.
- Der Schalter „Geburtstagserinnerung“ (Unterricht und Veranstaltungen) schaltet alles ab.

## Laufende Stunde und Unterrichtsansicht (gebaut in 0a2df04)
- Einzelunterricht: Schülerkarte ohne letzte Notiz, wenn eine Planung da ist; Planung mit höchstens 3 Punkten („+ N weitere Punkte“).
- Gruppe/Ensemble: Chips für alle Schüler (kein „+ 2 Schüler“ mehr); darunter einmal „Geplant für heute · für alle“ bzw. „Datum · für alle: Notiz“, sonst eine Zeile pro Schüler (Planung oder letzte Notiz).
- Unterrichtsansicht: gemeinsame Planung bzw. letzte Notiz einmal oben („Letzte Notiz · für alle“), bei den Schülern nur Geburtstag, eigene Planung/Notiz oder Instrument.
- Tagesspalte (iPad, Desktop): Überschrift „Unterricht“ (nicht „Später heute“, das gehört zur Handy-Ansicht mit der laufenden Stunde oben); die laufende bzw. nächste Stunde steht in der Mitte, solange die Liste so weit scrollen kann (67ea0fa, 14c3800).
