# Prüfbericht Phase 3, Nacharbeiten: Ränder nach Runde 17, Vorbereitung wird zur Stunde, zweite Stunde, „dran“

Datum: 22.12.2026. Branch `feature/phase-3-nacharbeiten`, PR #30, Basis `main` mit PR #29 (`a1f030c1`). Vorgänger:
`.qupil-wissen/pruefberichte/2026-12-18-phase-3-lehreroberflaeche.md`. Alles zu Aufgaben, „dran“, Vorbereitungen und „Nur für mich“ gilt weiter nur im
Testmodus (Schema 8 für echte Daten). Auf echten Daten laufen die Teile zum Ersetzen (Nextcloud, WLAN), die Meldungen
dazu, die Erinnerungs-Pop-ups und die Gerätekennung.

## 1. Was sich ändert

**Entscheidungen des Nutzers vom 22.12.2026** (Bilder vorab, drei Fragen, je Variante A; `.qupil-wissen/projekt-entscheidungen.md`):
- Die Karte einer Vorbereitung zeigt die ausgewählten Aufgaben mit aufklappbaren Punkten, auch ohne geschriebenen Text.
  „dran“ und „für die Vorbereitung ausgewählt“ sind dasselbe.
- „Stunde daraus machen“ (Einzelunterricht, ab dem Tag der Stunde): Bei geschriebenem Text fragt „Was war dran?“, was in die
  Notiz kommt; die Aufgaben kommen von selbst mit. Hat die Stunde schon eine Notiz, kommt der Text unten daran. Der Rest
  bleibt für die nächste Stunde vorbereitet.
- Ist diese Stunde schon abgeschlossen, bietet die Karte „Auf nächste Stunde schieben“; „Verwerfen“ steht unter „⋯“.
- „+ Stunde“ an einem Tag mit abgeschlossener Stunde fragt: weitere Stunde oder diese ansehen. Jede hat eigene Notiz und
  eigenen Abschluss; der Verlauf nummeriert sie.
- „dran“ steht, bis es zurückgenommen wird, auch über den Abschluss. Mit „geschafft“ verschwindet es und ist wieder da,
  wenn „geschafft“ zurückgenommen wird.
- Der Hinweis „nicht abgeschlossen“ kommt bei einer reinen Vorbereitung erst ab Beginn der Stunde.
- Reihenfolge auf der Schülerseite: Aufgaben, Vorbereitungen, Unterrichtsverlauf, Notizen.

**Ränder aus den Prüfrunden 7 und 14 bis 17:** OP-56, OP-64 bis OP-70, OP-72, OP-74 bis OP-77, OP-79, OP-80 (Abschnitt „Offene Punkte“).

## 2. Wie es gebaut ist (zentral, eine Stelle je Frage)

- **„dran“:** `Practice::dueTasks` liest, `Practice::setDue` schreibt, sonst niemand. `lesson_entry.dran` hält seit Runde 2 nur, was sich in der
  Stunde geändert hat (gesetzt, zurückgenommen, verworfen); es gilt die Summe aller Stunden bis dahin (§8). Verschieben und Absagen
  gehen über `moveLesson`, `handMarks` und `cancelLesson`. Das Fenster schickt, was es geladen hat (`baseDue`), damit Marken eines anderen Geräts bleiben. Keine Schemaänderung.
- **Vorbereitung:** `lesson_entry.preparation` ist `prepared`, wenn „Vorbereiten“ die Stunde angelegt hat, und wird leer, sobald
  das Stundenfenster sie speichert. `DataService::practicePreparations` liefert die Karten, `postponePreparation` und
  `discardPreparation` bewegen Text und vorbereitete Stunde zusammen. Eine notierte oder abgeschlossene Stunde wird dabei nie
  bewegt.
- **Text in eine vorhandene Notiz:** `DataService::planIntoNote`, beide Zeilen durch den Türsteher, beide oder keine.
- **Zweite Stunde:** die Kennung `new` in `practiceLesson` und `savePracticeLesson`; gefragt wird an einer Stelle (`qml/Main.qml`), auch vom
  Stundenplan aus.
- **Türsteher (OP-56):** `DataService::changedToPrivate` vergleicht die privaten Teile von jetzt mit den geladenen: dieselben Wörter,
  gleich oft, nicht zugleich öffentlich. Alles andere lehnt weiter ab.
- **Ersetzen:** Wer noch arbeitet, sagt sich selbst an (`src/app/BackgroundWork.h`); späte Antworten für ein Konto oder ein Gerät, das es nicht mehr
  gibt, werden verworfen; „ersetzen“ wird nie still zu „zusammenführen“; jeder Grund hat eine Meldung.

## 3. Test zuerst

Rot vor Grün, je eigener Commit: `df26f8ab`/`37cdb1fa` (OP-80), `43a2639a`/`7b661b3e` (OP-64 bis OP-79), `38fa83f3`/`8212d96c` (OP-56, OP-67),
`97571e89`/`5622de5c` (OP-68), `6355ec42`/`834a306a` (OP-58 bis OP-61), `e73d073b`/`6f60a998` und `76379e71`/`e209abfa` (Befunde der beiden Vorprüfungen). Neu: `tests/tst_controllers.cpp` (Nextcloud und WLAN gegen
einen Server und ein zweites Gerät im Test), `tests/tst_reminders.cpp`, UI-Fall `practice-preparation`.
**Abweichung:** `8212d96c` und `5622de5c` waren committet, bevor die Regelprüfung „Datenweg ohne Test“ für `src/app/NoteFormat.cpp` grün war; der
fehlende direkte Test (`privateRanges`) kam mit `6355ec42`. Seitdem ist sie in jedem Commit grün.

## 4. Fünf Fälle vor dem Review

- **Leer/fehlt:** Planung ohne Stundenkarte, Vorbereitung ohne Text, Stunde ohne Notiz, Karte ohne Marken.
- **Abbruch mittendrin:** `planIntoNote` und das Verschieben laufen in einem Schreibvorgang; Notiz anderswo gelöscht: nichts halb.
- **Fremdes:** Aufgabe einer anderen Karte, Planung oder Notiz eines anderen Schülers werden abgelehnt.
- **Mehrere:** zwei Stunden am Tag, Listen in drei Stunden hintereinander, zwei Geräte.
- **Jeder Zustand:** vor, während und nach der Stunde; offen, gespeichert, abgeschlossen; beendeter Unterricht.

## Vorprüfung durch einen frischen Agenten

