// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QString>
#include <QVariantMap>

#include <functional>

namespace Qupil::TakeOver {

struct Outcome
{
    bool ok = false;
    QString error;
    QString kind;          //!< "legacy" | "backup"
    QString source;        //!< for display
    QString newDatabase;   //!< ready file in the work folder
    QString legacyCopy;    //!< legacy: the copy of the 1.x database in the backups folder
    QVariantMap summary;
};

/*!
    Takes over the data the user picked: a Qupil 1.x database or data folder, or a
    Qupil 2 backup. Runs in a worker thread, with its own connections and files.

    The picked file is only ever read: it is copied into \a workDir first (with its
    WAL file, folded in), and everything else happens on that copy. The result is
    \c workDir/import.db, ready to replace the live database.

    A Qupil 1.x database is also kept as it was taken over, as
    \c qupil1-<time>.db in \a backupDir (none if \a backupDir is empty).

    \a shownAs replaces the path in messages and in the database's notes on
    where the data came from (e.g. the file name for a temporary copy).
*/
Outcome run(const QString &source, const QString &workDir, const QString &backupDir,
            const std::function<void(int percent, const QString &step)> &progress = {},
            const QString &shownAs = {});

//! Copies a file (also from content:// URIs) in chunks
bool copyFile(const QString &from, const QString &to, QString *error);

//! Removes a database file with its WAL, shared memory and journal files
void removeDatabaseFiles(const QString &path);

/*!
    Moves a database that cannot be opened to \a keepAs, together with its WAL, shared
    memory and journal files (keepAs + "-wal" …): the data may be in the WAL alone, when
    the main file is missing or empty. Returns false when a file that is there could not be
    moved; then the files already moved are put back, so the set stays together at the old
    place, and nothing must be deleted. Files that are not there are fine.
*/
bool keepDatabaseFiles(const QString &path, const QString &keepAs);

/*!
    Puts \a replacement (a database file; empty: a new, empty one) in the place of the data
    at \a live, all or nothing (S1). The data there is first moved aside to \a holdAs with
    its WAL (keepDatabaseFiles), then the replacement moved in and \a openLive called. When
    a move or the opening fails, the replacement goes back to its place, or to \a asideAs if
    that is not possible (a new empty file is removed), and the data from before comes back
    to \a live. The caller removes \a holdAs after Swapped; after Held the data from before
    is still there and must be kept.
*/
enum class Swap { Swapped, Restored, Held };
Swap swapInto(const QString &live, const QString &replacement, const QString &holdAs,
              const std::function<bool()> &openLive, const QString &asideAs = {});

//! Local time for file names: yyyy-MM-dd-HHmmss
QString timestamp();

} // namespace Qupil::TakeOver
