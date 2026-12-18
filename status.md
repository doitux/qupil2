# TestFlight-Sammellauf 2026-12-17 22:05

**Build 65 hochgeladen**

- Build 65 (Commit 0e4ae7b): success, Upload: success, Testtext: success
- https://github.com/doitux/qupil2/actions/runs/50191909808
- Seit Build 64 (Commit c7950d4)

Commits:
- cc946cc Add persistent practice tasks in test mode
- 2b71645 Order practice tasks by priority and mute test audio
- 79b7e08 Use drag handles for task priority and silence local UI tests
- 486b239 Put fold before edit and widen task touch targets
- 9b34e2a Keep task icon glyphs at their former size
- 97018eb Keep the fold chevron at the small glyph size
- 3205b56 Tighten task action row and align it with the drag handle
- 92b0364 Move task actions to the card edge and use round highlights
- 9ada1ce Make action highlights fill their targets and compact point rows
- 7cddbe6 Finish test-mode lessons and document their history
- 87b0bbb Phase 2 start: prototype on top of phase 1
- 2c827bc docs: draft of the schema-9 task model for phase 2
- fb751ac docs: change of lesson time decided (variant A)
- 7592fc4 test: phase-2 acceptance tests for the schema-9 task model (red)
- c65196d Phase 2: the schema-9 task model (Practice), the 16 acceptance cases green
- 1037583 test: a correction does not publish a later state change (red)
- dfce356 Phase 2: a correction keeps the state as given; no deleted card handed out
- 2296e17 test: conflicting closings wait for the teacher's choice (red)
- 23842b1 Phase 2: conflicts in the closing chain and the teacher's choice
- 6a8e9f9 test: archive fields versioned; a v8 database with any v9 field is rejected (red)
- fac4048 Phase 2: archive fields as normal versioned fields; any v9 column checked
- 73c11cd test: the feasibility test's A cases on the real schema 9
- bc902c1 Add teacher-order test and Phase 2 review report
- 3ae5a9b Test: rounds of a version not chosen never count as the active round (red)
- 2323221 Derive the active round from the chain; docs, report, roadmap status
- 542c2df Report: fill in commit ids
- e21e4c7 CI: show the output of every failed unit test, not a fixed list
- 5522b41 Test: closings within one millisecond keep the chain order (red)
- dc746e0 Order closings by the chain, not by the clock
- 53cc21e Report: fill in commit ids
- ab31475 Test: a closing cannot be changed, deleted, recreated or overwritten remotely (red)
- dbc6687 Lock closings in the store; test: deletion only with the student, one way (red)
- dcfc13b Store::retire: delete a never-changed record only with its student, one way
- 9338ab7 Test: feedback from two devices is one answer per round; answers only for the task's round and student (red)
- a64ada4 Feedback as answers that never change, with the same id on every device
- cbb8cb6 Test: equal closings stay one after the next step; broken chains show the last clear state (red)
- a367316 One chain analysis: equal ends settled by the next step; circles are a conflict (C1)
- dc68751 Test: correction only adds what was really given (A1), finishing undo before it was shown (B1), occupied cards are joined (red)
- e34979a Correction adds only what was really given; finishing undo; occupied cards are joined
- e2c78e8 Test: exact checks for new v9 tables, test-mode folder only, no deleted card written, tasks only for students of the card, no empty round (red)
- fc39570 Exact checks for new v9 tables, test-mode folder only, and smaller core checks
- 5f56a34 Docs: data model after review round 1, decisions A1/B1/C1 and joining, report §10
- 3863c1a Docs: decision E1 confirmed (variant A)
- 874cbbf Test: fix-round findings (red)
- 8570559 Fix-round findings: feedback ids with content, real rounds only, joining keeps a running round, nothing uncertain counts in a circle, link-proof test-mode guard
- 4b8281f Test: finishing locks during an open conflict; a linked test-mode folder named like its target is refused (red)
- 87ecf89 Finishing locks while a conflict is open; a linked test-mode folder is refused
- 4414acc Report §12: mini round, and the phone-size crash traced to Qt 6.4's Shape renderer
- f7e44b8 Test: choosing the finished version finishes the task; hard links and linked companion files are refused (red)
- cdf7fee Choosing a version finishes what it shows finished; test-mode guard refuses hard links and linked companion files
- 114db56 Tests: guard the POSIX include with _WIN32 (Q_OS_WIN is not defined yet there)
- 20b47ad Test: a choice settles the states it decides; the checked test-mode path is the opened path (red)
- 13cde48 A choice settles the task states it decides; the test-mode guard opens exactly the path it checked
- 22863d7 Report and roadmap: checkpoint 1 passed (last round without blockers)
- 0e4ae7b Merge pull request #28: Phase 2 final task model and core logic (test mode only)

Für iOS relevante Dateien:
- CMakeLists.txt
- i18n/qupil_de.ts
- i18n/qupil_en.ts
- i18n/qupil_es.ts
- i18n/qupil_fr.ts
- qml/Main.qml
- qml/Nav.qml
- qml/components/IconButton.qml
- qml/components/PracticeHistoryCard.qml
- qml/components/PracticeTasksCard.qml
- qml/idea/IdeaTask.qml
- qml/idea/IdeaTaskEdit.qml
- qml/idea/IdeaTaskSheet.qml
- qml/pages/AboutPage.qml
- qml/pages/StudentDetail.qml
- qml/pages/StudentsPage.qml
- src/app/AppController.cpp
- src/app/AppController.h
- src/app/DataService.cpp
- src/app/DataService.h
- src/app/DataServicePractice.cpp
- src/app/Practice.cpp
- src/app/Practice.h
- src/app/UiTest.cpp
- src/core/Database.cpp
- src/core/Database.h
- src/core/Inventory.cpp
- src/core/Schema.cpp
- src/core/Schema.h
- src/core/Store.cpp
- src/core/Store.h
- tests/tst_core.cpp
- tests/tst_practice.cpp
- tests/tst_tasks.cpp
- tests/tst_testmode.cpp
- tests/ui-test.cmake
- tools/dev/with-test-audio-sink.sh
- tools/i18n/catalog.py

Schüler-App (Qupil Üben): **Kein Build nötig**
- Seit Build 61 (Commit c7950d4)

Nächtliche Tests:
- Android: gestartet (seit c7950d4, letzter Lauf: success)
- Desktop: gestartet (seit c7950d4, letzter Lauf: success)
- iOS: gestartet (seit c7950d4, letzter Lauf: success)