**Erster Agent** (hat den Code nicht geschrieben, Stand `93ed3b87`): 2 Blocker und 6 kleinere Befunde, alle behoben, je mit rotem Test in `e73d073b`
und Reparatur in `6f60a998`:
- Blocker: Eine Planung bei einem Schüler ohne Stundenkarte bot keinen Weg in die Stunde und ließ sich nicht verwerfen (`aPlanWithoutACard`).
- Blocker: Eine alte Vorbereitung zu verschieben löschte später gesetzte Marken (`movingAnOldPreparationKeepsLaterMarks`).
- Eine notierte Stunde wurde wieder „nur vorbereitet“ (`aWrittenLessonIsNoPreparation`); ein Ersetzen neben anderer Arbeit scheiterte stumm
  (`replaceBesideOtherWorkSaysSo`); der Netzfehler überdeckte den Grund der Pause (`aFailedCheckKeepsTheReasonOfThePause`); „Verwerfen“ im Fenster ging am
  gemeinsamen Weg vorbei (`qml/editors/NoteEditor.qml`); die vorhandene Notiz verlor Leerzeilen (`joinedNoteKeepsTheNote`); die Ordnerprüfung wurde nach einem kurzen
  Testmodus nicht wiederholt (`folderCheckedAgainAfterAShortTestMode`); Verwerfen nahm Marken mit, die die Karte nicht zeigt
  (`discardingKeepsWhatTheCardDoesNotShow`).
- Türsteher aus Sicht eines Angreifers (verschobene, verlängerte, geteilte, doppelte und zugleich öffentliche Stellen, Kopien, Planung): kein Weg gefunden.

**Zweiter Agent** auf die Reparaturen (Stand `6f60a998`): 1 Blocker und 4 kleinere Befunde, alle behoben, rot `76379e71`, Reparatur `e209abfa`:
- Blocker, durch die Reparatur entstanden: Eine Vorbereitung verlor ihre Aufgaben, wenn am neuen Tag eine verworfene lag
  (`movingAPreparationToADayWithADiscardedOne`).
- `preparingALessonSavedForLater`, `joinedNoteKeepsTheNote`, `preparationOfAnotherOrAnEndedLesson` (übrige Planung nach dem Ende verwerfen) und
  `aFailedCheckKeepsTheReasonOfThePause` (kein Thread).

**Dabei selbst gefunden:** Die Gerätekennung war beim Start mit vorhandenen Daten nicht vermerkt; nach einem Ersetzen blieb das alte Gerät in der
Liste des Ordners (`nextcloudReplaces`).

## 5. Läufe

Code-Stand `e209abfa`; danach nur Bericht, Fallliste der Sabotage und Prüfauftrag.

- **Sabotage voll** (Variante A): 248 Fälle, im Gesamtlauf 246 an der benannten Stelle erkannt, keiner unbemerkt. Zwei scheiterten an einer anderen
  Stelle und sind im Nachlauf wie benannt erkannt: „R3 UI ended lesson: hint still closes“ (ein Schritt davor war unter Last zu langsam, Fall unverändert) und
  „R16 held replace beside another hold“ (seit `6f60a998` gibt es zwei Sicherungen, der Fall schaltet jetzt beide aus). Ausgabe:
  `.qupil-wissen/pruefberichte/2026-12-22-phase-3-sabotage.txt`. Elf ältere Fälle erwarten seitdem genaue statt allgemeiner Texte; geprüft an den Ausgaben dieses Laufs.
- **`tools/dev/check-all.sh`** (lokal Qt 6.4): Regelprüfung streng ok, Gegentests der Regelprüfung 84 von 84, die des Sabotage-Werkzeugs 11 von 11, Bau ok, alle 15
  CTest-Programme ohne Oberfläche grün, 27 UI-Fälle je Handy und Tablet grün, Bilder angesehen.
- **CI (Qt 6.8.3)** auf `e209abfa`, Push- und PR-Lauf: Linux und Windows (mit allen UI-Fällen), Sanitizer, Project rules, Android, TestFlight-Textlänge und Übersetzungen
  grün. **macOS und iOS sind nicht gelaufen:** GitHub hatte keinen Mac frei („not acquired by Runner“). Sie müssen vor dem Merge grün sein (Pflichtprüfungen auf `main`).
- Davor waren Linux und Windows auf `93ed3b87` rot: drei UI-Fälle passten nicht zu den neuen Fenstern (ein doppelter Satz auf der Karte, ein Aufruf mit zu wenig Argumenten,
  Annahmen über frühere Fälle). Behoben in `6f60a998`.

## 6. Fragen an die Reviewer

1. Bitte den **ganzen neuen Code** prüfen, in der Tiefe, nicht nur diese Fragen: den vollständigen Diff `main...feature/phase-3-nacharbeiten`.
2. **„dran“ (`Practice::standingMarks`, `setDue`, `moveLesson`):** Gibt es eine Folge von Stunden, Terminen oder Geräten, in der eine
   zurückgenommene Marke wiederkommt oder eine gesetzte verschwindet?
3. **Türsteher (OP-56):** Er lehnt jetzt weniger ab. Kommt damit etwas, das anderswo „Nur für mich“ wurde, über ein altes
   Fenster, eine Kopie oder eine Planung wieder nach außen (S4)?
4. **`planIntoNote` und das Stundenfenster:** Kann Text der Notiz oder der Vorbereitung verloren gehen oder doppelt stehen?
5. **Ersetzen auf echten Daten:** Bleibt ein Weg, auf dem Daten gegen die letzte Entscheidung ersetzt werden, oder auf dem
   die Meldung etwas anderes sagt, als geschah?
6. **`noteDeviceId` beim Start** (echte Daten): Kann dadurch ein noch benutztes Gerät aus der Geräteliste des Ordners fallen?

## 7. Review-Runde 1 (23.12.2026)

ChatGPT meldete 2 Blocker, DeepSeek 1. Alle Befunde beider Reviews wurden am Code nachgeprüft und stimmen; alle sind behoben. Rot
`e45d2761`, Reparatur `790481da`.

