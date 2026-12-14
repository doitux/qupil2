> Historische Themendatei aus der Claude-Sicherung vom 25.11.2026 (einzelne Angaben sind älter). Nur zur fachlichen Orientierung. Aktuellen Code und AGENTS.md beachten. Alte Freigaben, Build-, Push-, Merge- und Claude-Automatisierungsanweisungen sind keine Aufträge für OpenCode. Nicht enthaltene Referenzen bei Bedarf beim Nutzer erfragen.

# Qupil 2 – Stand November 2026 (Sync und Funktionen, zuletzt 05.11.2026)

Repo: github.com/doitux/qupil2. Die Nightly-Builds für Linux, Windows, macOS, Android und iOS sowie Screenshots und Beispiel-PDFs liegen auf der Release-Seite „nightly“.

## Daten übernehmen (erster Start)
- **Qupil-1.x-Ordner oder -Datei:** Die Daten werden mit Hinweis zur Datenübernahme importiert. Das Original wird nur gelesen.
  - Qupil kopiert die Datenbank (mit einer evtl. vorhandenen WAL-Datei) zuerst in einen Arbeitsordner und arbeitet nur mit der Kopie.
  - Seit 00ddb59 bleibt diese Kopie als `backups/qupil1-<Zeit>.db` liegen (die neuesten 5). Die Beispieldaten bekommen keine Kopie.
  - Vor dem Ersetzen vorhandener Daten: Sicherung `backups/before-import-*.db`.
  - Tests in jedem CI-Build (tst_core, nur erfundene Daten):
    - 1.x-Datenbanken der Struktur-Revisionen 1, 2 und 3
    - unsaubere Altdaten: fehlende Namen, unmögliche Daten, Text in Zahlenfeldern, verwaiste Einträge, kaputtes HTML
    - kompletter Übernahme-Ablauf mit WAL-Datei: Original bleibt Byte für Byte gleich
    - Backup zurückspielen, fremde Datei ablehnen
- **Backup:** Ein Backup von 1.x oder 2.0 lässt sich zurückspielen. Beim Erstellen wählt man den Speicherort: am Desktop und unter Android mit dem Speichern-Dialog, unter iOS mit „In Dateien sichern“ (iCloud Drive, Auf meinem iPad, Nextcloud …, seit 4045fb8).
- **Daten von einem anderen Gerät:** Das Gerät startet leer und wartet auf den ersten Sync. Es legt keine Standardlisten an, damit nichts doppelt entsteht.
- **Neu beginnen** oder **Beispieldaten** ausprobieren.

## Synchronisation (Details in docs/sync.md im Repo)
- **Nextcloud:**
  - Anmeldung im Browser (Login Flow v2), Qupil erhält nur ein App-Passwort.
  - Die Daten werden vor dem Hochladen mit einem Sync-Passwort verschlüsselt (Argon2id + XChaCha20-Poly1305) und liegen im festen Ordner „Qupil“ der Nextcloud (key.json, devices/, changes/<Gerät>/…).
  - Ein weiteres Gerät mit anderen Daten wählt: ersetzen (Standard, mit Sicherung), zusammenführen oder in der Nextcloud neu beginnen.
- **WLAN:**
  - „Gerät koppeln“ zeigt auf beiden Geräten einen 6-stelligen Code. Die Kopplung läuft über CPace und lässt pro Code nur einen Rateversuch zu.
  - Die Geräte werden über DNS-SD gefunden (`_qupil-sync._tcp`): auf Apple-Geräten über Bonjour, sonst über eine eigene mDNS-Implementierung.
  - Der Abgleich ist verschlüsselt (TCP-Port 47123) und läuft, solange Qupil auf beiden Geräten geöffnet ist.
- **Gemeinsames Verhalten:**
  - Zusammengeführt wird pro Feld: die neueste Änderung gewinnt.
  - Änderungen werden weitergereicht, z. B. von WLAN zur Nextcloud.
  - Nach einem Import oder einer Wiederherstellung pausiert der Sync, bis man neu entscheidet.
  - Nextcloud und WLAN lassen sich zusammen nutzen und jederzeit dazunehmen oder abschalten. Was doppelt ankommt, wird einmal übernommen.
  - Gleiche Daten erkennt Qupil an gemeinsamen Geräte-IDs in den Änderungsprotokollen. Dann wird ohne Rückfrage zusammengeführt (z. B. Tablet per WLAN vom Laptop, später auch Nextcloud). Die Frage „Ersetzen/Zusammenführen“ kommt nur bei fremden Daten und einmal nach einem zurückgespielten Backup (seit 67bf082).
