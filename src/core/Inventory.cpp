// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#include "Inventory.h"

#include "Schema.h"

#include <QCryptographicHash>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>

using namespace Qt::StringLiterals;

namespace Qupil {

namespace {

//! Date columns whose range the report shows
const QList<QPair<QString, QString>> &dateColumns()
{
    static const QList<QPair<QString, QString>> list {
        { u"note"_s, u"date"_s }, { u"piece"_s, u"start_date"_s }, { u"task"_s, u"date"_s },
        { u"plan"_s, u"date"_s }, { u"membership"_s, u"start_date"_s }, { u"event"_s, u"date"_s },
        { u"student_archive"_s, u"archived_on"_s },
    };
    return list;
}

} // namespace

const QStringList &Inventory::tables()
{
    // Every synchronised table of every schema version (also those of a test database with a
    // newer version), then the change log: derived, so a new table can never be missed
    static const QStringList list = [] {
        QStringList l;
        for (const EntityDef &e : Schema::entities())
            l << e.name;
        l << u"change_log"_s;
        return l;
    }();
    return list;
}

Inventory Inventory::of(const QSqlDatabase &db)
{
    Inventory r;
    const QStringList present = db.tables();
    for (const QString &table : tables()) {
        if (!present.contains(table))
            continue;   // an older schema: the table is simply not there
        QSqlQuery q(db);
        const bool hasDeleted = db.record(table).contains(u"deleted"_s);
        const bool hasId = db.record(table).contains(u"id"_s);
        // All columns of all rows, in a fixed order: a hash of them changes with any value
        // (an older change log has other columns: then the order it was written in, so the
        // check before a migration works on every layout)
        const bool logColumns = db.record(table).contains(u"origin"_s) && db.record(table).contains(u"seq"_s);
        const QString order = hasId ? u" ORDER BY id"_s : logColumns ? u" ORDER BY origin, seq"_s : u" ORDER BY rowid"_s;
        if (!q.exec(u"SELECT * FROM %1%2"_s.arg(table, order))) {
            r.error = table + u": "_s + q.lastError().text();
            return r;
        }
        QCryptographicHash hash(QCryptographicHash::Sha256);
        qint64 rows = 0, visible = 0;
        const int deletedColumn = hasDeleted ? q.record().indexOf(u"deleted"_s) : -1;
        while (q.next()) {
            ++rows;
            if (deletedColumn < 0 || q.value(deletedColumn).toInt() == 0)
                ++visible;
            const QSqlRecord rec = q.record();
            for (int i = 0; i < rec.count(); ++i) {
                hash.addData(rec.fieldName(i).toUtf8());
                hash.addData(QByteArrayView("=", 1));
                hash.addData(q.value(i).toString().toUtf8());
                hash.addData(QByteArrayView("\x1f", 1));
            }
            hash.addData(QByteArrayView("\x1e", 1));
        }
        r.rows.insert(table, rows);
        r.visible.insert(table, visible);
        r.checksums.insert(table, hash.result().toHex());
    }
    for (const auto &[table, column] : dateColumns()) {
        if (!present.contains(table) || !db.record(table).contains(column))
            continue;
        QSqlQuery q(db);
        const QString deleted = db.record(table).contains(u"deleted"_s) ? u" AND deleted = 0"_s : QString();
        if (q.exec(u"SELECT MIN(%2), MAX(%2) FROM %1 WHERE %2 <> ''%3"_s.arg(table, column, deleted)) && q.next()) {
            r.firstDate.insert(table + u'.' + column, q.value(0).toString());
            r.lastDate.insert(table + u'.' + column, q.value(1).toString());
        }
    }
    if (present.contains(u"meta"_s)) {
        QSqlQuery q(db);
        if (q.exec(u"SELECT key, value FROM meta WHERE key IN ('imported_from', 'imported_revision', 'imported_at', "
                   u"'imported_copy')"_s))
            while (q.next())
                r.origin.insert(q.value(0).toString(), q.value(1).toString());
    }
    return r;
}

bool Inventory::operator==(const Inventory &other) const
{
    return error == other.error && rows == other.rows && visible == other.visible && firstDate == other.firstDate
           && lastDate == other.lastDate && checksums == other.checksums && origin == other.origin;
}

QStringList Inventory::differences(const Inventory &other) const
{
    QStringList out;
    QStringList keys = rows.keys();
    for (const QString &k : other.rows.keys())
        if (!keys.contains(k))
            keys << k;
    for (const QString &table : std::as_const(keys))
        if (rows.value(table, -1) != other.rows.value(table, -1) || checksums.value(table) != other.checksums.value(table))
            out << table;
    if (origin != other.origin)
        out << u"meta"_s;
    return out;
}

QString Inventory::toText() const
{
    QStringList lines;
    if (!error.isEmpty())
        lines << u"error: "_s + error;
    for (auto it = rows.cbegin(); it != rows.cend(); ++it)
        lines << u"%1: %2 (%3 visible) %4"_s.arg(it.key()).arg(it.value()).arg(visible.value(it.key()))
                     .arg(QString::fromLatin1(checksums.value(it.key()).left(12)));
    for (auto it = firstDate.cbegin(); it != firstDate.cend(); ++it)
        lines << u"%1: %2 … %3"_s.arg(it.key(), it.value(), lastDate.value(it.key()));
    for (auto it = origin.cbegin(); it != origin.cend(); ++it)
        // A path or the name of a picked copy can name a person: only that it is there
        if (it.key() == u"imported_from"_s || it.key() == u"imported_copy"_s)
            lines << u"%1: %2"_s.arg(it.key(), it.value().isEmpty() ? u"-"_s : u"(set)"_s);
        else
            lines << u"%1: %2"_s.arg(it.key(), it.value());
    return lines.join(u'\n');
}

} // namespace Qupil