| Befund | Einstufung | Reparatur | Test |
|---|---|---|---|
| ChatGPT B1: doppelte Leerzeichen verdecken, dass ein privater Teil auch öffentlich stand (S4) | Blocker | Vergleich ohne Rücksicht auf Leerzeichen, auch geschützte; ein leerer Bereich blockiert nicht | `aKnownPrivatePartDoesNotBlockAPublicChange` |
| ChatGPT B2: Verschieben auf einen Tag mit verworfener Vorbereitung verliert „dran“ einer pausierten Aufgabe | Blocker | `Practice::moveLesson` nimmt auch mit, was dort noch steht | `movingKeepsAMarkLeftByTheDiscardedOne` |
| DeepSeek 1: Vorbereitungen der Version davor werden nicht erkannt | Blocker (Regel Y) | einmal beim ersten Öffnen der Testdaten vermerkt; notierte, abgeschlossene und abgehakte Stunden nicht | `preparationsFromBeforeTheUpdateAreRecognized` |
| ChatGPT: ein drittes WLAN-Gerät bringt nach dem Ersetzen die alten Daten zurück (Rest von OP-79) | Später | jedes andere Gerät wartet auf seine eigene Antwort | `wifiReplaceKeepsAThirdDeviceWaiting`, `wifiMergeCountsForItsDevice` |
| DeepSeek 2: eine WLAN-Entscheidung nimmt ein Nextcloud-Ersetzen zurück (Rest von OP-80) | Später | ein Schein je Weg | `nextcloudReplaceGoesOnBesideWifi`, `wifiReplaceGoesOnBesideTheNextcloud` |
| DeepSeek 3: die Regel übersieht ein `return` davor (Rest von OP-80) | Später | erkannt, ebenso ein Aufruf nur unter einer Bedingung | `tools/dev/test_check_rules.py` |
| DeepSeek 4: „Diese Stunde ansehen“ öffnet irgendeine von zwei abgeschlossenen | Später | die zuletzt abgeschlossene | `theNewestClosedLessonOfTheDay` |
| ChatGPT W1: der Hinweis „nicht abgeschlossen“ kommt nicht, solange die Seite offen bleibt | Später | die Seite sieht alle 20 Sekunden nach der Uhr | UI `practice-preparation` |
| DeepSeek 5: ein Thread, der nicht startet, hält die Oberfläche 5 Sekunden an | Später | Meldung sofort; der Rest unter Windows ist OP-83 | `aThreadThatCannotStartIsToldAtOnce` |

**Falsch im vorigen Bericht:** OP-79 und OP-80 standen als „erledigt“, obwohl je ein bzw. zwei benannte Teile fehlten. Beide
Punkte sind jetzt Teil für Teil mit den Tests abgeglichen und in der Liste berichtigt.

**Vorprüfung der Reparaturen durch einen frischen Agenten** (Stand `6e3a7f10`): 2 Blocker und 4 kleinere Befunde, alle nachgestellt; rot
`711806ff`, Reparatur `b30cbcee`:
- Blocker: Zwei verworfene Vorbereitungen am selben Tag waren sich über „dran“ uneinig, eine zurückgenommene Marke kam wieder (`severalDiscardedOnesOnOneDay`).
- Blocker, durch die getrennten Scheine entstanden: Ein älteres WLAN-Ersetzen überholte die neuere Entscheidung zur Nextcloud (`theLatestDecisionCounts`).
  Wer neu entscheidet, wie die Daten zusammenkommen, nimmt jetzt beide Scheine zurück.
- „Zusammenführen“ mit einem Gerät gab andere wartende ungefragt frei; ein wartendes Gerät, das ein Update brauchte, ließ sich nicht mehr entscheiden
  (`aWaitingDeviceCanBeDecided`); eine abgehakte Stunde ohne Notiz wurde zur Vorbereitung. Behoben. Die fehlende dritte Antwort ist OP-82.

**Zweiter Blick** auf diese Reparaturen (Stand `b30cbcee`): kein Blocker, 4 kleinere Befunde; rot `2ab9d680`, Reparatur `25252072`: Eine Vorbereitung, die
weiterwandert, ließ am alten Tag eine zurückgenommene Marke stehen (`aMovedPreparationLeavesNoOldMarkBehind`, jetzt eine Stelle für Absagen und Verschieben:
`Practice::alignCancelled`); die Regel übersah den zweiten Aufruf unter einer Bedingung, nach einem `return` oder nach Beginn des Ladens; zwei Tests waren
nicht scharf genug. Der in OP-82 zuerst genannte Umweg half nicht immer und ist berichtigt.

**Bewusst so:** Nach einer wiederhergestellten Sicherung oder einem Ersetzen beantwortet man die Frage je Gerät einmal; vorher galt eine Antwort für alle. Ein
Punkt, der am Tag einer alten Vorbereitung auf der Aufgabenkarte abgehakt wurde, lässt sie als gehaltene Stunde gelten (nur Testdaten, einmalig, sichere Richtung).

**Selbst gefunden: rote Nachtläufe auf `main`** („UI test (desktop)“ und „iOS test“, seit dem 18.12.2026). Ursache im Test, nicht in der App: In niedrigen
Fenstern tippte er auf die schwebenden Knöpfe über „Wieder aufnehmen“. Lokal im Fenster 1000 × 660 nachgestellt und behoben. macOS und
iPhone (Tastatureinstellung, Laufzeit) zeigt erst der nächste Nachtlauf, siehe OP-81 (Phase 4).

**Läufe** (App-Code `25252072`; danach nur Tests und Fallliste `3f3c0eb3`, Bericht, Prüfauftrag):
- **Sabotage voll:** 269 Fälle, 263 im Gesamtlauf an der benannten Stelle erkannt, keiner unbemerkt. Sechs scheiterten an einem anderen Vergleich als dem
  benannten: Zwei Fälle erwarteten den Text des Scheins noch ohne Weg, vier trafen zuerst auf die neuen Vergleiche für Leerzeichen, die im Test vor den älteren standen. Erwartung
  und Reihenfolge berichtigt (`3f3c0eb3`), im Nachlauf mit drei Nachbarfällen 9 von 9 wie benannt erkannt. Ausgabe beider Läufe:
  `.qupil-wissen/pruefberichte/2026-12-23-phase-3-sabotage.txt`.
- **`tools/dev/check-all.sh`** (lokal Qt 6.4): Regelprüfung streng ok, Gegentests 94 von 94, alle 15 CTest-Programme, 27 UI-Fälle je Handy und Tablet grün; die vier
  Aufgabenfälle zusätzlich im niedrigen Fenster 1000 × 660 (Stand `790481da`).
- **CI (Qt 6.8.3)** auf `25252072`: Linux, Windows, Sanitizer, Project rules, Android und TestFlight-Textlänge im Push- und im PR-Lauf grün. **macOS und iOS sind
  im PR-Lauf grün**, im Push-Lauf desselben Commits bekamen sie keinen Mac und wurden abgebrochen. Vor dem Merge müssen sie auf dem letzten Commit grün sein.

## 8. Review-Runde 2 (23.12.2026)

Drei Reviews (DeepSeek und zweimal ChatGPT in getrennten Chats). Zusammen 4 verschiedene Freigabeblocker und 2 kleinere Hinweise; alle am Code nachgeprüft,
alle stimmen, alle behoben. Rot `1ee6c60e`, Reparatur `0556899a`.

