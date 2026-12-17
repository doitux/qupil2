// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include "Practice.h"

#include "DataService.h"

// Interface first (tests/tst_practice.cpp is written against it and red); the model follows.

Practice::Practice(DataService *data, QObject *parent)
    : QObject(parent)
    , m_data(data)
{
}

bool Practice::available() const { return false; }
QString Practice::ensureCard(const QString &) { return {}; }
QString Practice::cardOf(const QString &) const { return {}; }
bool Practice::linkLessons(const QString &, const QString &) { return false; }
bool Practice::moveStudent(const QString &, const QString &) { return false; }
bool Practice::setTasksEnabled(const QString &, bool) { return false; }
bool Practice::tasksEnabled(const QString &) const { return false; }
bool Practice::tasksAvailable(const QString &, const QString &) const { return false; }
bool Practice::taskManagementActive(const QString &, const QString &) const { return false; }
QString Practice::addTask(const QString &, const QString &, const QString &, int, int, bool) { return {}; }
QString Practice::addGroupTask(const QString &, const QString &, int, int) { return {}; }
QString Practice::groupCopy(const QString &, const QString &) const { return {}; }
bool Practice::setTaskTitle(const QString &, const QString &) { return false; }
bool Practice::setTaskState(const QString &, int, const QString &) { return false; }
bool Practice::setTaskPrivate(const QString &, bool, const QStringList &) { return false; }
bool Practice::moveTask(const QString &, int) { return false; }
bool Practice::removeTask(const QString &) { return false; }
QString Practice::addPoint(const QString &, const QString &, bool) { return {}; }
bool Practice::setPointText(const QString &, const QString &) { return false; }
bool Practice::setPointPrivate(const QString &, bool) { return false; }
bool Practice::tickPoint(const QString &, const QString &) { return false; }
bool Practice::untickPoint(const QString &) { return false; }
bool Practice::movePoint(const QString &, int) { return false; }
bool Practice::removePoint(const QString &) { return false; }
QVariantList Practice::tasks(const QString &, const QString &) const { return {}; }
QVariantMap Practice::task(const QString &) const { return {}; }
QVariantMap Practice::point(const QString &) const { return {}; }
QString Practice::addLesson(const QString &, const QString &, const QString &, const QStringList &) { return {}; }
bool Practice::moveLesson(const QString &, const QString &) { return false; }
bool Practice::cancelLesson(const QString &) { return false; }
QVariantMap Practice::lesson(const QString &) const { return {}; }
QStringList Practice::closeLesson(const QString &, const QDateTime &) { return {}; }
QString Practice::correct(const QString &, const QString &, const QDateTime &) { return {}; }
QVariantMap Practice::currentState(const QString &, const QString &) const { return {}; }
QVariantMap Practice::closing(const QString &) const { return {}; }
QVariantList Practice::closings(const QString &, const QString &) const { return {}; }
bool Practice::recordFeedback(const QString &, const QString &, const QString &, int, int, bool, qint64) { return false; }
QVariantList Practice::feedback(const QString &, const QString &) const { return {}; }
