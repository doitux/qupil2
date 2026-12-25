# Android test run 108 (76bb382)

- device: Android SDK built for x86_64, Android 13, 1080x2400, 420 dpi
- date on the device: Tue Dec 22 14:20:00 CET 2026

## Qupil's own UI test (inside the app) and its restart half

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 10.5 s |  |
| ✅ | pages – every page opens | 7.3 s |  |
| ✅ | today – today with the running lesson, switching days | 2.5 s |  |
| ✅ | note-save – write and save a note for the running lesson | 6.6 s |  |
| ✅ | note-cancel – cancel a note: nothing saved, no draft | 6.1 s |  |
| ✅ | keyboard-smooth – the keyboard comes in an open editor: the editor makes room smoothly | 15.7 s | No on-screen keyboard came: not measured.  |
| ✅ | note-touch-select – double tap with a finger selects a word, B makes it bold | 9.6 s |  |
| ✅ | student-search – search a student, open and close the student page | 7.7 s |  |
| ✅ | student-new – add a student | 9.9 s |  |

9 of 9 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.6 s |  |
| ✅ | text-tap – finger: a tap places the cursor; a tap on the cursor shows and hides the menu | 11.5 s |  |
| ✅ | text-double-tap – finger: a double tap selects the word at the second touch; B and B again | 6.0 s |  |
| ✅ | text-triple-tap – finger: a triple tap selects the paragraph (without its end); B, B again | 5.4 s |  |
| ✅ | text-long-press – finger: a long press selects the word while the finger is down | 12.8 s |  |
| ✅ | text-handles – finger: the handles make the selection longer at either end | 7.2 s |  |
| ✅ | text-tap-selection – finger: a tap into the selection hides/shows the menu, outside ends it | 12.4 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.5 s |  |
| ✅ | text-menu – finger: Kopieren, Einsetzen, Alles auswählen, Ausschneiden | 10.7 s |  |
| ✅ | text-menu-paste-unasked – finger: Einsetzen is offered without reading the clipboard; empty, it changes nothing | 7.1 s |  |
| ✅ | text-wipe – finger: wiping over the text scrolls and selects nothing | 5.5 s |  |
| ✅ | text-field – finger: the same in a one-line field (title of a piece) | 15.1 s |  |
| ✅ | text-field-wipe – finger: wiping sideways moves a long text in a one-line field; without focus it shows its start | 25.7 s |  |
| ✅ | text-mouse – mouse: double click at the start of a paragraph takes the word; B, B again; triple click | 6.3 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.6 s |  |
| ✅ | event-open – open an event and go back | 3.2 s |  |
| ✅ | metronome – start and stop the metronome | 3.9 s |  |
| ✅ | appearance – switch to dark and back to light | 3.7 s |  |
| ✅ | language – switch the language to English and back | 5.1 s |  |
| ✅ | reminders – open the reminders | 3.6 s |  |
| ✅ | test-mode – switch the test mode on (7 taps on the version) and off | 6.2 s |  |

