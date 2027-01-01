// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QDateTime>
#include <QHash>
#include <QList>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QVariantMap>

#include <optional>
#include <utility>

namespace Qupil {

class Database;
struct EntityDef;

//! One write of a record (a new record or changed fields), as stored in the
//! change log and exchanged between devices
struct Change
{
    //! -1: the schema this change was written under is not known (legacy formats)
    static constexpr int SchemaUnknown = -1;

    QString origin;       // device that made the change
    qint64 seq = 0;       // per-origin sequence number
    qint64 time = 0;      // hybrid clock (HybridClock)
    QString entity;
    QString rowId;
    QVariantMap fields;   // the new values
    int schema = SchemaUnknown;   //!< schema version that originally wrote this change

    //! Order of all changes, the same on every device: later time first, the device id decides a tie
    bool isNewerThan(qint64 otherTime, const QString &otherOrigin) const
    {
        return time != otherTime ? time > otherTime : origin > otherOrigin;
    }
};

//! Highest sequence number known per origin device
using VersionVector = QHash<QString, qint64>;

/*!
    All writes to synchronised data. A write goes to the table, to the change
    log and to the clock in one transaction, so any device can later merge it
    field by field ("newest time wins").

    The clock of a record is kept once for the whole record (when it was
    created) and once more only for each field changed after that.
*/
class Store : public QObject
{
    Q_OBJECT

public:
    explicit Store(Database *db, QObject *parent = nullptr);

    Database *database() const { return m_db; }

    //! New record; returns its id (taken from fields["id"] if given)
    QString create(const QString &entity, const QVariantMap &fields);
    //! Changes only the fields whose value differs; returns false on error
    bool update(const QString &entity, const QString &id, const QVariantMap &fields);
    //! Marks the record as deleted (tombstone, synchronised like any other field)
    bool remove(const QString &entity, const QString &id);
    /*!
        The value of "deleted" that says why: not taken out by itself, but the whole was deleted. An
        event with its programme, which stays under it; a student with their pieces, which carry it
        too. An older Qupil writes 1 for everything, and reads every value but 0 as deleted.
    */
    static constexpr int Whole = 2;
    bool removeWhole(const QString &entity, const QString &id);
    /*!
        Replaces a value by another form of the same content (packed, a newer
        layout) in the table and in the change log, without a new change: every
        device makes that form itself, so nothing needs to travel and the old
        form does not stay in the log. Only where the value is still from.
    */
    bool rewrite(const QString &entity, const QString &id, const QString &field, const QString &from,
                 const QString &to);

    QVariantMap get(const QString &entity, const QString &id) const;
    /*!
        The only way to delete a record that is never changed (Schema::isImmutable): sets
        deleted, nothing else, one way. Meant for deleting a student with its history.
    */
    bool retire(const QString &entity, const QString &id);
    /*!
        When this value was written, on whichever device (0: not known). Comes with the data, so
        every device says the same. It orders what one device wrote or already had; between two devices
        that had not synced yet it says nothing sure (their clocks may differ).
    */
    qint64 writtenAt(const QString &entity, const QString &id, const QString &field) const;
    //! Whether a row with \a id exists in \a entity (also a deleted one)
    bool exists(const QString &entity, const QString &id) const;
    //! Non-deleted rows; where/order are SQL fragments with ? placeholders
    QList<QVariantMap> select(const QString &entity, const QString &where = {},
                              const QVariantList &binds = {}, const QString &orderBy = {}) const;

    //! Groups many writes into one transaction and one notification
    void beginBatch();
    bool endBatch(bool commit = true);
    /*!
        A batch that begins before something is looked at and is given up when the function returns
        early. What is read in it stays as it is until it ends: the sync, on its own connection,
        cannot write in between (Database::transaction). A function that returns early without
        having written anything leaves the batch around it as it was; one that has written takes
        the whole batch with it.
    */
    class Transaction
    {
    public:
        explicit Transaction(Store *store) : m_store(store), m_writes(store->m_writes) { m_store->beginBatch(); }
        ~Transaction()
        {
            if (m_store)
                m_store->endBatch(m_store->m_batchDepth > 1 && m_store->m_writes == m_writes);
        }
        Transaction(const Transaction &) = delete;
        Transaction &operator=(const Transaction &) = delete;
        //! Ends it: written with \a ok, given up without; true when it was written
        bool end(bool ok) { return std::exchange(m_store, nullptr)->endBatch(ok) && ok; }

    private:
        Store *m_store;
        quint64 m_writes;
    };

    // ------------------------------------------------------------- sync
    /*!
        After an update that added entities: applies the changes for them that the
        change log already holds (received while this device was older and did not
        know them). Runs once; returns the number of records written, -1 on error.
    */
    int catchUp();
    /*!
        Changes received from a newer Qupil that this version cannot show yet: records of
        an entity it does not know, fields it does not know. They stay in the log (relayed
        to the other devices, catchUp() after the update). Counted by applyRemote().
    */
    int heldBack() const;
    /*!
        Counts the held-back changes again when the database layout changed since the last
        count (after an update, or the first start of a version that counts them): what
        this version now knows is no longer held back. Records of an unknown entity are
        counted; unknown fields only from then on (applyRemote).
    */
    void recountHeldBack();