| Befund | Einstufung | Reparatur | Test |
|---|---|---|---|
| ChatGPT 1, B1: Eine zwischendurch zurückgenommene Marke kommt wieder, wenn eine ältere Vorbereitung darüber hinweg verschoben wird | Blocker | „dran“ neu gespeichert, siehe unten | `movingPastALessonWhereItWasTakenBack` |
| ChatGPT 2, B1: Nach dem Verschieben fehlt die Marke in der nächsten schon vorbereiteten Stunde | Blocker | ebenso | `aMovedMarkStandsInTheLessonsAfter` |
| Alle drei: Eine gehaltene Stunde der Version davor (ohne Notiz, Häkchen, Abschluss) gilt nach dem Update als Vorbereitung | Blocker | nur Stunden, die noch kommen; heutige und ältere bleiben Stunden (sichere Richtung) | `preparationsFromBeforeTheUpdateAreRecognized` |
| ChatGPT 1, B2: „Ersetzen“ richtet einen neuen Nextcloud-Ordner ein und lädt hoch, wenn der alte inzwischen weg ist (echte Daten) | Blocker | „Ersetzen“ legt nie einen Ordner an, meldet es und fragt neu | `replacingNeedsAFolderThatAnswers` (drei neue Zeilen) |
| ChatGPT 1, W1: Gegenproben zu `planIntoNote` | Später | Planung gelöscht, Planung oder Notiz inzwischen teilweise privat | `preparationBecomesALesson` |
| ChatGPT 1, W2: `docs/tasks-model.md` beschreibt OP-72 überholt | Später | berichtigt | – |

**Warum „dran“ neu gespeichert wird:** In beiden Runden und mehreren Vorprüfungen lag der Fehler an derselben Stelle. Jede Stunde hielt eine ganze Liste; beim Verschieben
war nicht mehr zu erkennen, ob eine Aufgabe von Hand zurückgenommen oder nur mit einer anderen Vorbereitung verworfen wurde. Jetzt hält `lesson_entry.dran` je Stunde nur die
Änderungen: gesetzt, zurückgenommen, verworfen (`Practice::lessonMarks`). Was gilt, ist die Summe aller Stunden bis dahin. Die alten Listen (nur Testdaten) werden als
Änderungen gelesen (`marksOfTheVersionBefore`). Schema und Felder bleiben, wie sie sind.

**Zufallstest:** `marksInAnyOrder` spielt 60 feste, zufällig erzeugte Folgen aus Vorbereiten, Pausieren, Halten (auch zweite Stunden), Verwerfen, Verschieben und Tageswechsel durch und
vergleicht nach jedem Schritt alle Tage mit einem eigenen Protokoll. Im alten Code scheiterten 5 von 60. Beim Umbau liefen von Hand mehrere tausend weitere Folgen (`QUPIL_SEEDS`); jeder dabei
gefundene Fehler hat einen festen Test (`takenBackOutlastsADiscard`). **Grenze:** erledigte und gelöschte Aufgaben, Korrekturen und mehrere Geräte kommen darin nicht vor.

**Vorprüfung der Reparaturen durch einen frischen Agenten:** 2 Blocker und 3 kleinere Befunde, nachgestellt (rot `cdf15769`) und behoben (`f92e9a87`):
- Blocker, durch die Reparatur zu „Ersetzen“ sichtbar geworden: War der Ordner beim nächsten Versuch wieder da, trat ein Passwort „für einen neuen Ordner“ dem alten ungefragt bei. Jetzt kommt die Frage
  (`aFolderThatIsThereAgainIsAskedAbout`). Das galt vorher schon, wenn ein zweites Gerät den Ordner inzwischen angelegt hatte.
- Blocker: Eine zurückgenommene Marke kam neben einer verworfenen Vorbereitung desselben Tages wieder (`takenBackBesideADiscardedOne`, `Practice::settleDay`), ebenso neben einer abgeschlossenen
  Stunde (`discardingBesideAClosedLesson`, nur mit zwei Geräten).
- Kleiner: Der Zufallstest prüfte abgelehnte Schritte und die Tage dazwischen nicht; ein Sabotagefall erwartete den falschen Vergleich.

**Zweiter Blick** (Stand `f92e9a87`): kein Blocker, 4 kleinere Befunde, behoben (rot `9c148d6a`, Reparatur `a442c78f`): Von zwei Stunden eines Tages verlor die erste beim Verschieben ihre Marke
in der eigenen Ansicht (`aLessonBetweenKeepsItsMarks`); der Text `sync.folder_there` passte nicht für ein Gerät ohne Daten; zwei Sabotagefälle; ein fehlender Test für die
unbeantwortete erste Abfrage.

**Bewusst so:** An den Tagen, die eine Karte beim Verschieben verlässt, gilt, was dort ohne sie galt. Wird eine spätere Vorbereitung verworfen und danach eine ältere auf einen Tag davor verschoben,
bleibt die Aufgabe ab dem verworfenen Tag weg, wenn sie zwischendurch nie verschwunden war.

**Fehler im Ablauf:** Commit `0556899a` entstand, obwohl die Regelprüfung zwei Punkte meldete (Zeile für `handMarks` fehlte; die Prüfung hielt eine innere Struktur für die Klasse der Datei). Beides in
`a2cb5457` behoben; seitdem committet ein Skript nur bei grüner Prüfung (nur auf diesem Rechner, nicht im Repository).

**Läufe** (App-Code `a442c78f`; danach nur Tests und Fallliste `e8809ec7`, Bericht, Prüfauftrag):
- **Sabotage voll:** 281 Fälle, 277 an der benannten Stelle erkannt. **Drei blieben unbemerkt:** Einer (`N7 a lesson with a note …`), weil der Testeintrag im neuen Format keine Marken mehr hatte; zwei
  (`N8`), weil `settleDay` dieselben Fälle jetzt ebenfalls abdeckt. Der erste Test ist geschärft, für die verbliebene Aufgabe der Zeile gibt es einen eigenen
  (`theNewestDecisionOfADayOutlastsItsClosing`), der doppelte Fall ist entfallen (jetzt 280). Ein UI-Fall scheiterte an einem früheren, unbeteiligten Schritt. Nachlauf mit diesen dreien und zwei Nachbarfällen: 5 von 5 wie
  benannt erkannt. Ausgabe: `.qupil-wissen/pruefberichte/2026-12-23-phase-3-sabotage-runde-3.txt`.
- **`tools/dev/check-all.sh`** (lokal Qt 6.4) auf `a442c78f`: Regelprüfung streng ok, Gegentests 96 von 96, alle 15 CTest-Programme, 27 UI-Fälle je Handy und Tablet grün (je Größe ein Neustart nach dem bekannten
  zufälligen Absturz von Qt 6.4 ohne Bildschirm). Auf `e8809ec7` liefen die beiden geänderten Testprogramme.
- **CI (Qt 6.8.3)** auf `a442c78f`: Linux, Windows, Sanitizer, Project rules, Android und TestFlight-Textlänge im Push- und im PR-Lauf grün, **macOS und iOS** je einmal grün und einmal abgebrochen (kein freier
  Mac). Vor dem Merge müssen sie auf dem letzten Commit grün sein.

## 9. Review-Runde 3 (23.12.2026)