7 of 7 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.6 s |  |
| ✅ | note-menu – a note: a tap only shows a block, the menu has new note, plan, edit, share, delete | 17.7 s |  |
| ✅ | tasks-menu – tasks of a coupled student: a tap shows the hints, the menu plans, edits and deletes | 14.4 s |  |
| ✅ | idea-demo – The trial of the new idea: a lesson, the history, preparing, pausing; nothing is stored | 65.3 s |  |
| ✅ | idea-point-wrap – trial: a long point wraps in its field while it is written | 12.1 s |  |
| ✅ | idea-fold-arrow – trial: the arrow of a task unfolds it in the window of a lesson | 6.8 s |  |
| ✅ | plan-save – plan the next lesson of a student | 11.0 s |  |
| ✅ | plan-finish-lines – what was covered: single lines of a block into the note, the rest planned | 11.3 s |  |
| ✅ | plan-from-note-lines – plan the next lesson from a note: one line of a block | 8.9 s |  |
| ✅ | note-share – share a note as a message (homework for a student without the app) | 8.3 s |  |
| ✅ | tasks-text-touch – tasks: a double tap selects a word in the title and the hint, a triple tap the whole field; cut, copy and paste | 29.3 s |  |
| ✅ | tasks-long-texts – tasks: a long hint wraps in its field, a long title is wiped sideways and shows its start | 31.8 s |  |
| ✅ | card-long-texts – student page: a long private note and a long block heading wrap instead of being cut | 8.0 s |  |
| ✅ | plan-icon-coming – a plan for next week shows in the schedule of this week, next to a birthday too | 3.4 s |  |
| ✅ | piece-new – add a piece for a student | 14.9 s |  |
| ✅ | lesson-new – add a lesson from the schedule | 3.7 s |  |
| ✅ | lesson-times – a lesson of 11 minutes, times typed and saved at once | 6.5 s |  |
| ✅ | together – two individual lessons of a student kept together | 11.5 s |  |
| ✅ | together-new – new lesson for a student who has one: kept together | 9.2 s |  |
| ✅ | reminder-new – add a reminder | 7.3 s |  |
| ✅ | lesson-plan-for-all – plan for a whole ensemble from the lesson view | 10.2 s |  |
| ✅ | lesson-reminder – reminders for one lesson | 26.8 s |  |
| ✅ | loan-return – return sheet music from the student's page | 9.0 s |  |
| ✅ | more-pages – birthdays and data pages open | 3.4 s |  |
| ✅ | alert-volume – volume of alert sounds (iOS: hint to the system setting) | 3.0 s |  |
| ✅ | restart-prepare – an unsaved note when Qupil quits | 5.2 s |  |

26 of 26 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | restart-draft – after a restart the unsaved note is in the editor again | 24.6 s |  |

1 of 1 cases passed.

- platform: Android 13 (13.0) (android), Qt 6.8.3
- window: 411 × 866

| | Case | Time | Failure / note |
|---|---|---|---|
| ✅ | start – close the reminders shown at the start | 4.6 s |  |
| ✅ | reset – reset Qupil on this device, then restore the data from before | 8.6 s |  |
| ✅ | update-hint – changes from a newer Qupil: More asks for an update | 2.3 s |  |

3 of 3 cases passed.


## Start with sample data

- screenshot `shots/01-start-today.png`
- process: `2270`
- top: `topResumedActivity=ActivityRecord{d254f08 u0 de.qupil.app/.QupilActivity} t13}`

```
14:34:30.809  2270  2288 I Qupil   : main: first frame
14:34:30.809  2270  2288 I Qupil   : activity: content ready
14:34:30.846  2270  2270 I Qupil   : activity: focus true
14:34:31.042  2270  2288 I Qupil   : main: application state 4
14:34:36.365  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.365  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866ad0da0), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.365  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.365  2270  2270 W default : (Parent is ProgressBar_QMLTYPE_155(0x7a88f6a540b0), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.365  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.365  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866ad0dd0), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.365  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.365  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866ad2270), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.365  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.365  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866ad3a40), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.365  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.365  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866ad4d30), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.366  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.366  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866ad7010), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.366  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.366  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866ad9680), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.366  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.366  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866ada790), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.366  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.366  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866adadc0), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.366  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.366  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866b25070), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.366  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.366  2270  2270 W default : (Parent is StackView_QMLTYPE_99(0x7a88f6adfc10), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.366  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.366  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866b1de70), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.367  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.367  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866b1e830), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.367  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.367  2270  2270 W default : (Parent is ScrollIndicator_QMLTYPE_37(0x7a88f6ae1170), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.367  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.367  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866b1c250), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.367  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.367  2270  2270 W default : (Parent is ScrollBar_QMLTYPE_15(0x7a88f6aecd50), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
14:34:36.367  2270  2270 W default : QObject: Cannot create children for a parent that is in a different thread.
14:34:36.367  2270  2270 W default : (Parent is QQuickPopupItem(0x7a8866b1e8c0), parent's thread is QThread(0x7a8856a1d450), current thread is QThread(0x7a8856a5da50)
```


## To the background and back (process stays)

- screenshot `shots/02-home-screen.png`
- screenshot `shots/03-back.png`
- process: `2270`
- top: `topResumedActivity=ActivityRecord{d254f08 u0 de.qupil.app/.QupilActivity} t13}`

