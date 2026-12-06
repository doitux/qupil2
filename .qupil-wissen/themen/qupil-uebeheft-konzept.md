> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil Übeheft – Konzept (Stand 07.11.2026)

Schülerinnen und Schüler sehen ihre Aufgaben wie ein digitales Hausaufgabenheft auf dem eigenen Gerät, dazu ihre aktuellen Werke und Termine. Ohne eigenen Qupil-Server und ohne das WLAN der Musikschule.

## Entscheidung Aufgaben statt freigegebener Notizen (06.11.2026)
- **Notizen bleiben, wie sie sind, und bleiben immer privat.** Kein Schalter „für Schüler sichtbar“ pro Notiz mehr.
- **Aufgaben** gibt es nur bei Schülern, die mit dem Übeheft gekoppelt sind. Jede Aufgabe ist ein eigener Datensatz (eigene Entität, feste ID) mit Überschrift und beliebig vielen Hinweisen (einzeilige Zeilen, z. B. „Rechter Ellenbogen locker“), beim Schüler aufklappbar. Rückmeldung, Status „erledigt“ und spätere Erweiterungen (Material, Tempo-Leiter) hängen an der Aufgabe.
- **Darstellung Variante A** (gewählt statt eigener Reiter „Aufgaben“): Beim gekoppelten Schüler wird aus „+ Notiz“ der Knopf „+ Aufgaben“. Das Fenster „Stunde vom …“ zeigt oben die Aufgaben, darunter zugeklappt „Private Notiz hinzufügen“. In der Liste eine Karte pro Stunde mit den Aufgaben und ggf. einer Zeile „Privat“. Grund: ein Knopf nach der Stunde, kein sechster Reiter auf dem Handy, ein Datum = eine Karte, Planung passt nahtlos („Aufgaben daraus machen“: Blöcke → Aufgaben, Zeilen → Hinweise).
- **Eingabe mit Tastatur:** „Speichern“ oben, kompakter Kopf (Schüler, Datum, „für beide“ in einer Zeile), nur die gerade bearbeitete Aufgabe aufgeklappt. Jeder Hinweis ist ein eigenes einzeiliges Feld (kein scrollendes Textfeld); nur das Fenster scrollt. Leiste über der Tastatur: „+ Hinweis“, „+ Aufgabe“, „Privat“, Tastatur schließen. Enter im Hinweis = nächster Hinweis, Enter in leerer Hinweiszeile = neue Aufgabe. Physische Tastatur: Enter, Enter Enter, Tab, ⌘+Enter (Speichern). Private Notiz bleibt mehrzeilig und wächst mit dem Text. Siehe qupil2-tastatur-und-eingabefenster.md.
- Offene Aufgaben wandern in die nächste Stunde mit („offen seit …“). Aufgaben ohne Üben (z. B. „Noten besorgen“) hakt der Schüler nur ab.
- Gruppen: „Für alle Schüler speichern“ – jeder bekommt eigene Aufgaben und gibt eigene Rückmeldung.
- **Teilen per Messenger** (Schüler ohne Übeheft-App): Die Lehrkraft wählt eine Notiz aktiv aus und schickt sie selbst über das Teilen-Menü. Synchronisiert wird nichts.

## Planung beim gekoppelten Schüler (Grundregel, 07.11.2026)
- **Gekoppelt = Planung und Aufgaben im selben Editor.** Beim gekoppelten Schüler wird auch die Planung im Aufgaben-Modus eingegeben (Überschrift + einzeilige Hinweisfelder, Leiste „+ Hinweis“/„+ Aufgabe“), nicht im mehrzeiligen Textfeld mit Leerzeilen. Gespeichert wird die Planung weiter im Blockformat (Block = Aufgabe, Zeile = Hinweis), also keine neuen Daten für die Planung selbst.
- Nach der Stunde: „Aufgaben daraus machen“ (statt „Notiz daraus machen“): angehakte Blöcke werden Aufgaben mit ihren Hinweisen, der Rest bleibt Planung für die nächste Stunde (wie heute bei Notizen).
- Nicht gekoppelte Schüler: unverändert, freies Textfeld mit Formatierung (fett, rot), Blöcke durch Leerzeilen.
- **Zeitpunkt:** gebaut wird das zusammen mit Schritt 2 (Aufgaben-Editor), nach der Rückmeldung der Kollegen zum Übeheft. Vorher hätte es keine sichtbare Wirkung (es gibt noch keine gekoppelten Schüler).