ChatGPT meldete 1 Blocker und 2 kleinere Punkte, DeepSeek 1 Blocker und 3 kleinere; alle nachgestellt, alle behoben. Rot `5a06daba` und `76937a65`, Reparatur
`334f299b` und `07554574`. Beide Reviews halten die neue Speicherung von „dran“ für richtig und raten von weiterem Umbau ab.

| Befund | Einstufung | Reparatur | Test |
|---|---|---|---|
| ChatGPT B1: Taucht während des Einrichtens ein Nextcloud-Ordner auf, tritt das Passwort ihm ungefragt bei oder überschreibt seine Schlüsseldatei (echte Daten) | Blocker (nur gleichzeitig; im Zweifel, S5) | `FolderSync::unlock` weiß, wonach gefragt wurde (`Want`); die Schlüsseldatei entsteht nur mit `If-None-Match: *` | `aFolderThatAppearsWhileSettingUp`, `folderSetUpByTwoAtOnce` |
| ChatGPT W1: Beim Zusammenlegen zweier Karten gilt die alte Liste der einen als Zurücknahme für die andere | Später (Phase 7) | gleich behoben: vorher getrennt gelesen | `linkedCardsKeepTheirMarks` |
| ChatGPT W2: Der Zufallstest endet grün, wenn Verschieben abgelehnt wird | Später | jedes Verschieben muss gelingen | `marksInAnyOrder` |
| DeepSeek 1: Eine Karte, die in eine schon abgeschlossene Stunde wandert, verliert verworfene Marken | Blocker | `Practice::handMarks` auch für abgeschlossene | `movingIntoAClosedLesson` |
| DeepSeek 2: Zwei offene Stunden am Tag; nach dem Abschluss der einen zeigt sie etwas anderes | Später | `Practice::keepShown` | `twoOpenLessonsOfADay` |
| DeepSeek 3: Verschieben nimmt einer anderen offenen Stunde des Tages die Marke | Später | `settleDay` gleicht beim Verschieben nur verworfene an | `twoOpenLessonsOfADay` |
| DeepSeek 4: Ein Gerät ohne Daten erfährt nicht, dass es den Ordner gibt; jedes neue Passwort ist „falsch“ | Später | dieselbe Meldung wie bei den anderen | `aWaitingDeviceSeesTheFolderToo` |

**Selbst gefunden (Nachbarstelle):** „Zusammenführen“ mit einem inzwischen entfernten Ordner legte still einen neuen an, mit einem nur einmal getippten Passwort. Jetzt kommt die Meldung
(`togetherNeedsTheFolderItWasAskedAbout`).

**Frische Gegenprüfung der Reparaturen** (unabhängiger Agent ohne Kenntnis der Arbeit, drei Durchgänge): kein Blocker, acht kleinere Befunde; sieben behoben, jeder Verhaltensfehler mit Test vorher (rot `f348cf7b`,
`49b10d57`, `7c62356b`; Reparatur `9c0e51bf`, `3e6d3f8e`, `17403de8`):

- Trugen zwei offene Stunden eines Tages gegensätzliche Marken (aus dem Abgleich), kippte der Abschluss der einen, was danach galt: `keepShown` räumt das jetzt auf (`twoOpenLessonsOfADay`).
- Ging nur die Antwort auf die eigene Schlüsseldatei verloren, galt sie als fremd: sie wird noch einmal gelesen und verglichen (`theAnswerToTheKeyFileGetsLost`).
- **Echte Daten:** Die Seite fragt nicht, wenn der Ordner dieselben Daten hat. Beginnt ein anderes Gerät danach mit eigenem Bestand neu, führte dessen Passwort beide ungefragt zusammen. Jetzt wird
  direkt vor dem Beitritt noch einmal verglichen; sind es andere Daten oder ist das nicht lesbar, tritt nichts bei (`sameDataThatAreNoLongerThere`).
- Was über einen Ordner bekannt war, wird mit ihm vergessen (`anotherFolderIsNotTheSameData`); eine offene Seite erfährt sofort von ersetzten Daten (`aFailedCheckKeepsTheReasonOfThePause`).
- Zwei Sabotagefälle geschärft, eine Zeile in `docs/tasks-model.md` berichtigt.

**Nicht behoben:** Das Vergessen bei „Ordner ist schon da“ und bei einer neuen Anmeldung hat keinen eigenen Test; der Vergleich direkt vor dem Beitritt sichert beide Wege mit ab.
**Bewusst so:** Beachtet ein Server `If-None-Match` nicht, bleibt das kleine Zeitfenster von vorher. Bricht „neu beginnen“ nach dem Umbenennen ab, bleibt der alte Ordner unter dem neuen Namen erhalten.

**Abweichungen von Rot vor Grün:** `folderSetUpByTwoAtOnce` braucht die neue Schnittstelle und kam mit der Reparatur. `aWaitingDeviceSeesTheFolderToo` scheiterte im Rot-Commit zuerst aus einem
falschen Grund (die Störung traf eine andere Anfrage) und wurde im Reparatur-Commit berichtigt.

**Läufe** (App-Code `17403de8`; danach nur Tests und Fallliste bis `4b7c8882`, Bericht, Prüfauftrag):
- **Sabotage voll:** 297 Fälle, 295 an der benannten Stelle erkannt. **Zwei blieben unbemerkt:** `N8 an older decision of the day …`, weil `keepShown` den Abschluss jetzt ebenfalls absichert; der Test prüft nun
  auch, was die andere offene Stunde des Tages sofort zeigt. `N10 an open lesson loses its mark …`, weil die Aufgabe schon an einem früheren Tag „dran“ war; der Test hat jetzt auch eine, die es nicht war.
  Im Nachlauf beide erkannt. Ausgabe: `.qupil-wissen/pruefberichte/2026-12-23-phase-3-sabotage-runde-4.txt`.
- **`tools/dev/check-all.sh`** (lokal Qt 6.4) auf `4b7c8882`: Regelprüfung streng ok, Gegentests 96 von 96, alle 15 CTest-Programme, 27 UI-Fälle je Handy und Tablet grün (auf dem Handy ein
  Neustart nach dem bekannten zufälligen Absturz von Qt 6.4 ohne Bildschirm).
- **CI (Qt 6.8.3):** auf `4b7c8882` Linux, Windows, Sanitizer, Project rules, Android und TestFlight-Textlänge im Push- und im PR-Lauf grün; **iOS** einmal grün, einmal abgebrochen; **macOS in beiden Läufen
  abgebrochen**, also auf diesem Stand noch ohne Ergebnis. Vor dem Merge müssen beide auf dem letzten Commit grün sein.

## 10. Review-Runde 4 (23.12.2026)

DeepSeek meldete **keinen Blocker** und 2 kleinere Punkte, ChatGPT 2 Blocker und 2 kleinere. Von den beiden Blockern trifft einer zu. Rot `b505f8eb`, `1977633c` und `cdee39e6`; Reparatur `a3e510e3`, `a231c960` und `f4cd2d39`.

