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
    A blocking connection that carries whole messages (frames): TCP in the
    app, an in-memory pipe in the tests. Used from one worker thread.
*/
class FrameChannel
{
public:
    virtual ~FrameChannel() = default;
    virtual bool send(const QByteArray &frame) = 0;
    //! nullopt on timeout, error or when the other side closed the connection
    virtual std::optional<QByteArray> receive() = 0;
};

/*!
    Sync between two devices in the same Wi-Fi, without a server.

    Pairing: one device shows a 6-digit code, the other enters it. Both run
    CPace (a password-authenticated key exchange on X25519 with Elligator 2):
    whoever listens in learns nothing about the code, and an attacker in the
    middle gets exactly one guess per attempt. Over that channel the devices
    exchange their long-term X25519 keys.

    Sync: the paired devices authenticate each other with their long-term keys
    and fresh ephemeral keys (like Noise KK), then exchange version vectors and
    the changes the other side is missing. Every frame after the greeting is
    encrypted (XChaCha20-Poly1305) and numbered, so nothing can be read,
    changed, repeated or reordered.

    Order, so neither side waits for the other: the client sends its changes,
    then the server sends its own.
*/
namespace WifiSync {

//! 2: sync format 2 (one change per record and write)
constexpr int ProtocolVersion = 2;

//! This installation (not the database: that one gets a new id on restore)
struct Identity
{
    QString id;
    QString name;
    QByteArray secretKey;
    QByteArray publicKey;
    QString app;   //!< this Qupil, e.g. "2.0.0 (0c34f48)": told to the other device with Schema::Version
    QStringList capabilities;   //!< additive epoch/capability advertisement; empty for older clients
    qint64 epoch = 0;           //!< active sync epoch; 0: the unchanged V8 stream
};

//! A paired device
struct Peer
{
    QString id;
    QString name;
    QByteArray publicKey;
    bool hasData = false;   //!< told while pairing: the device already had data
    //! Told while pairing: devices in its change log. A device in both logs means
    //! the same data (synchronised before, e.g. through the Nextcloud)
    QStringList history;
    //! Its Qupil and database layout, as it told when pairing or at the last sync.
    //! schema 0: not known yet; -1: an older Qupil that does not tell
    QString app;
    int schema = 0;
    QStringList capabilities;   //!< empty for an older Qupil that does not tell
    qint64 epoch = 0;           //!< 0: the unchanged V8 stream
};

enum class Status {
    Ok,
    WrongCode,        //!< pairing: the code did not match
    NotPairing,       //!< pairing: the other device does not show a code (any more)
    UnknownDevice,    //!< sync: the other device does not know us (not paired or removed)
    Refused,          //!< sync: the other device paused the sync with us
    AuthFailed,       //!< sync: keys do not match (paired again elsewhere?)
    Outdated,         //!< the other device speaks another protocol version
    V9Protected,      //!< a V9 or transition database: the legacy transport is blocked
    Failed            //!< connection or data problem
};

struct Stats
{
    int sent = 0;        //!< changes sent
    int received = 0;    //!< changes received
    int applied = 0;     //!< of those, newer than what we had
    qint64 maxTime = 0;  //!< latest received time (for our clock)
    QString peerApp;     //!< the other device's Qupil (see Peer::app)
    int peerSchema = -1; //!< the other device's database layout; -1: an older Qupil that does not tell
    QStringList peerCapabilities;   //!< empty for an older Qupil that does not tell
    qint64 peerEpoch = 0;           //!< 0: the unchanged V8 stream
};

//! Client: pairs with the device that shows code. On success, *peer is that device.
//! hasData and history: what the other device is told about the data here (see Peer)
Status pair(FrameChannel *channel, const Identity &me, const QString &code, bool hasData, const QStringList &history,
            Peer *peer, QString *error = nullptr);

//! Client: syncs with a paired device
Status sync(FrameChannel *channel, Store *store, const Identity &me, const Peer &peer, Stats *stats,
            QString *error = nullptr);

//! What the server allows when another device connects
struct ServerState
{
    QList<Peer> peers;          //!< paired devices
    QStringList paused;         //!< paired, but sync is paused until the user decides
    QString pairingCode;        //!< empty: not in pairing mode
    bool hasData = false;
    QStringList history;        //!< devices in this database's change log (see Peer)
};

struct ServeResult
{
    enum Kind { None, Paired, Synced };
    Status status = Status::Failed;
    Kind kind = None;
    Peer peer;                  //!< the other device (for Paired: new)
    Stats stats;
    QString error;
};

//! Server: answers one connection (pairing or sync)
ServeResult serve(FrameChannel *channel, Store *store, const Identity &me, const ServerState &state);

//! "482913" from "482 913", "482-913"
QString normalizeCode(const QString &code);
//! A new random 6-digit code
QString newCode();

} // namespace WifiSync
} // namespace Qupil