## Zweimal Einzelunterricht pro Woche (seit 07.11.2026 in der Lehrer-App)
- Hat ein Schüler an mehreren Tagen Einzelunterricht und sind die Stunden „gemeinsam geführt“ (siehe qupil2-doppelstunde.md), gelten auch Aufgaben für beide: eine Liste, oben „Bis Donnerstag“ bzw. „Bis Montag“ je nach nächster Stunde, offene Aufgaben wandern in die nächste der beiden Stunden, Rückmeldungs-Pop-up bei beiden Stundenbeginnen.

## Rahmen
- Die Musikschule hat eine eigene Nextcloud. Jede Lehrkraft hat dort einen eigenen Zugang mit eigenen Ordnern und darf Freigabelinks anlegen.
- Version der Nextcloud: 33.0.10 (Stand 27.10.2026). Der öffentliche WebDAV-Zugang für Freigabelinks (ab Version 29) ist vorhanden.
- Qupil meldet sich dort schon für den Sync an (Login Flow v2, App-Passwort, `src/app/SyncController.*`, `src/app/WebDavFolder.*`). Das Übeheft nutzt denselben Zugang.
- Entschieden (27.10.2026): **eine zweite App** im selben Repo doitux/qupil2. Arbeitsname „Qupil Übeheft“, eigene Bundle-ID, z. B. `de.qupil.uebeheft`. Name noch offen (Ideenpapier schlägt „Qupil für Schüler“ vor, „Übeheft“ als Bereich).

## Ablauf
1. **Übeheft einrichten (einmal pro Schüler, im Unterricht):** Qupil legt in der Nextcloud der Lehrkraft einen Ordner für den Schüler an, dazu einen Freigabelink (nur lesen) und einen zufälligen Schlüssel, und zeigt einen QR-Code. Für ein zweites eigenes Gerät des Schülers noch einmal scannen. Eltern bekommen später einen eigenen Zugang (eigener Code, eigene Ansicht).
2. **Aufgaben eintragen** (siehe Entscheidung oben).
3. **Zustellung:** Nach jedem Sync schreibt die Lehrer-App die verschlüsselte Mappe des Schülers neu; die Übeheft-App lädt sie beim Öffnen und Aktualisieren, in jedem Netz.
4. **Rückweg:** Rückmeldung pro Aufgabe (Geübt: viel/etwas/kaum; Klappt: gut/geht so/noch nicht), optional Fragen, über einen zweiten Link „Dateiablage“ (nur hochladen), verschlüsselt mit dem Schülerschlüssel. Kommt beim nächsten Abgleich der Lehrer-App an. Anzeige beim Schüler an der Aufgabe und im Pop-up zum Stundenbeginn („Aus dem Übeheft“).
5. **Zugang beenden:** Links und Ordner löschen. Neuer Zugang = neu koppeln, neuer Schlüssel.

## Was der Schüler sieht
- Seine Aufgaben mit Hinweisen. Bei Gruppen jeder seine eigenen.
- Seine aktuellen Werke (Titel, Komponist, seit wann, vorspielbereit), Unterrichtszeit und Ort, kommende Vorspiele mit seinem Beitrag.
- Nie: Notizen der Lehrkraft, andere Schüler, Eltern- und Kontaktdaten, Leihnoten anderer, Archiv.

