# Testing Qupil

Everything runs with invented sample data (the demo generator), never with real data.

## On every push (CI "Desktop", ctest)

| Test | What it checks |
|---|---|
| `core`, `notes`, `languagemanager` | unit tests of the data layer |
| `cutover` | cutover manifest validation, policy and state transitions |
| `qml_smoke` | the whole QML UI loads without a single QML warning |
| `ui_test_phone`, `ui_test_wide` | the UI test below in a phone and a wide window, without a screen |

Run them locally with `QT_QPA_PLATFORM=offscreen ctest --test-dir build`.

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

**New feature → new case.** Add a case to `UiTest::addCases()` for every new flow:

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

## Planned: `Aufgaben verwenden` per teaching card (D-36)

Not implemented yet. These acceptance and regression cases belong to the V10/V11 work.
Add them to the existing core and UI test cases where possible instead of creating a
parallel suite, and use invented data only. The rule under test is
`tasksAvailable(studentId, cardId) = card.tasksEnabled || isCoupled(studentId)`.
Coupling is a derived override: it never overwrites the stored card value, and it never
creates, publishes, activates or changes a task, phase or feedback round.

| # | Case | Expected behaviour | Decisions / open points |
|---|---|---|---|
| 1 | Paul uses Qupil only for free notes | No task controls on his card; prepare, save, later open `+ Stunde`, edit and save still produce the dated note history. | D-01, D-28, D-36 |
| 2 | Jonas uses the full task module | His card is `Ein`; tasks, points, phases, feedback and history remain reachable without detours. | D-02, D-11, D-36 |
| 3 | A mixed teacher uses both working styles in parallel | Cards A/C stay note-only, B uses tasks, D is one connected card with a shared task history; neither style complicates the other. | D-01, D-30, D-36; `O-14` for D if source settings differ |
| 4 | Two students have cards with different settings | Each card keeps its own value; changing one does not change the other. | D-30, D-36 |
| 5 | The same student has two independent cards with different settings | One card can be note-only while the other uses tasks; navigation, preparation, closure, history, archive and PDF stay separated per card. | D-07, D-30, D-36 |
| 6 | Two dates are connected | They become one card with exactly one stored setting and one task history; connecting creates no task copies and loses no history. If the source settings differ, an explicit safe choice is required. | D-30, D-36; `O-14` |
| 7 | A connected card is split later | Tasks, points, notes, works and historical assignments survive; the setting continues on both resulting cards according to the agreed rule. | D-30, D-36; `O-14` |
| 8 | Existing tasks are hidden and shown again | Card `Aus` hides every task entry, list, counter, action, feedback and task-related history row for a non-coupled student, including running, paused and finished tasks. No data changes; switching back shows the same IDs, texts, states, ticks, order and feedback. | D-13, D-36, I-28, I-29 |
| 9 | A coupled student has a card stored as `Aus` | Tasks remain available on all his cards; the effective UI shows `Ein`, locked, with an explanation; the stored value stays `Aus`. | D-33, D-36, I-28 |
| 10 | A coupled student still uses only free notes | The simple note flow works without a task, closure or extra confirmation; coupling is availability, not an obligation. | D-01, D-28, D-36 |
| 11 | A new coupling is created | Nothing is published: no task is created or activated, no phase or feedback round starts, historical tasks do not change. | D-10, D-25, D-33, D-36 |
| 12 | Decoupling is still pending | The student still counts as coupled and keeps the mandatory task availability; no new booklet is written; after safe completion the stored card value applies again. | D-33, D-36 |
| 13 | A group card mixes coupled and non-coupled students | Availability is derived per member; the coupled member must be able to reach the tasks, the non-coupled member must not get a false availability indicator; stored card value stays shared. | D-12, D-26, D-36; `O-16` |
| 14 | A normal note is saved | The usual dated note history appears immediately; no lesson closure, task or coupling is required. | D-28, D-36 |
| 15 | A hidden task surface meets `Stunde abschließen` with active tasks | Toggling itself publishes nothing and changes no task. Whether the closure creates a new phase on card `Aus` is still open; the test must not silently assume either answer. | D-10, D-11, D-25, D-31, D-36; `O-15` |
| 16 | History, feedback, archive and private content after toggling/coupling | No task, point, state, tick, order, publication, phase, feedback, note, preparation, history, archive or PDF content is lost or changed; the internal archive stays complete and private content does not become visible. | D-13, D-24, D-29, D-34, D-36 |
| 17 | The card setting is synced between teacher devices | The field syncs with the card; simultaneous changes resolve as a normal field conflict, not as a publication or feedback conflict; no task state changes. | D-30, D-36; V10 plan |
| 18 | Existing cards are migrated for the first time | Every card gets a safe initial value; the general default (fallback `Ein`) may seed new cards, but no existing individual card value is overwritten. | D-30, D-36; `O-17` |

Cases 6, 7, 13, 15 and 18 include genuinely open subject-matter details. They stay
planned until those decisions are made; a green implementation test must not turn an
assumption into a requirement.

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

## Security and migration changes

Schema, migration, sync-format, cutover, encryption and other data-loss-prone changes
are security changes even when the diff is small. The reusable-cutover principle below
was confirmed on 2026-12-08.

- Reuse an existing, carefully developed and independently reviewed mechanism when it
  fits technically. Reuse is allowed, not mandatory; not every compatible change needs
  a cutover.
- Add or extend regression tests for old-client isolation, version and format
  rejection, idempotence, retry after interruption, rollback, preservation of local
  unsynced changes, schema origin, field clocks and version vectors. Use invented data
  only.
- Run the affected core, notes and tasks tests plus dependent UI/platform tests. State
  clearly which platforms and device tests were not run.
- An independent security review is required before a change goes to `main`. It covers
  the threat model, old clients, sync-area separation, permissions, protocol
  compatibility, rollback and data loss. A review of one cutover (for example V9) does
  not approve a later cutover (V10, V11, V12).
- Document and test the rollback: backup, abort before commit, restore, and unchanged
  local/remote state after a failed or interrupted cutover. Never use production data.
- Every cutover version needs its own explicit re-approval before `main`; reusing the
  mechanism does not reuse the approval.

## Development and fixes

Normal development happens on the permanent `feature/entwicklung` branch. Local
commits and pushes there are allowed after the required tests. No separate feature
branch or pull request is needed for every small step. `fix/<topic>` and
`feature/<topic>` may still be used for isolated experiments and follow the same
tests. Security and migration changes require the independent review above and an
explicit approval before `main`; nightly builds and TestFlight are made from `main`
only. After a push to `main`, `cleanup-branches.yml` deletes merged `fix/…` and
`feature/…` branches, but keeps `feature/entwicklung` and
`feature/archive-v9-tests`.