```
14:34:38.428  2270  2288 I Qupil   : main: application state 2
14:34:38.434  2270  2270 I Qupil   : activity: focus false
14:34:38.494  2270  2270 I Qupil   : activity: stop
14:34:38.495  2270  2288 I Qupil   : main: application state 0
14:34:43.759  2270  2270 I Qupil   : activity: start
14:34:43.759  2270  2270 I Qupil   : activity: resume, content ready true
14:34:43.792  2270  2270 I Qupil   : activity: focus true
14:34:43.860  2270  2288 I Qupil   : main: application state 4
```


## Android ends Qupil in the background, then back

- process after ending: `` (was 2270)
- screenshot `shots/04-after-process-end.png`
- process: `2449`
- top: `topResumedActivity=ActivityRecord{28ff5c9 u0 de.qupil.app/.QupilActivity} t13}`

```
14:35:00.799  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.799  2449  2449 W default : (Parent is ProgressBar_QMLTYPE_270(0x7a88f6a552b0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.799  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.799  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866aca4a0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.799  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.799  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866acc390), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.799  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.799  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866ace040), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866acf7b0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866ad14c0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866ad38c0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866ad4ca0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866ad5840), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866af1a10), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is StackView_QMLTYPE_100(0x7a88f6a95ed0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866af3ab0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866af38a0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is ScrollIndicator_QMLTYPE_59(0x7a88f6a94df0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866af5340), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is ScrollBar_QMLTYPE_16(0x7a88f6a9f7d0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.800  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.800  2449  2449 W default : (Parent is QQuickPopupItem(0x7a8866af3750), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.801  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.801  2449  2449 W default : (Parent is CheckBox_QMLTYPE_151(0x7a88f6ae41d0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.801  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.801  2449  2449 W default : (Parent is CheckBox_QMLTYPE_151(0x7a88f6b039d0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
14:35:00.801  2449  2449 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:00.801  2449  2449 W default : (Parent is CheckBox_QMLTYPE_151(0x7a88f6b18fd0), parent's thread is QThread(0x7a8856a1d570), current thread is QThread(0x7a8856a692d0)
```


## Draft: typing in the note editor, Android ends Qupil, back

- tapped `^OK$` at 910 1579
- tapped `^Notiz$` at 312 1768
- tapped `^Notiz$`, `^Notiz speichern$` is there
- screenshot `shots/05-editor-typing.png`
- screenshot `shots/06-draft-back.png`
- the draft is back in the editor
- process: `2675`
- top: `topResumedActivity=ActivityRecord{dd8081 u0 de.qupil.app/.QupilActivity} t13}`

```
14:35:37.646  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.646  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b87970), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.646  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.646  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b89b30), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.646  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.646  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b88ed0), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.646  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.646  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b88c90), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.646  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.646  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b862f0), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.646  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.646  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b87f10), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.646  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.646  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8b630), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8a430), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8d5b0), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8bf30), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8ad30), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8b090), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8cb90), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8b2d0), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b90850), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b91150), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8fad0), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is CheckBox_QMLTYPE_205(0x7a88f6b8ef90), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is CheckBox_QMLTYPE_205(0x7a88f6ba4a10), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is CheckBox_QMLTYPE_205(0x7a88f6ba3ff0), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
```

- screenshot `shots/07-editor-left.png`
- process: `2675`
- top: `topResumedActivity=ActivityRecord{8fbd217 u0 com.android.fakesystemapp/.launcher.EmptyHomeActivity} t14}`

```
14:35:37.646  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.646  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b88c90), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.646  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.646  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b862f0), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.646  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.646  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b87f10), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.646  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.646  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8b630), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8a430), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8d5b0), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8bf30), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8ad30), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8b090), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8cb90), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8b2d0), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b90850), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b91150), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is AbstractButton_QMLTYPE_18_QML_43(0x7a88f6b8fad0), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is CheckBox_QMLTYPE_205(0x7a88f6b8ef90), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is CheckBox_QMLTYPE_205(0x7a88f6ba4a10), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:37.647  2675  2675 W default : QObject: Cannot create children for a parent that is in a different thread.
14:35:37.647  2675  2675 W default : (Parent is CheckBox_QMLTYPE_205(0x7a88f6ba3ff0), parent's thread is QThread(0x7a8856a1d970), current thread is QThread(0x7a8856a67ff0)
14:35:41.903  2675  2694 I Qupil   : main: application state 2
14:35:41.914  2675  2694 I default : Draft note: kept, 230 characters
14:35:41.951  2675  2675 I Qupil   : activity: focus false
14:35:41.982  2675  2675 I Qupil   : activity: stop
14:35:41.983  2675  2694 I Qupil   : main: application state 0
14:35:41.986  2675  2694 I default : Draft note: kept, 230 characters
```


