// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

#pragma once

#include <QByteArray>
#include <QMap>
#include <QString>
#include <QStringList>

class QSqlDatabase;

namespace Qupil {

/*!
    A data-neutral report of what a database holds (.qupil-wissen/themen/qupil2-datenbewahrung.md
    §1): rows per table, date ranges and a checksum per table over all of its rows. No names,
    no texts – only numbers, dates and hashes – so it can be shown, logged or compared with the
    report of a backup. Two reports are equal when the data is the same.
*/
struct Inventory
{
    QMap<QString, qint64> rows;            //!< table → rows (including deleted ones)
    QMap<QString, qint64> visible;         //!< table → rows not deleted
    QMap<QString, QString> firstDate;      //!< e.g. "note.date" → earliest
    QMap<QString, QString> lastDate;       //!< e.g. "note.date" → latest
    QMap<QString, QByteArray> checksums;   //!< table → SHA-256 (hex) of all rows, ordered by id
    QMap<QString, QString> origin;         //!< meta keys about a take-over from Qupil 1.x
    QString error;                         //!< set when a table could not be read

    //! The report of \a db (an open connection; read only)
    static Inventory of(const QSqlDatabase &db);

    bool isValid() const { return error.isEmpty() && !rows.isEmpty(); }
    //! Same data: rows, dates and checksums (the origin is compared as well)
    bool operator==(const Inventory &other) const;
    bool operator!=(const Inventory &other) const { return !(*this == other); }
    //! The tables whose rows or checksums differ, for a message
    QStringList differences(const Inventory &other) const;
    //! One line per table, numbers and dates only
    QString toText() const;

    //! The tables of the report
    static const QStringList &tables();
};

} // namespace Qupil
