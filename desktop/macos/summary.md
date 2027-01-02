## macos

### phone (390x844), first
- platform: macOS Sequoia (15.8) (cocoa), Qt 6.8.3
- window: 390 × 653

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 11.0 s |  |
| ✅ | pages – every page opens | 8.4 s |  |
| ✅ | today – today with the running lesson, switching days | 2.9 s |  |
| ✅ | note-save – write and save a note for the running lesson | 4.2 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 3.4 s |  |
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 8.7 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 12.8 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 6.8 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 6.5 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 15.1 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 8.2 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 14.9 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 12.5 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 8.0 s |  |
| ✅ | text-menu-narrow – finger: the menu fits the window, wiping the bar shows the rest | 7.9 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 6.0 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 10.4 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 23.6 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 6.9 s |  |
| ✅ | dialogs-all – every editor sheet is in the keyboard test | 0.9 s |  |
| ✅ | dialogs-prepare – sample data for the editors | 1.2 s |  |
| ✅ | dialogs-note – NoteEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 25.6 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-plan – NoteEditor (editPlan) with the keyboard: Save and the cursor stay in view, no jumping | 26.6 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-lesson-window – NoteEditor (editLessonPreview) with the keyboard: Save and the cursor stay in view, no jumping | 28.7 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-tasks – TaskEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 28.6 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-plan-finish – PlanFinish (start) with the keyboard: Save and the cursor stay in view, no jumping | 22.7 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-plan-from-note – PlanFinish (startFromNote) with the keyboard: Save and the cursor stay in view, no jumping | 25.8 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-booklet – BookletSheet (show) with the keyboard: Save and the cursor stay in view, no jumping | 27.2 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-piece – PieceEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 29.0 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-student – NewStudent (start) with the keyboard: Save and the cursor stay in view, no jumping | 28.7 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-lesson – LessonEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 28.3 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-activity – ActivityEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 26.6 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-reminder – ReminderEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 27.4 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-event – EventEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 29.0 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-external – ExternalEditor (start) with the keyboard: Save and the cursor stay in view, no jumping | 28.8 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-ready-pieces – ReadyPiecesPicker (start) with the keyboard: Save and the cursor stay in view, no jumping | 25.6 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-library – LibraryItemEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 28.3 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-pairing – PairingSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 27.0 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-day-overview – DayOverviewSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 25.8 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-csv-import – CsvImportSheet (picked) with the keyboard: Save and the cursor stay in view, no jumping | 25.3 s | The window cannot be 375×667 here (it stays 375×656): that size left out.  |
| ✅ | dialogs-cleanup – the editors' sample data goes again | 1.3 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 17.9 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 14.0 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 48.6 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 10.3 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 7.3 s |  |
| ✅ | student-search – search a student, open and close the student page | 5.2 s |  |
| ✅ | student-new – add a student | 4.7 s |  |
| ✅ | student-archive-delete – archive and delete: checked archive; a coupled student stays while the link cannot go | 10.9 s |  |
| ✅ | student-back – a deleted student another device still had a note of is there again | 5.3 s |  |
| ✅ | student-gone-while-writing – a student is deleted elsewhere while a new note is written: saved, both are there | 10.9 s |  |
| ✅ | event-piece-gone – a piece chosen for a programme is deleted elsewhere: it is not chosen any more | 5.9 s |  |
| ✅ | event-back – a deleted event another device had added a piece to is there again | 4.8 s |  |
| ✅ | takeover-backup-fails – restore with a failing safety backup: nothing replaced, the app stays usable | 4.4 s |  |
| ✅ | takeover-archive-only – restore over data with archive entries only: backed up first, then replaced | 4.3 s |  |
| ✅ | takeover-closed-data – restore over data that is not open (data only in the WAL): its files are kept | 4.2 s |  |
| ✅ | event-open – open an event and go back | 3.1 s |  |
| ✅ | metronome – start and stop the metronome | 4.2 s |  |
| ✅ | appearance – switch to dark and back to light | 4.2 s |  |
| ✅ | language – switch the language to English and back | 5.9 s |  |
| ✅ | reminders – open the reminders | 3.5 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 7.5 s |  |
| ✅ | practice-tasks – test mode: create and edit a task with points, leave and re-enter, reset the sample data | 82.8 s |  |
| ✅ | practice-preparation – test mode: a preparation with tasks becomes the lesson, a second lesson the same day, marks (OP-58 to 60) | 33.1 s |  |
| ✅ | practice-lesson-flow – test mode, phase 3: a lesson through '+ Stunde', its history, a pause, a correction | 97.4 s |  |
| ✅ | practice-testmode-leave – test mode, phase 3: leaving test mode closes an open lesson window, the real data stays as it was | 8.9 s |  |
| ✅ | practice-testmode-more – test mode: leaving it closes the windows of "More", dialogs and late picks, the real data stays as it was | 9.3 s |  |
| ✅ | practice-student-days – test mode: the student's practice days on the card, the switch on the coupling page | 9.3 s |  |
| ✅ | practice-private-note – test mode: a note 'Nur für mich' is kept from sharing | 205.1 s |  |
| ✅ | plan-save – plan the next lesson of a student | 6.0 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 10.4 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 6.9 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 6.4 s |  |
| ✅ | tasks-note-elsewhere – a note changed on another device while it is open here stays | 26.4 s |  |
| ✅ | lesson-elsewhere – a lesson moved on another device while its times are changed here | 6.0 s |  |
| ✅ | event-finish-elsewhere – an event deleted on another device while its page asks whether to finish it | 4.7 s |  |
| ✅ | forms-elsewhere – an event, an activity and a reminder changed on another device while their window is open | 14.1 s |  |
| ✅ | group-who-has-it – a group's note from before somebody joined: its window counts who has it, a new note is for all | 9.0 s |  |
| ✅ | tasks-done-edited – a task of an earlier lesson: its hint is changed and it is ticked off in one go, both are saved | 5.5 s |  |
| ✅ | tasks-enter – tasks of a coupled student with the keyboard: title, hints, next task | 11.6 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 29.2 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 28.5 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 6.1 s |  |
| ✅ | booklet-sheet – practice book sheet: QR code of a coupled student, ending asks first | 8.4 s |  |
| ✅ | booklet-questions – practice book: the student's questions on the lesson's card, "Gelesen" takes them away; link copied is said | 14.6 s |  |
| ✅ | booklet-devices – practice book sheet: how many devices have the booklet, where it was removed, the last feedback | 9.4 s |  |
| ✅ | plan-tasks – coupled: plan as tasks, then tasks from it with one block kept private | 6.9 s |  |
| ✅ | plan-tasks-edit – coupled: covered blocks into the tasks editor before saving | 3.5 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 4.1 s |  |
| ✅ | piece-new – add a piece for a student | 6.6 s |  |
| ✅ | date-calendar – the calendar of a date field is on the screen as a whole | 6.0 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 4.5 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 7.7 s |  |
| ✅ | together – two individual lessons of a student kept together | 10.0 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 7.8 s |  |
| ✅ | reminder-new – add a reminder | 4.6 s |  |
| ✅ | reminders-many – more reminders at once than the screen holds | 4.6 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 8.1 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 16.7 s |  |
| ✅ | loan-return – return sheet music from the student's page | 7.4 s |  |
| ✅ | more-pages – birthdays and data pages open | 4.0 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 3.2 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 2.7 s |  |

