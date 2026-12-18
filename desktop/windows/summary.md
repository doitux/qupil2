## windows

### phone (390x844), first
- platform: Windows Server 2022 Version 21H2 (windows), Qt 6.8.3
- window: 390 × 749

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.3 s |  |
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
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 7.5 s |  |
| ✅ | text-menu-narrow – finger: the menu fits the window, wiping the bar shows the rest | 8.9 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 5.9 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 9.0 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 20.3 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 6.6 s |  |
| ✅ | dialogs-all – every editor sheet is in the keyboard test | 1.3 s |  |
| ✅ | dialogs-prepare – sample data for the editors | 1.6 s |  |
| ✅ | dialogs-note – NoteEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 24.2 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-plan – NoteEditor (editPlan) with the keyboard: Save and the cursor stay in view, no jumping | 24.2 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-tasks – TaskEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 26.0 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-plan-finish – PlanFinish (start) with the keyboard: Save and the cursor stay in view, no jumping | 20.8 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-plan-from-note – PlanFinish (startFromNote) with the keyboard: Save and the cursor stay in view, no jumping | 20.8 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-booklet – BookletSheet (show) with the keyboard: Save and the cursor stay in view, no jumping | 24.2 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-piece – PieceEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 26.0 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-student – NewStudent (start) with the keyboard: Save and the cursor stay in view, no jumping | 26.0 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-lesson – LessonEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 26.0 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-activity – ActivityEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 24.2 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-reminder – ReminderEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 24.2 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-event – EventEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 25.5 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-external – ExternalEditor (start) with the keyboard: Save and the cursor stay in view, no jumping | 25.5 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-ready-pieces – ReadyPiecesPicker (start) with the keyboard: Save and the cursor stay in view, no jumping | 20.4 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-library – LibraryItemEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 25.5 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-pairing – PairingSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 20.5 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-day-overview – DayOverviewSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 20.4 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-csv-import – CsvImportSheet (picked) with the keyboard: Save and the cursor stay in view, no jumping | 20.4 s | The window cannot be 844×390 here (it stays 844×560): that size left out.  |
| ✅ | dialogs-cleanup – the editors' sample data goes again | 1.7 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 15.5 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 13.0 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 46.6 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 9.6 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 7.0 s |  |
| ✅ | student-search – search a student, open and close the student page | 7.0 s |  |
| ✅ | student-new – add a student | 5.1 s |  |
| ✅ | student-archive-delete – archive and delete: checked archive; a coupled student stays while the link cannot go | 9.8 s |  |
| ✅ | takeover-backup-fails – restore with a failing safety backup: nothing replaced, the app stays usable | 4.6 s |  |
| ✅ | takeover-archive-only – restore over data with archive entries only: backed up first, then replaced | 4.9 s |  |
| ✅ | takeover-closed-data – restore over data that is not open (data only in the WAL): its files are kept | 3.6 s |  |
| ✅ | event-open – open an event and go back | 3.9 s |  |
| ✅ | metronome – start and stop the metronome | 3.2 s | no sound: Konnte die Soundkarte nicht initialisieren. |
| ✅ | appearance – switch to dark and back to light | 4.5 s |  |
| ✅ | language – switch the language to English and back | 6.4 s |  |
| ✅ | reminders – open the reminders | 4.7 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 6.9 s |  |
| ❌ | practice-tasks – test mode: create and edit a task with points, leave and re-enter, reset the sample data | 62.2 s | step 154: see "^Weniger wichtig$" |
| ❌ | plan-save – plan the next lesson of a student | 9.6 s | step 2: tab "Schüler" |
| ❌ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 9.6 s | step 2: tab "Schüler" |
| ❌ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 9.6 s | step 2: tab "Schüler" |
| ❌ | note-share – share a note as a message (homework for a student without the app) | 9.6 s | step 2: tab "Schüler" |
| ❌ | tasks-enter – tasks of a coupled student with the keyboard: title, hints, next task | 9.6 s | step 2: tab "Stundenplan" |
| ❌ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 9.6 s | step 2: tab "Stundenplan" |
| ❌ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 9.6 s | step 2: tab "Stundenplan" |
| ❌ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 9.7 s | step 2: tab "Schüler" |
| ❌ | booklet-sheet – practice book sheet: QR code of a coupled student, ending asks first | 9.6 s | step 2: see "^Koppeln$" |
| ❌ | booklet-questions – practice book: the student's questions on the lesson's card, "Gelesen" takes them away; link copied is said | 9.7 s | step 2: tab "Schüler" |
| ✅ | booklet-devices – practice book sheet: how many devices have the booklet, where it was removed, the last feedback | 10.2 s |  |
| ✅ | plan-tasks – coupled: plan as tasks, then tasks from it with one block kept private | 8.0 s |  |
| ✅ | plan-tasks-edit – coupled: covered blocks into the tasks editor before saving | 3.4 s |  |
| ❌ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 9.3 s | step 1: tab "Stundenplan" |
| ❌ | piece-new – add a piece for a student | 9.5 s | step 2: tab "Schüler" |
| ❌ | date-calendar – the calendar of a date field is on the screen as a whole | 9.3 s | step 1: tab "Schüler" |
| ❌ | lesson-new – add a lesson from the schedule | 9.5 s | step 2: tap "^Neu$" |
| ❌ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 9.5 s | step 2: tap "^Neu$" |
| ❌ | together – two individual lessons of a student kept together | 9.9 s | step 3: tab "Schüler" |
| ❌ | together-new – new lesson for a student who has one: kept together | 9.5 s | step 2: tap "^Neu$" |
| ❌ | reminder-new – add a reminder | 9.5 s | step 2: tab "Mehr" |
| ❌ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 9.3 s | step 1: tab "Stundenplan" |
| ❌ | lesson-reminder – reminders for one lesson | 9.8 s | step 3: tap "Streicherensemble" |
| ❌ | loan-return – return sheet music from the student's page | 9.8 s | step 3: tab "Schüler" |
| ❌ | more-pages – birthdays and data pages open | 9.3 s | step 1: tab "Mehr" |
| ❌ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 9.3 s | step 1: tab "Mehr" |
| ❌ | restart-prepare – an unsaved note when Qupil quits | 9.5 s | step 2: tap "^Notiz$" |

