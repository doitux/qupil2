// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

#include "Store.h"

namespace Qupil {

/*!
    A folder on a server (Nextcloud via WebDAV) or, in tests, in memory.
    Calls block; FolderSync runs in a worker thread.
*/
class RemoteFolder
{
public:
    virtual ~RemoteFolder() = default;
    //! Creates the folder (and does nothing if it exists)
    virtual bool makeFolder(const QString &path) = 0;
    //! Names of files and folders (folders end with "/"); nullopt on error, empty if missing
    virtual std::optional<QStringList> list(const QString &path) = 0;
    //! nullopt on error or if the file does not exist (see lastErrorWasNotFound)
    virtual std::optional<QByteArray> read(const QString &path) = 0;
    virtual bool write(const QString &path, const QByteArray &data) = 0;
    //! Writes a file that must not be there yet: the server refuses to write over one, also when
    //! it appeared this moment (then lastErrorWasThere)
    virtual bool create(const QString &path, const QByteArray &data) = 0;
    //! Renames a file or folder (the target must not exist)
    virtual bool move(const QString &from, const QString &to) = 0;
    //! Deletes a file; true also when it was not there
    virtual bool remove(const QString &path) = 0;
    virtual QString lastError() const = 0;
    virtual bool lastErrorWasNotFound() const = 0;
    virtual bool lastErrorWasThere() const = 0;
};

/*!
    Sync through a shared folder, end-to-end encrypted with the sync password.

    Qupil/
      key.json                         salt and a check value for the password
      devices/<device>.bin             name, last sync and Qupil version of every device
      changes/<device>/<first>-<last>.bin   the change log of each device in batches

    Each device only writes its own folder and reads all others, so nothing is
    ever overwritten by two devices. Everything except key.json is encrypted.
*/
class FolderSync
{
public:
    enum class Status {
        Ok,
        NoPassword,       //!< the folder is set up, the password is needed on this device
        AlreadyThere,     //!< a new folder was to be set up, but there is one
        WrongPassword,
        Outdated,         //!< another device wrote with a newer version of Qupil
        Failed            //!< network or server problem, see error()
    };

    //! Another device of the folder, as it described itself at its last sync
    struct Device
    {
        QString id;
        QString name;
        QString platform;
        QString app;        //!< its Qupil, e.g. "2.0.0 (0c34f48)"; empty: an older Qupil
        QString lastSync;   //!< ISO, UTC
        int schema = -1;    //!< its database layout (Schema::Version); -1: an older Qupil that does not tell
    };

    struct Stats
    {
        int uploaded = 0;
        int downloaded = 0;
        int applied = 0;
        qint64 maxTime = 0;   //!< latest received time (for our clock)
        QList<Device> devices;   //!< the other devices
        QStringList removedDevices;   //!< of setDevicesToRemove: deleted (or not there)
        QStringList broughtBack;   //!< students (Store::bringBackHidden)
    };

    FolderSync(Store *store, RemoteFolder *remote, const QString &root = QStringLiteral("Qupil"));

