// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Test helper: writes committed changes into a V8 database, reports readiness,
// and keeps the SQLite connection open until the parent kills this process.
// Artificial data only.

#include <QCoreApplication>
#include <QSqlQuery>

#include <chrono>
#include <cstdio>
#include <thread>

#include "Database.h"
#include "Store.h"

using namespace Qupil;
using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    const QString path = app.arguments().value(1);
    if (path.isEmpty())
        return 2;

    Database db;
    QString error;
    if (!db.open(path, &error))
        return 3;

    QSqlQuery q(db.connection());
    if (!q.exec(u"PRAGMA wal_autocheckpoint = 0"_s))
        return 4;

    Store store(&db);
    if (store.create(u"student"_s, { { u"surname"_s, u"Absturz"_s }, { u"forename"_s, u"Lena"_s } }).isEmpty())
        return 5;
    const auto students = store.select(u"student"_s, u"surname = ?"_s, { u"Absturz"_s });
    if (students.size() != 1)
        return 6;
    if (!store.update(u"student"_s, students.first().value(u"id"_s).toString(), { { u"phone"_s, u"0123"_s } }))
        return 7;

    // The parent waits for this line, checks the WAL, then kills this process.
    std::fputs("QUPIL_WAL_READY\n", stdout);
    std::fflush(stdout);

    // Keep db and store alive and the SQLite connection open.
    for (;;)
        std::this_thread::sleep_for(std::chrono::seconds(1));
}