| Befund | Einstufung | Reparatur | Test |
|---|---|---|---|
| ChatGPT B2: In einem Nextcloud-Ordner mit Daten, aber ohne `key.json`, legt „neues Passwort“ einen neuen Schlüssel auf die alten Daten; danach hängt der Abgleich fest (echte Daten) | Blocker (S5) | `FolderSync::unlock` benennt den alten Ordner zuerst um; sein Inhalt bleibt, der neue Name wird gesagt | `aFolderWithoutItsKeyFile` |
| ChatGPT W1: Wird der Ordner später entfernt, gilt er weiter als „dieselben Daten“ | Später | `syncNow` vergisst ihn ganz | `sameDataThatAreNoLongerThere` |
| ChatGPT W2: `docs/tasks-model.md` nennt „dran“ noch eine Liste | Später | berichtigt | – |
| DeepSeek 1: Geht die Uhr eines Geräts nach, sortiert sich eine Stunde vor eine schon abgeschlossene desselben Tages und zeigt eine Marke nicht mehr | Später | `Practice::closeLesson`: ein Abschluss kommt immer nach denen des Tages, die schon da sind | `closedByAClockThatIsBehind` |
| DeepSeek 2: „Bitte wählen“ auf einem Gerät ohne Daten, das keine Auswahl zeigt | Später | Meldung wie bei `sync.folder_there` („Fragt Qupil …“), vier Sprachen | – (nur Text) |

**Trifft nicht zu – ChatGPT B1** („dran“ einer neuen Aufgabe geht im Vorbereitungsfenster verloren): In „Vorbereiten“ lässt sich keine neue Aufgabe anlegen. Eingabezeile und Karte „Neu“ in
`qml/idea/IdeaLessonTasks.qml` sind dort ausgeblendet (`!list.prepare`), und im Stundenfenster fehlt „dran“ bei neuen Aufgaben. Der Filter in `qml/components/PracticeAdapter.qml` verwirft also nichts, was jemand
markieren konnte. Ein unabhängiger Agent konnte das nicht widerlegen. Der UI-Fall `practice-preparation` hält es jetzt fest: Die Eingabezeile steht im Stundenfenster und fehlt in „Vorbereiten“.

**Frische Gegenprüfung** (vier Durchgänge): kein Blocker, fünf kleinere Punkte, alle behoben. Zuerst zwei Nachbarstellen (Zeilen „the key file is empty“ und „the first try fails“ in `aFolderWithoutItsKeyFile`): Eine leere `key.json` ließ kein Passwort mehr zu;
scheiterte das Einrichten nach dem Umbenennen, ging der neue Name des alten Ordners in der Fehlermeldung unter. Danach zwei Folgen der Reparaturen selbst
(rot `1cbbfe40`, Reparatur `190effd7`): Eine Antwort, die nach dem Status abbricht, galt als ganze Datei, eine gesunde Schlüsseldatei also als leer; `WebDavFolder::send` lässt sie zentral nicht mehr gelten
(`anAnswerThatBreaksOffIsNoEmptyFile`). Eine Korrektur mit eigener Uhrzeit verschob ihre Stunde wieder; für die Reihenfolge zählt nur der erste Abschluss (`closedByAClockThatIsBehind`). Zuletzt eine Nachweislücke dazu (`495030c5`).
**Abweichung von Rot vor Grün:** Eine Erwartung in `aFolderWithoutItsKeyFile` passte nicht zu einem zweiten Versuch und wurde im Reparatur-Commit berichtigt.
**Bewusst so:** Richten zwei Geräte denselben beschädigten Ordner im selben Augenblick neu ein, kann das zweite den gerade fertigen zur Seite legen; sein Inhalt bleibt unter dem neuen Namen erhalten.

**Läufe** (App-Code `190effd7`, Tests und Fallliste `495030c5`; danach nur Bericht und Prüfauftrag):
- **Sabotage voll** auf `495030c5`: 306 Fälle, **306 an der benannten Stelle erkannt**. Ausgabe: `.qupil-wissen/pruefberichte/2026-12-24-phase-3-sabotage-runde-5.txt`.
- **`tools/dev/check-all.sh`** (lokal Qt 6.4) auf `190effd7`: Regelprüfung streng ok, Gegentests 96 von 96, alle 15 CTest-Programme, 27 UI-Fälle je Handy und Tablet grün (ein Neustart nach dem bekannten zufälligen
  Absturz von Qt 6.4 ohne Bildschirm). Auf `495030c5` lief das geänderte Testprogramm.
- **CI (Qt 6.8.3)** auf `495030c5`: Linux, Windows, **macOS**, Sanitizer, Project rules, Android und TestFlight-Textlänge im Push- und im PR-Lauf grün; **iOS in beiden Läufen abgebrochen**, zuletzt grün auf dem Stand der Runde 4 (`d933af93`, einmal; macOS dort ebenfalls). Vor dem Merge müssen macOS und iOS auf dem letzten Commit grün sein.

## 11. Review-Runde 5 (24.12.2026)

**Beide Reviewer melden keinen Blocker.** ChatGPT zieht B1 aus Runde 4 zurück, zählt den Sabotagelauf mit 306 von 306 nach und empfiehlt den Merge, sobald iOS auf dem letzten Commit grün ist. DeepSeek bestätigt die
Reparaturen und ebenfalls, dass es für B1 keinen Bedienweg gibt. Beide haben nicht den ganzen Diff in dieser Runde erneut Zeile für Zeile gelesen und sagen das auch.

Vier kleinere Punkte, am Code nachgeprüft und zutreffend. Nach der Stoppregel (Leitlinien §4.4) werden sie nicht mehr in diesem PR geändert:

| Befund | Einstufung | Wohin |
|---|---|---|
| Unvollständige, aber lesbare `key.json` gilt als falsches Passwort (beide Reviewer) | Später | OP-85, Phase 4 |
| „Neu beginnen“ nennt den neuen Namen des alten Ordners nicht (beide Reviewer) | Später | OP-86, Phase 4 |
| Rückfrage beim Verwerfen verspricht zu viel, wenn die Stunde schon eine Notiz hat (ChatGPT) | Später | OP-87, Phase 4 |
| Karte ohne Text gibt ihre Stunde nicht weiter, bei zwei offenen Stunden am Tag (ChatGPT) | Später | OP-88, Phase 6 |

Seit dem geprüften Stand `6a586b28` ändern sich nur dieser Bericht und die Liste der offenen Punkte.

## Offene Punkte