    //! Is the folder set up already (key.json exists)? nullopt on error
    std::optional<bool> isSetUp();
    //! Devices whose changes are in the folder (readable without the password); nullopt on error
    std::optional<QStringList> origins();
    //! What loadInto brought
    struct Loaded
    {
        Status status = Status::Failed;
        int applied = 0;   //!< changes that arrived
        bool hasData = false;   //!< students, lessons or appointments (not just default lists)
        QString error;
        bool complete() const { return status == Status::Ok && hasData; }
    };
    /*!
        Replacing a device's data by the folder's, first step (review round 15): the whole
        folder is loaded into a new database at \a path, with the same run as every sync, but
        only reading: nothing is written into the folder (the sync after the swap does that).
        Complete only with students, lessons or appointments, not just default lists.
        Only when complete() the database is there, closed and ready to be swapped in – it is
        exactly what replaces the data. Otherwise the file is removed and the device's data
        stay as they are: an empty folder, a broken, empty or too new batch, a folder that
        changed meanwhile (another password) never empty the device.
    */
    static Loaded loadInto(const QString &path, RemoteFolder *remote, const QByteArray &key,
                           const QString &deviceName, const QString &app,
                           const QString &root = QStringLiteral("Qupil"));
    /*!
        First device: creates key.json for this password. Other devices: checks
        the password. Returns the key to keep on this device (empty on failure).
    */
    //! What the user was asked about (review round 3): only the folder that is there (else
    //! NoPassword), only a new one (else AlreadyThere, nothing opened or overwritten), or
    //! whichever it is (tests; the app always knows)
    enum class Want { Existing, New, Either };
    QByteArray unlock(const QString &password, Status *status, Want want = Want::Either);
    //! The name under which unlock() or startOver() kept a folder that had data but no key.json
    //! (deleted on the server): nobody can read it with a new password (review round 4)
    QString keptAs() const { return m_keptAs; }
    //! It was put aside because the user started over (not because its key file was unusable)
    bool keptByStartingOver() const { return m_keptByStartingOver; }
    /*!
        Starts over with this device's data: the existing folder is kept under
        a new name (Qupil-2026-10-15-1420) and a new one is set up for this
        password. Other devices then need the (new) password again.
    */
    QByteArray startOver(const QString &password, Status *status);
    /*!
        Uploads this device's new changes and applies those of the others.
        NoPassword if the folder was removed or started over, WrongPassword if
        the key does not fit any more (password changed on another device).
    */
    Status run(const QByteArray &key, const QString &deviceName, Stats *stats);

    QString error() const { return m_error; }
    //! What this Qupil is, for the other devices (in this device's file): e.g. "2.0.0 (0c34f48)"
    void setAppVersion(const QString &app) { m_app = app; }
    /*!
        Device files to delete at the next run: ids this device had before (a new database
        gets a new id) and devices taken out of the list by hand. Only the small file with
        name and version goes; their changes stay for the others. A device still in use
        writes its file again at its next sync. Stats::removedDevices says which went.
    */
    void setDevicesToRemove(const QStringList &ids) { m_removeDevices = ids; }

    //! Changes per file (also the unit of upload)
    static constexpr int BatchSize = 2000;

private:
    bool fail(const QString &message);
    QString path(const QString &relative) const;
    QString moveAside();
    //! Does the key still belong to key.json?
    Status checkKey(const QByteArray &key);

    Store *m_store;
    RemoteFolder *m_remote;
    QString m_root;
    QString m_keptAs;
    bool m_keptByStartingOver = false;
    QString m_error;
    QString m_app;
    QStringList m_removeDevices;
    bool m_readOnly = false;   //!< loadInto: download only, nothing written into the folder
};

//! Changes as compact, compressed bytes (sync files and Wi-Fi messages)
namespace SyncFormat {
//! 2: one change per record and write (Qupil 2 builds since October 2026)
constexpr int Version = 2;
//! Format 3 is available separately, but not used by FolderSync or Wi-Fi yet.
constexpr int Version3 = 3;
QByteArray encode(const QList<Change> &changes);
//! Versions 1 and 2; version: the one found (also when it is not readable)
std::optional<QList<Change>> decode(const QByteArray &data, int *version = nullptr);

/*!
    Format 3: {"v":3,"changes":[[origin, seq, ms, counter, entity, id, fields, schema], …]}
    Each change keeps the schema version that originally wrote it. The schema is an
    integer >= 1 or null for an explicitly unknown legacy schema. Missing or invalid
    schema values make the whole batch unreadable. Format 3 does not promote old
    schemas to the current one.
*/
QByteArray encodeV3(const QList<Change> &changes);
//! Only format 3; version: the one found (also when it is not readable)
std::optional<QList<Change>> decodeV3(const QByteArray &data, int *version = nullptr);
} // namespace SyncFormat

} // namespace Qupil
