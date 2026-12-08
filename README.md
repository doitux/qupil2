# Desktop UI test run 70 (739550a)

## linux

### phone (390x844), first
- platform: Ubuntu 24.04.5 LTS (xcb), Qt 6.8.3
- window: 390 × 844

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.4 s |  |
| ✅ | pages – every page opens | 6.8 s |  |
| ✅ | today – today with the running lesson, switching days | 2.3 s |  |
| ✅ | note-save – write and save a note for the running lesson | 3.2 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 2.9 s |  |
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 7.0 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 11.0 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 5.7 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 5.2 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 12.6 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 6.6 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 12.2 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 10.2 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 7.0 s |  |
| ✅ | text-menu-narrow – finger: the menu fits the window, wiping the bar shows the rest | 6.7 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 5.3 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 8.2 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 18.0 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 6.1 s |  |
| ✅ | dialogs-all – every editor sheet is in the keyboard test | 0.8 s |  |
| ✅ | dialogs-prepare – sample data for the editors | 1.1 s |  |
| ✅ | dialogs-note – NoteEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 20.5 s |  |
| ✅ | dialogs-plan – NoteEditor (editPlan) with the keyboard: Save and the cursor stay in view, no jumping | 20.5 s |  |
| ✅ | dialogs-tasks – TaskEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 23.2 s |  |
| ✅ | dialogs-plan-finish – PlanFinish (start) with the keyboard: Save and the cursor stay in view, no jumping | 17.8 s |  |
| ✅ | dialogs-plan-from-note – PlanFinish (startFromNote) with the keyboard: Save and the cursor stay in view, no jumping | 17.8 s |  |
| ✅ | dialogs-booklet – BookletSheet (show) with the keyboard: Save and the cursor stay in view, no jumping | 20.5 s |  |
| ✅ | dialogs-piece – PieceEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 23.2 s |  |
| ✅ | dialogs-student – NewStudent (start) with the keyboard: Save and the cursor stay in view, no jumping | 23.2 s |  |
| ✅ | dialogs-lesson – LessonEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 23.2 s |  |
| ✅ | dialogs-activity – ActivityEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 20.5 s |  |
| ✅ | dialogs-reminder – ReminderEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 20.5 s |  |
| ✅ | dialogs-event – EventEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 23.2 s |  |
| ✅ | dialogs-external – ExternalEditor (start) with the keyboard: Save and the cursor stay in view, no jumping | 23.2 s |  |
| ✅ | dialogs-ready-pieces – ReadyPiecesPicker (start) with the keyboard: Save and the cursor stay in view, no jumping | 17.8 s |  |
| ✅ | dialogs-library – LibraryItemEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 23.2 s |  |
| ✅ | dialogs-pairing – PairingSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 17.9 s |  |
| ✅ | dialogs-day-overview – DayOverviewSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 17.8 s |  |
| ✅ | dialogs-csv-import – CsvImportSheet (picked) with the keyboard: Save and the cursor stay in view, no jumping | 17.8 s |  |
| ✅ | dialogs-cleanup – the editors' sample data goes again | 1.1 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 14.0 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 10.4 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 33.6 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 6.9 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 4.8 s |  |
| ✅ | student-search – search a student, open and close the student page | 3.6 s |  |
| ✅ | student-new – add a student | 3.6 s |  |
| ✅ | event-open – open an event and go back | 2.1 s |  |
| ✅ | metronome – start and stop the metronome | 2.6 s | no sound: Konnte die Soundkarte nicht initialisieren. |
| ✅ | appearance – switch to dark and back to light | 3.0 s |  |
| ✅ | language – switch the language to English and back | 4.2 s |  |
| ✅ | reminders – open the reminders | 2.3 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 5.1 s |  |
| ✅ | plan-save – plan the next lesson of a student | 4.2 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 7.5 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 5.2 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 4.6 s |  |
| ✅ | tasks-enter – tasks of a coupled student with the keyboard: title, hints, next task | 8.1 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 22.7 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 21.3 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 4.3 s |  |
| ✅ | booklet-sheet – practice book sheet: QR code of a coupled student, ending asks first | 6.2 s |  |
| ✅ | booklet-questions – practice book: the student's questions on the lesson's card, "Gelesen" takes them away; link copied is said | 11.2 s |  |
| ✅ | booklet-devices – practice book sheet: how many devices have the booklet, where it was removed, the last feedback | 5.6 s |  |
| ✅ | plan-tasks – coupled: plan as tasks, then tasks from it with one block kept private | 5.4 s |  |
| ✅ | plan-tasks-edit – coupled: covered blocks into the tasks editor before saving | 2.7 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 3.2 s |  |
| ✅ | piece-new – add a piece for a student | 5.1 s |  |
| ✅ | date-calendar – the calendar of a date field is on the screen as a whole | 4.4 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 3.2 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 6.0 s |  |
| ✅ | together – two individual lessons of a student kept together | 7.7 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 5.8 s |  |
| ✅ | reminder-new – add a reminder | 3.5 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 6.4 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 12.8 s |  |
| ✅ | loan-return – return sheet music from the student's page | 5.3 s |  |
| ✅ | more-pages – birthdays and data pages open | 2.4 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 2.3 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 2.0 s |  |

80 of 80 cases passed.

### phone (390x844), restart
- platform: Ubuntu 24.04.5 LTS (xcb), Qt 6.8.3
- window: 390 × 844

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 3.5 s |  |

1 of 1 cases passed.

### wide (1000x660), first
- platform: Ubuntu 24.04.5 LTS (xcb), Qt 6.8.3
- window: 1000 × 660

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.4 s |  |
| ✅ | pages – every page opens | 6.9 s |  |
| ✅ | today – today with the running lesson, switching days | 2.4 s |  |
| ✅ | note-save – write and save a note for the running lesson | 3.2 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 2.9 s |  |
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 7.0 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 11.0 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 5.7 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 5.2 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 12.6 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 6.6 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 12.2 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 10.2 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 7.0 s |  |
| ✅ | text-menu-narrow – finger: the menu fits the window, wiping the bar shows the rest | 6.8 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 5.3 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 8.2 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 18.0 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 6.1 s |  |
| ✅ | dialogs-all – every editor sheet is in the keyboard test | 0.8 s |  |
| ✅ | dialogs-prepare – sample data for the editors | 1.1 s |  |
| ✅ | dialogs-note – NoteEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 7.2 s |  |
| ✅ | dialogs-plan – NoteEditor (editPlan) with the keyboard: Save and the cursor stay in view, no jumping | 7.2 s |  |
| ✅ | dialogs-tasks – TaskEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 8.1 s |  |
| ✅ | dialogs-plan-finish – PlanFinish (start) with the keyboard: Save and the cursor stay in view, no jumping | 6.3 s |  |
| ✅ | dialogs-plan-from-note – PlanFinish (startFromNote) with the keyboard: Save and the cursor stay in view, no jumping | 6.3 s |  |
| ✅ | dialogs-booklet – BookletSheet (show) with the keyboard: Save and the cursor stay in view, no jumping | 7.2 s |  |
| ✅ | dialogs-piece – PieceEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 8.1 s |  |
| ✅ | dialogs-student – NewStudent (start) with the keyboard: Save and the cursor stay in view, no jumping | 8.1 s |  |
| ✅ | dialogs-lesson – LessonEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 8.1 s |  |
| ✅ | dialogs-activity – ActivityEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 7.2 s |  |
| ✅ | dialogs-reminder – ReminderEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 7.2 s |  |
| ✅ | dialogs-event – EventEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 8.1 s |  |
| ✅ | dialogs-external – ExternalEditor (start) with the keyboard: Save and the cursor stay in view, no jumping | 8.1 s |  |
| ✅ | dialogs-ready-pieces – ReadyPiecesPicker (start) with the keyboard: Save and the cursor stay in view, no jumping | 6.3 s |  |
| ✅ | dialogs-library – LibraryItemEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 8.1 s |  |
| ✅ | dialogs-pairing – PairingSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 6.3 s |  |
| ✅ | dialogs-day-overview – DayOverviewSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 6.3 s |  |
| ✅ | dialogs-csv-import – CsvImportSheet (picked) with the keyboard: Save and the cursor stay in view, no jumping | 6.3 s |  |
| ✅ | dialogs-cleanup – the editors' sample data goes again | 1.1 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 14.0 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 10.5 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 34.2 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 6.9 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 4.8 s |  |
| ✅ | student-search – search a student, open and close the student page | 3.6 s |  |
| ✅ | student-new – add a student | 3.6 s |  |
| ✅ | event-open – open an event and go back | 2.1 s |  |
| ✅ | metronome – start and stop the metronome | 2.6 s | no sound: Konnte die Soundkarte nicht initialisieren. |
| ✅ | appearance – switch to dark and back to light | 3.0 s |  |
| ✅ | language – switch the language to English and back | 4.1 s |  |
| ✅ | reminders – open the reminders | 2.3 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 5.1 s |  |
| ✅ | plan-save – plan the next lesson of a student | 4.2 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 7.6 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 5.2 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 4.7 s |  |
| ✅ | tasks-enter – tasks of a coupled student with the keyboard: title, hints, next task | 8.2 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 22.7 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 21.4 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 4.4 s |  |
| ✅ | booklet-sheet – practice book sheet: QR code of a coupled student, ending asks first | 6.2 s |  |
| ✅ | booklet-questions – practice book: the student's questions on the lesson's card, "Gelesen" takes them away; link copied is said | 11.3 s |  |
| ✅ | booklet-devices – practice book sheet: how many devices have the booklet, where it was removed, the last feedback | 5.7 s |  |
| ✅ | plan-tasks – coupled: plan as tasks, then tasks from it with one block kept private | 5.5 s |  |
| ✅ | plan-tasks-edit – coupled: covered blocks into the tasks editor before saving | 2.7 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 3.2 s |  |
| ✅ | piece-new – add a piece for a student | 5.1 s |  |
| ✅ | date-calendar – the calendar of a date field is on the screen as a whole | 4.4 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 3.3 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 6.1 s |  |
| ✅ | together – two individual lessons of a student kept together | 7.8 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 5.8 s |  |
| ✅ | reminder-new – add a reminder | 3.5 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 6.4 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 12.8 s |  |
| ✅ | loan-return – return sheet music from the student's page | 5.2 s |  |
| ✅ | more-pages – birthdays and data pages open | 2.5 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 2.4 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 2.0 s |  |

