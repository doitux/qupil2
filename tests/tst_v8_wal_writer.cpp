// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Test helper: writes committed changes into a V8 database and exits without
// closing SQLite, leaving an uncheckpointed WAL behind. Artificial data only.

#include <QCoreApplication>
#include <QSqlQuery>
#include <cstdlib>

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

    // No Database/Store destructors and no SQLite close: the committed WAL stays.
    std::_Exit(0);
}
