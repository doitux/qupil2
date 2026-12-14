// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QVariantMap>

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
        Replaces a value by another form of the same content (packed, a newer
        layout) in the table and in the change log, without a new change: every
        device makes that form itself, so nothing needs to travel and the old
        form does not stay in the log. Only where the value is still from.
    */
    bool rewrite(const QString &entity, const QString &id, const QString &field, const QString &from,
                 const QString &to);

    QVariantMap get(const QString &entity, const QString &id) const;
    //! Non-deleted rows; where/order are SQL fragments with ? placeholders
    QList<QVariantMap> select(const QString &entity, const QString &where = {},
                              const QVariantList &binds = {}, const QString &orderBy = {}) const;

    //! Groups many writes into one transaction and one notification
    void beginBatch();
    bool endBatch(bool commit = true);

    // ------------------------------------------------------------- sync
    /*!
        When and on which device a value was written. Used by the import of old
        tasks, which must keep the clocks of the fields they were derived from.
    */
    struct Stamp
    {
        qint64 time = 0;
        QString origin;   // device id that wrote the value
    };
    //! The stamps of all fields of a record ("" is the record's own clock)
    QHash<QString, Stamp> fieldStamps(const QString &entity, const QString &id) const;
    /*!
        Writes a record with historical stamps, without touching the local clock
        (insert or replace: the import of old tasks uses it for both). Each field
        needs its stamp (or the record stamp under ""). The change log entries keep
        this device's origin and sequence numbers, so other devices can merge and
        relay them; the field clocks keep the original device.
        The caller must have established that the write is allowed (no newer local
        edit); the method itself does not compare clocks.
    */
    bool writeDerived(const QString &entity, const QString &id, const QVariantMap &fields,
                      const QHash<QString, Stamp> &stamps, QString *error = nullptr);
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

    //! Field values as stored in the change log ({"field": value, …})
    static QString encodeFields(const QVariantMap &fields);
    static QVariantMap decodeFields(const QString &json);
    //! One value as "[value]" (sync format 1)
    static QString encodeValue(const QVariant &value);
    static QVariant decodeValue(const QString &json);

    QString lastError() const { return m_lastError; }

    //! Tells all views to reload, e.g. after the database file was replaced
    void notifyReset();

signals:
    //! Data of these entities changed (local or remote); views reload
    void dataChanged(const QStringList &entities);

private:
    //! When a value was written and by which device (local number)
    struct Clock
    {
        qint64 time = 0;
        int origin = 0;
        bool isNull() const { return origin == 0; }
    };
    bool isNewer(const Clock &a, const Clock &b) const;
    //! Clocks of a record: field '' is the record's own
    QHash<QString, Clock> clocks(const QString &entity, const QString &id) const;
    //! Writes the fields of a change that are newer than ours: 1 written, 0 nothing newer, -1 error.
    //! With \a onlyField: just that field, compared only with its own clock (catchUp() of a new field)
    int merge(const EntityDef *def, const Change &c, int origin, const QString &onlyField = {});
    bool setClocks(const EntityDef *def, const QString &id, const QStringList &written, bool complete,
                   const QHash<QString, Clock> &before, const Clock &clock);
    bool writeFields(const EntityDef *def, const QString &id, const QVariantMap &fields);
    bool writeLocal(const EntityDef *def, const QString &id, const QVariantMap &fields);
    bool logChange(int origin, const Change &c);
    void touched(const QString &entity);
    void flushNotifications();
    bool fail(const QString &message);

    Database *m_db;
    int m_batchDepth = 0;
    bool m_batchOk = true;
    QSet<QString> m_pending;
    QString m_lastError;
};

} // namespace Qupil