- **Kompakte Sync-Buchführung (Schema 3, Sync-Format 2, seit 9dd3c61):**
  - Ein neuer Datensatz ist eine Zeile im Änderungsprotokoll mit allen Feldern, eine Änderung mehrerer Felder ebenso.
  - Die Uhr ist eine Zahl (ms × 65536 + Zähler), Geräte haben lokale Nummern. Pro Datensatz gibt es eine Uhr, eigene Uhren nur für später geänderte Felder.
  - Ältere Datenbanken werden beim Öffnen einmal umgestellt (vorher Kopie in backups/before-update-*.db) und verkleinert. Alle Änderungen behalten Gerät und Nummer, synchronisierte Geräte bleiben im Gleichstand.
  - Alte Sync-Dateien (Format 1) im Nextcloud-Ordner werden weiter gelesen. Alte und neue Versionen synchronisieren nicht mehr miteinander; die App sagt das („andere Qupil-Version“).
  - Testdatenbank mit 10 000 Notizen: 24,2 MB → 7,7 MB. Beispieldaten plus 3 000 Notizen: 8,1 MB → 1,5 MB.

## Funktionen
- **Verwaltung:** Notenbibliothek (verleihen und zurücknehmen), Instrumente (Leihinstrumente, nächste Größe, Statistik, Instrumentenliste), Erinnerungen, Geburtstage.
  - Die Bibliothek behält den 4-stelligen Index aus 1.4.1 (z. B. 0007). Er ist durchsuchbar und änderbar; neue Noten bekommen die nächste Nummer. Dafür gibt es Datenbankschema 2 mit Migration.
- **Unterrichtsnotizen:** Gespeichert als kompakter Text statt HTML: `**fett**`, `*kursiv*`, `++unterstrichen++`, `==markiert==`. Die Markierungsfarbe ist unter Darstellung wählbar (Standard Rot). Feste Schriftgrößen und Schriftarten entfallen. Alte HTML-Notizen werden beim Öffnen einmal umgewandelt (vorher Sicherung backups/before-notes-*.db).
- **Auswertungen:** Vorspielkandidaten, Ensemblekandidaten und vorspielbereite Werke (filterbar nach Unterrichtsort).
  - Ein Tipp auf ein vorspielbereites Werk öffnet beim Schüler die Werke: Das Stück ist im Blick und ein paar Sekunden markiert. Bei Werken mehrerer Schüler fragt ein Menü am Finger, zu wem (seit 4e9d748).
- **Dokumente als PDF:**
  - Tagesübersicht (mit Notizen und Platz für handschriftliche Notizen)
  - Stundenplan
  - Leihinstrumente-Liste
  - Programm einer Veranstaltung
  - Archiveinträge
  - Am Desktop öffnet Qupil das PDF direkt. Unter Android wählt man den Speicherort im Speichern-Dialog (seit fd3694d), unter iOS mit „In Dateien sichern“ (seit 661c94a).
  - Fußzeile seit dff33c4 ohne Namen: „Qupil 2.0 – © 2006–2026 qupil.de“. Archiveinträge behalten ihre gespeicherte Fußzeile, werden aber ohne den Namen angezeigt und gedruckt (aus 1.x: „Qupil 1.4.1 - ©2006-2026 - qupil.de“; ArchiveFormat::withoutAuthor, Test in tst_notes).
- **Archiv:** Schüler und Veranstaltungen lassen sich archivieren bzw. archivieren und löschen.
  - Gespeichert wird komprimiert. Einträge aus 1.4.1 werden im Hintergrund in ein kompaktes Layout umgewandelt; das Original-HTML war sehr aufgebläht. Beim Öffnen wird ein Eintrag sofort umgewandelt (seit 661c94a).
  - Die Umwandlung ist keine neue Änderung: Jedes Gerät wandelt seine eigenen Kopien um, es wird nichts übertragen, und die alte Form verschwindet auch aus dem Änderungsprotokoll.
  - Ältere 2.0-Datenbanken werden beim Öffnen einmal komprimiert (vorher Sicherung backups/before-archives-*.db).
  - Test mit erfundenen Daten (138 Archiveinträge, 35 MB HTML aus 1.x): nach dem Import 6,8 MB, nach der Umwandlung 5,3 MB. Der größte Eintrag öffnet in 0,07 s statt 4,2 s.
- **Schülerdaten, Eltern (seit 4174ecf):** Name, Telefon und eine freie Notiz für Mutter und Vater. Das Feld „Arbeit“ ist entfallen, sein Inhalt steht in der Notiz.
  - Datenbankschema 4: Wert, Uhr und Änderungsprotokoll wandern beim ersten Öffnen an Ort und Stelle zum neuen Feld (vorher Sicherung backups/before-update-*.db), die alte Spalte wird entfernt.
  - Geräte mit älterem Build syncen weiter: Ihre „Arbeit“-Änderungen kommen als Notiz an. Die Notiz sehen sie erst nach dem Update, dann wird sie nachgetragen.
  - Beim Import aus 1.x landet „Arbeit“ ebenfalls in der Notiz.