80 of 80 cases passed.

### wide (1000x660), restart
- platform: Ubuntu 24.04.5 LTS (xcb), Qt 6.8.3
- window: 1000 × 660

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 3.5 s |  |

1 of 1 cases passed.

- screenshot tour: 172 pictures

## macos

### phone (390x844), first
- platform: macOS Sequoia (15.8) (cocoa), Qt 6.8.3
- window: 390 × 653

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.6 s |  |
| ✅ | pages – every page opens | 7.7 s |  |
| ✅ | today – today with the running lesson, switching days | 2.7 s |  |
| ✅ | note-save – write and save a note for the running lesson | 3.8 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 3.3 s |  |
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 7.8 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 11.9 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 6.5 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 6.2 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 14.6 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 8.1 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 14.1 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 12.1 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 8.3 s |  |
| ✅ | text-menu-narrow – finger: the menu fits the window, wiping the bar shows the rest | 8.3 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 6.4 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 10.4 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 22.3 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 7.0 s |  |
| ✅ | dialogs-all – every editor sheet is in the keyboard test | 0.9 s |  |
| ✅ | dialogs-prepare – sample data for the editors | 1.1 s |  |
| ✅ | dialogs-note – NoteEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 25.4 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-plan – NoteEditor (editPlan) with the keyboard: Save and the cursor stay in view, no jumping | 26.3 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-tasks – TaskEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 27.2 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-plan-finish – PlanFinish (start) with the keyboard: Save and the cursor stay in view, no jumping | 24.4 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-plan-from-note – PlanFinish (startFromNote) with the keyboard: Save and the cursor stay in view, no jumping | 24.6 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-booklet – BookletSheet (show) with the keyboard: Save and the cursor stay in view, no jumping | 26.2 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-piece – PieceEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 29.1 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-student – NewStudent (start) with the keyboard: Save and the cursor stay in view, no jumping | 27.7 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-lesson – LessonEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 29.3 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-activity – ActivityEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 26.7 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-reminder – ReminderEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 27.4 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-event – EventEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 29.3 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-external – ExternalEditor (start) with the keyboard: Save and the cursor stay in view, no jumping | 28.0 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-ready-pieces – ReadyPiecesPicker (start) with the keyboard: Save and the cursor stay in view, no jumping | 25.4 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-library – LibraryItemEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 29.2 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-pairing – PairingSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 26.5 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-day-overview – DayOverviewSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 25.1 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-csv-import – CsvImportSheet (picked) with the keyboard: Save and the cursor stay in view, no jumping | 25.2 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-cleanup – the editors' sample data goes again | 1.3 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 17.9 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 13.4 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 48.8 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 10.3 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 7.6 s |  |
| ✅ | student-search – search a student, open and close the student page | 5.3 s |  |
| ✅ | student-new – add a student | 4.9 s |  |
| ✅ | event-open – open an event and go back | 2.7 s |  |
| ✅ | metronome – start and stop the metronome | 4.8 s |  |
| ✅ | appearance – switch to dark and back to light | 4.1 s |  |
| ✅ | language – switch the language to English and back | 5.6 s |  |
| ✅ | reminders – open the reminders | 3.3 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 7.0 s |  |
| ✅ | plan-save – plan the next lesson of a student | 6.0 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 9.9 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 7.0 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 6.1 s |  |
| ✅ | tasks-enter – tasks of a coupled student with the keyboard: title, hints, next task | 11.2 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 28.6 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 28.0 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 5.7 s |  |
| ✅ | booklet-sheet – practice book sheet: QR code of a coupled student, ending asks first | 8.1 s |  |
| ✅ | booklet-questions – practice book: the student's questions on the lesson's card, "Gelesen" takes them away; link copied is said | 15.0 s |  |
| ✅ | booklet-devices – practice book sheet: how many devices have the booklet, where it was removed, the last feedback | 7.1 s |  |
| ✅ | plan-tasks – coupled: plan as tasks, then tasks from it with one block kept private | 7.0 s |  |
| ✅ | plan-tasks-edit – coupled: covered blocks into the tasks editor before saving | 3.6 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 4.2 s |  |
| ✅ | piece-new – add a piece for a student | 7.2 s |  |
| ✅ | date-calendar – the calendar of a date field is on the screen as a whole | 6.3 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 4.3 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 7.7 s |  |
| ✅ | together – two individual lessons of a student kept together | 10.7 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 7.8 s |  |
| ✅ | reminder-new – add a reminder | 4.8 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 8.4 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 17.3 s |  |
| ✅ | loan-return – return sheet music from the student's page | 7.1 s |  |
| ✅ | more-pages – birthdays and data pages open | 4.0 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 3.4 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 2.8 s |  |

80 of 80 cases passed.

### phone (390x844), restart
- platform: macOS Sequoia (15.8) (cocoa), Qt 6.8.3
- window: 390 × 656

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 3.9 s |  |

1 of 1 cases passed.

### wide (1000x660), first
- platform: macOS Sequoia (15.8) (cocoa), Qt 6.8.3
- window: 1000 × 656

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.5 s |  |
| ✅ | pages – every page opens | 8.4 s |  |
| ✅ | today – today with the running lesson, switching days | 3.1 s |  |
| ✅ | note-save – write and save a note for the running lesson | 4.0 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 3.6 s |  |
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 9.1 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 13.9 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 7.4 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 7.0 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 15.6 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 8.4 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 15.4 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 13.2 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 8.7 s |  |
| ✅ | text-menu-narrow – finger: the menu fits the window, wiping the bar shows the rest | 8.7 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 6.7 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 10.8 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 24.3 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 7.6 s |  |
| ✅ | dialogs-all – every editor sheet is in the keyboard test | 0.9 s |  |
| ✅ | dialogs-prepare – sample data for the editors | 1.5 s |  |
| ✅ | dialogs-note – NoteEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.2 s |  |
| ✅ | dialogs-plan – NoteEditor (editPlan) with the keyboard: Save and the cursor stay in view, no jumping | 9.0 s |  |
| ✅ | dialogs-tasks – TaskEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 10.0 s |  |
| ✅ | dialogs-plan-finish – PlanFinish (start) with the keyboard: Save and the cursor stay in view, no jumping | 8.2 s |  |
| ✅ | dialogs-plan-from-note – PlanFinish (startFromNote) with the keyboard: Save and the cursor stay in view, no jumping | 8.1 s |  |
| ✅ | dialogs-booklet – BookletSheet (show) with the keyboard: Save and the cursor stay in view, no jumping | 9.0 s |  |
| ✅ | dialogs-piece – PieceEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 10.1 s |  |
| ✅ | dialogs-student – NewStudent (start) with the keyboard: Save and the cursor stay in view, no jumping | 10.0 s |  |
| ✅ | dialogs-lesson – LessonEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 10.2 s |  |
| ✅ | dialogs-activity – ActivityEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.0 s |  |
| ✅ | dialogs-reminder – ReminderEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.3 s |  |
| ✅ | dialogs-event – EventEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 10.2 s |  |
| ✅ | dialogs-external – ExternalEditor (start) with the keyboard: Save and the cursor stay in view, no jumping | 9.6 s |  |
| ✅ | dialogs-ready-pieces – ReadyPiecesPicker (start) with the keyboard: Save and the cursor stay in view, no jumping | 8.5 s |  |
| ✅ | dialogs-library – LibraryItemEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.8 s |  |
| ✅ | dialogs-pairing – PairingSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 8.9 s |  |
| ✅ | dialogs-day-overview – DayOverviewSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 8.3 s |  |
| ✅ | dialogs-csv-import – CsvImportSheet (picked) with the keyboard: Save and the cursor stay in view, no jumping | 8.0 s |  |
| ✅ | dialogs-cleanup – the editors' sample data goes again | 1.4 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 17.9 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 13.7 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 47.3 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 10.2 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 7.5 s |  |
| ✅ | student-search – search a student, open and close the student page | 4.9 s |  |
| ✅ | student-new – add a student | 5.0 s |  |
| ✅ | event-open – open an event and go back | 3.0 s |  |
| ✅ | metronome – start and stop the metronome | 4.2 s |  |
| ✅ | appearance – switch to dark and back to light | 4.0 s |  |
| ✅ | language – switch the language to English and back | 5.7 s |  |
| ✅ | reminders – open the reminders | 3.6 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 7.5 s |  |
| ✅ | plan-save – plan the next lesson of a student | 5.8 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 9.7 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 6.7 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 6.5 s |  |
| ✅ | tasks-enter – tasks of a coupled student with the keyboard: title, hints, next task | 11.3 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 28.9 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 27.7 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 5.6 s |  |
| ✅ | booklet-sheet – practice book sheet: QR code of a coupled student, ending asks first | 8.1 s |  |
| ✅ | booklet-questions – practice book: the student's questions on the lesson's card, "Gelesen" takes them away; link copied is said | 14.4 s |  |
| ✅ | booklet-devices – practice book sheet: how many devices have the booklet, where it was removed, the last feedback | 7.6 s |  |
| ✅ | plan-tasks – coupled: plan as tasks, then tasks from it with one block kept private | 7.1 s |  |
| ✅ | plan-tasks-edit – coupled: covered blocks into the tasks editor before saving | 3.4 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 4.1 s |  |
| ✅ | piece-new – add a piece for a student | 7.1 s |  |
| ✅ | date-calendar – the calendar of a date field is on the screen as a whole | 5.9 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 4.1 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 7.7 s |  |
| ✅ | together – two individual lessons of a student kept together | 10.5 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 8.1 s |  |
| ✅ | reminder-new – add a reminder | 4.6 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 8.1 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 17.8 s |  |
| ✅ | loan-return – return sheet music from the student's page | 7.2 s |  |
| ✅ | more-pages – birthdays and data pages open | 3.6 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 3.1 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 2.6 s |  |

