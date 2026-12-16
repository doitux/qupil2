# Qupil 2 – Schüler-App „Qupil – Musik üben“ und Übeheft

**Stand:** 16.12.2026 (zusammengeführt aus Übeheft-Konzept, Stand der Schüler-App und Übergabe der Schüler-App vom 07.–25.11.2026)  
**Status:** Beschreibt die Entscheidungen und in Kürze das gebaute Verhalten. Maßgeblich für das Verhalten ist der Code; die Technik steht in `docs/student-app.md`. Wie Aufgaben, Stunden und Rückmeldungen künftig funktionieren sollen, regelt das Gesamtkonzept (D-01 bis D-36); umgesetzt wird es nach der Roadmap (Phase 4).

## 1. Was es ist

Schülerinnen und Schüler sehen auf dem eigenen Gerät, was sie zum Üben mitbekommen haben – wie ein digitales Hausaufgabenheft –, dazu ihre aktuellen Werke, Unterrichtszeit und kommende Vorspiele. Ohne eigenen Qupil-Server und ohne das WLAN der Musikschule.

**Begriffe:** Unter dem Icon steht „Qupil Üben“ / „Qupil Practice“, im Store „Qupil – Musik üben“ / „Qupil – Music Practice“ (Nutzerentscheidung 20.11.2026). Kennung `de.qupil.student`, Ordner `student/`. In der Lehrer-App heißt die Funktion „Mit Qupil Üben koppeln“, im Code „booklet“. Die Schüler-App ist eine eigene, zweite App im selben Repository (Entscheidung 27.10.2026).

## 2. Nutzerentscheidungen

- **06.11.2026:** Notizen der Lehrkraft gehen nie an Schüler; es gibt keinen Schalter „für Schüler sichtbar“ an einer Notiz. An Schüler gehen nur Aufgaben. (Die spätere Regel D-35 „Notizen sind normal, ‚Nur für mich‘ ist privat“ betrifft nur die PDF-Ausgabe, nicht die Schüler-App.)
- **06.11.2026, abgelöst:** Aufgaben gab es zunächst nur bei gekoppelten Schülern, eingegeben als „Variante A“ (beim gekoppelten Schüler „+ Aufgaben“ statt „+ Notiz“, ein Fenster „Stunde vom …“ mit Aufgaben oben und zugeklappter privater Notiz). Einzelne Hinweise privat zu machen war bewusst nicht vorgesehen. Durch das Gesamtkonzept (Dezember 2026) abgelöst: Aufgaben gibt es auch ohne Kopplung (D-22), Punkte können privat sein (D-04), die Einstellung „Aufgaben verwenden“ gilt je Karte (D-36). Gebaut ist bis zur Umstellung weiter die Variante A.
- **Teilen per Messenger** für Schüler ohne App: Die Lehrkraft wählt eine Notiz aus und schickt sie selbst über das Teilen-Menü („Hausaufgaben vom …“, ohne Formatierung). Synchronisiert wird dabei nichts.
- **Was die Lehrkraft über die Geräte erfährt, ist bewusst wenig (24.11.2026):** nur Anzahl und Datum, nie wessen Gerät, kein „zuletzt geöffnet“. Die Lehrer-App beendet eine Kopplung nie von selbst. Ein einzelnes Gerät lässt sich nicht aussperren, denn alle teilen Link und Schlüssel; dafür gibt es „Kopplung beenden“. Nicht erweitern ohne Rückfrage.
- **Rückmeldung je Vergabe (04.12.2026):** Wird eine offene Aufgabe in eine neue Stunde weitergegeben, gilt das als neue Vergabe, und „Geübt/Klappt“ beginnt frisch. Reine Text- und Hinweiskorrekturen und erneutes Speichern derselben Stunde löschen nichts. Alte Runden bleiben als Verlauf. Kein Kalenderwochenbegriff, kein zusätzlicher Hinweis. Im Zielmodell entspricht das der Runde je Stundenabschluss (D-11). **Achtung:** Der dazugehörige Code (Commit `ca6355a`, Branch `test/feedback-assignment`) ist auf GitHub nicht vorhanden; siehe Roadmap §10.
- **Die Schüler-App duzt** (Kinder und Eltern), anders als die Lehrer-App. Deutsche Sätze ohne „an <Name>“, weil der Name der Lehrkraft frei eingetippt ist: „Deine Frage · Herr Beispiel“, „Geschickt · Herr Beispiel · heute, 19:21“. Willkommenstext (freigegeben 22.11.2026): „Hier findest du, was deine Lehrerin oder dein Lehrer dir zum Üben mitgibt – oft mit Tipps. Wenn du magst, kannst du kurz zurückmelden, wie es lief.“
- **Build-Kennung** am Ende der Einstellungen wie in der Lehrer-App: „Qupil – Musik üben 1.0.0 (abc1234)“; Antippen kopiert sie (24.11.2026).
- Die Schüler-App kommt mit in den Sammellauf, ihr Testtext wird automatisch gesetzt (25.11.2026; Regeln in `qupil2-testflight-regeln.md`).