## Dark mode switched on while Qupil runs

- screenshot `shots/08-dark-runtime.png`
- screenshot `shots/09-dark-back.png`
- process: `2675`
- top: `topResumedActivity=ActivityRecord{dd8081 u0 de.qupil.app/.QupilActivity} t13}`

```
14:35:57.657  2675  2675 I Qupil   : activity: start
14:35:57.658  2675  2675 I Qupil   : activity: resume, content ready true
14:35:57.694  2675  2675 I Qupil   : activity: focus true
14:35:57.701  2675  2697 W default : makeCurrent(): no EGLSurface, likely Surface destroyed by Android.
14:35:57.701  2675  2697 W default : QRhiGles2: Failed to make context current. Expect bad things to happen.
14:35:57.701  2675  2697 W default : Failed to start frame
14:35:57.701  2675  2694 I Qupil   : main: application state 4
```


## Fresh start in dark mode

- screenshot `shots/10-dark-start.png`
- screenshot `shots/11-light-again.png`
- process: `2883`
- top: `topResumedActivity=ActivityRecord{f0d6833 u0 de.qupil.app/.QupilActivity} t15}`

```
14:36:10.652  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.652  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b87bb0), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.652  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.652  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b86650), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.652  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.652  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b87cd0), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.652  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.652  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b896b0), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.652  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.652  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b89c50), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.652  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.652  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b86530), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.652  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.652  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b8d370), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b8ae50), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b8ac10), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b8d490), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b8cef0), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b8b510), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b8a9d0), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b8c170), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b8f530), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b8e450), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is AbstractButton_QMLTYPE_16_QML_59(0x7a88f6b90cd0), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is CheckBox_QMLTYPE_99(0x7a88f6b90190), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is CheckBox_QMLTYPE_99(0x7a88f6ba2850), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
14:36:10.653  2883  2883 W default : QObject: Cannot create children for a parent that is in a different thread.
14:36:10.653  2883  2883 W default : (Parent is CheckBox_QMLTYPE_99(0x7a88f6ba2a90), parent's thread is QThread(0x7a8856a1d390), current thread is QThread(0x7a8856a7a870)
```


## Landscape

- screenshot `shots/12-landscape.png`
- screenshot `shots/13-portrait-again.png`
- process: `2883`
- top: `topResumedActivity=ActivityRecord{f0d6833 u0 de.qupil.app/.QupilActivity} t15}`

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
- process: `3363`
- top: `topResumedActivity=ActivityRecord{26f3e10 u0 de.qupil.app/.QupilActivity} t17}`