80 of 80 cases passed.

### wide (1000x660), restart
- platform: macOS Sequoia (15.8) (cocoa), Qt 6.8.3
- window: 1000 × 656

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 3.8 s |  |

1 of 1 cases passed.


## windows

### phone (390x844), first
- platform: Windows Server 2022 Version 21H2 (windows), Qt 6.8.3
- window: 390 × 749

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.4 s |  |
| ✅ | pages – every page opens | 10.1 s |  |
| ✅ | today – today with the running lesson, switching days | 2.9 s |  |
| ✅ | note-save – write and save a note for the running lesson | 4.7 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 3.4 s |  |
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 8.4 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 12.1 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 7.0 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 5.7 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 13.2 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 8.1 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 12.9 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 10.8 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 7.6 s |  |
| ✅ | text-menu-narrow – finger: the menu fits the window, wiping the bar shows the rest | 8.9 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 5.9 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 9.0 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 20.2 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 6.6 s |  |
| ✅ | dialogs-all – every editor sheet is in the keyboard test | 1.3 s |  |
| ✅ | dialogs-prepare – sample data for the editors | 1.7 s |  |
| ✅ | dialogs-note – NoteEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 24.3 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-plan – NoteEditor (editPlan) with the keyboard: Save and the cursor stay in view, no jumping | 24.3 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-tasks – TaskEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 26.0 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-plan-finish – PlanFinish (start) with the keyboard: Save and the cursor stay in view, no jumping | 20.8 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-plan-from-note – PlanFinish (startFromNote) with the keyboard: Save and the cursor stay in view, no jumping | 20.8 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-booklet – BookletSheet (show) with the keyboard: Save and the cursor stay in view, no jumping | 24.2 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-piece – PieceEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 26.0 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-student – NewStudent (start) with the keyboard: Save and the cursor stay in view, no jumping | 26.0 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-lesson – LessonEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 26.0 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-activity – ActivityEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 24.3 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-reminder – ReminderEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 24.2 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-event – EventEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 25.5 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-external – ExternalEditor (start) with the keyboard: Save and the cursor stay in view, no jumping | 25.5 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-ready-pieces – ReadyPiecesPicker (start) with the keyboard: Save and the cursor stay in view, no jumping | 20.4 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-library – LibraryItemEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 25.5 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-pairing – PairingSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 20.5 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-day-overview – DayOverviewSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 20.4 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-csv-import – CsvImportSheet (picked) with the keyboard: Save and the cursor stay in view, no jumping | 20.4 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-cleanup – the editors' sample data goes again | 1.7 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 15.6 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 13.0 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 46.9 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 9.7 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 7.0 s |  |
| ✅ | student-search – search a student, open and close the student page | 6.7 s |  |
| ✅ | student-new – add a student | 5.1 s |  |
| ✅ | event-open – open an event and go back | 4.3 s |  |
| ✅ | metronome – start and stop the metronome | 3.3 s | no sound: Konnte die Soundkarte nicht initialisieren. |
| ✅ | appearance – switch to dark and back to light | 4.5 s |  |
| ✅ | language – switch the language to English and back | 6.5 s |  |
| ✅ | reminders – open the reminders | 4.7 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 6.9 s |  |
| ✅ | plan-save – plan the next lesson of a student | 6.2 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 9.2 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 6.9 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 6.1 s |  |
| ✅ | tasks-enter – tasks of a coupled student with the keyboard: title, hints, next task | 10.7 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 24.4 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 23.6 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 6.1 s |  |
| ✅ | booklet-sheet – practice book sheet: QR code of a coupled student, ending asks first | 7.7 s |  |
| ✅ | booklet-questions – practice book: the student's questions on the lesson's card, "Gelesen" takes them away; link copied is said | 13.7 s |  |
| ✅ | booklet-devices – practice book sheet: how many devices have the booklet, where it was removed, the last feedback | 10.4 s |  |
| ✅ | plan-tasks – coupled: plan as tasks, then tasks from it with one block kept private | 8.2 s |  |
| ✅ | plan-tasks-edit – coupled: covered blocks into the tasks editor before saving | 3.5 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 4.7 s |  |
| ✅ | piece-new – add a piece for a student | 5.9 s |  |
| ✅ | date-calendar – the calendar of a date field is on the screen as a whole | 6.3 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 4.9 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 8.2 s |  |
| ✅ | together – two individual lessons of a student kept together | 11.1 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 7.6 s |  |
| ✅ | reminder-new – add a reminder | 4.2 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 10.2 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 19.5 s |  |
| ✅ | loan-return – return sheet music from the student's page | 7.6 s |  |
| ✅ | more-pages – birthdays and data pages open | 3.8 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 4.6 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 2.7 s |  |

80 of 80 cases passed.

### phone (390x844), restart
- platform: Windows Server 2022 Version 21H2 (windows), Qt 6.8.3
- window: 390 × 749

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 3.3 s |  |

1 of 1 cases passed.

### wide (1000x660), first
- platform: Windows Server 2022 Version 21H2 (windows), Qt 6.8.3
- window: 1000 × 660

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.4 s |  |
| ✅ | pages – every page opens | 10.2 s |  |
| ✅ | today – today with the running lesson, switching days | 2.9 s |  |
| ✅ | note-save – write and save a note for the running lesson | 4.7 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 3.4 s |  |
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 8.4 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 12.1 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 7.1 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 5.8 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 13.2 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 8.1 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 12.9 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 10.8 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 7.6 s |  |
| ✅ | text-menu-narrow – finger: the menu fits the window, wiping the bar shows the rest | 8.9 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 5.9 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 9.0 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 20.1 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 6.6 s |  |
| ✅ | dialogs-all – every editor sheet is in the keyboard test | 1.3 s |  |
| ✅ | dialogs-prepare – sample data for the editors | 1.7 s |  |
| ✅ | dialogs-note – NoteEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.1 s |  |
| ✅ | dialogs-plan – NoteEditor (editPlan) with the keyboard: Save and the cursor stay in view, no jumping | 9.0 s |  |
| ✅ | dialogs-tasks – TaskEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-plan-finish – PlanFinish (start) with the keyboard: Save and the cursor stay in view, no jumping | 7.3 s |  |
| ✅ | dialogs-plan-from-note – PlanFinish (startFromNote) with the keyboard: Save and the cursor stay in view, no jumping | 7.3 s |  |
| ✅ | dialogs-booklet – BookletSheet (show) with the keyboard: Save and the cursor stay in view, no jumping | 9.1 s |  |
| ✅ | dialogs-piece – PieceEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-student – NewStudent (start) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-lesson – LessonEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-activity – ActivityEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.0 s |  |
| ✅ | dialogs-reminder – ReminderEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.0 s |  |
| ✅ | dialogs-event – EventEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-external – ExternalEditor (start) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-ready-pieces – ReadyPiecesPicker (start) with the keyboard: Save and the cursor stay in view, no jumping | 7.4 s |  |
| ✅ | dialogs-library – LibraryItemEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-pairing – PairingSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 7.5 s |  |
| ✅ | dialogs-day-overview – DayOverviewSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 7.3 s |  |
| ✅ | dialogs-csv-import – CsvImportSheet (picked) with the keyboard: Save and the cursor stay in view, no jumping | 7.3 s |  |
| ✅ | dialogs-cleanup – the editors' sample data goes again | 2.0 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 15.4 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 13.1 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 47.1 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 9.8 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 7.0 s |  |
| ✅ | student-search – search a student, open and close the student page | 6.8 s |  |
| ✅ | student-new – add a student | 5.1 s |  |
| ✅ | event-open – open an event and go back | 4.4 s |  |
| ✅ | metronome – start and stop the metronome | 3.1 s | no sound: Konnte die Soundkarte nicht initialisieren. |
| ✅ | appearance – switch to dark and back to light | 4.6 s |  |
| ✅ | language – switch the language to English and back | 6.4 s |  |
| ✅ | reminders – open the reminders | 4.8 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 7.0 s |  |
| ✅ | plan-save – plan the next lesson of a student | 6.1 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 9.3 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 7.0 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 6.1 s |  |
| ✅ | tasks-enter – tasks of a coupled student with the keyboard: title, hints, next task | 10.8 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 24.4 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 23.6 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 6.1 s |  |
| ✅ | booklet-sheet – practice book sheet: QR code of a coupled student, ending asks first | 7.7 s |  |
| ✅ | booklet-questions – practice book: the student's questions on the lesson's card, "Gelesen" takes them away; link copied is said | 13.9 s |  |
| ✅ | booklet-devices – practice book sheet: how many devices have the booklet, where it was removed, the last feedback | 10.7 s |  |
| ✅ | plan-tasks – coupled: plan as tasks, then tasks from it with one block kept private | 8.2 s |  |
| ✅ | plan-tasks-edit – coupled: covered blocks into the tasks editor before saving | 3.5 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 4.7 s |  |
| ✅ | piece-new – add a piece for a student | 6.0 s |  |
| ✅ | date-calendar – the calendar of a date field is on the screen as a whole | 6.5 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 4.7 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 8.3 s |  |
| ✅ | together – two individual lessons of a student kept together | 11.1 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 7.6 s |  |
| ✅ | reminder-new – add a reminder | 4.3 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 10.2 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 19.6 s |  |
| ✅ | loan-return – return sheet music from the student's page | 7.6 s |  |
| ✅ | more-pages – birthdays and data pages open | 3.9 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 4.6 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 2.7 s |  |

