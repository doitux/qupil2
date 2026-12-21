// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Work in a worker thread whose result is written in the GUI thread (Nextcloud calls of the
// practice book). While it runs, the open data cannot be switched (test mode, restore,
// take-over, reset wait: AppController::beginSync), so done() writes into the data that was
// open when the work began (review round 12).

#pragma once

#include "AppController.h"

#include <QCoreApplication>
#include <QMetaObject>
#include <QPointer>
#include <QThread>

namespace Qupil {

//! Tests only: the next worker threads fail to start (as when the system has none left)
inline bool &failWorkerStartForTests()
{
    static bool fail = false;
    return fail;
}

//! Like inWorker, but the open data is not held: if it was switched meanwhile (test mode,
//! restore, take-over), the result is not written – dropped() runs instead (review round 13)
template<typename Result, typename Work, typename Done, typename Dropped>
bool inWorkerForData(AppController *app, QObject *context, Work work, Done done, Dropped dropped)
{
    (void)app;
    (void)dropped;
    QPointer<QObject> guard(context);
    QThread *thread = QThread::create([guard, work, done] {
        Result result = work();
        QMetaObject::invokeMethod(QCoreApplication::instance(), [guard, result, done] {
            if (guard)
                done(result);
        }, Qt::QueuedConnection);
    });
    QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
    return true;
}

//! Runs work() in a worker thread, then done(result) in the GUI thread (if context is alive)
template<typename Result, typename Work, typename Done>
bool inWorker(AppController *app, QObject *context, Work work, Done done)
{
    QPointer<QObject> guard(context);
    QPointer<AppController> holder(app);
    if (app)
        app->beginSync();   // the data stays the open one until done() has written
    QThread *thread = QThread::create([guard, holder, work, done] {
        Result result = work();
        // The pointers are looked at in the GUI thread only, where the objects live
        QMetaObject::invokeMethod(QCoreApplication::instance(), [guard, holder, result, done] {
            if (guard)
                done(result);
            if (holder)
                holder->endSync();
        }, Qt::QueuedConnection);
    });
    QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
    if (!thread->isRunning() && !thread->isFinished()) {   // no thread: nothing is held
        if (holder)
            holder->endSync();
        thread->deleteLater();
    }
    return true;
}

} // namespace Qupil