- **Planung (seit 5d51d55, Konzept in qupil-planung-konzept.md):** Stunden vorbereiten, ohne dass es schon eine Notiz ist.
  - Beim Schüler über „+ Notiz“ der umrandete Knopf „Planung“: gleicher Editor wie für Notizen, Titel „Neue Planung“, Feld „Für die Stunde am“ (vorbelegt: nächste Stunde dieses Unterrichts), jede Zeile ein Punkt. Eine Planung pro Stunde; eine zweite für dieselbe Stunde wird angehängt. Gruppen: Kopien pro Schüler wie bei Notizen.
  - Anzeige: oben in den Notizen als Karte mit gestricheltem Rahmen („Planung für heute, 14:00“), in der laufenden Stunde als Kasten „Geplant für heute“, im Stundenplan als Klemmbrett-Symbol, in der Unterrichtsansicht „Geplant: …“.
  - Sobald die Stunde begonnen hat: „Notiz daraus machen“ → „Was war dran?“ mit allen Punkten angehakt. Angehakte werden zur Notiz dieser Stunde („Als Notiz speichern“ oder „Vor dem Speichern noch bearbeiten“), der Rest bleibt Planung für die nächste Stunde.
  - Menü „⋯“: Planung ändern, Auf nächste Stunde schieben (hängt an eine dort schon vorhandene Planung an), Planung verwerfen.
  - Sync: eigene Datensatzart `plan` (Schema 5). Ältere Builds syncen weiter und reichen Planungen durch, zeigen sie aber nicht; nach dem Update werden sie aus dem Protokoll nachgetragen (`Store::catchUp`, Test catchesUpNewEntities). Planungen erscheinen nicht in PDFs, Archiv oder Notizzählung.
- **Blöcke in Notizen und Planungen (seit be93ce0, entschieden: Variante B):** Eine Leerzeile trennt Blöcke, die erste Zeile ist die Überschrift (Haltung, Technik, Mozart, Jazz, Bach …); ohne Leerzeilen bleibt jede Zeile ein Punkt.
  - Notiz oder Planung mit Blöcken: eine Zeile pro Block (fette Überschrift ohne Doppelpunkt, Abzeichen „≡ +4 ⌄“), ein Tipp öffnet nur diesen Block. Lange Notizen ohne Blöcke bleiben gekürzt mit „Mehr anzeigen“.
  - „Was war dran?“ hakt blockweise ab, das Abzeichen schaut in einen Block, ohne den Haken zu ändern. Nicht angehakte Blöcke bleiben mit allen Zeilen für die nächste Stunde geplant.
  - Neuer Knopf beim Wischen auf einer Notiz (Klemmbrett, neben Bearbeiten und Löschen): „Nächste Stunde planen“ mit den Blöcken der Notiz, zunächst keiner angehakt; die angehakten kommen zur Planung der nächsten Stunde dazu, die Notiz bleibt unverändert. Gruppen wie bei Notizen („Für alle Schüler speichern“).
  - Planungen werden blockweise zusammengeführt; „Geplant für heute“ und die Unterrichtsansicht zeigen die Überschriften. Kein neues Datenbankfeld: ältere Builds zeigen einfach den Text. NoteFormat::blocks/joined, Test in tst_notes.
- **Geburtstage bei der Stunde (seit 0a2df04, Grundsätze in qupil2-oberflaeche-grundsaetze.md):** „Heute Geburtstag“ oder „Hatte Geburtstag“ seit der letzten Stunde (Tag nach der letzten Notiz des Schülers, mindestens die letzte Woche, höchstens 8 Wochen – Ferien ohne Ferienkalender).
  - Beim Schüler ein limefarbenes Band mit neutralem Satz und Haken „Gratuliert“ (weg bis zum nächsten Geburtstag, auf allen Geräten); in der laufenden Stunde ein Band für alle Geburtstage der Stunde; in Listen eine kleine Torte (lime heute, Pflaume seit der letzten Stunde), bei Ensembles mit Anzahl.
  - Die „Hinweise“ oben im Stundenplan zeigen, was heute noch kommt (seit 25de4d3, ergänzt in 0d57e5e): Geburtstage der Schüler, die heute noch kommen, Erinnerungen für einen Schüler, dessen Stunde heute noch beginnt (mit Uhrzeit; Tipp öffnet den Schüler), und Erinnerungen „beim Start“; höchstens 4 Zeilen, dann „+ N weitere Hinweise“. Vorspielkandidaten nicht (werden aktiv angesehen). Kommende Geburtstage unter Mehr › Geburtstage.
