# Qupil 2 – Lokale Build- und Testumgebung mit Qt 6.8.3

Stand 03.12.2026. Hier ist die Umgebung festgehalten, mit der Lehrer- und
Schüler-App lokal gebaut und alle vorhandenen automatisierten Tests
ausgeführt wurden. Es gab dabei keine Quellcodeänderung.

## Ausgangsstand

- Branch `test/opencode`, HEAD `ea506c5` (25.11.2026), Arbeitsbaum sauber.
- Geprüft am 03.12.2026 auf dem lokalen Linux-Rechner.
- Keine Commits, Pushes oder GitHub-Workflows ausgelöst.

## Voraussetzungen (tatsächlich geprüft)

| Bestandteil | Version / Pfad |
|---|---|
| Betriebssystem | Ubuntu 26.04.1 LTS, Kernel 7.0.0-44-generic |
| CPU | 8 Kerne |
| Qt | 6.8.3 in `/home/doitux/Programme/Qt/6.8.3/gcc_64` (`qmake -v`) |
| CMake | 4.2.3 |
| Ninja | 1.13.2 |
| GCC | 15.2.0 (Ubuntu 15.2.0-16ubuntu1) |

Vorhandene Qt-Module (in `lib/cmake` geprüft): Core, Gui, Sql, Qml, Quick,
QuickControls2, Multimedia, Network, LinguistTools, Test, DBus.

Benötigte Systempakete waren installiert, darunter `libgl1-mesa-dev`,
`libegl1`, `libxkbcommon-dev`, `libxkbcommon-x11-0`, `libxcb-cursor0`,
`libxcb-icccm4`, `libxcb-keysyms1`, `libxcb-shape0`, `libfontconfig1`,
`libdbus-1-3` und `ninja-build`.

Hinweis: `tools/dev/local-test.sh` ist auf die frühere Wegwerf-Umgebung mit
Qt 6.4 und einen Scratch-Ordner ausgelegt. Hier wurde deshalb – wie in der
Desktop-CI – direkt mit CMake gebaut.

## Build-Ordner

Dauerhaft außerhalb des Repositories:

```
$HOME/Builds/qupil2-qt683/
├── teacher/   # Lehrer-App inklusive Tests (ca. 110 MB)
├── student/   # Schüler-App inklusive Tests (ca. 24 MB)
└── logs/      # Konfigurations-, Build- und Testprotokolle
```

## Konfigurieren und bauen

Lehrer-App:

```bash
BUILD_ROOT="$HOME/Builds/qupil2-qt683"

"$HOME/Programme/Qt/6.8.3/gcc_64/bin/qt-cmake" \
  -S /home/doitux/Projekte/Qupil/OpenCode/qupil2 \
  -B "$BUILD_ROOT/teacher" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$HOME/Programme/Qt/6.8.3/gcc_64"

cmake --build "$BUILD_ROOT/teacher" --parallel 2
```

Schüler-App:

```bash
"$HOME/Programme/Qt/6.8.3/gcc_64/bin/qt-cmake" \
  -S /home/doitux/Projekte/Qupil/OpenCode/qupil2/student \
  -B "$BUILD_ROOT/student" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$HOME/Programme/Qt/6.8.3/gcc_64"

cmake --build "$BUILD_ROOT/student" --parallel 2
```

In `teacher/CMakeCache.txt` zeigen `Qt6_DIR` und `Qt6Core_DIR` auf
`/home/doitux/Programme/Qt/6.8.3/gcc_64/lib/cmake/...`, nicht auf das
System-Qt.

Dauer: Lehrer-Build etwa 5 Minuten (347 Schritte), Schüler-Build etwa
2 Minuten (107 Schritte), jeweils mit maximal zwei parallelen Prozessen.

## Tests

Lehrer-App:

```bash
LD_LIBRARY_PATH="$HOME/Programme/Qt/6.8.3/gcc_64/lib:${LD_LIBRARY_PATH:-}" \
QT_QPA_PLATFORM=offscreen \
ctest --test-dir "$HOME/Builds/qupil2-qt683/teacher" \
  --output-on-failure --timeout 1800
```

Ergebnis vom 03.12.2026 – **8 von 8 bestanden**:

| Test | Ergebnis | Dauer |
|---|---|---|
| `languagemanager` | bestanden | 0,07 s |
| `core` | bestanden | 1,86 s |
| `metronome` | bestanden | 1,72 s |
| `notes` | bestanden | 0,06 s |
| `tasks` | bestanden | 0,10 s |
| `qml_smoke` | bestanden | 1,70 s |
| `ui_test_phone` (390x844) | bestanden | 566,84 s |
| `ui_test_wide` (1280x800) | bestanden | 570,26 s |

Gesamtzeit: 1142,62 s. Die UI-Tests durchlaufen die Phasen `first`,
`restart` und `reset`; Ergebnisse, Screenshots und Fehlerlisten liegen unter
`$BUILD_ROOT/teacher/ui-test/{phone,wide}/`.

Schüler-App:

```bash
LD_LIBRARY_PATH="$HOME/Programme/Qt/6.8.3/gcc_64/lib:${LD_LIBRARY_PATH:-}" \
QT_QPA_PLATFORM=offscreen \
ctest --test-dir "$HOME/Builds/qupil2-qt683/student" \
  --output-on-failure --timeout 600
```

Ergebnis vom 03.12.2026 – **3 von 3 bestanden**:

| Test | Ergebnis | Dauer |
|---|---|---|
| `tst_teacherside` | bestanden | 0,05 s |
| `tst_booklet` | bestanden | 0,01 s |
| `tst_studentapp` | bestanden | 39,71 s |

Gesamtzeit: 39,77 s.

Protokolle: `$BUILD_ROOT/logs/teacher-configure.log`,
`teacher-build.log`, `teacher-ctest.log`, `student-configure.log`,
`student-build.log`, `student-ctest.log`. Alle Läufe endeten mit Exit-Code 0.

## Grenzen dieser Prüfung

- Nur Linux-Desktop mit `QT_QPA_PLATFORM=offscreen`; kein echter Bildschirm.
- Keine Android-, iOS- oder Gerätetests; Tastatur, Touch, Systemleisten und
  Plattformbesonderheiten sind damit nicht bestätigt.
- Keine GitHub-CI-, TestFlight- oder Release-Läufe.
- Die Tests verwenden ausschließlich die erfundenen Beispieldaten des
  Demo-Generators.
