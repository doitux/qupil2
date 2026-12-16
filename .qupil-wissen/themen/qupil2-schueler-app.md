# Qupil 2 – Schüler-App „Qupil – Musik üben“ und Übeheft

**Stand:** 16.12.2026 (zusammengeführt aus Übeheft-Konzept, Stand der Schüler-App und Übergabe der Schüler-App vom 07.–25.11.2026)  
**Status:** Beschreibt gebautes Verhalten und die dafür getroffenen Entscheidungen. Maßgeblich für das Verhalten ist der Code; die Technik im Detail steht in `docs/student-app.md` im Repo. Wie Aufgaben, Stunden und Rückmeldungen künftig funktionieren sollen, regelt das Gesamtkonzept (D-01 bis D-36); umgesetzt wird es nach der Roadmap (Phase 4).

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

- **Heft:** Datei `heft.qupil` im Ordner des Schülers: JSON, komprimiert, verschlüsselt mit XChaCha20-Poly1305 (Monocypher, wie der Sync). Schlüssel 32 Byte je Schüler, in der Qupil-Datenbank, zwischen den Lehrergeräten synchronisiert. Heft-Format 1.
- **Link:** OCS Share API (`shareType=3`), Abruf ohne Anmeldung über `/public.php/dav/files/<token>/heft.qupil` (ab Nextcloud 29), Hochladen der Rückmeldungen über denselben Link (Feld `uploads`).
- **QR-Code / Kopplungslink:** `https://qupil.de/u#<base64url eines kurzen JSON>` mit Nextcloud-Adresse, Link-Token, Link-Passwort und Schlüssel (`src/shared/Booklet.h`) – der Teil nach `#` geht nie an einen Server. Universal Links / App Links über qupil.de; Seite `student/web/u/index.html` mit „Noch keine App?“ (TestFlight-Knopf auf iPhone/iPad, Android-Testversion mit festem Dateinamen `Qupil-Practice-Android-arm64.apk`).
- **Datenbank:** Datensatzarten `task` und `coupling` (Schema 8). Die Geräte stehen bei der Lehrkraft nur lokal (Tabelle `meta`), nichts davon wird synchronisiert.
- **Formatregel:** Heft-Format 1 und Schema 8 bleiben stabil. Neue Felder nur so, dass ältere Apps sie ignorieren können (Beispiele `uploads`, `since`, `left`, `assigned`).

## 5. Datenschutz

- Die Daten liegen in der Nextcloud der Musikschule, Ende-zu-Ende verschlüsselt; Administratoren sehen nur eine unlesbare Datei.
- **Der Kopplungslink ist der Schlüssel.** Nie in ein Protokoll, eine Ausgabe, ein Bild oder einen Chat. Tests benutzen erfundene Links auf `cloud.example.org`.
- Vor dem Einsatz mit echten Schülern: Datenschutzbeauftragte einbeziehen; bei Minderjährigen klärt die Schule die Zustimmung der Eltern; der Rückweg bringt Daten vom Schüler (Übeverhalten, Fragen) und gehört in die Absprache.

## 6. Bauen und testen

- **Lokal:** `tools/dev/student-test.sh` baut die Schüler-App und lässt `tst_booklet`, `tst_teacherside` und `tst_studentapp` (gegen eine nachgebaute Nextcloud) laufen, etwa zwei Minuten. Einzelner Fall: `tools/dev/student-test.sh uiKeepsClearOfTheSystemBars`.
- **CI (Workflow „Student app“)** bei jedem Push, der `student/` oder geteilten Code betrifft: Android-Emulator (Links, Scanner, echte Bildschirmtastatur) und iOS-Simulator (Start, Links, Scanner, Knopf der Seite qupil.de/u in Safari, Bildschirmränder). Bilder auf den Branches `student-test-android` und `student-test-ios`. Dauer: Linux und Android etwa 10 Minuten, Simulator 15–25 Minuten ab freiem Mac.
- **Build-Nummer = Laufnummer von `student.yml`.** Jeder Push-Lauf verbraucht eine Nummer; hochgeladen wird nur bei einem Start mit `upload`, also vom Sammellauf.
- Die Lehrer-Seite prüft der Oberflächentest der Lehrer-App (Fälle `booklet-*`, `tasks-*`, `plan-tasks*`), die Daten `tst_tasks`.
- **Übersetzungen:** `student/i18n/strings.py` bearbeiten, dann `python3 -I student/i18n/strings.py`. Eigener Katalog, nicht `tools/i18n`.
- **Ändert sich `student/web/`,** muss es auf qupil.de: dem Nutzer die geänderten Dateien als ZIP zum Hochladen per FTP geben.