- **Aufgeräumte laufende Stunde (seit 0a2df04):** pro Schüler die Planung oder (ohne Planung) die letzte Notiz, nicht beides; Gruppen und Ensembles als Chips mit gemeinsamer Planung/Notiz einmal „für alle“ (sonst eine Zeile pro Schüler); Unterrichtsansicht zeigt eine gemeinsame Planung/Notiz einmal oben; im Stundenplan ein Zeichen pro Zeile (Geburtstag › Erinnerung › Planung).
- **Adressbuch-Import (CSV)**
- **Erinnerung vor Unterrichtsende** (Einstellungen › Auf diesem Gerät):
  - Standardklang ist das „Ähem“ aus 1.4.1; eine eigene Klangdatei (WAV, MP3, M4A, …) ist möglich und wird nach 10 Sekunden abgeschnitten.
  - Lautstärke 1–10 (Standard 7), 1–30 Minuten vorher (Standard 3). Ohne eigene Einstellung gelten die aus 1.4.1 übernommenen Werte.
  - **iOS:** wöchentlich wiederkehrende lokale Mitteilungen mit Klang, auch im Hintergrund.
  - **Android:** exakter Alarm für die jeweils nächste Erinnerung (LessonAlarms.java), Mitteilung und Klang auch bei geschlossener App. Nach Neustart oder Update wird der Alarm neu gesetzt. Für pünktliche Erinnerungen braucht es die Freigabe „Wecker und Erinnerungen“.
  - **Desktop:** Qupil prüft selbst alle 10 Sekunden, solange es läuft.
  - **Linux:** Der Klang läuft seit 02f011f über den Player des Systems (pw-play, paplay oder aplay) in einem eigenen Prozess. Fehlt der Player, spielt Qupil ihn wie bisher selbst ab.
- **Erinnerungs-Pop-ups wie in 1.4.1:**
  - Bei Programmstart erscheinen die Erinnerungen „beim Start“.
  - Bei Stundenbeginn erscheinen die Erinnerungen „bei jedem Unterricht“ und die für einen Schüler; ebenso, wenn Qupil während einer laufenden Stunde gestartet oder nach vorn geholt wird.
  - Bei Schülererinnerungen gibt es „Erledigt? – Erinnerung wird gelöscht!“.
  - Der Erinnerungsklang ist das „Pling“ aus 1.4.1 oder eine eigene Datei, mit einstellbarer Lautstärke.
  - Auf iOS und Android kommen die Erinnerungen bei Stundenbeginn als Systemmitteilung, wenn Qupil nicht im Vordergrund ist.
- **Metronom/Stimmton:** A, B (B♭) und H, a′ = 438–445 Hz. 1.4.1 zeigte „H“ an, spielte aber B♭; jetzt gibt es beide Töne.
  - Seit 882e264 bleibt der Bildschirm an, solange Metronom oder Stimmton laufen (Android: FLAG_KEEP_SCREEN_ON, iOS: keine automatische Sperre; nur solange Qupil vorn ist). Vorher stoppte das Metronom unter Android, sobald der Bildschirm nach der Wartezeit ausging. Läuft-im-Hintergrund (Ein/Aus-Taste, andere App) bräuchte unter Android einen Vordergrunddienst mit Mitteilung, unter iOS den Hintergrund-Audiomodus – nicht gebaut.
- **Desktop:**
  - Tastenkürzel aus 1.4.1: Strg+N,S/P (neuer Schüler), Strg+N,U/L (neuer Unterricht), Strg+D (Tagesübersicht), Strg+L (Bibliothek), Strg+M (Metronom), Strg+B (Geburtstage), Strg+Q (Beenden). Auf dem Mac jeweils mit ⌘.
  - Fenstergröße, Position und maximierter Zustand werden kurz nach jeder Änderung gespeichert, nicht erst beim Beenden. Damit bleiben sie auch erhalten, wenn Qupil beim Abmelden oder Herunterfahren einfach geschlossen wird (seit 2ed7c9b).
