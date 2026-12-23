// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// The one way to run work in a worker thread whose result is written afterwards in the GUI
// thread (a rule makes sure no other worker thread is started, review round 13). Its result
// always reaches the data the work began with:
//   inWorker         holds the open data meanwhile (AppController::beginSync): test mode,
//                    restore, take-over and reset wait or are refused (practice book, sync,
//                    setting up the Nextcloud – it changes the server, its answer is never
//                    dropped; it replaces the data through replaceWithLoadedFromHeldWork);
//   inWorkerForData  does not hold it; if it was switched meanwhile, the result is dropped and
//                    dropped() runs instead (checking the Nextcloud folder, pairing over Wi-Fi:
//                    they change nothing on the server).
// Both return false when no thread could start; then nothing runs and nothing is held.

#pragma once

#include "AppController.h"

#include <QCoreApplication>
#include <QMetaObject>
#include <QPointer>
#include <QSemaphore>
#include <QThread>

#include <atomic>
#include <functional>
#include <memory>

namespace Qupil {

//! Tests only: the next worker threads fail to start (as when the system has none left)
inline bool &failWorkerStartForTests()
{
    static bool fail = false;
    return fail;
}

//! Tests only: the next worker threads seem to run, but never do the work (Windows with no
//! thread left: QThread says "running" and nothing happens)
inline bool &hangWorkerStartForTests()
{
    static bool hang = false;
    return hang;
}

//! For tests: the system gives no thread, start() leaves it as it was
inline bool &refuseWorkerStartForTests()
{
    static bool refuse = false;
    return refuse;
}

//! Work that has begun and not ended yet: a test waits for it before the next one starts (OP-69)
inline std::atomic<int> &runningWorkers()
{
    static std::atomic<int> count { 0 };
    return count;
}

namespace detail {

//! Starts job in a worker thread; false when there is none
inline bool startWorker(std::function<void()> job)
{
    if (failWorkerStartForTests())
        return false;
    // The thread itself tells that it runs: on Windows a thread that could not be created
    // still looks as if it did (OP-64)
    struct Start
    {
        std::atomic<bool> decided { false };   // whoever is first: the thread, or giving up on it
        QSemaphore running;
    };
    const auto start = std::make_shared<Start>();
    std::function<void()> run = [start, job = std::move(job)] {
        if (start->decided.exchange(true))
            return;   // too late: the caller has gone on without it
        ++runningWorkers();
        start->running.release();
        job();
        --runningWorkers();
    };
    if (hangWorkerStartForTests())
        run = [] { };
    QThread *thread = QThread::create(std::move(run));
    QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    if (!refuseWorkerStartForTests())
        thread->start();
    // The system refused it (not on Windows, there it seems to run): told at once, nothing left over
    if (!thread->isRunning() && !thread->isFinished()) {
        delete thread;
        return false;
    }
    // At once, unless there is no thread left or the machine stands still
    if (start->running.tryAcquire(1, hangWorkerStartForTests() ? 50 : 5000))
        return true;
    return start->decided.exchange(true);   // given up – or it began this very moment
}

} // namespace detail

//! Runs work() in a worker thread, then done(result) in the GUI thread (if context is alive),
//! holding the open data in between
template<typename Result, typename Work, typename Done>
bool inWorker(AppController *app, QObject *context, Work work, Done done)
{
    QPointer<QObject> guard(context);
    QPointer<AppController> holder(app);
    if (app)
        app->beginSync();   // the data stays the open one until done() has written
    const bool started = detail::startWorker([guard, holder, work, done] {
        Result result = work();
        // The pointers are looked at in the GUI thread only, where the objects live
        QMetaObject::invokeMethod(QCoreApplication::instance(), [guard, holder, result, done] {
            if (holder)
                holder->setFinishingHeldWork(true);
            if (guard)
                done(result);
            if (holder) {
                holder->setFinishingHeldWork(false);
                holder->endSync();
            }
        }, Qt::QueuedConnection);
    });
    if (!started && holder)
        holder->endSync();   // no thread: nothing is held
    return started;
}

//! Runs work() in a worker thread, then done(result) in the GUI thread – or dropped() when the
//! open data was switched meanwhile (counted by AppController::dataGeneration)
template<typename Result, typename Work, typename Done, typename Dropped>
bool inWorkerForData(AppController *app, QObject *context, Work work, Done done, Dropped dropped)
{
    QPointer<QObject> guard(context);
    QPointer<AppController> owner(app);
    const int asked = app ? app->dataGeneration() : 0;
    return detail::startWorker([guard, owner, asked, work, done, dropped] {
        Result result = work();
        QMetaObject::invokeMethod(QCoreApplication::instance(), [guard, owner, asked, result, done, dropped] {
            if (!guard)
                return;
            if (owner && owner->dataGeneration() != asked)
                dropped();   // other data is open now: nothing of this result goes into it
            else
                done(result);
        }, Qt::QueuedConnection);
    });
}

} // namespace Qupil
