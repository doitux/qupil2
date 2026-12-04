# Android test run 102 (6cdb034)

- device: Android SDK built for x86_64, Android 13, 1080x2400, 420 dpi
- date on the device: Tue Dec  1 14:20:00 CET 2026

## Qupil's own UI test (inside the app) and its restart half

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.6 s |  |
| ✅ | pages – every page opens | 7.3 s |  |
| ✅ | today – today with the running lesson, switching days | 2.5 s |  |
| ✅ | note-save – write and save a note for the running lesson | 6.5 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 6.1 s |  |
| ✅ | keyboard-smooth – the keyboard comes in an open editor: the editor makes room smoothly | 15.7 s | No on-screen keyboard came: not measured.  |
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 9.6 s |  |
| ✅ | student-search – search a student, open and close the student page | 7.6 s |  |
| ✅ | student-new – add a student | 9.9 s |  |

9 of 9 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.6 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 11.3 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 6.0 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 5.4 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 12.8 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 7.1 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 12.4 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.7 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 10.4 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 7.1 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 5.6 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 14.9 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 25.3 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 6.2 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.6 s |  |
| ✅ | event-open – open an event and go back | 3.0 s |  |
| ✅ | metronome – start and stop the metronome | 3.9 s |  |
| ✅ | appearance – switch to dark and back to light | 3.5 s |  |
| ✅ | language – switch the language to English and back | 4.9 s |  |
| ✅ | reminders – open the reminders | 3.2 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 5.9 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.7 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 17.5 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 14.1 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 64.5 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 11.8 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 6.5 s |  |
| ✅ | plan-save – plan the next lesson of a student | 10.8 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 11.1 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 8.7 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 8.1 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 29.1 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 31.6 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 7.9 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 3.4 s |  |
| ✅ | piece-new – add a piece for a student | 14.7 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 3.6 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 6.4 s |  |
| ✅ | together – two individual lessons of a student kept together | 11.3 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 9.2 s |  |
| ✅ | reminder-new – add a reminder | 7.0 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 10.0 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 26.3 s |  |
| ✅ | loan-return – return sheet music from the student's page | 8.9 s |  |
| ✅ | more-pages – birthdays and data pages open | 3.2 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 2.9 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 5.2 s |  |

26 of 26 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 3.4 s |  |

1 of 1 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.7 s |  |
| ✅ | reset – reset Qupil on this device, then restore the data from before | 8.1 s |  |
| ✅ | update-hint – changes from a newer Qupil: More asks for an update | 2.3 s |  |

3 of 3 cases passed.


## Start with sample data

- screenshot `shots/01-start-today.png`
- process: `2259`
- top: `topResumedActivity=ActivityRecord{3f8b4e u0 de.qupil.app/.QupilActivity} t13}`

```
14:33:57.914  2259  2277 I Qupil   : main: window visible 1, exposed 0
14:33:57.959  2259  2281 I Qupil   : main: graphics ready
14:33:58.255  2259  2277 I Qupil   : main: event loop
14:33:58.279  2259  2277 I Qupil   : main: sample data loaded
14:33:58.346  2259  2277 I Qupil   : main: first frame
14:33:58.346  2259  2277 I Qupil   : activity: content ready
14:33:58.368  2259  2259 I Qupil   : activity: focus true
14:33:58.568  2259  2277 I Qupil   : main: application state 4
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is QQuickPopupItem(0x7c65bac96f60), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is ProgressBar_QMLTYPE_342(0x7c664ac18ef0), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is QQuickPopupItem(0x7c65bac96db0), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is QQuickPopupItem(0x7c65bac97fe0), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is QQuickPopupItem(0x7c65bac99c00), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is QQuickPopupItem(0x7c65bac9af50), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is QQuickPopupItem(0x7c65bac9d890), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is QQuickPopupItem(0x7c65bac9e610), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is QQuickPopupItem(0x7c65bacdb810), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is StackView_QMLTYPE_83(0x7c664ac94550), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is QQuickPopupItem(0x7c65bacde1e0), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is QQuickPopupItem(0x7c65bacddb50), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is ScrollIndicator_QMLTYPE_11(0x7c664ac96950), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is QQuickPopupItem(0x7c65bacdfc50), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is ScrollBar_QMLTYPE_50(0x7c664ac9f830), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
14:34:03.872  2259  2259 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:03.872  2259  2259 W default : (Parent is QQuickPopupItem(0x7c65bacdda00), parent's thread is QThread(0x7c65aabf1350), current thread is QThread(0x7c65aac2f330)
```


## To the background and back (process stays)