## 3. Was gebaut ist

**Lehrer-App:**
- **Koppeln:** Schüler-Menü › „Mit Qupil Üben koppeln …“. Braucht die Nextcloud der Synchronisierung. Qupil legt einen Ordner „Qupil Übeheft/<zufällig>“ neben dem Sync-Ordner an, dazu einen Freigabelink mit Passwort (lesen und hinzufügen) und einen zufälligen Schlüssel, und zeigt einen QR-Code. Am Computer „Kopplungslink in Zwischenablage kopieren“ mit Meldung „Kopplungslink kopiert“. Schalter für Rückmeldung und Fragen, alle Fragen des Schülers mit Datum, „Kopplung beenden“ mit Rückfrage, „Ihr Name in Qupil Üben“.
- **Geräte-Zeile** über dem QR-Code: „Noch kein Gerät verbunden.“ / „1 Gerät verbunden (seit …)“ / „…, auf 1 Gerät entfernt am …“ / „Auf allen Geräten entfernt (…). Sie können die Kopplung unten beenden.“ und „Letzte Rückmeldung: …“. Solange der Code gezeigt wird, schaut das Fenster alle 8 Sekunden nach, damit das Scannen in der Stunde sofort bestätigt wird.
- **Aufgaben (Beta, Variante A):** Fenster „Stunde vom …“ mit Aufgaben (Überschrift, einzeilige Hinweise, Üben/Erledigen) und zugeklappter privater Notiz. Tastatur: Enter → Hinweis, Enter → nächster Hinweis, Enter in leerem Hinweis → neue Aufgabe, Strg/⌘+Enter speichert; Leiste „+ Hinweis / + Aufgabe / Privat“. Offene Aufgaben früherer Stunden kommen mit („offen seit …“).
- **Planung beim gekoppelten Schüler** im selben Fenster, gespeichert als Blöcke; „Aufgaben daraus machen“ macht angehakte Blöcke zu Aufgaben; ein Schloss am Block schickt ihn stattdessen in die private Notiz.
- **Rückweg:** Nach jedem Sync und kurz nach Änderungen werden die Hefte geschrieben und Rückmeldungen eingesammelt. Anzeige an der Aufgabe; ungelesene Fragen auf der Karte der neuesten Stunde, der Haken räumt nur diese eine Frage weg; Pop-up zum Stundenbeginn („Aus dem Übeheft von …“, nur in der App, nicht als Systemmitteilung).

**Schüler-App:**
- Willkommen mit QR-Scanner in der App, Link einfügen oder Beispiel ansehen. Danach Aufgaben mit Hinweisen, Rückmeldung (Geübt: viel/etwas/kaum; Klappt: gut/geht so/noch nicht), Erledigt-Haken für Aufgaben ohne Üben, Frage an die Lehrkraft, Stücke, Termine. Mehrere Lehrkräfte. Einstellungen mit Datenschutztext und Version. Vier Sprachen, hell und dunkel.
- Die App meldet der Lehrkraft einmal „dieses Gerät hat das Heft“ und beim Entfernen einer Lehrkraft „hier entfernt“ (ohne Netz bis zu 30 Tage nachgeholt). Beides erscheint beim Schüler nie als „Geschickt“.
- Beendet die Lehrkraft die Kopplung, zeigt die App „<Name> hat die Verbindung beendet. Du kannst den Eintrag in den Einstellungen entfernen.“; der letzte Stand bleibt lesbar.
- **Was der Schüler nie sieht:** Notizen der Lehrkraft, andere Schüler, Eltern- und Kontaktdaten, Leihnoten anderer, Archiv.

