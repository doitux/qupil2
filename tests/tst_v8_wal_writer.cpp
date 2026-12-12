// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Test helper: writes committed changes into a V8 database, reports readiness,
// and keeps the SQLite connection open until the parent kills this process.
// Artificial data only.
//
// With "--hold" the helper only opens the database, reports readiness and waits
// for commands on stdin. It is used to prove that another Qupil process cannot
// write while V9 recovery owns the database. Commands:
//   STORE_WRITE  -> normal Store update (uses Database::transaction())
//   RAW_WRITE    -> raw SQL update that bypasses Database/Store checks
//   QUIT         -> exit cleanly

#include <QCoreApplication>
#include <QSqlQuery>

#include <chrono>
#include <cstdio>
#include <iostream>
#include <string>
#include <thread>

#include "Database.h"
#include "Store.h"
#include "V9Migration.h"
#include "V9RecoveryLock.h"

using namespace Qupil;
using namespace Qt::StringLiterals;

namespace {

void printLine(const char *line)
{
    std::fputs(line, stdout);
    std::fputc('\n', stdout);
    std::fflush(stdout);
}

int holdMode(Database &db)
{
    QSqlQuery busy(db.connection());
    busy.exec(u"PRAGMA busy_timeout = 300"_s);
    printLine("QUPIL_HOLD_READY");

    std::string command;
    while (std::getline(std::cin, command)) {
        if (command == "STORE_WRITE") {
            Store store(&db);
            const QList<QVariantMap> rows = store.select(u"student"_s, {}, {});
            bool ok = false;
            if (!rows.isEmpty()) {
                ok = store.update(u"student"_s, rows.first().value(u"id"_s).toString(),
                                  { { u"phone"_s, u"HELPER_STORE"_s } });
            }
            printLine(ok ? "QUPIL_STORE_WRITE_OK" : "QUPIL_STORE_WRITE_FAILED");
        } else if (command == "RAW_WRITE") {
            QSqlQuery q(db.connection());
            const bool ok = q.exec(u"UPDATE student SET notes = 'HELPER_RAW' "
                                   "WHERE id = (SELECT id FROM student WHERE deleted = 0 "
                                   "ORDER BY id LIMIT 1)"_s)
                            && q.numRowsAffected() > 0;
            printLine(ok ? "QUPIL_RAW_WRITE_OK" : "QUPIL_RAW_WRITE_FAILED");
        } else if (command == "QUIT") {
            return 0;
        }
    }
    return 0;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    const QString path = app.arguments().value(1);
    if (path.isEmpty())
        return 2;

    if (app.arguments().contains(u"--lock-only"_s)) {
        V9RecoveryLock lock(path);
        QString lockError;
        if (!lock.acquire(&lockError))
            return 8;
        printLine("QUPIL_LOCK_READY");
        for (;;)
            std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    Database db;
    QString error;
    if (!db.open(path, &error)) {
        // Test helper for recovery: a produced V9 database is opened through the
        // protected test entry, exactly like the migration tests do.
        if (Database::schemaVersionOf(path) != 9
            || !V9Migration::openProtectedV9(db, path, &error))
            return 3;
    }

    if (app.arguments().contains(u"--hold"_s))
        return holdMode(db);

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
    printLine("QUPIL_WAL_READY");

    // Keep db and store alive and the SQLite connection open.
    for (;;)
        std::this_thread::sleep_for(std::chrono::seconds(1));
}