- screenshot `shots/02-home-screen.png`
- screenshot `shots/03-back.png`
- process: `2259`
- top: `topResumedActivity=ActivityRecord{3f8b4e u0 de.qupil.app/.QupilActivity} t13}`

```
14:34:05.902  2259  2277 I Qupil   : main: application state 2
14:34:05.917  2259  2259 I Qupil   : activity: focus false
14:34:05.969  2259  2259 I Qupil   : activity: stop
14:34:05.970  2259  2277 I Qupil   : main: application state 0
14:34:11.168  2259  2259 I Qupil   : activity: start
14:34:11.169  2259  2259 I Qupil   : activity: resume, content ready true
14:34:11.205  2259  2259 I Qupil   : activity: focus true
14:34:11.328  2259  2277 I Qupil   : main: application state 4
```


## Android ends Qupil in the background, then back

- process after ending: `` (was 2259)
- screenshot `shots/04-after-process-end.png`
- process: `2439`
- top: `topResumedActivity=ActivityRecord{7899a56 u0 de.qupil.app/.QupilActivity} t13}`

```
14:34:23.665  2439  2439 I Qupil   : activity: focus true
14:34:23.748  2439  2457 I Qupil   : main: application state 4
14:34:28.068  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.068  2439  2439 W default : (Parent is QQuickPopupItem(0x7c65bac8ee90), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.068  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.068  2439  2439 W default : (Parent is ProgressBar_QMLTYPE_349(0x7c664ac197f0), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.068  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.068  2439  2439 W default : (Parent is QQuickPopupItem(0x7c65bac8f340), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is QQuickPopupItem(0x7c65bac90fc0), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is QQuickPopupItem(0x7c65bac92f40), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is QQuickPopupItem(0x7c65bac942c0), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is QQuickPopupItem(0x7c65bac96000), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is QQuickPopupItem(0x7c65bac964b0), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is QQuickPopupItem(0x7c65bacaf4a0), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is StackView_QMLTYPE_228(0x7c664ac46370), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is QQuickPopupItem(0x7c65bacb1d80), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is QQuickPopupItem(0x7c65bacb0fa0), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is ScrollIndicator_QMLTYPE_33(0x7c664ac4ac90), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is QQuickPopupItem(0x7c65bacb3a30), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is ScrollBar_QMLTYPE_48(0x7c664ac559d0), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is QQuickPopupItem(0x7c65bacb0dc0), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is CheckBox_QMLTYPE_206(0x7c664ac9bc90), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is CheckBox_QMLTYPE_206(0x7c664acc9e90), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
14:34:28.069  2439  2439 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:28.069  2439  2439 W default : (Parent is CheckBox_QMLTYPE_206(0x7c664accf650), parent's thread is QThread(0x7c65aabf1770), current thread is QThread(0x7c65aac3afd0)
```


## Draft: typing in the note editor, Android ends Qupil, back

- tapped `^OK$` at 910 1579
- tapped `^Notiz$` at 312 1768
- tapped `^Notiz$`, `^Notiz speichern$` is there
- screenshot `shots/05-editor-typing.png`
- screenshot `shots/06-draft-back.png`
- the draft is back in the editor
- process: `2664`
- top: `topResumedActivity=ActivityRecord{70ec2c8 u0 de.qupil.app/.QupilActivity} t13}`

```
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad15010), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad14b90), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad155b0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad19db0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad18f10), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad18610), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad18df0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1d950), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1ac50), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.553  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.553  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1b9d0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1d4d0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1a350), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1b0d0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1c1b0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1baf0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1e250), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1e490), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is CheckBox_QMLTYPE_106(0x7c664ad213d0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is CheckBox_QMLTYPE_106(0x7c664acf1130), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is CheckBox_QMLTYPE_106(0x7c664ad2c8f0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
```

- screenshot `shots/07-editor-left.png`
- process: `2664`
- top: `topResumedActivity=ActivityRecord{319f891 u0 com.android.fakesystemapp/.launcher.EmptyHomeActivity} t14}`

