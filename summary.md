# Android test run 103 (739550a)

- device: Android SDK built for x86_64, Android 13, 1080x2400, 420 dpi
- date on the device: Tue Dec  8 14:20:00 CET 2026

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
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 9.5 s |  |
| ✅ | student-search – search a student, open and close the student page | 7.5 s |  |
| ✅ | student-new – add a student | 10.0 s |  |

9 of 9 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.5 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 11.3 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 5.9 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 5.3 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 12.8 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 7.2 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 12.3 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.5 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 10.4 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 7.1 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 5.7 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 15.0 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 25.2 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 6.2 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.5 s |  |
| ✅ | event-open – open an event and go back | 3.2 s |  |
| ✅ | metronome – start and stop the metronome | 3.9 s |  |
| ✅ | appearance – switch to dark and back to light | 4.0 s |  |
| ✅ | language – switch the language to English and back | 4.9 s |  |
| ✅ | reminders – open the reminders | 3.3 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 6.0 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.5 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 17.5 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 14.0 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 64.2 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 11.8 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 6.6 s |  |
| ✅ | plan-save – plan the next lesson of a student | 10.7 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 11.0 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 8.7 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 8.1 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 29.1 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 31.5 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 7.8 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 3.4 s |  |
| ✅ | piece-new – add a piece for a student | 14.7 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 3.6 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 6.4 s |  |
| ✅ | together – two individual lessons of a student kept together | 11.3 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 9.1 s |  |
| ✅ | reminder-new – add a reminder | 7.1 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 10.0 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 26.1 s |  |
| ✅ | loan-return – return sheet music from the student's page | 8.8 s |  |
| ✅ | more-pages – birthdays and data pages open | 3.2 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 2.8 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 5.2 s |  |

26 of 26 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 3.3 s |  |

1 of 1 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.5 s |  |
| ✅ | reset – reset Qupil on this device, then restore the data from before | 8.4 s |  |
| ✅ | update-hint – changes from a newer Qupil: More asks for an update | 2.3 s |  |

3 of 3 cases passed.


## Start with sample data

- screenshot `shots/01-start-today.png`
- process: `2251`
- top: `topResumedActivity=ActivityRecord{2a65fb8 u0 de.qupil.app/.QupilActivity} t13}`

```
14:34:00.292  2251  2269 I Qupil   : main: window visible 1, exposed 0
14:34:00.362  2251  2273 I Qupil   : main: graphics ready
14:34:00.612  2251  2269 I Qupil   : main: event loop
14:34:00.636  2251  2269 I Qupil   : main: sample data loaded
14:34:00.712  2251  2269 I Qupil   : main: first frame
14:34:00.712  2251  2269 I Qupil   : activity: content ready
14:34:00.737  2251  2251 I Qupil   : activity: focus true
14:34:00.951  2251  2269 I Qupil   : main: application state 4
14:34:06.288  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.288  2251  2251 W default : (Parent is QQuickPopupItem(0x7a047c9618d0), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.289  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.289  2251  2251 W default : (Parent is ProgressBar_QMLTYPE_68(0x7a050c8ef830), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.290  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.290  2251  2251 W default : (Parent is QQuickPopupItem(0x7a047c8ff230), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.290  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.290  2251  2251 W default : (Parent is QQuickPopupItem(0x7a047c961e70), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.290  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.290  2251  2251 W default : (Parent is QQuickPopupItem(0x7a047c963730), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.290  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.290  2251  2251 W default : (Parent is QQuickPopupItem(0x7a047c9658c0), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.291  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.291  2251  2251 W default : (Parent is QQuickPopupItem(0x7a047c967150), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.291  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.291  2251  2251 W default : (Parent is QQuickPopupItem(0x7a047c967a80), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.291  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.291  2251  2251 W default : (Parent is QQuickPopupItem(0x7a047c9aca80), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.292  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.292  2251  2251 W default : (Parent is StackView_QMLTYPE_142(0x7a050c9696f0), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.292  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.292  2251  2251 W default : (Parent is QQuickPopupItem(0x7a047c9af090), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.292  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.292  2251  2251 W default : (Parent is QQuickPopupItem(0x7a047c9aed30), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.293  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.293  2251  2251 W default : (Parent is ScrollIndicator_QMLTYPE_23(0x7a050c96d3b0), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.293  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.293  2251  2251 W default : (Parent is QQuickPopupItem(0x7a047c9b1040), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.293  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.293  2251  2251 W default : (Parent is ScrollBar_QMLTYPE_13(0x7a050c979d10), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
14:34:06.293  2251  2251 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:06.293  2251  2251 W default : (Parent is QQuickPopupItem(0x7a047c9ae880), parent's thread is QThread(0x7a046c8bea10), current thread is QThread(0x7a046c8fc3b0)
```