60 of 85 cases passed.

### phone (390x844), restart
- platform: Windows Server 2022 Version 21H2 (windows), Qt 6.8.3
- window: 390 × 749

| | Case | Time | Failure / note |
|---|---|---|---|
| ❌ | restart-draft – after a restart the unsaved note is in the editor again | 8.8 s | step 1: see "^Notiz speichern$" |

0 of 1 cases passed.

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
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 7.0 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 5.8 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 13.2 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 8.1 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 12.9 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 10.8 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 7.6 s |  |
| ✅ | text-menu-narrow – finger: the menu fits the window, wiping the bar shows the rest | 8.9 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 5.9 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 9.0 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 20.0 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 6.6 s |  |
| ✅ | dialogs-all – every editor sheet is in the keyboard test | 1.3 s |  |
| ✅ | dialogs-prepare – sample data for the editors | 1.6 s |  |
| ✅ | dialogs-note – NoteEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.0 s |  |
| ✅ | dialogs-plan – NoteEditor (editPlan) with the keyboard: Save and the cursor stay in view, no jumping | 9.0 s |  |
| ✅ | dialogs-tasks – TaskEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-plan-finish – PlanFinish (start) with the keyboard: Save and the cursor stay in view, no jumping | 7.3 s |  |
| ✅ | dialogs-plan-from-note – PlanFinish (startFromNote) with the keyboard: Save and the cursor stay in view, no jumping | 7.3 s |  |
| ✅ | dialogs-booklet – BookletSheet (show) with the keyboard: Save and the cursor stay in view, no jumping | 9.0 s |  |
| ✅ | dialogs-piece – PieceEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-student – NewStudent (start) with the keyboard: Save and the cursor stay in view, no jumping | 10.0 s |  |
| ✅ | dialogs-lesson – LessonEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 10.0 s |  |
| ✅ | dialogs-activity – ActivityEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.0 s |  |
| ✅ | dialogs-reminder – ReminderEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.0 s |  |
| ✅ | dialogs-event – EventEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-external – ExternalEditor (start) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-ready-pieces – ReadyPiecesPicker (start) with the keyboard: Save and the cursor stay in view, no jumping | 7.4 s |  |
| ✅ | dialogs-library – LibraryItemEditor (edit) with the keyboard: Save and the cursor stay in view, no jumping | 9.9 s |  |
| ✅ | dialogs-pairing – PairingSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 7.4 s |  |
| ✅ | dialogs-day-overview – DayOverviewSheet (start) with the keyboard: Save and the cursor stay in view, no jumping | 7.3 s |  |
| ✅ | dialogs-csv-import – CsvImportSheet (picked) with the keyboard: Save and the cursor stay in view, no jumping | 7.3 s |  |
| ✅ | dialogs-cleanup – the editors' sample data goes again | 2.0 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 15.4 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 12.9 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 46.5 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 9.7 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 7.0 s |  |
| ✅ | student-search – search a student, open and close the student page | 6.7 s |  |
| ✅ | student-new – add a student | 5.1 s |  |
| ✅ | student-archive-delete – archive and delete: checked archive; a coupled student stays while the link cannot go | 9.9 s |  |
| ✅ | takeover-backup-fails – restore with a failing safety backup: nothing replaced, the app stays usable | 4.7 s |  |
| ✅ | takeover-archive-only – restore over data with archive entries only: backed up first, then replaced | 4.9 s |  |
| ✅ | takeover-closed-data – restore over data that is not open (data only in the WAL): its files are kept | 3.6 s |  |
| ✅ | event-open – open an event and go back | 3.9 s |  |
| ✅ | metronome – start and stop the metronome | 3.1 s | no sound: Konnte die Soundkarte nicht initialisieren. |
| ✅ | appearance – switch to dark and back to light | 4.6 s |  |
| ✅ | language – switch the language to English and back | 6.4 s |  |
| ✅ | reminders – open the reminders | 4.8 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 7.1 s |  |
| ✅ | practice-tasks – test mode: create and edit a task with points, leave and re-enter, reset the sample data | 70.8 s |  |
| ✅ | plan-save – plan the next lesson of a student | 6.2 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 9.2 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 6.9 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 6.1 s |  |
| ✅ | tasks-enter – tasks of a coupled student with the keyboard: title, hints, next task | 10.6 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 24.3 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 23.3 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 5.9 s |  |
| ✅ | booklet-sheet – practice book sheet: QR code of a coupled student, ending asks first | 7.9 s |  |
| ✅ | booklet-questions – practice book: the student's questions on the lesson's card, "Gelesen" takes them away; link copied is said | 13.7 s |  |
| ✅ | booklet-devices – practice book sheet: how many devices have the booklet, where it was removed, the last feedback | 10.4 s |  |
| ✅ | plan-tasks – coupled: plan as tasks, then tasks from it with one block kept private | 8.1 s |  |
| ✅ | plan-tasks-edit – coupled: covered blocks into the tasks editor before saving | 3.4 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 4.6 s |  |
| ✅ | piece-new – add a piece for a student | 5.9 s |  |
| ✅ | date-calendar – the calendar of a date field is on the screen as a whole | 6.4 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 4.6 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 8.2 s |  |
| ✅ | together – two individual lessons of a student kept together | 10.9 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 7.5 s |  |
| ✅ | reminder-new – add a reminder | 4.2 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 10.1 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 19.5 s |  |
| ✅ | loan-return – return sheet music from the student's page | 7.5 s |  |
| ✅ | more-pages – birthdays and data pages open | 3.9 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 4.6 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 2.7 s |  |

85 of 85 cases passed.

### wide (1000x660), restart
- platform: Windows Server 2022 Version 21H2 (windows), Qt 6.8.3
- window: 1000 × 660

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 23.0 s |  |

1 of 1 cases passed.