## 7. Fallstricke

- Qt liefert auf Android keine Links von außen; dafür gibt es die eigene `StudentActivity`. Auf iOS kommt der Startlink über `IncomingLinks_ios.mm`.
- „Dieses Gerät hat das Heft“ läuft über das eigene Merkmal `said`, nicht über den Stand der Rückmeldung; ein zweiter Abruf während des ersten Uploads sendet nicht noch einmal (`sending`).
- iOS-Ränder: Nur auf iOS läuft das Fenster über den ganzen Bildschirm (`Qt::MaximizeUsingFullscreenGeometryHint`); `SafeArea_ios.mm` liest die Ränder vom UIWindow, sobald es erscheint. Mit Qt 6.9 kann `SafeArea.h` weg.
- Tastatur auf Android wie in der Lehrer-App: `adjustNothing`, eigene Messung der Tastaturhöhe (`qupil2-tastatur-und-eingabefenster.md`). Auf iOS schiebt das System.
- Simulator-Test: idb sieht weder Safaris Seite noch dessen Meldungen; beides wird im Bildschirmfoto gesucht (`ios-find-*.py`, `ios-edges.py`, brauchen Pillow). Eine Prüfung, die nicht hinsehen kann, muss fehlschlagen. Der Simulator läuft unter Rosetta und startet langsam.
- Emulator: Das Abbild `aosp_atd` hat keine Bildschirmtastatur; der Tastaturtest braucht `target: default`.
- Android-Bau: Maven antwortet gelegentlich mit 429. Kein Codefehler; nur den fehlgeschlagenen Job neu starten.
- Bei einem Upload schreibt der Export keine `DistributionSummary.plist`; die Meldung dazu ist ein Hinweis, kein Fehler.
- `assetlinks.json` auf qupil.de passt zum öffentlichen Testschlüssel der APK; eine anders signierte APK öffnet Links nicht mehr direkt.
- „Adresse ungültig“ in Safari nach dem Knopf auf qupil.de/u heißt nur: Die App ist nicht installiert.
- Die App liest die Zwischenablage nur beim Tipp auf „Einfügen“.
- Sammellauf: Was in die iOS-App der Schüler geht, steht in `STUDENT_FILES` in `.github/scripts/testflight-collect.py`; kommt ein neuer geteilter Ordner dazu, dort eintragen.

## 8. Offen

- **Am Gerät noch nicht geprüft:** Scanner auf dem iPhone; helle Bildschirmränder auf iPad und iPhone; Tastatur am Fragefeld.
- **Übeheft-Fälle im Android-Test der Lehrer-App** (`booklet-*`, `tasks-enter`, `plan-tasks`) stehen nicht in `PARTS` von `.github/scripts/android-test.sh`. Eintragen verlängert den Lauf – Entscheidung des Nutzers.
- **Lehrer-App, schwarze Ränder?** Die Lehrer-App setzt das Vollbild-Flag ebenfalls nicht; ob sie auf dem iPad im hellen Modus schwarze Streifen zeigt, ist ungeprüft. Erst den Nutzer fragen.
- **Xcode 27 vor April 2027** (Apple-Hinweis ITMS-90725): `student.yml` und `testflight.yml` wählen fest `Xcode_26*`; umstellen mit Probelauf, ob Qt 6.8.3 damit baut.
- **Vor dem Einsatz mit echten Schülern:** die Nextcloud der Musikschule ausprobieren (Links mit Passwort, Hochladen per Link, erzwungenes Ablaufdatum – ohne Hochladen per Link gibt es keine Rückmeldungen und keine Geräte-Zeile), Datenschutz klären, Datenschutzerklärung der Apps.
- **Google Play:** braucht den Fingerabdruck des Play-Schlüssels in `assetlinks.json` und die Store-Links in `student/web/u/index.html`.
- Endgültige Frage, ob und ab welchem Alter Eltern die Aufgaben sehen.