```
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad19db0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad18f10), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad18610), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad18df0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1d950), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.552  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.552  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1ac50), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.553  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.553  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1b9d0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1d4d0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1a350), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1b0d0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1c1b0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1baf0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1e250), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is AbstractButton_QMLTYPE_13_QML_55(0x7c664ad1e490), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is CheckBox_QMLTYPE_106(0x7c664ad213d0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is CheckBox_QMLTYPE_106(0x7c664acf1130), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:04.554  2664  2664 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:04.554  2664  2664 W default : (Parent is CheckBox_QMLTYPE_106(0x7c664ad2c8f0), parent's thread is QThread(0x7c65aabf13d0), current thread is QThread(0x7c65aac46610)
14:35:08.695  2664  2682 I Qupil   : main: application state 2
14:35:08.779  2664  2664 I Qupil   : activity: focus false
14:35:08.788  2664  2682 I default : Draft note: kept, 230 characters
14:35:08.819  2664  2664 I Qupil   : activity: stop
14:35:08.819  2664  2682 I Qupil   : main: application state 0
14:35:08.821  2664  2682 I default : Draft note: kept, 230 characters
```


## Dark mode switched on while Qupil runs

- screenshot `shots/08-dark-runtime.png`
- screenshot `shots/09-dark-back.png`
- process: `2664`
- top: `topResumedActivity=ActivityRecord{70ec2c8 u0 de.qupil.app/.QupilActivity} t13}`

```
14:35:24.280  2664  2664 I Qupil   : activity: start
14:35:24.280  2664  2664 I Qupil   : activity: resume, content ready true
14:35:24.305  2664  2664 I Qupil   : activity: focus true
14:35:24.313  2664  2686 W default : makeCurrent(): no EGLSurface, likely Surface destroyed by Android.
14:35:24.313  2664  2686 W default : QRhiGles2: Failed to make context current. Expect bad things to happen.
14:35:24.313  2664  2686 W default : Failed to start frame
14:35:24.313  2664  2682 I Qupil   : main: application state 4
```


## Fresh start in dark mode

- screenshot `shots/10-dark-start.png`
- screenshot `shots/11-light-again.png`
- process: `2870`
- top: `topResumedActivity=ActivityRecord{139fb77 u0 de.qupil.app/.QupilActivity} t15}`

```
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad156d0), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad172f0), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad18bb0), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad18cd0), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad19ed0), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad18df0), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad19390), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad1c630), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad1d050), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad1b8b0), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad1c990), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad1ad70), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad1ae90), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad1c090), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad1eb50), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad20ad0), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is AbstractButton_QMLTYPE_16_QML_90(0x7c664ad21070), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is CheckBox_QMLTYPE_124(0x7c664ad04f90), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is CheckBox_QMLTYPE_124(0x7c664aceff30), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
14:35:37.092  2870  2870 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.092  2870  2870 W default : (Parent is CheckBox_QMLTYPE_124(0x7c664ad2d790), parent's thread is QThread(0x7c65aabf1710), current thread is QThread(0x7c65aac45ed0)
```


## Landscape

- screenshot `shots/12-landscape.png`
- screenshot `shots/13-portrait-again.png`
- process: `2870`
- top: `topResumedActivity=ActivityRecord{139fb77 u0 de.qupil.app/.QupilActivity} t15}`

```
```


## Light chosen in Qupil (not the system's), then a new start

- tapped `^OK$` at 910 1579
- tapped `^Mehr$` at 962 2258
- tapped `^Mehr$` at 962 2258
- tapped `^Mehr$`, `^Einstellungen$` is there
- tapped `^Einstellungen$` at 968 290
- tapped `^Einstellungen$`, `^Darstellung` is there
- tapped `^Darstellung` at 539 975
- tapped `^Darstellung`, `^Hell$` is there
- tapped `^Hell$` at 552 700
- screenshot `shots/14-light-chosen.png`
- Qupil starts with its own light mode
- screenshot `shots/15-light-start.png`
- process: `3350`
- top: `topResumedActivity=ActivityRecord{b87cc17 u0 de.qupil.app/.QupilActivity} t17}`