## To the background and back (process stays)

- screenshot `shots/02-home-screen.png`
- screenshot `shots/03-back.png`
- process: `2251`
- top: `topResumedActivity=ActivityRecord{2a65fb8 u0 de.qupil.app/.QupilActivity} t13}`

```
14:34:08.349  2251  2269 I Qupil   : main: application state 2
14:34:08.386  2251  2251 I Qupil   : activity: focus false
14:34:08.405  2251  2251 I Qupil   : activity: stop
14:34:08.405  2251  2269 I Qupil   : main: application state 0
14:34:13.740  2251  2251 I Qupil   : activity: start
14:34:13.740  2251  2251 I Qupil   : activity: resume, content ready true
14:34:13.772  2251  2251 I Qupil   : activity: focus true
14:34:13.859  2251  2269 I Qupil   : main: application state 4
```


## Android ends Qupil in the background, then back

- process after ending: `` (was 2251)
- screenshot `shots/04-after-process-end.png`
- process: `2430`
- top: `topResumedActivity=ActivityRecord{882ed03 u0 de.qupil.app/.QupilActivity} t13}`

```
14:34:26.499  2430  2430 I Qupil   : activity: focus true
14:34:26.573  2430  2448 I Qupil   : main: application state 4
14:34:30.889  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.889  2430  2430 W default : (Parent is QQuickPopupItem(0x7a047c960280), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.890  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.890  2430  2430 W default : (Parent is ProgressBar_QMLTYPE_59(0x7a050c8ef3b0), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.890  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.890  2430  2430 W default : (Parent is QQuickPopupItem(0x7a047c960340), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.890  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.890  2430  2430 W default : (Parent is QQuickPopupItem(0x7a047c961c60), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.890  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.890  2430  2430 W default : (Parent is QQuickPopupItem(0x7a047c9639d0), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.890  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.890  2430  2430 W default : (Parent is QQuickPopupItem(0x7a047c965290), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.891  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.891  2430  2430 W default : (Parent is QQuickPopupItem(0x7a047c966ca0), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.891  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.891  2430  2430 W default : (Parent is QQuickPopupItem(0x7a047c967780), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.891  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.891  2430  2430 W default : (Parent is QQuickPopupItem(0x7a047c980080), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.891  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.891  2430  2430 W default : (Parent is StackView_QMLTYPE_223(0x7a050c920610), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.891  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.891  2430  2430 W default : (Parent is QQuickPopupItem(0x7a047c982f60), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.891  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.891  2430  2430 W default : (Parent is QQuickPopupItem(0x7a047c982000), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.891  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.891  2430  2430 W default : (Parent is ScrollIndicator_QMLTYPE_34(0x7a050c922110), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.891  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.891  2430  2430 W default : (Parent is QQuickPopupItem(0x7a047c984520), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.891  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.891  2430  2430 W default : (Parent is ScrollBar_QMLTYPE_41(0x7a050c92f010), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.891  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.891  2430  2430 W default : (Parent is QQuickPopupItem(0x7a047c982630), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.892  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.892  2430  2430 W default : (Parent is CheckBox_QMLTYPE_73(0x7a050c973470), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.892  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.892  2430  2430 W default : (Parent is CheckBox_QMLTYPE_73(0x7a050c9a3cb0), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
14:34:30.892  2430  2430 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:30.892  2430  2430 W default : (Parent is CheckBox_QMLTYPE_73(0x7a050c9a7bb0), parent's thread is QThread(0x7a046c8b4930), current thread is QThread(0x7a046c8b4d30)
```


## Draft: typing in the note editor, Android ends Qupil, back

- tapped `^OK$` at 910 1579
- tapped `^Notiz$` at 312 1768
- tapped `^Notiz$`, `^Notiz speichern$` is there
- screenshot `shots/05-editor-typing.png`
- screenshot `shots/06-draft-back.png`
- the draft is back in the editor
- process: `2657`
- top: `topResumedActivity=ActivityRecord{b0ca0e2 u0 de.qupil.app/.QupilActivity} t13}`

```
14:35:07.736  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.736  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9ee890), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.736  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.736  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9ebb90), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9ec490), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9eb710), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9ef190), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9ef730), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f0390), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f0930), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f0ff0), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f4050), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f4830), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f3f30), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f1b30), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f32d0), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f4950), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f4290), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f5b50), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is CheckBox_QMLTYPE_50(0x7a050c9d6110), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.738  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.738  2657  2657 W default : (Parent is CheckBox_QMLTYPE_50(0x7a050c9c6630), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.738  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.738  2657  2657 W default : (Parent is CheckBox_QMLTYPE_50(0x7a050ca04c10), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
```

- screenshot `shots/07-editor-left.png`
- process: `2657`
- top: `topResumedActivity=ActivityRecord{cacc023 u0 com.android.fakesystemapp/.launcher.EmptyHomeActivity} t14}`

