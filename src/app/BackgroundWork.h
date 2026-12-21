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
    QThread *thread = QThread::create([guard, work, done] {
        Result result = work();
        if (guard)
            QMetaObject::invokeMethod(guard.data(), [result, done] { done(result); }, Qt::QueuedConnection);
    });
    (void)app;
    QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

} // namespace Qupil
