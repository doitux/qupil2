# Testing Qupil

Everything runs with invented sample data (the demo generator), never with real data.

## On every push (CI "Desktop", ctest)

| Test | What it checks |
|---|---|
| `core`, `notes`, `tasks`, `metronome`, `languagemanager` | unit tests of the data layer, the practice book's tasks and the metronome's timing; `core` also checked backups, the inventory (no file names; every synchronised table covered), the instance lock, an unreadable database kept with its WAL (all or nothing), replacing the data all or nothing (`swapInto`, the new data put aside when it cannot go back), `holdsData` (archive entries alone are data to back up) and faults in the Nextcloud folder; `tasks` ending a student's link against a fake Nextcloud (removed, other account, other Nextcloud, old Nextcloud, not reachable); `notes` the standard PDF version (marks that do not pair up: no PDF) |
| `practice` | the schema-9 task model (`docs/tasks-model.md`): the acceptance cases of the concept (Jonas, Mia, Paul, linked and separate cards, Emma's group, moved and cancelled lessons, privacy, correction, pause, card off/on and coupling, change of lesson time), conflicts and the teacher's choice, feedback per round, nothing on schema 8, and the A cases of the feasibility test on the real schema (old devices relay and catch up, archive fields catch up, reception order) |
| `archive` | archiving a student: read back, earlier content kept, complete (tasks, recitals, loans, reminders; plans and questions internal, not in the PDF), a failed read stops archiving, Qupil 1.x entries converted only when they are in a checked backup as they are (also entries that came later, also with other data), and test path B: Qupil 1.4.1 data used further in Qupil 2, archived and deleted |
| `qml_smoke` | the whole QML UI loads without a single QML warning |
| `ui_test_phone`, `ui_test_wide` | the UI test below in a phone and a wide window, without a screen |
| `rules` | fixed project rules (`tools/dev/check-rules.py`): TextTouch on the teacher app's text fields, schema 8 and sync format 2 until their release, a warning when `src/core` changed without a test |

Two more CI jobs: **Project rules** (the same check in seconds) and **Sanitizers (Linux)**
(the data tests again with AddressSanitizer and UBSan). The student app has its own
tests and workflow (`docs/student-app.md`).

Run them locally with `QT_QPA_PLATFORM=offscreen ctest --test-dir build`. In a fresh
Linux environment with Qt 6.4 packages, `tools/dev/check-all.sh` runs the rules, the build
and the tests without the UI in one go (`tools/dev/README.md`); full UI runs need Qt 6.8,
because Qt 6.4's software renderer crashes in some of them. On Linux with a running
PulseAudio/PipeWire server, `ui_test_phone`/`ui_test_wide` start Qupil through
`tools/dev/with-test-audio-sink.sh`, so the metronome/UI-test audio stays off the physical
speakers. Without a running audio server (CI), Qupil runs directly.

On Linux, the metronome/UI tests can play on a private null sink instead of the real speakers:

```bash
tools/dev/with-test-audio-sink.sh   env QT_QPA_PLATFORM=offscreen ./qupil --ui-test <folder> --lang de \
      --ui-test-size 390x844 --data-dir <folder>/data --ui-test-phase only:metronome
```

It uses PulseAudio/PipeWire (`pactl`): while the wrapped command runs, the temporary sink is
the server default; existing streams are moved back to their previous sinks immediately,
and the normal default is restored and the temporary sink removed afterwards. New streams
started during the test also go to the null sink. Without a null sink it refuses to start,
so a test cannot unexpectedly play on the physical output.

## The UI test (`--ui-test`)

`qupil --ui-test <folder> [--ui-test-size 390x844] [--data-dir <folder>]` goes through
the important flows the way a person would: it finds buttons, tabs and fields by the
names Qupil gives them for screen readers, taps them, types, and checks the screen and
the data (`src/app/UiTest.cpp`). "Today" is a Tuesday at 14:20, so a lesson is running.
The run ends with an unsaved note; `--ui-test-phase restart` on the same `--data-dir`
checks that the note editor comes back with it.

The folder gets `results.md` / `results.json`, a screenshot at the end of every case
(`case-*.png`) and, for a failed case, `fail-<case>.png` with `fail-<case>.txt` – the
list of everything that was on the screen (role, position, name).

**New feature → new case.** Add a case to `UiTest::addCases()` for every new flow. Not
needed: extra cases only to check single controls (every case makes each run longer);
tap the icon itself in the existing case instead of the name beside it:

```cpp
Case &c = add(u"piece-new"_s, u"add a piece for a student"_s);
c.steps << tab(u"Schüler"_s) << tap(u"^Lena Muster$"_s) << tap(u"^Werk$"_s)
        << tap(u"edit:^Titel$"_s) << type(u"Menuett"_s)
        << tap(u"^Speichern$"_s) << gone(u"edit:^Titel$"_s)
        << check(u"saved"_s, [this] { return …; });
```

- Patterns are regular expressions on the accessible name; `edit:`, `button:`,
  `combobox:`, `menuitem:` … limit the role, `tab:` means the navigation.
- Give new controls an `Accessible.name` (screen readers need it as well).
- Cases must not depend on the window size: `backIfThere()` taps a back button only
  where the layout has one; elements scrolled out of sight are scrolled to.
- A case that changes data the later cases rely on puts it back (see `lesson-new`,
  `loan-return`).
- A popup that should close after a choice: `tapUntilGone(pattern)` taps until the
  entry is gone (iOS: the first tap may only close the keyboard).
- A toast is found by its text (its `Accessible.name`), its undo button by
  "Rückgängig".

## Text by finger

The `text-*` cases drive real touch events (`fingerTaps`, `fingerLong`, `fingerDrag`) and
timestamped mouse clicks (`mouseClicks`) against the rules in `docs/text-touch.md`; the
platform runs also touch the note editor from outside (`select-scenarios.sh`).

## On-screen keyboard

Neither the iOS simulator nor the Android emulator of the test runs shows an on-screen
keyboard (on iOS also not with `ConnectHardwareKeyboard` off per device and the Simulator
app open, which hung the iPad run). `keyboard-smooth` (the editor makes room with the
keyboard, frame by frame, and iOS's view stays in place) then notes "not measured" instead
of passing quietly; what depends on the keyboard is checked on a device.

## Readable text

Every screenshot a case takes (`snap`) and the screen at the end of every case are
checked for text that cannot be read: for each visible text the test finds what is
painted behind its middle (a control's background, a card, the window) and computes
the contrast ratio (WCAG). Below 2:1 the case fails with "text not readable: …" and
names the text and both colours. It found an entry in the lists of choices
(ChoiceField) that turned white on an almost white row under the finger.

So a new screen, list, menu or popup gets a case that opens it, puts the highlight
on an entry where it has one (a key press), and takes a `snap` - before it is
committed.

## Platform runs (every evening on main when something changed, and by hand; results on a branch)

| Workflow | Where | Branch |
|---|---|---|
| UI test (desktop) – `ui-test.yml` | Linux (X11), Windows, macOS with a real window; optional screenshot tour | `ui-test-desktop` |
| iOS test – `ios-test.yml` | iPhone and iPad simulator: the UI test inside the app, then with idb from outside: background, ended, started again (draft), dark mode | `ios-test` |
| Android test – `android-test.yml` | Android 13 emulator (ATD image): start with sample data, background, process ended, draft, dark mode, landscape, the UI test | `android-test` |

The TestFlight collect run at 22:05 German time starts them on main
(`.github/scripts/testflight-collect.py`, `start_tests()`), each only when something it
tests changed since the commit of its last run – no run without a change. GitHub's own
schedules started them hours late or not at all, so they have none. The desktop run then
has the input `nightly` (screenshot tour on Linux). The desktop run compares every screenshot with the run before
(`visual-diff.sh`): screens that changed are listed in `visual-diff.md` with a
"before | after | difference" picture.

Each branch holds only the latest run (screenshots, screen dumps, a summary). Start with
`gh workflow run <workflow> -R doitux/qupil2 --ref main`, read with
`git fetch origin <branch>` and the branch's `summary.md` (desktop: `README.md`).

### Details of the platform runs

**Android emulator**
- A test build (`-DQUPIL_ANDROID_TEST_ARGS=ON`) is the only one that takes start
  arguments from the intent (`--es applicationArguments '…'`); normal builds ignore them,
  so other apps cannot start Qupil that way. `--load-demo` loads the sample data.
- Graphics: the ATD image `aosp_atd` API 33 draws cleanly. With google_apis API 34,
  `swiftshader_indirect` painted stripes and `swangle_indirect` hung before the first
  frame (Qt's shader disk cache reads compiled programs back over the GL pipe to the
  host). The test build switches the cache off (`QT_DISABLE_SHADER_DISK_CACHE`,
  `QSG_RHI_DISABLE_DISK_CACHE`); software rendering is unstable with Qt on Android. A
  start without a first frame after 25 s is recorded with memory and stacks and ended.
  Error dialogs are off (`hide_error_dialogs`); after installing, the run waits 40 s.
- Qt reports its controls to Android (uiautomator dump, `android-ui.py` finds them by
  name), but not the text in fields. Typing waits for the on-screen keyboard and checks
  the field. `--ui-test-phase only:a,b,c` runs a part.
- "Don't keep activities" cannot be switched on in the emulator; "Android ends Qupil"
  covers it, because Qt ends the whole process when the window closes.
- The note draft is kept with `App.keepDraft` (QSettings + sync) at once: Qt's `Settings`
  writes only after 500 ms, and Android may end Qupil in the background before.
- Never call `QAccessible::setActive(true)`: on Android the start hangs.
- The `aosp_atd` image has no on-screen keyboard; a test that needs one uses
  `target: default`.

**iOS simulator**
- Qt's iOS libraries hold the simulator only as x86_64: built with `ARCHS=x86_64`, it
  runs under Rosetta and starts slowly.
- Arguments through `xcrun simctl launch … de.qupil.app --ui-test …`; results in the app
  container (`simctl get_app_container … data`).
- idb: `idb ui describe-all`, `idb ui tap`, `idb ui text`; evaluated by
  `.github/scripts/ios-ui.py`. idb cannot double tap and does not see Safari's page or
  its alerts; those are found in screenshots. A check that cannot look must fail.
- All tests share the simulator's clipboard: a tap on the build badge copies
  "Qupil 2.0.0 (…)", which can show up when another test pastes.
- Only one iOS run at a time: a new run cancels the running one. Without a free Mac,
  GitHub cancels a run after about 20 minutes of waiting; that is no failed test.

## Fixes

A fix goes to a branch `fix/<topic>` first, with a UI test case that shows the problem.
Pushes to `fix/**` run the Desktop and Mobile CI (unit tests, UI test on three systems,
Android build); the platform runs are started on the branch with
`gh workflow run <workflow> --ref fix/<topic>`. Only when everything is green does the
fix go to main (nightly builds and TestFlight are made from main only). A bigger new
feature goes the same way on `feature/<topic>`, with its UI test cases. After a push to
main, `cleanup-branches.yml` deletes every `fix/…` and `feature/…` branch that is
completely in main.