- OP-01 | Stand: erledigt | Nachweis: `hintOpensTheLessonThatIsOpen` (beide Reihenfolgen der Kennungen, zwei offene Stunden), `lessonWindowSavesIntoTheLessonItShowed`, `olderApiClosesTheLessonItNames`, UI `practice-lesson-flow`; Commits `423d596f`, `b83875e9`, `3c59606b`
- OP-02 | Stand: erledigt | Nachweis: `endedLessonGetsNoNewTasks`, `endedLessonIsReadOnly`, `linkedLessonEndedKeepsTheOtherOpen`, `endedLessonRefusesTheLastWays` (Konfliktwahl, „Aufgaben verwenden“, alte Schnittstelle), UI `practice-lesson-flow`; alle Schreibwege mit ihrer Prüfung in `docs/tasks-model.md`; Entscheidung A vom 18.12.2026; Commits `423d596f`, `3c59606b`, `7dffef12`
- OP-03 | Stand: erledigt | Nachweis: `finishedByMistakeCanBeTakenBack`, `finishedAfterTheLastLessonLocksWithTheNext`, UI `practice-lesson-flow`
- OP-04 | Stand: erledigt | Nachweis: ohne eigenen Test (Rolle eines Bedienelements, §4.6: keine Einzeltests für Bedienelemente), Commit `b83875e9`
- OP-05 | Stand: erledigt | Nachweis: UI `practice-private-note` (Speichern scheitert, die Karte bleibt an), Commit `b83875e9`
- OP-39 | Stand: erledigt | Nachweis: `catchUpOffersTheLastLessonBeforeTheEnd`, UI `practice-lesson-flow` („Stunde nachtragen“ auf der beendeten Karte, Endtag und Tag vor dem Beginn abgelehnt, Abschluss mit Notiz); Entscheidung des Nutzers vom 18.12.2026 (Variante A); Commits `7e48ffb9`, `6a888aa7`
- OP-53 | Stand: verschoben | Grund: nachgetragene Stunde nach Datum einsortieren, ohne neue Übephase; Entscheidung des Nutzers am 18.12.2026: erst diesen PR ohne neue Funktion reparieren und mergen, dann als eigener PR
- OP-54 | Stand: verschoben | Grund: bei einer Ablehnung durch die zentrale Prüfung bleibt das Fenster mit dem getippten Text offen („neu laden“); neue Funktion, Entscheidung des Nutzers am 19.12.2026: nach dem Merge als eigener PR
- OP-56 | Stand: erledigt | Nachweis: `aKnownPrivatePartDoesNotBlockAPublicChange`, `privateRanges`; abgelehnt wird nur ein neuer privater Teil (dieselben Wörter, gleich oft, nicht zugleich öffentlich); Commit `8212d96c`
- OP-58 | Stand: erledigt | Nachweis: `preparationsShowTheChosenTasks`, `preparationBecomesALesson`, `preparationMovesWithItsTasks`, `movingAnOldPreparationKeepsLaterMarks`, `aPlanWithoutACard`, `aWrittenLessonIsNoPreparation`, `discardingKeepsWhatTheCardDoesNotShow`, `joinedNoteKeepsTheNote`, `movingAPreparationToADayWithADiscardedOne`, `preparingALessonSavedForLater`, UI `practice-preparation`; Bilder und drei Fragen vom Nutzer am 22.12.2026 entschieden (je Variante A)
- OP-59 | Stand: erledigt | Nachweis: `aSecondLessonOnTheSameDay`, UI `practice-preparation`
- OP-60 | Stand: erledigt | Nachweis: `dueMarkSurvivesLessonClosing`, `dueMarkHidesWithTheTick`, `aMarkOfAnotherDeviceStays`, UI `practice-preparation`
- OP-61 | Stand: erledigt | Nachweis: `theHintWaitsForTheLesson`; ohne feste Uhrzeit kommt der Hinweis, wenn der Tag vorbei ist
- OP-64 | Stand: erledigt | Nachweis: `aWorkerThatNeverRunsHoldsNothing`, `workThatCannotStartSaysSo`; der Thread meldet seinen Start selbst (`src/app/BackgroundWork.h`)
- OP-65 | Stand: erledigt | Nachweis: `folderCheckedAgainForReplacedData`, `folderCheckedAgainAfterAShortTestMode`, `aFailedCheckKeepsTheReasonOfThePause`
- OP-66 | Stand: erledigt | Nachweis: ohne eigenen Test in der App (Qt 6.4 öffnet den Dialog im Test nicht zweimal): Regel „Dateiauswahl“ in `tools/dev/check-rules.py` mit Gegentests in `tools/dev/test_check_rules.py`, Commit `81894ef1`
- OP-67 | Stand: erledigt | Nachweis: `aTickOfClosedDataDeletesNothing`, `closingDataWithoutPopUpsCountsToo`
- OP-68 | Stand: erledigt | Nachweis: `pairingWhileOtherDataOpens`
- OP-69 | Stand: erledigt | Nachweis: ohne eigenen Test (Aufräumen der Tests selbst): `runningWorkers` in `tests/tst_testmode.cpp` und `tests/tst_controllers.cpp`, Commit `81894ef1`
- OP-70 | Stand: erledigt | Nachweis: `replaceOnlyFromTheWorkThatHolds`, `nextcloudReplaces`, `replacingNeedsAFolderThatAnswers`, `nextcloudDisconnectedWhileJoining`; Regel „Ersetzen“ in `tools/dev/check-rules.py` (Schein vor dem Laden, Laden hält die Daten) mit Gegentests
- OP-71 | Stand: erledigt | Nachweis: Runde 15 (§36): ersetzt wird nur, was vollständig in eine neue Datenbank geladen ist (`FolderSync::loadInto`, `replaceWithLoadedFromHeldWork`); `replacingLoadsTheFolderFirst` (leerer, zu neuer, kaputter späterer Stapel), `heldWorkSwapsInTheLoadedData`
- OP-72 | Stand: erledigt | Nachweis: `replacingNeedsAFolderThatAnswers`
- OP-74 | Stand: erledigt | Nachweis: ohne eigenen Test (Schärfe der Sabotagefälle in `tools/dev/sabotage-phase-3.json`): jeder Fall erwartet jetzt den Vergleich, der scheitern soll; Commit `6f60a998`
- OP-75 | Stand: erledigt | Nachweis: `replacingNeedsAFolderThatAnswers`, `wifiReplaceThatFails`, `replaceBesideOtherWorkSaysSo`, `nextcloudReplaces` (am Anfang gesagt: offene Fenster schließen sich beim Ersetzen)
- OP-76 | Stand: erledigt | Nachweis: `aFailedTakeOverLeavesTheLoadingAlone`
- OP-77 | Stand: erledigt | Nachweis: `replaceRefusedInTheTestMode`, `nextcloudReplaces` (die alte Gerätekennung verlässt den Ordner beim ersten Abgleich)
- OP-79 | Stand: erledigt | Nachweis: `wifiReplaceKeepsAThirdDeviceWaiting`, `wifiMergeCountsForItsDevice` (Rest, Runde 1), `wifiReplaceThatFails`, `wifiDecidedOtherwiseWhileReplacing`, `wifiReplaces`; Regel „Ersetzen“ in `tools/dev/check-rules.py`
- OP-80 | Stand: erledigt | Nachweis: `nextcloudReplaceGoesOnBesideWifi`, `wifiReplaceGoesOnBesideTheNextcloud`, `theLatestDecisionCounts` (Rest, Runde 1), `nextcloudDisconnectedWhileReplacing`, `nextcloudDisconnectedWhileJoining`, `folderCheckDoesNotEndTheSetup`, `lateAnswerOfASignInAfterAReset`, `disconnectedWhileSyncing`, `wifiDecidedOtherwiseWhileReplacing`

