// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The real tasks of a lesson card (test mode, schema 9) in the shape the trial's list reads
// (IdeaLessonTasks, IdeaModel): one list for both, nothing built twice (roadmap phase 3).
// It only reads; saving goes through Data.savePracticeLesson (lessonDraft()).

import QtQml
import Qupil

QtObject {
    id: adapter

    property string membershipId
    property string name
    //! The lesson's day
    property string date
    //! Tasks planned for that lesson ("Vorbereiten")
    property var due: []
    property int counter: 0

    function newId() { return "new:" + (++counter) }
    function student(id) {
        const info = Data.practiceCardInfo(membershipId)
        const tasks = Data.practiceTasks(membershipId).map(t => ({
            id: t.id, title: t.title, state: t.state, until: t.until || "", feedback: t.feedback || null,
            points: (t.points || []).map(p => ({ id: p.id, text: p.text, done: p.done, priv: p.priv })) }))
        return { id: id, name: name, coupled: !!info.coupled, today: date, extra: [], tasks: tasks,
                 prepared: due.length > 0 ? { date: date, due: due, note: "" } : null }
    }
    function showsTasks(s) { return true }
    function feedbackText(fb) {
        if (!fb)
            return ""
        const parts = []
        if (fb.practised > 0)
            parts.push(qsTrId("practice.fb.practised").arg(Labels.practiced(fb.practised)))
        if (fb.works > 0)
            parts.push(qsTrId("practice.fb.works").arg(Labels.works(fb.works)))
        return parts.join(", ")
    }
    //! "2 points open" under a task's title
    function status(s, t) {
        const open = t.points.filter(p => !p.done && !p.priv).length
        return open > 0 ? qsTrId("idea.points_open", open) : ""
    }
    //! What the list holds (IdeaLessonTasks.draft) as Data.savePracticeLesson takes it
    function lessonDraft(d) {
        // With what the window loaded (base…): only its own changes count (review round 3)
        // "dran": the marks shown and the ones loaded, paused tasks included (their mark stays)
        return { due: d.tasks.filter(t => t.due && !t.isNew).map(t => t.id),
                 baseDue: d.tasks.filter(t => t.baseDue && !t.isNew).map(t => t.id),
                 tasks: d.tasks.map(t => ({
            id: t.id, title: t.title, ticked: t.ticked, state: t.state, until: t.until,
            baseTitle: t.baseTitle, baseState: t.baseState, baseUntil: t.baseUntil || "",
            points: t.points.map(p => p.isNew ? { id: "", text: p.text, done: p.done, priv: p.priv }
                                              : { id: p.id, text: p.text, done: p.done, priv: p.priv,
                                                  baseText: p.baseText, baseDone: p.baseDone, basePriv: p.basePriv }) })) }
    }
}