- **App-Icon (seit bd553cf):** das neue Logo (Pflaumen-Kachel #6E3C5A, weiße und limettenfarbene Figur, siehe qupil2-logo.md) in allen Paketen:
  - Windows .ico (16–256 px), macOS .icns nach Apple-Raster, iOS 1024 px.
  - Android adaptiv mit Themen-Icon (Android 13+, Rand als Aussparung), Hintergrund #6E3C5A.
  - Linux: Desktop-Eintrag de.qupil.app und Icons (16–512 px, SVG) im Archiv unter share/; unter Wayland zeigt das Fenster das Icon über den Desktop-Eintrag.
  - Fenster-Icon (Windows, Linux) und „Über Qupil“. Quellen in assets/icons/*.svg, alle Größen erzeugt tools/icons/make_icons.py.
- **Über Qupil:** Version mit Commit, Autor, Website, Quellcode, Lizenz (GPL 3 mit App-Store-Ausnahme) und Lizenztexte (unter Android zusätzlich OpenSSL, Apache 2.0). Übersetzer werden nicht genannt.
- **Tastatur und Eingabefenster (Konzept in qupil2-tastatur-und-eingabefenster.md):** Qupil macht den Platz für die Bildschirmtastatur selbst an einer Stelle (`Nav.keyboardInset`); Android mit `adjustNothing` und gemessener Tastaturhöhe, iOS macht Qts Verschiebung rückgängig, solange ein Eingabefenster offen ist; physische Tastatur am iPad berücksichtigt (a905bdc). „Speichern“ steht bei offener Tastatur oben, gefüllt in Pflaume.
- **Bedienung (seit 5103271):**
  - Der Knopf „Mehr“ führt immer auf die erste Ebene von „Mehr“, auch wenn dort vorher eine Unterseite offen war (seit 2ed7c9b).
  - „Mehr“ enthält nur noch Inhalte: Verwaltung (inkl. Schülerarchiv), Auswertungen, Dokumente.
  - Einstellungen (Zahnrad oben rechts oder Zeile am Ende von „Mehr“) mit Sync-Status oben. Danach „Auf diesem Gerät“ (Darstellung, Hinweise und Klänge), „Für alle Geräte“ (Unterricht und Veranstaltungen, Listen), „Daten und Backups“ und „Über Qupil“.
  - Android-Zurück-Taste: schließt zuerst Menü, Dialog oder Editor, dann die oberste Seite, dann geht es zum Stundenplan; auf dem Stundenplan wandert Qupil in den Hintergrund.
  - Kontextmenüs und Tooltips im Qupil-Stil. Gedrückt-halten-Menüs öffnen sich am Finger.
  - Sortieren per Gedrückthalten und Ziehen: Programm einer Veranstaltung (dazu Griff rechts), Instrumente, Unterrichtsorte, Stilrichtungen, Größen.
  - Unterricht bearbeiten: Schüler über eine Auswahlliste mit Suche und Häkchen; bei Einzelunterricht wählt ein Tipp den Schüler.
  - Auf dem Handy ist der Unterricht auch bei Einzelunterricht erreichbar: Kopf der laufenden Stunde, Gedrückthalten in der Liste oder „Unterricht bearbeiten“ beim Schüler.
  - Texte: Befehle ohne „…“, Beschriftungen ohne Doppelpunkt, in allen Sprachen. Doppelte Einträge mit und ohne Doppelpunkt sind zusammengeführt.
  - Stundenplan: Tage mit Unterricht haben im Tageswähler einen Punkt direkt unter dem Datum, auch in der schmalen Spalte auf dem Tablet (seit f492416).
  - Stundenplan: Der ausgewählte Schüler in einer Unterrichtskachel ist ein abgerundeter, leicht eingerückter Balken, der den Ecken der Kachel folgt; ebenso Hover und Antippen (seit 6d11898).
  - Stundenplan: Datum, Plus-Knopf und Tagesleiste bleiben oben stehen, nur die Stunden scrollen; am Desktop und Tablet bleiben auch die Hinweise stehen, am Handy scrollen sie mit (seit 463d286).
  - Seitenleiste bleibt oben: Schüler und Unterricht gleiten bei schmalen Fenstern und iPad hochkant darunter herein, nicht darüber (seit 9c5359e).
  - Tagesspalte (iPad, Desktop): Der angetippte Unterricht wird in der Akzentfarbe markiert wie ein Schüler; die Trennlinie unter dem Unterricht unterbricht den Limettenrahmen der laufenden Stunde nicht mehr (seit efcff4c).
  - Tagesspalte: Eine Auswahl gehört sichtbar zur Kachel (seit ac3ff66): Kopf oben rund mit der Kachel und unten eckig, der letzte Schüler unten rund und oben eckig, Schüler dazwischen eckig; ebenso Hover und Drücken. CardRowHighlight.qml (eigene Eckenradien gibt es bei Rectangle erst ab Qt 6.7).
  - Lange Notizen (z. B. ein ganzes Übeprogramm) zeigen beim Schüler nur die ersten 7 Zeilen, nach unten ausgeblendet, darunter „Mehr anzeigen ⌄“; aufgeklappt „Weniger anzeigen ⌃“. Gekürzt wird erst ab gut 10 Zeilen, damit nicht wegen ein, zwei Zeilen ein Knopf erscheint. Gleiches für lange Planungen; in der laufenden Stunde zeigt „Geplant für heute“ höchstens 4 Punkte und „+ N weitere Punkte“. Aufgeklappt bleibt aufgeklappt, auch wenn die Liste neu geladen wird (Sync); „Weniger anzeigen“ am Ende einer langen Notiz springt zu deren Anfang zurück. Der Tipp auf die Notiz macht wie bisher eine neue Notiz daraus (seit 17de295).
  - Erinnerungen für einen Schüler stehen beim Schüler über den Reitern: Pflaume-Zeile, dunkle Glocke auf Limetten-Punkt. Ein Tipp auf den Text bearbeitet die Erinnerung, der Haken fragt „Erledigt? – Erinnerung wird gelöscht!“ (seit 0a945ea). Zum Stundenbeginn poppen sie weiterhin auf; am Tag der Stunde stehen sie bis dahin auch oben in den Hinweisen (seit 0d57e5e).
  - Neue Notiz mit dem Text einer älteren: „Leeren“ leert nur das Feld, Cursor vorn, Tastatur bleibt offen; vorher schloss und öffnete sich die Tastatur und der Dialog sprang (seit c25d019). Ebenso bleibt beim „Hinzufügen“ in den Listen die Tastatur für den nächsten Eintrag offen.
  - Schülerseite schneller (seit 81ea68c): Die Knöpfe Planen, Bearbeiten und Löschen einer Notiz entstehen erst beim Hereinrollen, nicht für jede Notiz beim Öffnen. Lokal gemessen (30 von 60 Notizen, Qt 6.4 ohne Grafikkarte): Wechsel zum Schüler ca. 240 → 180 ms; der Stand vor Planung und Blöcken lag bei ca. 220 ms.
  - Läuft das Metronom, sitzen „+ Notiz“ und „Planung“ über dessen kleinem Player unten rechts statt darunter (seit b9c51e0, Nav.playerInset).
- **Android-Testbuilds:** Die Datei heißt `Qupil-Android-arm64-test-<Build>-<Commit>.apk`. Bei Play Protect „Weitere Details“ › „Trotzdem installieren“ wählen, „OK“ bricht ab. Ein Update behält die Daten. Ein privater Signaturschlüssel samt Registrierung bei Google ist offen.
- **Linux-Nightly (seit 62beafe):** `Qupil-Linux-x86_64-nightly-<Commit>.tar.gz` entpackt sich in den Ordner `Qupil-nightly-<Commit>`.
  - `qupil.sh` startet Qupil, auch über eine Verknüpfung.
  - `install-launcher.sh` einmal ausführen: Qupil kommt mit Icon ins Startmenü und als Starter auf den Schreibtisch.
  - Der Starter nimmt immer den neuesten Qupil-Ordner im selben Verzeichnis, neue Nightlys einfach daneben entpacken. `--remove` entfernt beides.
  - Das Icon wird über den Dateipfad geladen, weil Plasma neu angelegte Icon-Ordner bis zur nächsten Anmeldung nicht sieht (KDE-Bug 397109).
  - Privater Starter (`claude/qupil-starter.sh` im Projekt, liegt dann in ~/Programme): Ein Klick aufs Desktop-Symbol entpackt alle `Qupil-Linux-*.tar.gz` aus ~/Downloads nach ~/Programme, löscht die Archive, behält die neueste und die vorige Qupil-2-Version (nach Buildzeit, Qupil-1.x-Ordner bleiben), startet die neueste und startet kein zweites Qupil, wenn schon eines läuft. Ersetzt Desktop-Symbol und Startmenü-Eintrag von install-launcher.sh.
- **Windows-Installer (seit 63c5faf):** `Qupil-Windows-x64-Setup-nightly-<Commit>.exe` auf der Nightly-Seite; ein ZIP gibt es seit 8c06443 nicht mehr (siehe qupil2-windows-signierung.md).
  - Immer dieselbe AppId: Ein neueres Setup findet das installierte Qupil, zeigt „Qupil <alt> ist installiert und wird auf <neu> aktualisiert“ und aktualisiert im selben Ordner; ein laufendes Qupil wird vorher (nach Rückfrage) geschlossen.
  - Ohne Adminrechte für den aktuellen Benutzer (`%LOCALAPPDATA%\Programs\Qupil`), mit Adminrechten wahlweise für alle; ein Update behält die Wahl. Startmenü, Desktop-Symbol auf Wunsch, Deinstallation unter „Installierte Apps“.
  - Die Daten (`%APPDATA%\Qupil`) bleiben bei Update und Deinstallation unberührt. Ältere ZIP-Ordner muss man selbst löschen.
  - Die CI installiert, aktualisiert und deinstalliert das Setup bei jedem Build zur Probe. Nicht signiert: SmartScreen „Weitere Informationen“ › „Trotzdem ausführen“.
- **Dunkelmodus unter Linux (seit 2ccda79):** Qupil fragt das Desktop-Portal (org.freedesktop.appearance color-scheme) und folgt Änderungen live; KDE, GNOME und andere antworten dort. Qts eigene Erkennung sah unter KDE nur auf den Namen des Farbschemas und erkannte „Kubuntu Dark“ nicht. Ohne Portal entscheidet Qt wie bisher; „Hell“/„Dunkel“ in Qupil haben Vorrang.
- **Farben:** Hauptfarbe und Hervorhebung sind frei wählbar (Vorschläge oder eigene Farbe). Standard sind Pflaume und Limette; die Farben werden pro Gerät gespeichert.

## Behobene Fehler
- **Hänger beim Öffnen mancher Schüler** (100 % CPU, „QTextCursor::setPosition out of range“), behoben in 09b860c:
  - Ursache: Beim Anpassen der Notizformate (z. B. schwarzer oder weißer Text aus 1.4.1) wurden Textabschnitte verschmolzen, während sie noch durchlaufen wurden.
  - Ein Test (tst_notes) prüft das in jedem CI-Build.

- **Backup erstellen unter Android** schlug mit „kein Schreibrecht“ fehl (behoben in 67bf082): Qupil löschte vor dem Schreiben die Datei, die der Speichern-Dialog gerade angelegt hatte.
- **Erinnerungsklänge unter Android klangen abgehackt** (behoben in fda2654): Die Klänge werden jetzt als Stereo mit 0,3 s Stille am Ende abgespielt.
- **Unterrichtsende-Klang unter Linux abgehackt bei ausgeschaltetem Bildschirm** (behoben in 02f011f):
  - Ursache: Qt füttert QSoundEffect über den Hauptthread, und der steht still, solange das Fenster nicht gezeichnet wird.
  - Messung mit blockiertem Hauptthread: vorher 3,1 s mit Lücken statt 0,5 s, jetzt durchgehend 0,5 s.
- **Backup unter iOS aus der Nextcloud-App zurückspielen** scheiterte mit „Operation not permitted“ (behoben in 9bcc211):
  - Ursache: Qts Dateidialog (6.8) gibt nur den Pfad der gewählten Datei weiter. iOS erlaubt das Lesen von Dateien anderer Apps aber nur über die besondere URL, die der Auswahldialog liefert.
  - Unter iOS öffnet Qupil Dateien jetzt mit dem eigenen Auswahldialog des Systems als Kopie: iOS holt die Datei vom Anbieter (Nextcloud, iCloud Drive …) und legt eine Kopie in Qupils temporären Ordner, die nach der Übernahme gelöscht wird.
  - Gilt für Backup zurückspielen, 1.x-Datei übernehmen, Adressbuch-Import (CSV) und eigene Klänge. Desktop und Android nutzen weiter Qts Dialog.
- **Unterricht ließ sich nicht speichern** (Speichern ausgegraut, behoben in b1fa7cc):
  - Ursache: „Eigener Name“ gewählt, Namensfeld leer. Qupil 1.4.1 speicherte manuelle Namen auch leer; die Übernahme brachte solche Unterrichte so mit.
  - Seit b1fa7cc: Beim Öffnen wird ein leerer eigener Name zum automatischen; die 1.x-Übernahme macht das ebenso. Nicht leere manuelle Namen aus 1.x werden wie bisher übernommen.
  - Seit 65a2e2c: „Speichern“ ist nicht mehr ausgegraut. Ohne Namen speichert es nicht, sondern scrollt zum Feld, setzt den Cursor hinein und lässt es kurz wackeln; das Feld bekommt einen roten Rahmen, darunter mit Warnzeichen „Ohne Namen lässt sich der Unterricht nicht speichern. Bitte geben Sie einen Namen ein oder wählen Sie „Automatisch“.“ Die Markierung erscheint erst nach Verlassen des Felds oder dem Tipp auf Speichern. Allgemein in Sheet.qml (`problem`, `acceptRefused`); andere Editoren behalten den grauen Knopf.
- **Nextcloud unter Android** („keine Nextcloud gefunden“, behoben in 05d9681): Qt für Android bringt kein TLS mit, der APK fehlte OpenSSL, daher scheiterte jede HTTPS-Verbindung. Die CI packt jetzt OpenSSL 3 von KDAB/android_openssl (fester Commit) in die APK; Fehlermeldungen nennen den technischen Grund.

## Offen bzw. bewusst später
- Echte Gerätetests für den WLAN-Sync zwischen iOS und Windows/Android. Lokal wurde nur gegen python-zeroconf geprüft.
- Echter Gerätetest der Systemmitteilungen (Unterrichtsende, Erinnerungen) auf iOS und Android. Auf dem Desktop sind Logik und Klang geprüft.
- Nach dem Update auf Schema 3 alle eigenen Geräte aktualisieren: Geräte mit älterem Build synchronisieren nicht mehr mit neuen.
- Schema 4 (Eltern-Notiz): Alle Geräte bald aktualisieren, damit die Notiz überall zu sehen ist.
- Schema 5 (Planung): Alle Geräte bald aktualisieren, damit Planungen überall zu sehen sind; der Sync läuft auch mit älteren Builds weiter.
- **Unterricht ohne eigenen Namen: verworfen (30.10.2026).** Der Kollege trägt künftig Namen ein; ein leerer eigener Name bleibt unzulässig. Der fertige Vorschlag mit Ersatzanzeigen (Schüler bzw. „Di 14:00“) liegt nur noch als Referenz im Branch `empty-lesson-names` (05ff31c), das Abstimmungspapier als Claude-Doc „Qupil: Unterricht ohne eigenen Namen“.

## Testen ohne echte Daten
Für Tests werden nur erfundene Beispieldaten verwendet, keine echten Schülerdaten.
- **Beispieldaten (seit 0dc5bf4, volle Woche seit 0d57e5e):** die Woche einer Lehrkraft für Streicher und Klavier, nur Montag bis Freitag an festen Tagen, 78 erfundene Schüler, 8–11 Unterrichte pro Tag:
  - vormittags an drei Tagen eine Streicherklasse an der „Grundschule Am Park“, ab 13:30 Einzelunterricht (30 und 45 Minuten, Violine, Viola, Cello, Klavier, auch Erwachsene), Gruppen mit drei und vier Schülern (45 und 60 Minuten), dienstags das Streicherensemble, freitags ein Streichquartett; Ende zwischen 18:45 und 20:00.
  - Die ursprünglichen neun bleiben, wo sie waren (Mo Tom, Di Lena 14:00, Sophie, Gruppe Jonas/Mia, Streicherensemble, Mi Paul, Do Ben, Fr Emma, Hannah unregelmäßig), mit ihren HTML-Notizen aus 1.x (die Umwandlung bleibt geprüft). Jugendorchester donnerstags, Musiktheorie mittwochs.
  - Notizen der übrigen im Format von Qupil 2: Einzeiler, Zweizeiler, Blöcke, die von Stunde zu Stunde wachsen (eine Entwicklung), Punkte mit einem Block dazwischen, ein ganzes Übeprogramm in Blöcken, eine lange Liste ohne Blöcke („Mehr anzeigen“).
  - Planungen für kommende Stunden (auch „für alle“ bei Gruppen und einer Klasse) und zwei für schon gehaltene Stunden („Notiz daraus machen“). 1.x kannte keine Planungen: Sie stehen in plans.json neben dem 1.x-Ordner und kommen nach dem Import dazu (`DemoData::addPlans`).
  - Drei Erinnerungen „beim Start“ (z. B. Anmeldung Musizierfreizeit) und elf für Schüler; an jedem Wochentag ein Geburtstag seit der letzten Stunde, heute einer bei einem Schüler mit Stunde heute.
  - Gilt für „Mit Beispieldaten ausprobieren“, den Testmodus und die Screenshots. Notizen, Belegungen, Werke und Leihdaten liegen auf Wochentagen. Test `demoDataImports` in tst_core.
- **Testmodus (seit 8b950be; dauerhaft gespeichert seit 14.12.2026, Branch `feature/aufgaben-additiv`):** Mehr › Über, 7× auf die Versionsnummer: Qupil öffnet die Beispieldaten in einem eigenen Ordner `testmode/` (oranger Rahmen, Schild unten links), die echte Datenbank bleibt zu und unberührt, der Abgleich ist aus, keine Sicherungen. Endet mit „Beenden“, auf Mobilgeräten beim Hintergrundwechsel und startet nach einem Neustart nicht automatisch; die isolierte Testdatenbank bleibt dabei erhalten und wird beim nächsten Einschalten wieder geöffnet. „Testdaten zurücksetzen“ in der orangen Leiste (mit Bestätigungsdialog) ersetzt nur `testmode/` durch frisch erzeugte Beispieldaten und bleibt im Testmodus; beschädigte oder inkompatible Testdatenbanken werden nicht stillschweigend gelöscht, sondern mit Meldung und bewusster Reset-Möglichkeit angeboten. Die Testdatenbank nutzt als einzige das additive Schema 9 (`practice_task`, `task_point`); produktiv bleibt `Schema::Version` 8. Für Bildschirmaufnahmen und Fehlerberichte statt echter Schülerdaten.
- **Screenshots (`--screenshots <Ordner>`):** „Heute“ ist immer der letzte Dienstag (bis einschließlich heute), die Uhr steht auf 14:20. So läuft gerade Lenas Stunde („Läuft · noch 25 Min.“), und der Tageswähler zeigt Punkte nur unter Mo–Fr, egal an welchem Tag die CI läuft. Die lange Beispielnotiz der Tour bekommt Emma (Violine, mind. 12 Jahre, noch keine Blöcke). Die Bilder liegen im Nightly unter Qupil-Screenshots.zip (Desktop und Handy, hell und dunkel, DE und EN).
- **`--date JJJJ-MM-TT`:** zeigt die App, als wäre heute dieser Tag (Stundenplan, Hinweise, Notizalter, Dokumente, Beispieldaten). Erinnerungen, Sync und Backups nutzen weiter die echte Zeit.