## 4. Technik in Kürze

Das Heft ist eine verschlüsselte Datei `heft.qupil` im Nextcloud-Ordner des Schülers (Heft-Format 1, Schlüssel je Schüler). Die Schüler-App holt sie über einen öffentlichen Link mit Passwort und lädt Rückmeldungen über denselben Link hoch. Der Kopplungslink `https://qupil.de/u#…` enthält alles Nötige; der Teil nach `#` geht nie an einen Server. Bei der Lehrkraft liegen Aufgaben und Kopplung als Datensatzarten `task` und `coupling` (Schema 8). Was sie über die Geräte weiß, steht nur lokal und wird nicht synchronisiert.

**Formatregel:** Heft-Format 1 und Schema 8 bleiben stabil; neue Felder nur so, dass ältere Apps sie ignorieren können.

Alle technischen Einzelheiten – Format, Rückweg, Scanner und Links, Tastatur, Bildschirmränder, Tests, Builds, Fallstricke – stehen in `docs/student-app.md`.

## 5. Datenschutz

- Die Daten liegen in der Nextcloud der Musikschule, Ende-zu-Ende verschlüsselt; Administratoren sehen nur eine unlesbare Datei.
- **Der Kopplungslink ist der Schlüssel.** Nie in ein Protokoll, eine Ausgabe, ein Bild oder einen Chat. Tests benutzen erfundene Links auf `cloud.example.org`.
- Vor dem Einsatz mit echten Schülern: Datenschutzbeauftragte einbeziehen; bei Minderjährigen klärt die Schule die Zustimmung der Eltern; der Rückweg bringt Daten vom Schüler (Übeverhalten, Fragen) und gehört in die Absprache.

## 6. Bauen, testen, Fallstricke

Siehe `docs/student-app.md` (Abschnitte „Tests“, „Builds“, „Locally, translations, the web page“, „Pitfalls“). Zwei Dinge, die nicht im Code stehen:
- Ändert sich `student/web/`, bekommt der Nutzer die geänderten Dateien als ZIP zum Hochladen per FTP auf qupil.de.
- Den iOS-Job der Schüler-App mit Upload nie von Hand neu starten (er lädt zu TestFlight hoch; `qupil2-testflight-regeln.md`).

## 7. Offen

- **Am Gerät noch nicht geprüft:** Scanner auf dem iPhone; helle Bildschirmränder auf iPad und iPhone; Tastatur am Fragefeld.
- **Übeheft-Fälle im Android-Test der Lehrer-App** (`booklet-*`, `tasks-enter`, `plan-tasks`) stehen nicht in `PARTS` von `.github/scripts/android-test.sh`. Eintragen verlängert den Lauf – Entscheidung des Nutzers.
- **Lehrer-App, schwarze Ränder?** Die Lehrer-App setzt das Vollbild-Flag ebenfalls nicht; ob sie auf dem iPad im hellen Modus schwarze Streifen zeigt, ist ungeprüft. Erst den Nutzer fragen.
- **Xcode 27 vor April 2027** (Apple-Hinweis ITMS-90725): `student.yml` und `testflight.yml` wählen fest `Xcode_26*`; umstellen mit Probelauf, ob Qt 6.8.3 damit baut.
- **Vor dem Einsatz mit echten Schülern:** die Nextcloud der Musikschule ausprobieren (Links mit Passwort, Hochladen per Link, erzwungenes Ablaufdatum – ohne Hochladen per Link gibt es keine Rückmeldungen und keine Geräte-Zeile), Datenschutz klären, Datenschutzerklärung der Apps.
- **Google Play:** braucht den Fingerabdruck des Play-Schlüssels in `assetlinks.json` und die Store-Links in `student/web/u/index.html`.
- Endgültige Frage, ob und ab welchem Alter Eltern die Aufgaben sehen.
