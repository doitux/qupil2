// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Texts for the numbers stored in the database (weekdays, types, states).
// Functions, so they follow a language switch wherever they are bound.
pragma Singleton
import QtQuick

QtObject {
    //! 0 = Monday … 6 = Sunday, 7 = irregular
    function weekday(index) {
        switch (index) {
        case 0: return qsTrId("weekday.monday")
        case 1: return qsTrId("weekday.tuesday")
        case 2: return qsTrId("weekday.wednesday")
        case 3: return qsTrId("weekday.thursday")
        case 4: return qsTrId("weekday.friday")
        case 5: return qsTrId("weekday.saturday")
        case 6: return qsTrId("weekday.sunday")
        default: return qsTrId("common.irregular")
        }
    }
    function weekdayLabel(index) { return weekday(index) }

    function lessonKind(kind) {
        switch (kind) {
        case 2: return qsTrId("lesson.type.group")
        case 3: return qsTrId("lesson.type.ensemble")
        default: return qsTrId("lesson.type.individual")
        }
    }

    //! Practice book: what the student answered ("a lot", "some", "hardly"; 3 … 1; 4 "not at all")
    function practiced(value) {
        switch (value) {
        case 4: return qsTrId("task.practiced.4")
        case 3: return qsTrId("task.practiced.3")
        case 2: return qsTrId("task.practiced.2")
        default: return qsTrId("task.practiced.1")
        }
    }
    //! "works well", "so-so", "not yet" (3 … 1)
    function works(value) {
        switch (value) {
        case 3: return qsTrId("task.works.3")
        case 2: return qsTrId("task.works.2")
        default: return qsTrId("task.works.1")
        }
    }

    function pieceState(state) {
        switch (state) {
        case 1: return qsTrId("piece.status.in_progress")
        case 2: return qsTrId("piece.status.paused")
        case 3: return qsTrId("piece.status.ready")
        case 4: return qsTrId("piece.status.finished")
        default: return qsTrId("piece.status.planned")
        }
    }

    //! Regular activities: 0 ensemble, 1 theory, 2 accompanist rehearsal, 3 other
    function continuousKind(kind) {
        switch (kind) {
        case 1: return qsTrId("activity.type.theory")
        case 2: return qsTrId("activity.type.coaching")
        case 3: return qsTrId("common.other")
        default: return qsTrId("activity.type.ensemble")
        }
    }

    //! One-off activities: 0 solo, 1 ensemble participation, 2 other
    function singleKind(kind) {
        switch (kind) {
        case 1: return qsTrId("activity.type.ensemble_participation")
        case 2: return qsTrId("common.other")
        default: return qsTrId("activity.type.solo")
        }
    }

    //! Reminder: 0 when Qupil starts, 1 every lesson, 2 lessons of one student
    //! When a reminder comes; for mode 3 the lesson name and its day ("Fr 16:00", may be empty)
    function reminderMode(mode, studentName, lessonName, lessonDay) {
        switch (mode) {
        case 1: return qsTrId("reminder.mode.every_lesson")
        case 2: return qsTrId("reminder.mode.student").arg(studentName)
        case 3: return lessonDay ? qsTrId("reminder.mode.lesson_day").arg(lessonName || "").arg(lessonDay)
                                 : qsTrId("reminder.mode.lesson").arg(lessonName || "")
        default: return qsTrId("reminder.mode.startup")
        }
    }

    //! Recital interval index → label (Qupil 1.x: 0 never, then 1–24 months)
    readonly property var intervalMonths: [0, 1, 2, 3, 4, 6, 9, 12, 18, 24]
    function recitalInterval(index) {
        return index === 0 ? qsTrId("common.never") : qsTrId("common.duration_months", intervalMonths[index])
    }

    //! "just now", "3 minutes ago", "today 13:05" or a short date (ISO time in UTC)
    function syncWhen(iso, now) {
        if (!iso)
            return qsTrId("sync.never")
        const when = new Date(iso)
        const minutes = Math.floor((now.getTime() - when.getTime()) / 60000)
        if (minutes < 1)
            return qsTrId("sync.just_now")
        if (minutes < 60)
            return qsTrId("sync.minutes_ago", minutes)
        if (when.toDateString() === now.toDateString())
            return qsTrId("sync.today_at").arg(when.toLocaleTimeString(Qt.locale(), Locale.ShortFormat))
        return when.toLocaleString(Qt.locale(), Locale.ShortFormat)
    }

    //! A device of the Nextcloud folder that synced in the last 30 days (or tells no time).
    //! The others are mostly earlier installs of a device (a new database is a new device)
    function deviceActive(device, now) {
        if (!device.lastSync)
            return true
        return now.getTime() - new Date(device.lastSync).getTime() < 30 * 24 * 3600 * 1000
    }

    //! Another device's Qupil next to this one (an entry of Sync.devices or Wifi.peers):
    //! "older", "newer" or "" (the same, or not known yet). mine: App.schemaVersion
    function versionState(device, mine) {
        const schema = device.schema ?? 0
        if (schema === 0)
            return ""          // not known yet (no sync since this version)
        if (schema < 0 || schema < mine)
            return "older"     // -1: a Qupil that does not tell its version yet
        return schema > mine ? "newer" : ""
    }
    //! "2.0.0 (0c34f48) · Older Qupil: …" under a device
    function versionLine(device, mine) {
        const parts = []
        if ((device.app ?? "") !== "")
            parts.push(device.app)
        const state = versionState(device, mine)
        if (state === "older")
            parts.push(qsTrId("sync.version.older"))
        else if (state === "newer")
            parts.push(qsTrId("sync.version.newer"))
        return parts.join(" · ")
    }
}