```
14:36:45.904  3350  3350 I Qupil   : activity: focus true
14:36:45.989  3350  3369 I Qupil   : main: application state 4
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is QQuickPopupItem(0x7c65bac8f4c0), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is ProgressBar_QMLTYPE_201(0x7c664ac17630), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is QQuickPopupItem(0x7c65bac8ee30), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is QQuickPopupItem(0x7c65bac90de0), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is QQuickPopupItem(0x7c65bac92ac0), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is QQuickPopupItem(0x7c65bac93ff0), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is QQuickPopupItem(0x7c65bac95d60), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is QQuickPopupItem(0x7c65bac96810), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is QQuickPopupItem(0x7c65bacaf980), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is StackView_QMLTYPE_61(0x7c664ac48770), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is QQuickPopupItem(0x7c65bacb1900), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is QQuickPopupItem(0x7c65bacb1030), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.520  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.520  3350  3350 W default : (Parent is ScrollIndicator_QMLTYPE_41(0x7c664ac4cf70), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.521  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.521  3350  3350 W default : (Parent is QQuickPopupItem(0x7c65bacb37c0), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.521  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.521  3350  3350 W default : (Parent is ScrollBar_QMLTYPE_30(0x7c664ac57710), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.521  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.521  3350  3350 W default : (Parent is QQuickPopupItem(0x7c65bacb16f0), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.521  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.521  3350  3350 W default : (Parent is CheckBox_QMLTYPE_85(0x7c664ac9a190), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.521  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.521  3350  3350 W default : (Parent is CheckBox_QMLTYPE_85(0x7c664accb750), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
14:36:50.521  3350  3350 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:50.521  3350  3350 W default : (Parent is CheckBox_QMLTYPE_85(0x7c664acce0f0), parent's thread is QThread(0x7c65aabe70b0), current thread is QThread(0x7c65aac3b4b0)
```

- tapped `^OK$` at 910 1579
- tapped `^Mehr$` at 962 2258
- tapped `^Mehr$`, `^Einstellungen$` is there
- tapped `^Einstellungen$` at 968 290
- tapped `^Einstellungen$`, `^Darstellung` is there
- tapped `^Darstellung` at 539 975
- tapped `^Darstellung`, `^System$` is there
- tapped `^System$` at 280 700

## Selecting words by touch in the note editor


### Selecting text by touch (note editor)