```
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9eb710), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9ef190), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9ef730), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f0390), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f0930), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f0ff0), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f4050), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f4830), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f3f30), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f1b30), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f32d0), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f4950), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f4290), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is AbstractButton_QMLTYPE_8_QML_49(0x7a050c9f5b50), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.737  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.737  2657  2657 W default : (Parent is CheckBox_QMLTYPE_50(0x7a050c9d6110), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.738  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.738  2657  2657 W default : (Parent is CheckBox_QMLTYPE_50(0x7a050c9c6630), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:07.738  2657  2657 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:07.738  2657  2657 W default : (Parent is CheckBox_QMLTYPE_50(0x7a050ca04c10), parent's thread is QThread(0x7a046c8be3d0), current thread is QThread(0x7a046c906db0)
14:35:11.959  2657  2675 I Qupil   : main: application state 2
14:35:12.008  2657  2657 I Qupil   : activity: focus false
14:35:12.013  2657  2675 I default : Draft note: kept, 230 characters
14:35:12.039  2657  2657 I Qupil   : activity: stop
14:35:12.040  2657  2675 I Qupil   : main: application state 0
14:35:12.042  2657  2675 I default : Draft note: kept, 230 characters
```


## Dark mode switched on while Qupil runs

- screenshot `shots/08-dark-runtime.png`
- screenshot `shots/09-dark-back.png`
- process: `2657`
- top: `topResumedActivity=ActivityRecord{b0ca0e2 u0 de.qupil.app/.QupilActivity} t13}`

```
14:35:27.707  2657  2657 I Qupil   : activity: start
14:35:27.708  2657  2657 I Qupil   : activity: resume, content ready true
14:35:27.737  2657  2657 I Qupil   : activity: focus true
14:35:27.762  2657  2679 W default : makeCurrent(): no EGLSurface, likely Surface destroyed by Android.
14:35:27.762  2657  2679 W default : QRhiGles2: Failed to make context current. Expect bad things to happen.
14:35:27.762  2657  2679 W default : Failed to start frame
14:35:27.762  2657  2675 I Qupil   : main: application state 4
```


## Fresh start in dark mode

- screenshot `shots/10-dark-start.png`
- screenshot `shots/11-light-again.png`
- process: `2862`
- top: `topResumedActivity=ActivityRecord{d570e59 u0 de.qupil.app/.QupilActivity} t15}`

```
14:35:40.825  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.825  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9ed0f0), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.825  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.825  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9ecb50), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9ecc70), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9ee410), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9ee9b0), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9ef190), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9f0030), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9f06f0), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9efdf0), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9f1e90), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9f1230), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9f21f0), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9f2430), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9f1fb0), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9f17d0), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9f3ab0), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is AbstractButton_QMLTYPE_12_QML_26(0x7a050c9f3e10), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is CheckBox_QMLTYPE_130(0x7a050c9d7670), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is CheckBox_QMLTYPE_130(0x7a050c9c5c10), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
14:35:40.826  2862  2862 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:40.826  2862  2862 W default : (Parent is CheckBox_QMLTYPE_130(0x7a050ca04f70), parent's thread is QThread(0x7a046c8b9390), current thread is QThread(0x7a046c9135b0)
```


## Landscape

- screenshot `shots/12-landscape.png`
- screenshot `shots/13-portrait-again.png`
- process: `2862`
- top: `topResumedActivity=ActivityRecord{d570e59 u0 de.qupil.app/.QupilActivity} t15}`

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
- process: `3339`
- top: `topResumedActivity=ActivityRecord{c5671f9 u0 de.qupil.app/.QupilActivity} t17}`