## Abgleich mit den Leitlinien

Vorlage für den Prüfauftrag: `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md`. Jeder Verweis in `Backticks` wird von der Regelprüfung
nachgeschlagen; ob er die Aussage trägt, prüft der Reviewer.

| Schlüssel | Regel | Wie erfüllt | Nachweis |
|---|---|---|---|
| `A-4.6.1` | Erst suchen, dann bauen | Aufgaben auf der Karte in derselben Form wie die Blöcke einer Notiz, dieselben Zeilen; „Was war dran?“ und das Stundenfenster erweitert statt neu; `finishPlan`, `updateNote`, `postponePlan` wiederverwendet | `qml/editors/PlanFinish.qml`, `qml/editors/NoteEditor.qml` |
| `A-4.6.2` | Datenpfade zuerst mit Test | Rot vor Grün je Paket (§3), Sabotagefälle N1 bis N11; eine Abweichung benannt (§3) | rot `df26f8ab`, `43a2639a`, `38fa83f3`, `97571e89`, `6355ec42`, `e73d073b`, `76379e71`, `e45d2761`, `711806ff`, `1ee6c60e`, `cdf15769`, `9c148d6a`, `5a06daba`, `76937a65`, `f348cf7b`, `49b10d57`, `7c62356b`, `b505f8eb`, `1977633c`, `cdee39e6`, `1cbbfe40`; `tools/dev/sabotage-phase-3.json` |
| `A-4.6.3` | Auswirkung in der PR-Beschreibung | PR #30 nach Vorlage | `.github/pull_request_template.md` |
| `A-4.6.4` | Regelprüfung grün | Streng, mit Gegentests; neu: Schein vor dem Laden, `pick()` der Dateiauswahl, `planIntoNote` im Türsteher | `tools/dev/check-rules.py`, `tools/dev/test_check_rules.py` |
| `A-4.6.5` | Prüfschleife vor „fertig“ | §5 | `tools/dev/check-all.sh` |
| `A-UI` | Oberflächentest je neuer Funktion | Karte, Reihenfolge der Seite, Übernehmen, Marke und Häkchen, zweite Stunde, Verlauf mit Nummern, Schieben, Verwerfen; Tastatur im Stundenfenster mit dem neuen Knopf „dran“ | UI `practice-preparation`, `practice-lesson-flow` |
| `A-S1` | Kein Datensatz verloren | Text und Notiz in einem Schreibvorgang oder gar nicht; eine notierte oder abgeschlossene Stunde wird nie verschoben oder abgesagt; „ersetzen“ ohne Antwort des Ordners ändert nichts | `preparationBecomesALesson`, `aWrittenLessonIsNoPreparation`, `replacingNeedsAFolderThatAnswers` |
| `A-S2` | Schemaänderungen ergänzend | nicht anwendbar: keine Schemaänderung; vorhandene Felder „dran“ und „preparation“ von Schema 9 (nur Testmodus) | `src/core/Schema.h` |
| `A-S3` | Abgeschlossene Stunden unverändert | Eine weitere Stunde ist ein eigener Eintrag mit eigenem Abschluss; die erste bleibt | `aSecondLessonOnTheSameDay` |
| `A-S4` | Nichts Privates nach außen | Türsteher lehnt jeden neuen privaten Teil ab, auch länger, doppelt oder zugleich öffentlich; Planungstext behält seine Bereiche; „dran“ steht in keinem öffentlichen Stand | `aKnownPrivatePartDoesNotBlockAPublicChange`, `privateRanges` |
| `A-S5` | Fremde Dateien löschen nichts | Nur lesend laden, dann tauschen, mit Schein; ein leerer, neuerer oder stummer Ordner ersetzt nichts | `replacingNeedsAFolderThatAnswers`, `wifiReplaceThatFails` |
| `A-4.7-Code` | Prüfauftrag über den ganzen Code | §6 Punkt 1 und der Prüfauftrag nach Vorlage | `.qupil-wissen/themen/qupil2-vorlage-pruefauftrag.md` |
| `A-4.7-OP` | Offene Punkte genannt | Abschnitt „Offene Punkte“; OP-53 und OP-54 bleiben auf Entscheidung des Nutzers eigene PRs; OP-57 Phase 4; OP-62, OP-63, OP-73, OP-78, OP-82, OP-83 Phase 6; OP-81 Phase 4; neu: OP-85 bis OP-87 Phase 4, OP-84 und OP-88 Phase 6 | `.qupil-wissen/themen/qupil2-offene-punkte.md` |
| `A-4.7-Zusagen` | Zusagen mit Absicherung | Jede Zusage hat Test, Listeneintrag oder Regel; die Reihenfolge der Schülerseite sichert ein UI-Schritt | UI `practice-preparation`; `tools/dev/test_check_rules.py` |
| `A-4.7-Fälle` | Fünf Fälle vor dem Review | §4 | `aPlanWithoutACard`, `preparationOfAnotherOrAnEndedLesson` |
| `A-4.7-Reparatur` | Zeitpunkt- und Gegner-Gegenprobe | Befunde der Vorprüfungen und der Runden 1 bis 4 mit Test vor der Reparatur und Sabotagefällen N5 bis N11; je Reparatur ein frischer Blick auf vorher, während, nachher und die Nachbarstellen (§7 bis §10); Türsteher aus Sicht eines Angreifers geprüft (Abschnitt „Vorprüfung“) | `movingAnOldPreparationKeepsLaterMarks`, `folderCheckedAgainAfterAShortTestMode` |
| `A-4.7-Runden` | Review-Runden mit festem Ende | Runde 1 mit 3 Blockern (§7), Runde 2 mit 4 (§8), Runde 3 mit 2 (§9), Runde 4 mit 1 (§10), **Runde 5 ohne Blocker (§11)**; der Merge braucht noch die Freigabe des Nutzers und grünes macOS und iOS auf dem letzten Commit; Leitplanke B und Regel Y gelten | `.qupil-wissen/themen/qupil2-entwicklungsleitlinien.md` |