- window offset: 0, 128 ("Fett" at 110 2112 on the screen, Qupil logged 110 1984)
- screenshot `shots/16-select-start.png`
- screenshot `shots/17-select-1-double-tap.png`
- screenshot `shots/18-select-3-bold.png`
- screenshot `shots/19-select-5-long-press.png`
- screenshot `shots/20-select-8-word.png`
- screenshot `shots/21-select-9-phrase.png`
- screenshot `shots/22-select-13-colour.png`
- screenshot `shots/23-select-17-paste-menu.png`
- screenshot `shots/24-select-18-pasted.png`
- screenshot `shots/25-select-19-wipe.png`
| | Scenario | Expected | Got |
|---|---|---|---|
| ✅ | 0 first long press of the tool | `Bogeneinteilung` | `Bogeneinteilung` |
| ✅ | 1 double tap on a word, line 1 | `Tonleitern` | `Tonleitern` |
| ✅ | 2 menu after the double tap | `Ausschneiden, Kopieren, Alles auswählen` | `Ausschneiden, Kopieren, Einsetzen, Alles auswählen` |
| ✅ | 2 menu after the double tap: no system menu | `` | `` |
| ✅ | 3 "B" with the first tap | `\*\*Tonleitern\*\*` | `**Tonleitern** G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogenei` |
| ✅ | 4 a tap behind the text ends the selection | `` | `` |
| ✅ | 4 menu closed | `` | `` |
| ✅ | 4 menu closed: no system menu | `` | `` |
| ✅ | 4 the text itself unchanged | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im Mittelteil` | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im Mittelteil` |
| ✅ | 5 long press on a word, line 2 | `Metronom` | `Metronom` |
| ✅ | 6 menu after the long press | `Ausschneiden, Kopieren, Alles auswählen` | `Ausschneiden, Kopieren, Einsetzen, Alles auswählen` |
| ✅ | 6 menu after the long press: no system menu | `` | `` |
| ✅ | 7 "I" on it | `\*Metronom\*` | `**Tonleitern** G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogen` |
| ✅ | 8 double tap on "G-Dur" | `G-Dur` | `G-Dur` |
| ✅ | 9 end handle dragged to "D-Dur" | `G-Dur und D-Dur` | `G-Dur und D-Dur` |
| ✅ | 10 menu again after the handle | `Ausschneiden, Kopieren, Alles auswählen` | `Ausschneiden, Kopieren, Einsetzen, Alles auswählen` |
| ✅ | 10 menu again after the handle: no system menu | `` | `` |
| ✅ | 11 "U" on the phrase | `\+\+G-Dur und D-Dur\+\+` | `**Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: B` |
| ✅ | 12 double tap on a word, line 3 | `Mittelteil` | `Mittelteil` |
| ✅ | 13 colour on it | `==Mittelteil==` | `**Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: B` |
| ✅ | 13 the text itself unchanged | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im Mittelteil` | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im Mittelteil` |
| ✅ | 15 long press on "Etüde" | `Etüde` | `Etüde` |
| ✅ | 16 "Kopieren" closes the menu | `` | `` |
| ✅ | 16 "Kopieren" closes the menu: no system menu | `` | `` |
| ✅ | 17 a tap on the cursor: menu | `Auswählen, Einsetzen, Alles auswählen` | `Auswählen, Einsetzen, Alles auswählen` |
| ✅ | 17 a tap on the cursor: menu: no system menu | `` | `` |
| ✅ | 18 "Einsetzen" puts it at the end | `Etüde(==)?$` | `**Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: B` |
| ✅ | 18 the text: what was pasted at the end, nothing else changed | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im MittelteilEtüde` | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im MittelteilEtüde` |
| ✅ | 19 a quick wipe over the text selects nothing | `` | `` |
| ✅ | 19 the text after the wipe unchanged | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im MittelteilEtüde` | `Tonleitern G-Dur und D-Dur langsam üben / Etüde Nr. 3 bis Takt 16 mit Metronom / Vortragsstück: Bogeneinteilung im MittelteilEtüde` |

30 of 30 touch checks as expected.

Markup at the end: `**Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogeneinteilung im ==Mittelteil==Etüde`
- double tap: 168 ms for both;double tap: 169 ms for both;double tap: 171 ms for both;
- process: `3618`
- top: `topResumedActivity=ActivityRecord{6be40d9 u0 de.qupil.app/.QupilActivity} t18}`

```
14:38:30.272  3618  3637 I default : select: sel 111 121 Mittelteil
14:38:30.272  3618  3637 I default : select: cursor 121
14:38:30.275  3618  3637 I default : select: menu Ausschneiden, Kopieren, Einsetzen, Alles auswählen
14:38:30.276  3618  3637 I default : select: button Ausschneiden 69.1 193.0
14:38:30.276  3618  3637 I default : select: button Kopieren 175.2 193.0
14:38:30.277  3618  3637 I default : select: button Einsetzen 266.8 193.0
14:38:30.278  3618  3637 I default : select: handle start 288.2 232.0
14:38:30.279  3618  3637 I default : select: handle end 351.7 266.0
14:38:31.274  3618  3637 I default : select: menu 
14:38:31.278  3618  3637 I default : select: markup **Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogeneinteilung im ==Mittelteil==
14:38:34.872  3618  3637 I default : select: sel 121 121 
14:38:34.878  3618  3637 I default : select: handle start -
14:38:34.879  3618  3637 I default : select: handle end -
14:38:37.479  3618  3637 I default : select: sel 40 45 Etüde
14:38:37.479  3618  3637 I default : select: cursor 45
14:38:37.487  3618  3637 I default : select: menu Ausschneiden, Kopieren, Einsetzen, Alles auswählen
14:38:37.488  3618  3637 I default : select: button Ausschneiden 69.1 161.0
14:38:37.489  3618  3637 I default : select: button Kopieren 52.9 161.0
14:38:37.490  3618  3637 I default : select: button Einsetzen 55.7 161.0
14:38:37.492  3618  3637 I default : select: handle start 38.0 200.0
14:38:37.493  3618  3637 I default : select: handle end 80.5 234.0
14:38:37.691  3618  3637 I default : select: button Kopieren 175.2 161.0
14:38:37.695  3618  3637 I default : select: button Einsetzen 266.8 161.0
14:38:39.084  3618  3637 I default : select: menu 
14:38:42.472  3618  3637 I default : select: sel 121 121 
14:38:42.472  3618  3637 I default : select: cursor 121
14:38:42.478  3618  3637 I default : select: handle start -
14:38:42.479  3618  3637 I default : select: handle end -
14:38:43.675  3618  3637 I default : select: menu Auswählen, Einsetzen, Alles auswählen
14:38:43.677  3618  3637 I default : select: button Einsetzen 221.1 207.0
14:38:43.678  3618  3637 I default : select: button Auswählen 122.8 207.0
14:38:49.270  3618  3637 I default : select: word Mittelteil 38.0 259.0 102.5 279.0
14:38:49.272  3618  3637 I default : select: sel 126 126 
14:38:49.272  3618  3637 I default : select: cursor 126
14:38:49.275  3618  3637 I default : select: menu 
14:38:49.279  3618  3637 I default : select: markup **Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogeneinteilung im ==Mittelteil==Etüde
14:38:53.882  3618  3637 I default : select: sel 107 107 
14:38:53.883  3618  3637 I default : select: cursor 107
14:38:57.274  3618  3637 I default : select: sel 122 122 
14:38:57.274  3618  3637 I default : select: cursor 122
```


## Crashes and hangs during the whole run

- none

Result: all steps ran