    VersionVector versionVector() const;
    //! Changes the other side has not seen yet, oldest first
    QList<Change> changesSince(const VersionVector &known, int limit = 5000) const;
    //! Changes of one device after a sequence number, in order
    QList<Change> changesOf(const QString &origin, qint64 afterSeq, int limit = 5000) const;
    //! Merges changes from another device; returns how many changed local data
    int applyRemote(const QList<Change> &changes);
    //! The time of the last change known here
    qint64 lastTime() const;
    //! What was deleted after that time went with this student (or lesson): not taken out on purpose
    bool rememberGoneWith(const QString &student, qint64 after);
    //! The same for plans that became a note or tasks, or were joined with the next one: nobody deleted
    //! what another device had added to them. After removing it
    bool rememberTakenOver(const QString &plan);
    /*!
        A student deleted on one device while another had something of theirs that was not synced
        yet: a note at a deleted lesson would be stored, and seen nowhere (S1, OP-103). After a
        sync (not in the middle of one: the deletion may still come) such students are there
        again, as former ones without a lesson (decision of 29.12.2026, variant A). Returns their
        names. beginSync() before: what a new device gets with its first sync is history.
    */
    void beginSync();
    QStringList bringBackHidden();
    //! The names of all students (or events) brought back that were not told yet; told from now on
    QStringList takeBroughtBack(bool events = false);
    //! Something is there again since the views were loaded, also when nobody has to be told
    bool takeViewsOutdated();

    //! Field values as stored in the change log ({"field": value, …})
    static QString encodeFields(const QVariantMap &fields);
    static QVariantMap decodeFields(const QString &json);
    //! One value as "[value]" (sync format 1)
    static QString encodeValue(const QVariant &value);
    static QVariant decodeValue(const QString &json);

    QString lastError() const { return m_lastError; }
    //! Reads that failed since the start: get() and select() then return nothing, as for "not there"
    int failedReads() const { return m_failedReads; }

    //! Tells all views to reload, e.g. after the database file was replaced
    void notifyReset();

signals:
    //! Data of these entities changed (local or remote); views reload
    void dataChanged(const QStringList &entities);
    //! Something was saved for somebody deleted elsewhere: they are there again (takeBroughtBack)
    void cameBack();

private:
    bool markDeleted(const QString &entity, const QString &id, int how);
    bool isHidden(const QVariantMap &membership) const;
    bool wasTakenOver(const QString &entity, const QString &id) const;
    bool playedByADeletedStudent(const QVariantMap &item) const;
    bool ofSomebodyDeleted(const Change &c) const;
    QString eventOf(const QString &entity, const QString &id) const;
    QStringList shownInArchive(const Change &c) const;
    QString reminderOf(const Change &c) const;
    QStringList mayBeHidden(const Change &c, bool applied, const QStringList &before, const QString &ownerBefore) const;
    bool deletedHere(const QString &entity, const QString &id) const;
    bool hasWritten() const;
    bool writtenHere(const QString &entity, const QString &id) const;
    bool isAboutWrittenHere(const QString &reason) const;
    bool wroteAfterDeletion(const QString &entity, const QString &id) const;
    bool isAsBefore(const QString &entity, const QString &id, const QString &field, qint64 time) const;
    bool showWritten(const QString &entity, const QString &id, const QVariantMap &fields);
    std::optional<QStringList> bringBack(const QStringList &found, bool own);
    bool goneWith(const QString &student, const QString &entity, const QString &id) const;
    bool hasOwnWriting(const QString &student) const;
    //! When a value was written and by which device (local number)
    struct Clock
    {
        qint64 time = 0;
        int origin = 0;
        bool isNull() const { return origin == 0; }
    };
    bool isFromHere(const Clock &c) const;
    bool isNewer(const Clock &a, const Clock &b) const;
    //! Clocks of a record: field '' is the record's own
    QHash<QString, Clock> clocks(const QString &entity, const QString &id) const;
    //! Writes the fields of a change that are newer than ours: 1 written, 0 nothing newer, -1 error.
    //! With \a onlyField: just that field, compared only with its own clock (catchUp() of a new field)
    int merge(const EntityDef *def, const Change &c, int origin, const QString &onlyField = {});
    bool setClocks(const EntityDef *def, const QString &id, const QStringList &written, bool complete,
                   const QHash<QString, Clock> &before, const Clock &clock);
    bool writeFields(const EntityDef *def, const QString &id, const QVariantMap &fields);
    static QVariantMap changes(const QString &entity, const QVariantMap &current, const QVariantMap &fields);
    bool writeLocal(const EntityDef *def, const QString &id, const QVariantMap &fields);
    bool logChange(int origin, const Change &c, bool own = false);
    void touched(const QString &entity);
    void flushNotifications();
    bool fail(const QString &message);

    Database *m_db;
    int m_batchDepth = 0;
    mutable int m_failedReads = 0;
    quint64 m_writes = 0;   // writes begun, also failed ones (Transaction)
    bool m_batchOk = true;
    QSet<QString> m_pending;
    bool m_bringingBack = false;
    bool m_cameBack = false;   // told with the commit
    QString m_lastError;
};

} // namespace Qupil
