// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Work in a worker thread whose result is written in the GUI thread (Nextcloud calls of the
// practice book). While it runs, the open data cannot be switched (test mode, restore,
// take-over, reset wait: AppController::beginSync), so done() writes into the data that was
// open when the work began (review round 12).

#pragma once

#include "AppController.h"

#include <QMetaObject>
#include <QPointer>
#include <QThread>

namespace Qupil {

//! Runs work() in a worker thread, then done(result) in the GUI thread (if context is alive)
template<typename Result, typename Work, typename Done>
void inWorker(AppController *app, QObject *context, Work work, Done done)
{
    QPointer<QObject> guard(context);
    QPointer<AppController> holder(app);
    if (app)
        app->beginSync();   // the data stays the open one until done() has written
    QThread *thread = QThread::create([guard, holder, work, done] {
        Result result = work();
        QObject *target = holder ? static_cast<QObject *>(holder.data()) : guard.data();
        if (!target)
            return;
        QMetaObject::invokeMethod(target, [guard, holder, result, done] {
            if (guard)
                done(result);
            if (holder)
                holder->endSync();
        }, Qt::QueuedConnection);
    });
    QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

} // namespace Qupil