```
14:37:25.170  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.170  3363  3363 W default : (Parent is ProgressBar_QMLTYPE_219(0x7a88f6a565d0), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.170  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.170  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866aca7a0), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.170  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.170  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866acc750), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.170  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.170  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866ace6a0), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.170  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.170  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866acf870), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.170  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.170  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866ad1040), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.170  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.170  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866ad2e40), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.170  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.170  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866ad4be0), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.170  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.170  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866ad5420), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.171  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.171  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866af15f0), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.171  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.171  3363  3363 W default : (Parent is StackView_QMLTYPE_160(0x7a88f6a943d0), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.171  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.171  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866af3ae0), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.171  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.171  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866af3510), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.171  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.171  3363  3363 W default : (Parent is ScrollIndicator_QMLTYPE_92(0x7a88f6a968f0), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.171  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.171  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866af5700), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.171  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.171  3363  3363 W default : (Parent is ScrollBar_QMLTYPE_22(0x7a88f6a9ffb0), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.171  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.171  3363  3363 W default : (Parent is QQuickPopupItem(0x7a8866af35a0), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.171  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.171  3363  3363 W default : (Parent is CheckBox_QMLTYPE_76(0x7a88f6ae9bd0), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.171  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.171  3363  3363 W default : (Parent is CheckBox_QMLTYPE_76(0x7a88f6b17b90), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
14:37:25.171  3363  3363 W default : QObject: Cannot create children for a parent that is in a different thread.
14:37:25.171  3363  3363 W default : (Parent is CheckBox_QMLTYPE_76(0x7a88f6b18fd0), parent's thread is QThread(0x7a8856a1d830), current thread is QThread(0x7a8856a699f0)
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
- double tap: 172 ms for both;double tap: 174 ms for both;double tap: 176 ms for both;
- process: `3631`
- top: `topResumedActivity=ActivityRecord{a60db4a u0 de.qupil.app/.QupilActivity} t18}`

```
14:39:05.846  3631  3649 I default : select: sel 115 115 
14:39:05.846  3631  3649 I default : select: cursor 115
14:39:06.046  3631  3649 I default : select: sel 111 121 Mittelteil
14:39:06.046  3631  3649 I default : select: cursor 121
14:39:06.050  3631  3649 I default : select: menu Ausschneiden, Kopieren, Einsetzen, Alles auswählen
14:39:06.051  3631  3649 I default : select: button Ausschneiden 69.1 193.0
14:39:06.052  3631  3649 I default : select: button Kopieren 175.2 193.0
14:39:06.053  3631  3649 I default : select: button Einsetzen 266.8 193.0
14:39:06.055  3631  3649 I default : select: handle start 288.2 232.0
14:39:06.056  3631  3649 I default : select: handle end 351.7 266.0
14:39:07.050  3631  3649 I default : select: menu 
14:39:07.054  3631  3649 I default : select: markup **Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogeneinteilung im ==Mittelteil==
14:39:10.449  3631  3649 I default : select: sel 121 121 
14:39:10.459  3631  3649 I default : select: handle start -
14:39:10.459  3631  3649 I default : select: handle end -
14:39:13.255  3631  3649 I default : select: sel 40 45 Etüde
14:39:13.255  3631  3649 I default : select: cursor 45
14:39:13.260  3631  3649 I default : select: menu Ausschneiden, Kopieren, Einsetzen, Alles auswählen
14:39:13.261  3631  3649 I default : select: button Ausschneiden 69.1 161.0
14:39:13.262  3631  3649 I default : select: button Kopieren 175.2 161.0
14:39:13.263  3631  3649 I default : select: button Einsetzen 266.8 161.0
14:39:13.264  3631  3649 I default : select: handle start 38.0 200.0
14:39:13.265  3631  3649 I default : select: handle end 80.5 234.0
14:39:14.862  3631  3649 I default : select: menu 
14:39:18.051  3631  3649 I default : select: sel 121 121 
14:39:18.051  3631  3649 I default : select: cursor 121
14:39:18.060  3631  3649 I default : select: handle start -
14:39:18.061  3631  3649 I default : select: handle end -
14:39:19.448  3631  3649 I default : select: menu Auswählen, Einsetzen, Alles auswählen
14:39:19.450  3631  3649 I default : select: button Einsetzen 221.1 207.0
14:39:19.451  3631  3649 I default : select: button Auswählen 122.8 207.0
14:39:25.043  3631  3649 I default : select: word Mittelteil 38.0 259.0 102.5 279.0
14:39:25.047  3631  3649 I default : select: sel 126 126 
14:39:25.047  3631  3649 I default : select: cursor 126
14:39:25.050  3631  3649 I default : select: menu 
14:39:25.053  3631  3649 I default : select: markup **Tonleitern** ++G-Dur und D-Dur++ langsam üben / Etüde Nr. 3 bis Takt 16 mit *Metronom* / Vortragsstück: Bogeneinteilung im ==Mittelteil==Etüde
14:39:29.663  3631  3649 I default : select: sel 107 107 
14:39:29.663  3631  3649 I default : select: cursor 107
14:39:33.646  3631  3649 I default : select: sel 122 122 
14:39:33.646  3631  3649 I default : select: cursor 122
```


## Crashes and hangs during the whole run

- none

Result: all steps ran