103 of 103 cases passed.

### phone (390x844), restart
- platform: macOS Sequoia (15.8) (cocoa), Qt 6.8.3
- window: 390 × 656

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 28.2 s |  |

1 of 1 cases passed.

### wide (1000x660), first
- platform: macOS Sequoia (15.8) (cocoa), Qt 6.8.3
- window: 1000 × 656

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.5 s |  |
| ✅ | pages – every page opens | 8.5 s |  |
| ✅ | today – today with the running lesson, switching days | 3.2 s |  |
| ✅ | note-save – write and save a note for the running lesson | 4.0 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 3.8 s |  |
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 9.1 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 13.6 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 7.3 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 6.9 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 15.3 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 9.1 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 15.0 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 13.0 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 8.8 s |  |
| ✅ | text-menu-narrow – finger: the menu fits the window, wiping the bar shows the rest | 8.5 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 6.9 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 10.6 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 24.0 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 7.8 s |  |
| ✅ | dialogs-all – every editor sheet is in the keyboard test | 0.9 s |  |
| ✅ | dialogs-prepare – sample data for the editors | 1.4 s |  |
| ✅ | dialogs-note – NoteEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 8.9 s |  |
| ✅ | dialogs-plan – NoteEditor (editPlan) with the keyboard: Save and the cursor stay in view, no jumping | 8.8 s |  |
| ✅ | dialogs-lesson-window – NoteEditor (editLessonPreview) with the keyboard: Save and the cursor stay in view, no jumping | 9.7 s |  |
| ✅ | dialogs-tasks – TaskEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-plan-finish – PlanFinish (start) with the keyboard: Save and the cursor stay in view, no jumping | 8.3 s |  |
| ✅ | dialogs-plan-from-note – PlanFinish (startFromNote) with the keyboard: Save and the cursor stay in view, no jumping | 8.2 s |  |
| ✅ | dialogs-booklet – BookletSheet (show) with the keyboard: Save and the cursor stay in view, no jumping | 9.0 s |  |
| ✅ | dialogs-piece – PieceEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-student – NewStudent (start) with the keyboard: Save and the cursor stay in view, no jumping | 10.3 s |  |
| ✅ | dialogs-lesson – LessonEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 10.2 s |  |
| ✅ | dialogs-activity – ActivityEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.1 s |  |
| ✅ | dialogs-reminder – ReminderEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.2 s |  |
| ✅ | dialogs-event – EventEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 10.5 s |  |
| ✅ | dialogs-external – ExternalEditor (start) with the keyboard: Save and the cursor stay in view, no jumping | 9.8 s |  |
| ✅ | dialogs-ready-pieces – ReadyPiecesPicker (start) with the keyboard: Save and the cursor stay in view, no jumping | 8.5 s |  |
| ✅ | dialogs-library – LibraryItemEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.6 s |  |
| ✅ | dialogs-pairing – PairingSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 9.1 s |  |
| ✅ | dialogs-day-overview – DayOverviewSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 8.3 s |  |
| ✅ | dialogs-csv-import – CsvImportSheet (picked) with the keyboard: Save and the cursor stay in view, no jumping | 8.4 s |  |
| ✅ | dialogs-cleanup – the editors' sample data goes again | 1.4 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 17.9 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 14.5 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 48.3 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 10.4 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 7.4 s |  |
| ✅ | student-search – search a student, open and close the student page | 5.0 s |  |
| ✅ | student-new – add a student | 4.8 s |  |
| ✅ | student-archive-delete – archive and delete: checked archive; a coupled student stays while the link cannot go | 11.4 s |  |
| ✅ | student-back – a deleted student another device still had a note of is there again | 5.3 s |  |
| ✅ | student-gone-while-writing – a student is deleted elsewhere while a new note is written: saved, both are there | 10.9 s |  |
| ✅ | event-piece-gone – a piece chosen for a programme is deleted elsewhere: it is not chosen any more | 6.6 s |  |
| ✅ | event-back – a deleted event another device had added a piece to is there again | 4.9 s |  |
| ✅ | takeover-backup-fails – restore with a failing safety backup: nothing replaced, the app stays usable | 4.2 s |  |
| ✅ | takeover-archive-only – restore over data with archive entries only: backed up first, then replaced | 4.6 s |  |
| ✅ | takeover-closed-data – restore over data that is not open (data only in the WAL): its files are kept | 3.8 s |  |
| ✅ | event-open – open an event and go back | 3.0 s |  |
| ✅ | metronome – start and stop the metronome | 4.2 s |  |
| ✅ | appearance – switch to dark and back to light | 4.5 s |  |
| ✅ | language – switch the language to English and back | 5.6 s |  |
| ✅ | reminders – open the reminders | 3.7 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 7.4 s |  |
| ✅ | practice-tasks – test mode: create and edit a task with points, leave and re-enter, reset the sample data | 81.1 s |  |
| ✅ | practice-preparation – test mode: a preparation with tasks becomes the lesson, a second lesson the same day, marks (OP-58 to 60) | 33.6 s |  |
| ✅ | practice-lesson-flow – test mode, phase 3: a lesson through '+ Stunde', its history, a pause, a correction | 96.5 s |  |
| ✅ | practice-testmode-leave – test mode, phase 3: leaving test mode closes an open lesson window, the real data stays as it was | 8.6 s |  |
| ✅ | practice-testmode-more – test mode: leaving it closes the windows of "More", dialogs and late picks, the real data stays as it was | 10.0 s |  |
| ✅ | practice-student-days – test mode: the student's practice days on the card, the switch on the coupling page | 9.1 s |  |
| ✅ | practice-private-note – test mode: a note 'Nur für mich' is kept from sharing | 206.8 s |  |
| ✅ | plan-save – plan the next lesson of a student | 5.6 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 10.4 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 7.1 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 6.3 s |  |
| ✅ | tasks-note-elsewhere – a note changed on another device while it is open here stays | 25.1 s |  |
| ✅ | lesson-elsewhere – a lesson moved on another device while its times are changed here | 5.7 s |  |
| ✅ | event-finish-elsewhere – an event deleted on another device while its page asks whether to finish it | 4.7 s |  |
| ✅ | forms-elsewhere – an event, an activity and a reminder changed on another device while their window is open | 14.2 s |  |
| ✅ | group-who-has-it – a group's note from before somebody joined: its window counts who has it, a new note is for all | 9.2 s |  |
| ✅ | tasks-done-edited – a task of an earlier lesson: its hint is changed and it is ticked off in one go, both are saved | 5.2 s |  |
| ✅ | tasks-enter – tasks of a coupled student with the keyboard: title, hints, next task | 11.0 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 27.8 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 28.0 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 5.8 s |  |
| ✅ | booklet-sheet – practice book sheet: QR code of a coupled student, ending asks first | 8.5 s |  |
| ✅ | booklet-questions – practice book: the student's questions on the lesson's card, "Gelesen" takes them away; link copied is said | 14.9 s |  |
| ✅ | booklet-devices – practice book sheet: how many devices have the booklet, where it was removed, the last feedback | 10.1 s |  |
| ✅ | plan-tasks – coupled: plan as tasks, then tasks from it with one block kept private | 7.4 s |  |
| ✅ | plan-tasks-edit – coupled: covered blocks into the tasks editor before saving | 3.6 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 4.0 s |  |
| ✅ | piece-new – add a piece for a student | 7.0 s |  |
| ✅ | date-calendar – the calendar of a date field is on the screen as a whole | 6.1 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 4.2 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 7.9 s |  |
| ✅ | together – two individual lessons of a student kept together | 10.4 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 7.8 s |  |
| ✅ | reminder-new – add a reminder | 4.5 s |  |
| ✅ | reminders-many – more reminders at once than the screen holds | 3.9 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 8.0 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 17.4 s |  |
| ✅ | loan-return – return sheet music from the student's page | 7.2 s |  |
| ✅ | more-pages – birthdays and data pages open | 3.8 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 3.4 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 2.8 s |  |

103 of 103 cases passed.

### wide (1000x660), restart
- platform: macOS Sequoia (15.8) (cocoa), Qt 6.8.3
- window: 1000 × 656

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 29.1 s |  |

1 of 1 cases passed.