80 of 80 cases passed.

### wide (1000x660), restart
- platform: Windows Server 2022 Version 21H2 (windows), Qt 6.8.3
- window: 1000 × 660

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 3.4 s |  |

1 of 1 cases passed.


## Screens changed since the run before

- unchanged: 615, changed: 637, new: 0

- `desktop/linux/phone/first/booklet-devices-all-left.png` – 0.5 % (`visual-diff/desktop_linux_phone_first_booklet-devices-all-left.png`)
- `desktop/linux/phone/first/booklet-devices-one-left.png` – 0.8 % (`visual-diff/desktop_linux_phone_first_booklet-devices-one-left.png`)
- `desktop/linux/phone/first/booklet-questions.png` – 1.1 % (`visual-diff/desktop_linux_phone_first_booklet-questions.png`)
- `desktop/linux/phone/first/card-long-texts.png` – 0.8 % (`visual-diff/desktop_linux_phone_first_card-long-texts.png`)
- `desktop/linux/phone/first/case-booklet-devices.png` – 1.0 % (`visual-diff/desktop_linux_phone_first_case-booklet-devices.png`)
- `desktop/linux/phone/first/case-booklet-questions.png` – 1.0 % (`visual-diff/desktop_linux_phone_first_case-booklet-questions.png`)
- `desktop/linux/phone/first/case-booklet-sheet.png` – 1.0 % (`visual-diff/desktop_linux_phone_first_case-booklet-sheet.png`)
- `desktop/linux/phone/first/case-dialogs-activity.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-activity.png`)
- `desktop/linux/phone/first/case-dialogs-all.png` – 1.0 % (`visual-diff/desktop_linux_phone_first_case-dialogs-all.png`)
- `desktop/linux/phone/first/case-dialogs-booklet.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-booklet.png`)
- `desktop/linux/phone/first/case-dialogs-cleanup.png` – 1.0 % (`visual-diff/desktop_linux_phone_first_case-dialogs-cleanup.png`)
- `desktop/linux/phone/first/case-dialogs-csv-import.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-csv-import.png`)
- `desktop/linux/phone/first/case-dialogs-day-overview.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-day-overview.png`)
- `desktop/linux/phone/first/case-dialogs-event.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-event.png`)
- `desktop/linux/phone/first/case-dialogs-external.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-external.png`)
- `desktop/linux/phone/first/case-dialogs-lesson.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-lesson.png`)
- `desktop/linux/phone/first/case-dialogs-library.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-library.png`)
- `desktop/linux/phone/first/case-dialogs-note.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-note.png`)
- `desktop/linux/phone/first/case-dialogs-pairing.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-pairing.png`)
- `desktop/linux/phone/first/case-dialogs-piece.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-piece.png`)
- `desktop/linux/phone/first/case-dialogs-plan-finish.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-plan-finish.png`)
- `desktop/linux/phone/first/case-dialogs-plan-from-note.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-plan-from-note.png`)
- `desktop/linux/phone/first/case-dialogs-plan.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-plan.png`)
- `desktop/linux/phone/first/case-dialogs-prepare.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-prepare.png`)
- `desktop/linux/phone/first/case-dialogs-ready-pieces.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-ready-pieces.png`)
- `desktop/linux/phone/first/case-dialogs-reminder.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-reminder.png`)
- `desktop/linux/phone/first/case-dialogs-student.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-student.png`)
- `desktop/linux/phone/first/case-dialogs-tasks.png` – 0.6 % (`visual-diff/desktop_linux_phone_first_case-dialogs-tasks.png`)
- `desktop/linux/phone/first/case-event-open.png` – 0.9 % (`visual-diff/desktop_linux_phone_first_case-event-open.png`)
- `desktop/linux/phone/first/case-lesson-new.png` – 1.0 % (`visual-diff/desktop_linux_phone_first_case-lesson-new.png`)
- `desktop/linux/phone/first/case-lesson-reminder.png` – 1.0 % (`visual-diff/desktop_linux_phone_first_case-lesson-reminder.png`)
- `desktop/linux/phone/first/case-lesson-times.png` – 1.0 % (`visual-diff/desktop_linux_phone_first_case-lesson-times.png`)
- `desktop/linux/phone/first/case-more-pages.png` – 0.5 % (`visual-diff/desktop_linux_phone_first_case-more-pages.png`)
- `desktop/linux/phone/first/case-note-cancel.png` – 1.0 % (`visual-diff/desktop_linux_phone_first_case-note-cancel.png`)
- `desktop/linux/phone/first/case-note-menu.png` – 0.8 % (`visual-diff/desktop_linux_phone_first_case-note-menu.png`)
- `desktop/linux/phone/first/case-note-save.png` – 1.0 % (`visual-diff/desktop_linux_phone_first_case-note-save.png`)
- `desktop/linux/phone/first/case-note-touch-select.png` – 1.0 % (`visual-diff/desktop_linux_phone_first_case-note-touch-select.png`)
- `desktop/linux/phone/first/case-pages.png` – 1.0 % (`visual-diff/desktop_linux_phone_first_case-pages.png`)
- `desktop/linux/phone/first/case-piece-new.png` – 0.5 % (`visual-diff/desktop_linux_phone_first_case-piece-new.png`)
- `desktop/linux/phone/first/case-plan-from-note-lines.png` – 0.5 % (`visual-diff/desktop_linux_phone_first_case-plan-from-note-lines.png`)
- `desktop/linux/phone/first/case-plan-icon-coming.png` – 1.0 %
- `desktop/linux/phone/first/case-plan-save.png` – 1.0 %
- `desktop/linux/phone/first/case-plan-tasks-edit.png` – 1.0 %
- `desktop/linux/phone/first/case-plan-tasks.png` – 1.0 %
- `desktop/linux/phone/first/case-start.png` – 1.0 %
- `desktop/linux/phone/first/case-tasks-long-texts.png` – 1.0 %
- `desktop/linux/phone/first/case-tasks-text-touch.png` – 1.0 %
- `desktop/linux/phone/first/case-text-double-tap.png` – 1.0 %
- `desktop/linux/phone/first/case-text-handles.png` – 1.0 %
- `desktop/linux/phone/first/case-text-long-press.png` – 1.0 %
- `desktop/linux/phone/first/case-text-menu-narrow.png` – 1.0 %
- `desktop/linux/phone/first/case-text-menu-paste-unasked.png` – 1.0 %
- `desktop/linux/phone/first/case-text-menu.png` – 1.0 %
- `desktop/linux/phone/first/case-text-mouse.png` – 1.0 %
- `desktop/linux/phone/first/case-text-tap-selection.png` – 1.0 %
- `desktop/linux/phone/first/case-text-tap.png` – 1.0 %
- `desktop/linux/phone/first/case-text-triple-tap.png` – 1.0 %
- `desktop/linux/phone/first/case-text-wipe.png` – 1.0 %
- `desktop/linux/phone/first/case-today.png` – 1.0 %
- `desktop/linux/phone/first/case-together-new.png` – 1.0 %
- `desktop/linux/phone/first/case-together.png` – 1.0 %
- `desktop/linux/phone/first/date-calendar.png` – 1.3 %
- `desktop/linux/phone/first/dialog-activity-keyboard-375x667.png` – 0.3 %
- `desktop/linux/phone/first/dialog-event-keyboard-375x667.png` – 0.7 %
- `desktop/linux/phone/first/dialog-event-keyboard-own.png` – 0.5 %
- `desktop/linux/phone/first/dialog-note-keyboard-844x390.png` – 1.8 %
- `desktop/linux/phone/first/dialog-plan-keyboard-375x667.png` – 0.3 %
- `desktop/linux/phone/first/dialog-tasks-keyboard-375x667.png` – 0.3 %
- `desktop/linux/phone/first/dialog-tasks-keyboard-844x390.png` – 0.7 %
- `desktop/linux/phone/first/event-page.png` – 1.6 %
- `desktop/linux/phone/first/idea-history.png` – 0.5 %
- `desktop/linux/phone/first/idea-notes-only.png` – 0.9 %
- `desktop/linux/phone/first/idea-student.png` – 0.3 %
- `desktop/linux/phone/first/note-menu.png` – 0.6 %
- `desktop/linux/phone/first/note-share.png` – 0.9 %
- `desktop/linux/phone/first/page-Stundenplan.png` – 1.0 %
- `desktop/linux/phone/first/page-Veranstaltungen.png` – 0.9 %
- `desktop/linux/phone/first/plan-finish-lines.png` – 0.4 %
- `desktop/linux/phone/first/plan-from-note-lines.png` – 1.1 %
- `desktop/linux/phone/first/plan-icon-coming.png` – 1.0 %
- `desktop/linux/phone/first/plan-tasks-private.png` – 0.5 %
- `desktop/linux/phone/first/student-lesson-reminder.png` – 1.0 %
- `desktop/linux/phone/first/student-page.png` – 0.7 %
- `desktop/linux/phone/first/tasks-card.png` – 1.0 %
- `desktop/linux/phone/first/tasks-enter.png` – 0.9 %
- `desktop/linux/phone/first/tasks-hint-wrapped.png` – 0.9 %
- `desktop/linux/phone/first/tasks-hints.png` – 0.6 %
- `desktop/linux/phone/first/tasks-menu.png` – 0.6 %
- `desktop/linux/phone/first/tasks-text-touch-title.png` – 0.7 %
- `desktop/linux/phone/first/together-menu.png` – 0.7 %
- `desktop/linux/phone/first/together-student.png` – 1.1 %
- `desktop/linux/phone/restart/case-restart-draft.png` – 1.0 %
- `desktop/linux/phone/restart/restart-draft.png` – 0.4 %
- `desktop/linux/tour/01-older-copy-light.png` – 0.4 %
- `desktop/linux/tour/01-older-copy-phone.png` – 1.0 %
- `desktop/linux/tour/02-older-copy-dark.png` – 0.4 %
- `desktop/linux/tour/1-desktop-light-11-pairing.png` – 0.6 %
- `desktop/linux/tour/1-desktop-light-2-events.png` – 0.4 %
- `desktop/linux/tour/1-desktop-light-5-student.png` – 0.3 %
- `desktop/linux/tour/1-desktop-light-5b-note-actions.png` – 0.3 %
- `desktop/linux/tour/1-desktop-light-5d-student-menu.png` – 0.3 %
- `desktop/linux/tour/1-desktop-light-6c-plan-finish.png` – 0.4 %
- `desktop/linux/tour/1-desktop-light-7b-long-note.png` – 0.3 %
- `desktop/linux/tour/1-desktop-light-7d-plan-finish-blocks.png` – 0.6 %
- `desktop/linux/tour/1-desktop-light-7d2-plan-finish-lines.png` – 0.8 %
- `desktop/linux/tour/1-desktop-light-7e-plan-from-note.png` – 0.5 %
- `desktop/linux/tour/1-desktop-light-8-event.png` – 0.4 %
- `desktop/linux/tour/2-desktop-dark-1-students.png` – 0.3 %
- `desktop/linux/tour/2-desktop-dark-11-pairing.png` – 0.5 %
- `desktop/linux/tour/2-desktop-dark-2-events.png` – 0.4 %
- `desktop/linux/tour/2-desktop-dark-5-student.png` – 0.3 %
- `desktop/linux/tour/2-desktop-dark-5b-note-actions.png` – 0.3 %
- `desktop/linux/tour/2-desktop-dark-5d-student-menu.png` – 0.3 %
- `desktop/linux/tour/2-desktop-dark-6c-plan-finish.png` – 0.4 %
- `desktop/linux/tour/2-desktop-dark-7b-long-note.png` – 0.3 %
- `desktop/linux/tour/2-desktop-dark-7d-plan-finish-blocks.png` – 0.6 %
- `desktop/linux/tour/2-desktop-dark-7d2-plan-finish-lines.png` – 0.8 %
- `desktop/linux/tour/2-desktop-dark-7e-plan-from-note.png` – 0.5 %
- `desktop/linux/tour/2-desktop-dark-8-event.png` – 0.4 %
- `desktop/linux/tour/3-phone-light-0-today.png` – 0.6 %
- `desktop/linux/tour/3-phone-light-0b-today-ensemble.png` – 1.1 %
- `desktop/linux/tour/3-phone-light-1-students.png` – 0.7 %
- `desktop/linux/tour/3-phone-light-11-pairing.png` – 1.4 %
- `desktop/linux/tour/3-phone-light-13-instruments.png` – 0.3 %
- `desktop/linux/tour/3-phone-light-17e-data.png` – 0.4 %
- `desktop/linux/tour/3-phone-light-2-events.png` – 0.9 %
- `desktop/linux/tour/3-phone-light-5-student.png` – 0.8 %
- `desktop/linux/tour/3-phone-light-5b-note-actions.png` – 0.7 %
- `desktop/linux/tour/3-phone-light-5c-note-copy.png` – 0.5 %
- `desktop/linux/tour/3-phone-light-5d-student-menu.png` – 0.8 %
- `desktop/linux/tour/3-phone-light-6c-plan-finish.png` – 0.9 %
- `desktop/linux/tour/3-phone-light-6d-note-draft.png` – 0.5 %
- `desktop/linux/tour/3-phone-light-7b-long-note.png` – 0.7 %
- `desktop/linux/tour/3-phone-light-7c-long-note-open.png` – 0.5 %
- `desktop/linux/tour/3-phone-light-7d-plan-finish-blocks.png` – 6.1 %
- `desktop/linux/tour/3-phone-light-7d2-plan-finish-lines.png` – 1.9 %
- `desktop/linux/tour/3-phone-light-7e-plan-from-note.png` – 0.6 %
- `desktop/linux/tour/3-phone-light-8-event.png` – 1.6 %
- `desktop/linux/tour/4-phone-dark-0-today.png` – 0.6 %
- `desktop/linux/tour/4-phone-dark-0b-today-ensemble.png` – 1.1 %
- `desktop/linux/tour/4-phone-dark-1-students.png` – 0.7 %
- `desktop/linux/tour/4-phone-dark-11-pairing.png` – 1.5 %
- `desktop/linux/tour/4-phone-dark-13-instruments.png` – 0.3 %
- `desktop/linux/tour/4-phone-dark-17e-data.png` – 0.4 %
- `desktop/linux/tour/4-phone-dark-2-events.png` – 1.6 %
- `desktop/linux/tour/4-phone-dark-5-student.png` – 0.8 %
- `desktop/linux/tour/4-phone-dark-5b-note-actions.png` – 0.7 %
- `desktop/linux/tour/4-phone-dark-5c-note-copy.png` – 0.5 %
- `desktop/linux/tour/4-phone-dark-5d-student-menu.png` – 0.8 %
- `desktop/linux/tour/4-phone-dark-6c-plan-finish.png` – 0.9 %
- `desktop/linux/tour/4-phone-dark-6d-note-draft.png` – 0.5 %
- `desktop/linux/tour/4-phone-dark-7b-long-note.png` – 0.7 %
- `desktop/linux/tour/4-phone-dark-7c-long-note-open.png` – 0.5 %
- `desktop/linux/tour/4-phone-dark-7d-plan-finish-blocks.png` – 6.1 %
- `desktop/linux/tour/4-phone-dark-7d2-plan-finish-lines.png` – 1.9 %
- `desktop/linux/tour/4-phone-dark-7e-plan-from-note.png` – 0.6 %
- `desktop/linux/tour/4-phone-dark-8-event.png` – 1.6 %
- `desktop/linux/wide/first/booklet-devices-all-left.png` – 0.6 %
- `desktop/linux/wide/first/booklet-devices-one-left.png` – 0.6 %
- `desktop/linux/wide/first/booklet-questions.png` – 0.5 %
- `desktop/linux/wide/first/card-long-texts.png` – 0.5 %
- `desktop/linux/wide/first/case-booklet-devices.png` – 0.7 %
- `desktop/linux/wide/first/case-booklet-questions.png` – 0.5 %
- `desktop/linux/wide/first/case-booklet-sheet.png` – 0.7 %
- `desktop/linux/wide/first/case-dialogs-activity.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-all.png` – 0.7 %
- `desktop/linux/wide/first/case-dialogs-booklet.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-cleanup.png` – 0.7 %
- `desktop/linux/wide/first/case-dialogs-csv-import.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-day-overview.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-event.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-external.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-lesson.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-library.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-note.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-pairing.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-piece.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-plan-finish.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-plan-from-note.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-plan.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-prepare.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-ready-pieces.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-reminder.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-student.png` – 0.4 %
- `desktop/linux/wide/first/case-dialogs-tasks.png` – 0.4 %
- `desktop/linux/wide/first/case-event-open.png` – 0.5 %
- `desktop/linux/wide/first/case-lesson-new.png` – 0.7 %
- `desktop/linux/wide/first/case-lesson-reminder.png` – 0.5 %
- `desktop/linux/wide/first/case-lesson-times.png` – 0.7 %
- `desktop/linux/wide/first/case-note-cancel.png` – 0.7 %
- `desktop/linux/wide/first/case-note-menu.png` – 0.4 %
- `desktop/linux/wide/first/case-note-save.png` – 0.7 %
- `desktop/linux/wide/first/case-note-touch-select.png` – 0.7 %
- `desktop/linux/wide/first/case-pages.png` – 0.9 %
- `desktop/linux/wide/first/case-plan-from-note-lines.png` – 0.3 %
- `desktop/linux/wide/first/case-plan-icon-coming.png` – 0.7 %
- `desktop/linux/wide/first/case-plan-save.png` – 0.5 %
- `desktop/linux/wide/first/case-plan-tasks-edit.png` – 0.7 %
- `desktop/linux/wide/first/case-plan-tasks.png` – 0.7 %
- `desktop/linux/wide/first/case-restart-prepare.png` – 0.3 %
- `desktop/linux/wide/first/case-start.png` – 0.9 %
- `desktop/linux/wide/first/case-tasks-long-texts.png` – 0.7 %
- `desktop/linux/wide/first/case-tasks-text-touch.png` – 0.7 %
- `desktop/linux/wide/first/case-text-double-tap.png` – 0.7 %
- `desktop/linux/wide/first/case-text-handles.png` – 0.7 %
- `desktop/linux/wide/first/case-text-long-press.png` – 0.7 %
- `desktop/linux/wide/first/case-text-menu-narrow.png` – 0.7 %
- `desktop/linux/wide/first/case-text-menu-paste-unasked.png` – 0.7 %
- `desktop/linux/wide/first/case-text-menu.png` – 0.7 %
- `desktop/linux/wide/first/case-text-mouse.png` – 0.7 %
- `desktop/linux/wide/first/case-text-tap-selection.png` – 0.7 %
- `desktop/linux/wide/first/case-text-tap.png` – 0.7 %
- `desktop/linux/wide/first/case-text-triple-tap.png` – 0.7 %
- `desktop/linux/wide/first/case-text-wipe.png` – 0.7 %
- `desktop/linux/wide/first/case-today.png` – 0.9 %
- `desktop/linux/wide/first/case-together-new.png` – 0.7 %
- `desktop/linux/wide/first/case-together.png` – 0.5 %
- `desktop/linux/wide/first/date-calendar.png` – 0.9 %
- `desktop/linux/wide/first/dialog-event-keyboard-own.png` – 0.4 %
- `desktop/linux/wide/first/dialog-tasks-keyboard-own.png` – 0.5 %
- `desktop/linux/wide/first/idea-notes-lesson.png` – 0.4 %
- `desktop/linux/wide/first/idea-notes-only.png` – 0.5 %
- `desktop/linux/wide/first/idea-notes-prepare.png` – 0.3 %
- `desktop/linux/wide/first/note-menu.png` – 0.3 %
- `desktop/linux/wide/first/note-share.png` – 0.5 %
- `desktop/linux/wide/first/note-touch-select.png` – 0.3 %
- `desktop/linux/wide/first/note-typed.png` – 0.4 %
- `desktop/linux/wide/first/page-Stundenplan.png` – 0.9 %
- `desktop/linux/wide/first/page-Veranstaltungen.png` – 0.5 %
- `desktop/linux/wide/first/plan-finish-lines.png` – 0.7 %
- `desktop/linux/wide/first/plan-from-note-lines.png` – 0.7 %
- `desktop/linux/wide/first/plan-icon-coming.png` – 0.7 %
- `desktop/linux/wide/first/plan-tasks-private.png` – 1.2 %
- `desktop/linux/wide/first/plan-tasks.png` – 0.4 %
- `desktop/linux/wide/first/student-lesson-reminder.png` – 0.5 %
- `desktop/linux/wide/first/student-page.png` – 0.4 %
- `desktop/linux/wide/first/tasks-card.png` – 0.5 %
- `desktop/linux/wide/first/tasks-enter.png` – 0.5 %
- `desktop/linux/wide/first/tasks-hint-wrapped.png` – 0.5 %
- `desktop/linux/wide/first/tasks-hints.png` – 0.3 %
- `desktop/linux/wide/first/tasks-menu.png` – 0.3 %
- `desktop/linux/wide/first/tasks-text-touch-title.png` – 0.6 %
- `desktop/linux/wide/first/text-double-tap.png` – 0.3 %
- `desktop/linux/wide/first/text-handles.png` – 0.3 %
- `desktop/linux/wide/first/text-menu-cursor.png` – 0.3 %
- `desktop/linux/wide/first/text-menu-narrow-wiped.png` – 0.3 %
- `desktop/linux/wide/first/text-menu-narrow.png` – 0.3 %
- `desktop/linux/wide/first/together-student.png` – 0.5 %
- `desktop/linux/wide/restart/case-restart-draft.png` – 0.7 %
- `desktop/linux/wide/restart/restart-draft.png` – 0.4 %
- `desktop/macos/phone/first/booklet-link-copied.png` – 0.4 %
- `desktop/macos/phone/first/booklet-questions.png` – 1.0 %
- `desktop/macos/phone/first/card-long-texts.png` – 0.8 %
- `desktop/macos/phone/first/case-booklet-devices.png` – 1.4 %
- `desktop/macos/phone/first/case-booklet-questions.png` – 4.0 %
- `desktop/macos/phone/first/case-booklet-sheet.png` – 1.4 %
- `desktop/macos/phone/first/case-card-long-texts.png` – 2.9 %
- `desktop/macos/phone/first/case-dialogs-activity.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-all.png` – 1.4 %
- `desktop/macos/phone/first/case-dialogs-booklet.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-cleanup.png` – 1.4 %
- `desktop/macos/phone/first/case-dialogs-csv-import.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-day-overview.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-event.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-external.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-lesson.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-library.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-note.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-pairing.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-piece.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-plan-finish.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-plan-from-note.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-plan.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-prepare.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-ready-pieces.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-reminder.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-student.png` – 0.7 %
- `desktop/macos/phone/first/case-dialogs-tasks.png` – 0.7 %
- `desktop/macos/phone/first/case-event-open.png` – 1.1 %
- `desktop/macos/phone/first/case-idea-demo.png` – 0.4 %
- `desktop/macos/phone/first/case-idea-fold-arrow.png` – 0.4 %
- `desktop/macos/phone/first/case-idea-point-wrap.png` – 0.4 %
- `desktop/macos/phone/first/case-lesson-new.png` – 1.4 %
- `desktop/macos/phone/first/case-lesson-reminder.png` – 1.0 %
- `desktop/macos/phone/first/case-lesson-times.png` – 1.4 %
- `desktop/macos/phone/first/case-more-pages.png` – 0.8 %
- `desktop/macos/phone/first/case-note-cancel.png` – 1.4 %
- `desktop/macos/phone/first/case-note-menu.png` – 0.6 %
- `desktop/macos/phone/first/case-note-save.png` – 1.4 %
- `desktop/macos/phone/first/case-note-touch-select.png` – 1.4 %
- `desktop/macos/phone/first/case-pages.png` – 1.2 %
- `desktop/macos/phone/first/case-piece-new.png` – 0.4 %
- `desktop/macos/phone/first/case-plan-finish-lines.png` – 4.9 %
- `desktop/macos/phone/first/case-plan-from-note-lines.png` – 4.9 %
- `desktop/macos/phone/first/case-plan-icon-coming.png` – 1.4 %
- `desktop/macos/phone/first/case-plan-save.png` – 1.0 %
- `desktop/macos/phone/first/case-plan-tasks-edit.png` – 1.4 %
- `desktop/macos/phone/first/case-plan-tasks.png` – 1.4 %
- `desktop/macos/phone/first/case-restart-prepare.png` – 0.3 %
- `desktop/macos/phone/first/case-start.png` – 1.2 %
- `desktop/macos/phone/first/case-tasks-long-texts.png` – 1.4 %
- `desktop/macos/phone/first/case-tasks-text-touch.png` – 1.4 %
- `desktop/macos/phone/first/case-text-double-tap.png` – 1.4 %
- `desktop/macos/phone/first/case-text-handles.png` – 1.4 %
- `desktop/macos/phone/first/case-text-long-press.png` – 1.4 %
- `desktop/macos/phone/first/case-text-menu-narrow.png` – 1.4 %
- `desktop/macos/phone/first/case-text-menu-paste-unasked.png` – 1.4 %
- `desktop/macos/phone/first/case-text-menu.png` – 1.4 %
- `desktop/macos/phone/first/case-text-mouse.png` – 1.4 %
- `desktop/macos/phone/first/case-text-tap-selection.png` – 1.4 %
- `desktop/macos/phone/first/case-text-tap.png` – 1.4 %
- `desktop/macos/phone/first/case-text-triple-tap.png` – 1.4 %
- `desktop/macos/phone/first/case-text-wipe.png` – 1.4 %
- `desktop/macos/phone/first/case-today.png` – 1.2 %
- `desktop/macos/phone/first/case-together-new.png` – 1.4 %
- `desktop/macos/phone/first/case-together.png` – 1.0 %
- `desktop/macos/phone/first/date-calendar.png` – 1.7 %
- `desktop/macos/phone/first/dialog-activity-keyboard-own.png` – 0.3 %
- `desktop/macos/phone/first/dialog-event-keyboard-own.png` – 0.7 %
- `desktop/macos/phone/first/dialog-lesson-keyboard-844x390.png` – 1.8 %
- `desktop/macos/phone/first/dialog-note-keyboard-own.png` – 0.3 %
- `desktop/macos/phone/first/dialog-plan-keyboard-own.png` – 0.4 %
- `desktop/macos/phone/first/dialog-tasks-keyboard-844x390.png` – 1.7 %
- `desktop/macos/phone/first/dialog-tasks-keyboard-own.png` – 0.9 %
- `desktop/macos/phone/first/event-page.png` – 2.1 %
- `desktop/macos/phone/first/idea-history.png` – 0.4 %
- `desktop/macos/phone/first/idea-lesson-end.png` – 0.3 %
- `desktop/macos/phone/first/idea-notes-only.png` – 1.1 %
- `desktop/macos/phone/first/idea-prepare.png` – 0.3 %
- `desktop/macos/phone/first/note-menu.png` – 0.6 %
- `desktop/macos/phone/first/note-share.png` – 0.8 %
- `desktop/macos/phone/first/page-Stundenplan.png` – 1.2 %
- `desktop/macos/phone/first/page-Veranstaltungen.png` – 1.1 %
- `desktop/macos/phone/first/plan-finish-lines.png` – 0.6 %
- `desktop/macos/phone/first/plan-from-note-lines.png` – 1.4 %
- `desktop/macos/phone/first/plan-icon-coming.png` – 1.4 %
- `desktop/macos/phone/first/plan-tasks-private.png` – 0.6 %
- `desktop/macos/phone/first/plan-tasks.png` – 0.4 %
- `desktop/macos/phone/first/plan-typed.png` – 0.4 %
- `desktop/macos/phone/first/student-lesson-reminder.png` – 0.8 %
- `desktop/macos/phone/first/student-page.png` – 0.7 %
- `desktop/macos/phone/first/tasks-card.png` – 0.9 %
- `desktop/macos/phone/first/tasks-enter.png` – 1.1 %
- `desktop/macos/phone/first/tasks-hint-wrapped.png` – 1.1 %
- `desktop/macos/phone/first/tasks-hints.png` – 0.5 %
- `desktop/macos/phone/first/tasks-menu.png` – 0.5 %
- `desktop/macos/phone/first/tasks-text-touch-title.png` – 0.9 %
- `desktop/macos/phone/first/text-menu-cursor.png` – 0.3 %
- `desktop/macos/phone/first/together-menu.png` – 0.4 %
- `desktop/macos/phone/first/together-student.png` – 1.0 %
- `desktop/macos/phone/restart/case-restart-draft.png` – 1.3 %
- `desktop/macos/phone/restart/restart-draft.png` – 0.5 %
- `desktop/macos/wide/first/booklet-questions.png` – 0.6 %
- `desktop/macos/wide/first/card-long-texts.png` – 0.5 %
- `desktop/macos/wide/first/case-booklet-devices.png` – 0.7 %
- `desktop/macos/wide/first/case-booklet-questions.png` – 1.7 %
- `desktop/macos/wide/first/case-booklet-sheet.png` – 0.7 %
- `desktop/macos/wide/first/case-card-long-texts.png` – 1.5 %
- `desktop/macos/wide/first/case-dialogs-activity.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-all.png` – 0.7 %
- `desktop/macos/wide/first/case-dialogs-booklet.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-cleanup.png` – 0.7 %
- `desktop/macos/wide/first/case-dialogs-csv-import.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-day-overview.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-event.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-external.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-lesson.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-library.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-note.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-pairing.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-piece.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-plan-finish.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-plan-from-note.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-plan.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-prepare.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-ready-pieces.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-reminder.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-student.png` – 0.4 %
- `desktop/macos/wide/first/case-dialogs-tasks.png` – 0.4 %
- `desktop/macos/wide/first/case-event-open.png` – 0.5 %
- `desktop/macos/wide/first/case-lesson-new.png` – 0.7 %
- `desktop/macos/wide/first/case-lesson-reminder.png` – 0.6 %
- `desktop/macos/wide/first/case-lesson-times.png` – 0.7 %
- `desktop/macos/wide/first/case-more-pages.png` – 0.3 %
- `desktop/macos/wide/first/case-note-cancel.png` – 0.7 %
- `desktop/macos/wide/first/case-note-menu.png` – 0.4 %
- `desktop/macos/wide/first/case-note-save.png` – 0.7 %
- `desktop/macos/wide/first/case-note-share.png` – 0.8 %
- `desktop/macos/wide/first/case-note-touch-select.png` – 0.7 %
- `desktop/macos/wide/first/case-pages.png` – 1.0 %
- `desktop/macos/wide/first/case-plan-finish-lines.png` – 2.2 %
- `desktop/macos/wide/first/case-plan-from-note-lines.png` – 1.7 %
- `desktop/macos/wide/first/case-plan-icon-coming.png` – 0.7 %
- `desktop/macos/wide/first/case-plan-save.png` – 0.6 %
- `desktop/macos/wide/first/case-plan-tasks-edit.png` – 0.7 %
- `desktop/macos/wide/first/case-plan-tasks.png` – 0.7 %
- `desktop/macos/wide/first/case-restart-prepare.png` – 0.4 %
- `desktop/macos/wide/first/case-start.png` – 1.0 %
- `desktop/macos/wide/first/case-tasks-long-texts.png` – 0.7 %
- `desktop/macos/wide/first/case-tasks-text-touch.png` – 0.7 %
- `desktop/macos/wide/first/case-text-double-tap.png` – 0.7 %
- `desktop/macos/wide/first/case-text-field-wipe.png` – 0.4 %
- `desktop/macos/wide/first/case-text-handles.png` – 0.7 %
- `desktop/macos/wide/first/case-text-long-press.png` – 0.7 %
- `desktop/macos/wide/first/case-text-menu-narrow.png` – 0.7 %
- `desktop/macos/wide/first/case-text-menu-paste-unasked.png` – 0.7 %
- `desktop/macos/wide/first/case-text-menu.png` – 0.7 %
- `desktop/macos/wide/first/case-text-mouse.png` – 0.7 %
- `desktop/macos/wide/first/case-text-tap-selection.png` – 0.7 %
- `desktop/macos/wide/first/case-text-tap.png` – 0.7 %
- `desktop/macos/wide/first/case-text-triple-tap.png` – 0.7 %
- `desktop/macos/wide/first/case-text-wipe.png` – 0.7 %
- `desktop/macos/wide/first/case-today.png` – 1.0 %
- `desktop/macos/wide/first/case-together-new.png` – 0.7 %
- `desktop/macos/wide/first/case-together.png` – 0.6 %
- `desktop/macos/wide/first/date-calendar.png` – 0.9 %
- `desktop/macos/wide/first/dialog-event-keyboard-own.png` – 0.4 %
- `desktop/macos/wide/first/dialog-tasks-keyboard-own.png` – 0.6 %
- `desktop/macos/wide/first/idea-notes-lesson.png` – 0.4 %
- `desktop/macos/wide/first/idea-notes-only.png` – 0.5 %
- `desktop/macos/wide/first/idea-notes-prepare.png` – 0.4 %
- `desktop/macos/wide/first/note-menu.png` – 0.3 %
- `desktop/macos/wide/first/note-share.png` – 0.5 %
- `desktop/macos/wide/first/note-touch-select.png` – 0.4 %
- `desktop/macos/wide/first/note-typed.png` – 0.4 %
- `desktop/macos/wide/first/page-Stundenplan.png` – 1.0 %
- `desktop/macos/wide/first/page-Veranstaltungen.png` – 0.5 %
- `desktop/macos/wide/first/plan-finish-lines.png` – 0.8 %
- `desktop/macos/wide/first/plan-from-note-lines.png` – 0.7 %
- `desktop/macos/wide/first/plan-icon-coming.png` – 0.7 %
- `desktop/macos/wide/first/plan-tasks-private.png` – 1.2 %
- `desktop/macos/wide/first/plan-tasks.png` – 0.4 %
- `desktop/macos/wide/first/student-lesson-reminder.png` – 0.5 %
- `desktop/macos/wide/first/student-page.png` – 0.4 %
- `desktop/macos/wide/first/tasks-card.png` – 0.5 %
- `desktop/macos/wide/first/tasks-enter.png` – 0.6 %
- `desktop/macos/wide/first/tasks-hint-wrapped.png` – 0.6 %
- `desktop/macos/wide/first/tasks-hints.png` – 0.4 %
- `desktop/macos/wide/first/tasks-menu.png` – 0.4 %
- `desktop/macos/wide/first/tasks-text-touch-title.png` – 0.6 %
- `desktop/macos/wide/first/text-double-tap.png` – 0.4 %
- `desktop/macos/wide/first/text-field-wiped.png` – 0.3 %
- `desktop/macos/wide/first/text-handles.png` – 0.4 %
- `desktop/macos/wide/first/text-menu-cursor.png` – 0.4 %
- `desktop/macos/wide/first/text-menu-narrow-wiped.png` – 0.4 %
- `desktop/macos/wide/first/text-menu-narrow.png` – 0.4 %
- `desktop/macos/wide/first/together-student.png` – 0.6 %
- `desktop/macos/wide/restart/case-restart-draft.png` – 0.7 %
- `desktop/macos/wide/restart/restart-draft.png` – 0.4 %
- `desktop/windows/phone/first/booklet-devices-all-left.png` – 0.6 %
- `desktop/windows/phone/first/booklet-devices-one-left.png` – 0.8 %
- `desktop/windows/phone/first/booklet-questions.png` – 1.1 %
- `desktop/windows/phone/first/card-long-texts.png` – 0.8 %
- `desktop/windows/phone/first/case-booklet-devices.png` – 1.2 %
- `desktop/windows/phone/first/case-booklet-questions.png` – 1.1 %
- `desktop/windows/phone/first/case-booklet-sheet.png` – 1.2 %
- `desktop/windows/phone/first/case-card-long-texts.png` – 4.5 %
- `desktop/windows/phone/first/case-dialogs-activity.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-all.png` – 1.2 %
- `desktop/windows/phone/first/case-dialogs-booklet.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-cleanup.png` – 1.2 %
- `desktop/windows/phone/first/case-dialogs-csv-import.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-day-overview.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-event.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-external.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-lesson.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-library.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-note.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-pairing.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-piece.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-plan-finish.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-plan-from-note.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-plan.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-prepare.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-ready-pieces.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-reminder.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-student.png` – 0.6 %
- `desktop/windows/phone/first/case-dialogs-tasks.png` – 0.6 %
- `desktop/windows/phone/first/case-event-open.png` – 1.1 %
- `desktop/windows/phone/first/case-idea-demo.png` – 0.3 %
- `desktop/windows/phone/first/case-idea-fold-arrow.png` – 0.3 %
- `desktop/windows/phone/first/case-idea-point-wrap.png` – 0.3 %
- `desktop/windows/phone/first/case-lesson-new.png` – 1.2 %
- `desktop/windows/phone/first/case-lesson-reminder.png` – 0.9 %
- `desktop/windows/phone/first/case-lesson-times.png` – 1.2 %
- `desktop/windows/phone/first/case-more-pages.png` – 0.5 %
- `desktop/windows/phone/first/case-note-cancel.png` – 1.2 %
- `desktop/windows/phone/first/case-note-menu.png` – 0.7 %
- `desktop/windows/phone/first/case-note-save.png` – 1.2 %
- `desktop/windows/phone/first/case-note-touch-select.png` – 1.2 %
- `desktop/windows/phone/first/case-pages.png` – 0.7 %
- `desktop/windows/phone/first/case-piece-new.png` – 0.4 %
- `desktop/windows/phone/first/case-plan-from-note-lines.png` – 0.6 %
- `desktop/windows/phone/first/case-plan-icon-coming.png` – 1.2 %
- `desktop/windows/phone/first/case-plan-save.png` – 0.9 %
- `desktop/windows/phone/first/case-plan-tasks-edit.png` – 1.2 %
- `desktop/windows/phone/first/case-plan-tasks.png` – 1.2 %
- `desktop/windows/phone/first/case-start.png` – 0.7 %
- `desktop/windows/phone/first/case-tasks-long-texts.png` – 1.2 %
- `desktop/windows/phone/first/case-tasks-text-touch.png` – 1.2 %
- `desktop/windows/phone/first/case-text-double-tap.png` – 1.2 %
- `desktop/windows/phone/first/case-text-handles.png` – 1.2 %
- `desktop/windows/phone/first/case-text-long-press.png` – 1.2 %
- `desktop/windows/phone/first/case-text-menu-narrow.png` – 1.2 %
- `desktop/windows/phone/first/case-text-menu-paste-unasked.png` – 1.2 %
- `desktop/windows/phone/first/case-text-menu.png` – 1.2 %
- `desktop/windows/phone/first/case-text-mouse.png` – 1.2 %
- `desktop/windows/phone/first/case-text-tap-selection.png` – 1.2 %
- `desktop/windows/phone/first/case-text-tap.png` – 1.2 %
- `desktop/windows/phone/first/case-text-triple-tap.png` – 1.2 %
- `desktop/windows/phone/first/case-text-wipe.png` – 1.2 %
- `desktop/windows/phone/first/case-today.png` – 0.7 %
- `desktop/windows/phone/first/case-together-new.png` – 1.2 %
- `desktop/windows/phone/first/case-together.png` – 0.9 %
- `desktop/windows/phone/first/date-calendar.png` – 1.5 %
- `desktop/windows/phone/first/dialog-event-keyboard-375x667.png` – 0.7 %
- `desktop/windows/phone/first/dialog-event-keyboard-own.png` – 0.6 %
- `desktop/windows/phone/first/dialog-plan-keyboard-375x667.png` – 0.3 %
- `desktop/windows/phone/first/dialog-plan-keyboard-own.png` – 0.3 %
- `desktop/windows/phone/first/event-page.png` – 2.0 %
- `desktop/windows/phone/first/idea-history.png` – 0.5 %
- `desktop/windows/phone/first/idea-notes-only.png` – 0.9 %
- `desktop/windows/phone/first/note-menu.png` – 0.5 %
- `desktop/windows/phone/first/note-share.png` – 0.8 %
- `desktop/windows/phone/first/page-Stundenplan.png` – 0.7 %
- `desktop/windows/phone/first/page-Veranstaltungen.png` – 1.1 %
- `desktop/windows/phone/first/plan-from-note-lines.png` – 0.6 %
- `desktop/windows/phone/first/plan-icon-coming.png` – 1.2 %
- `desktop/windows/phone/first/plan-tasks-private.png` – 0.5 %
- `desktop/windows/phone/first/plan-typed.png` – 0.3 %
- `desktop/windows/phone/first/student-lesson-reminder.png` – 0.9 %
- `desktop/windows/phone/first/student-page.png` – 0.7 %
- `desktop/windows/phone/first/tasks-card.png` – 0.9 %
- `desktop/windows/phone/first/tasks-enter.png` – 0.9 %
- `desktop/windows/phone/first/tasks-hint-wrapped.png` – 0.9 %
- `desktop/windows/phone/first/tasks-hints.png` – 0.5 %
- `desktop/windows/phone/first/tasks-menu.png` – 0.5 %
- `desktop/windows/phone/first/tasks-text-touch-title.png` – 0.8 %
- `desktop/windows/phone/first/together-menu.png` – 0.6 %
- `desktop/windows/phone/first/together-student.png` – 1.1 %
- `desktop/windows/phone/restart/case-restart-draft.png` – 1.2 %
- `desktop/windows/phone/restart/restart-draft.png` – 0.4 %
- `desktop/windows/wide/first/booklet-devices-all-left.png` – 0.6 %
- `desktop/windows/wide/first/booklet-devices-one-left.png` – 0.6 %
- `desktop/windows/wide/first/booklet-questions.png` – 0.6 %
- `desktop/windows/wide/first/card-long-texts.png` – 0.4 %
- `desktop/windows/wide/first/case-booklet-devices.png` – 0.7 %
- `desktop/windows/wide/first/case-booklet-questions.png` – 0.6 %
- `desktop/windows/wide/first/case-booklet-sheet.png` – 0.7 %
- `desktop/windows/wide/first/case-card-long-texts.png` – 2.8 %
- `desktop/windows/wide/first/case-date-calendar.png` – 3.4 %
- `desktop/windows/wide/first/case-dialogs-activity.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-all.png` – 0.7 %
- `desktop/windows/wide/first/case-dialogs-booklet.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-cleanup.png` – 0.7 %
- `desktop/windows/wide/first/case-dialogs-csv-import.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-day-overview.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-event.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-external.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-lesson.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-library.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-note.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-pairing.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-piece.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-plan-finish.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-plan-from-note.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-plan.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-prepare.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-ready-pieces.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-reminder.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-student.png` – 0.4 %
- `desktop/windows/wide/first/case-dialogs-tasks.png` – 0.4 %
- `desktop/windows/wide/first/case-event-open.png` – 0.5 %
- `desktop/windows/wide/first/case-lesson-new.png` – 0.7 %
- `desktop/windows/wide/first/case-lesson-reminder.png` – 0.6 %
- `desktop/windows/wide/first/case-lesson-times.png` – 0.7 %
- `desktop/windows/wide/first/case-note-cancel.png` – 0.7 %
- `desktop/windows/wide/first/case-note-menu.png` – 0.4 %
- `desktop/windows/wide/first/case-note-save.png` – 0.7 %
- `desktop/windows/wide/first/case-note-share.png` – 3.3 %
- `desktop/windows/wide/first/case-note-touch-select.png` – 0.7 %
- `desktop/windows/wide/first/case-pages.png` – 0.4 %
- `desktop/windows/wide/first/case-plan-from-note-lines.png` – 5.5 %
- `desktop/windows/wide/first/case-plan-icon-coming.png` – 0.7 %
- `desktop/windows/wide/first/case-plan-save.png` – 0.6 %
- `desktop/windows/wide/first/case-plan-tasks-edit.png` – 0.7 %
- `desktop/windows/wide/first/case-plan-tasks.png` – 0.7 %
- `desktop/windows/wide/first/case-restart-prepare.png` – 0.4 %
- `desktop/windows/wide/first/case-start.png` – 0.4 %
- `desktop/windows/wide/first/case-tasks-long-texts.png` – 0.7 %
- `desktop/windows/wide/first/case-tasks-text-touch.png` – 0.7 %
- `desktop/windows/wide/first/case-text-double-tap.png` – 0.7 %
- `desktop/windows/wide/first/case-text-handles.png` – 0.7 %
- `desktop/windows/wide/first/case-text-long-press.png` – 0.7 %
- `desktop/windows/wide/first/case-text-menu-narrow.png` – 0.7 %
- `desktop/windows/wide/first/case-text-menu-paste-unasked.png` – 0.7 %
- `desktop/windows/wide/first/case-text-menu.png` – 0.7 %
- `desktop/windows/wide/first/case-text-mouse.png` – 0.7 %
- `desktop/windows/wide/first/case-text-tap-selection.png` – 0.7 %
- `desktop/windows/wide/first/case-text-tap.png` – 0.7 %
- `desktop/windows/wide/first/case-text-triple-tap.png` – 0.7 %
- `desktop/windows/wide/first/case-text-wipe.png` – 0.7 %
- `desktop/windows/wide/first/case-today.png` – 0.4 %
- `desktop/windows/wide/first/case-together-new.png` – 0.7 %
- `desktop/windows/wide/first/case-together.png` – 0.6 %
- `desktop/windows/wide/first/date-calendar.png` – 0.9 %
- `desktop/windows/wide/first/dialog-event-keyboard-own.png` – 0.4 %
- `desktop/windows/wide/first/dialog-tasks-keyboard-own.png` – 0.5 %
- `desktop/windows/wide/first/idea-notes-lesson.png` – 0.4 %
- `desktop/windows/wide/first/idea-notes-only.png` – 0.5 %
- `desktop/windows/wide/first/idea-notes-prepare.png` – 0.3 %
- `desktop/windows/wide/first/note-share.png` – 0.4 %
- `desktop/windows/wide/first/note-touch-select.png` – 0.4 %
- `desktop/windows/wide/first/note-typed.png` – 0.4 %
- `desktop/windows/wide/first/page-Stundenplan.png` – 0.4 %
- `desktop/windows/wide/first/page-Veranstaltungen.png` – 0.5 %
- `desktop/windows/wide/first/plan-finish-lines.png` – 0.5 %
- `desktop/windows/wide/first/plan-from-note-lines.png` – 0.7 %
- `desktop/windows/wide/first/plan-icon-coming.png` – 0.7 %
- `desktop/windows/wide/first/plan-tasks-private.png` – 1.2 %
- `desktop/windows/wide/first/plan-tasks.png` – 0.4 %
- `desktop/windows/wide/first/student-lesson-reminder.png` – 0.5 %
- `desktop/windows/wide/first/student-page.png` – 0.4 %
- `desktop/windows/wide/first/tasks-card.png` – 0.5 %
- `desktop/windows/wide/first/tasks-enter.png` – 0.5 %
- `desktop/windows/wide/first/tasks-hint-wrapped.png` – 0.6 %
- `desktop/windows/wide/first/tasks-hints.png` – 0.3 %
- `desktop/windows/wide/first/tasks-menu.png` – 0.3 %
- `desktop/windows/wide/first/tasks-text-touch-title.png` – 0.6 %
- `desktop/windows/wide/first/text-double-tap.png` – 0.4 %
- `desktop/windows/wide/first/text-handles.png` – 0.4 %
- `desktop/windows/wide/first/text-menu-cursor.png` – 0.4 %
- `desktop/windows/wide/first/text-menu-narrow-wiped.png` – 0.4 %
- `desktop/windows/wide/first/text-menu-narrow.png` – 0.4 %
- `desktop/windows/wide/first/together-student.png` – 0.6 %
- `desktop/windows/wide/restart/case-restart-draft.png` – 0.7 %
- `desktop/windows/wide/restart/restart-draft.png` – 0.4 %