```
14:36:50.651  3339  3339 I Qupil   : activity: focus true
14:36:50.743  3339  3357 I Qupil   : main: application state 4
14:36:55.192  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.192  3339  3339 W default : (Parent is QQuickPopupItem(0x7a047c95fc20), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.193  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.193  3339  3339 W default : (Parent is ProgressBar_QMLTYPE_350(0x7a050c8eef30), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.193  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.193  3339  3339 W default : (Parent is QQuickPopupItem(0x7a047c960190), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.194  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.194  3339  3339 W default : (Parent is QQuickPopupItem(0x7a047c962080), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.194  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.194  3339  3339 W default : (Parent is QQuickPopupItem(0x7a047c962e60), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.194  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.194  3339  3339 W default : (Parent is QQuickPopupItem(0x7a047c964fc0), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.194  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.194  3339  3339 W default : (Parent is QQuickPopupItem(0x7a047c966760), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.194  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.194  3339  3339 W default : (Parent is QQuickPopupItem(0x7a047c967a20), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.195  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.195  3339  3339 W default : (Parent is QQuickPopupItem(0x7a047c980080), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.195  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.195  3339  3339 W default : (Parent is StackView_QMLTYPE_100(0x7a050c91e210), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.195  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.195  3339  3339 W default : (Parent is QQuickPopupItem(0x7a047c982f60), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.195  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.195  3339  3339 W default : (Parent is QQuickPopupItem(0x7a047c982000), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.195  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.195  3339  3339 W default : (Parent is ScrollIndicator_QMLTYPE_22(0x7a050c920bb0), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.195  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.195  3339  3339 W default : (Parent is QQuickPopupItem(0x7a047c984520), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.195  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.195  3339  3339 W default : (Parent is ScrollBar_QMLTYPE_13(0x7a050c92d2d0), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.195  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.195  3339  3339 W default : (Parent is QQuickPopupItem(0x7a047c982630), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.197  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.197  3339  3339 W default : (Parent is CheckBox_QMLTYPE_109(0x7a050c96c630), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.197  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.197  3339  3339 W default : (Parent is CheckBox_QMLTYPE_109(0x7a050c98f430), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
14:36:55.197  3339  3339 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:55.197  3339  3339 W default : (Parent is CheckBox_QMLTYPE_109(0x7a050c9a5210), parent's thread is QThread(0x7a046c8be930), current thread is QThread(0x7a046c908050)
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
- double tap: 171 ms for both;double tap: 174 ms for both;double tap: 176 ms for both;
- process: `3609`
- top: `topResumedActivity=ActivityRecord{37f28a5 u0 de.qupil.app/.QupilActivity} t18}`

```
14:38:35.487  3609  3627 I default : select: sel 115 115 
14:38:35.487  3609  3627 I default : select: cursor 115
14:38:35.686  3609  3627 I default : select: sel 111 121 Mittelteil
14:38:35.686  3609  3627 I default : select: cursor 121
14:38:35.690  3609  3627 I default : select: menu Ausschneiden, Kopieren, Einsetzen, Alles auswählen
14:38:35.691  3609  3627 I default : select: button Ausschneiden 69.1 193.0
14:38:35.692  3609  3627 I default : select: button Kopieren 175.2 193.0
14:38:35.692  3609  3627 I default : select: button Einsetzen 266.8 193.0
14:38:35.694  3609  3627 I default : select: handle start 288.2 232.0
14:38:35.695  3609  3627 I default : select: handle end 351.7 266.0
14:38:36.692  3609  3627 I default : select: menu 
14:38:36.698  3609  3627 I default : select: markup **Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogeneinteilung im ==Mittelteil==
14:38:40.286  3609  3627 I default : select: sel 121 121 
14:38:40.292  3609  3627 I default : select: handle start -
14:38:40.293  3609  3627 I default : select: handle end -
14:38:42.892  3609  3627 I default : select: sel 40 45 Etüde
14:38:42.894  3609  3627 I default : select: cursor 45
14:38:42.902  3609  3627 I default : select: menu Ausschneiden, Kopieren, Einsetzen, Alles auswählen
14:38:42.903  3609  3627 I default : select: button Ausschneiden 69.1 161.0
14:38:42.904  3609  3627 I default : select: button Kopieren 175.2 161.0
14:38:42.905  3609  3627 I default : select: button Einsetzen 266.8 161.0
14:38:42.907  3609  3627 I default : select: handle start 38.0 200.0
14:38:42.912  3609  3627 I default : select: handle end 80.5 234.0
14:38:44.491  3609  3627 I default : select: menu 
14:38:47.886  3609  3627 I default : select: sel 121 121 
14:38:47.886  3609  3627 I default : select: cursor 121
14:38:47.891  3609  3627 I default : select: handle start -
14:38:47.892  3609  3627 I default : select: handle end -
14:38:49.089  3609  3627 I default : select: menu Auswählen, Einsetzen, Alles auswählen
14:38:49.091  3609  3627 I default : select: button Einsetzen 221.1 207.0
14:38:49.092  3609  3627 I default : select: button Auswählen 122.8 207.0
14:38:54.684  3609  3627 I default : select: word Mittelteil 38.0 259.0 102.5 279.0
14:38:54.687  3609  3627 I default : select: sel 126 126 
14:38:54.687  3609  3627 I default : select: cursor 126
14:38:54.690  3609  3627 I default : select: menu 
14:38:54.693  3609  3627 I default : select: markup **Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogeneinteilung im ==Mittelteil==Etüde
14:38:59.487  3609  3627 I default : select: sel 107 107 
14:38:59.487  3609  3627 I default : select: cursor 107
14:39:02.887  3609  3627 I default : select: sel 122 122 
14:39:02.887  3609  3627 I default : select: cursor 122
```


## Crashes and hangs during the whole run

- none

Result: all steps ran