## Technik
- **Mappe:** Datei `heft.qupil`: JSON, komprimiert, XChaCha20-Poly1305 (Monocypher, wie der Sync). Schlüssel 32 Byte pro Schüler, in der Qupil-Datenbank, zwischen den Geräten der Lehrkraft synchronisiert.
- **Link anlegen:** OCS Share API `POST /ocs/v2.php/apps/files_sharing/api/v1/shares` mit `shareType=3`, `permissions=1`, Header `OCS-APIRequest: true`. Löschen: `DELETE …/shares/<id>`. Ist ein Passwort Pflicht, setzt Qupil ein zufälliges und nimmt es in den QR-Code auf.
- **Abruf ohne Anmeldung:** `GET /public.php/dav/files/<token>/heft.qupil` (ab Nextcloud 29). Bei Passwort Basic Auth mit Benutzer `anonymous`. Andere Methoden als GET brauchen `X-Requested-With: XMLHttpRequest`. Ältere Nextclouds: `/s/<token>/download?path=/&files=heft.qupil`.
- **QR-Code:** `https://qupil.de/u#<server>/<token>/<schlüssel>` (Teil nach `#` geht nie an einen Server). Universal Links / App Links über qupil.de, ohne App Store-Links. Zusätzlich Scanner in der App.
- **Datenbank:** neue Datensatzart Aufgabe (Kopplung/Schüler, Unterricht, Datum, Überschrift, Hinweise, Reihenfolge, Status), dazu die Kopplung pro Schüler (Ordner, Share-ID, Token, Schlüssel). Wie bei `plan` als eigene Datensatzart, damit ältere Builds weiter syncen. Rückmeldungen hängen an der Aufgaben-ID. Bei gemeinsam geführten Einzelstunden hängt eine Aufgabe wie Notizen am Unterricht ihres Wochentags und wird über `DataService::together()` für beide gelesen.

## Datenschutz
- Daten bleiben in der Nextcloud der Musikschule, Ende-zu-Ende verschlüsselt; Admins sehen nur eine unlesbare Datei.
- Der QR-Code ist der Schlüssel und wird wie ein Passwort behandelt.
- Vorab die Datenschutzbeauftragte einbeziehen; bei Minderjährigen klärt die Schule die Zustimmung der Eltern. Rückweg bringt Daten vom Schüler (Übeverhalten, Fragen) – gehört mit in die Absprache.

## Schritte
1. **Lehrer-App:** „Hausaufgaben teilen“ (Notiz als Text über das Teilen-Menü), sofort nutzbar ohne Nextcloud.
2. **Lehrer-App:** Kopplung (Mappe, Link, QR-Code, Zugang beenden), Aufgaben mit Hinweisen (Variante A), Planung im selben Editor beim gekoppelten Schüler, „Aufgaben daraus machen“, Einstellungen › Übeheft.
3. **Übeheft-App:** Koppeln, Abruf, Anzeige, mehrere Lehrkräfte, Store-Einträge, Weiterleitung über qupil.de.
4. **Rückweg:** Rückmeldung und Fragen über die Dateiablage.

## Unterlagen
- PDF für die Testgruppe: „Qupil für Schülerinnen, Schüler und Eltern“ (Teil 1 Übeheft, Teil 2 Ideen; 15 Seiten, farbige Etiketten Lehrer-App/Schüler-App/Eltern-Ansicht über jedem Handy). **Am 07.11.2026 mit einer Begleitnachricht an die Testkollegen verschickt.** Kernbotschaft: bis jetzt eine Ideensammlung, entschieden ist noch nichts; Teil 1 reicht, Teil 2 zum Stöbern; Vorrang hat das Testen der Lehrer-App; Rückmeldung gern formlos, auch nur mit den Nummern der Ankreuzliste.
- Entscheidungsvorlagen: Aufgaben Variante A/B, Aufgaben mit Tastatur.
- Ideenpapier (Docs): „Qupil für Schüler und Eltern – Ideen über das Übeheft hinaus“.

## Offen
- Rückmeldung der Kollegen zum Übeheft (danach Schritt 2 inkl. Planung im Aufgaben-Editor).
- Verlangt die Nextcloud der Musikschule bei Links ein Passwort oder ein Ablaufdatum?
- Endgültiger Name der Schüler-App.
- Sollen Eltern die Aufgaben sehen, bis zu welchem Alter?
