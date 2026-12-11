// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

/*!
    End-to-end encryption for the sync (Monocypher):
    XChaCha20-Poly1305 for data, Argon2id for the sync password,
    X25519 for pairing devices, BLAKE2b for hashing.
*/
namespace Qupil::Crypto {

constexpr int KeySize = 32;
constexpr int SaltSize = 16;

QByteArray randomBytes(int size);

struct KdfParams
{
    int memoryKiB = 64 * 1024;
    int passes = 3;
};

//! 32-byte key from the sync password (slow on purpose)
QByteArray deriveKey(const QString &password, const QByteArray &salt, KdfParams params = {});

//! nonce (24) + MAC (16) + cipher text. ad is authenticated but not encrypted.
QByteArray seal(const QByteArray &key, const QByteArray &plainText, const QByteArray &ad = {});
//! nullopt if the key is wrong or the data was changed
std::optional<QByteArray> open(const QByteArray &key, const QByteArray &sealed, const QByteArray &ad = {});

//! BLAKE2b, optionally keyed
QByteArray hash(const QByteArray &data, int size = 32, const QByteArray &key = {});

struct KeyPair
{
    QByteArray secretKey;
    QByteArray publicKey;
};
KeyPair x25519KeyPair();

//! Long-term EdDSA key pair for signed epoch documents (64/32 bytes).
struct SigningKeyPair
{
    QByteArray secretKey;
    QByteArray publicKey;
};
SigningKeyPair signingKeyPair();
//! Deterministic test key pair; \a seed is wiped like Monocypher does.
SigningKeyPair signingKeyPairFromSeed(QByteArray seed);
//! Public key of a 64-byte EdDSA secret key; empty for an invalid key
QByteArray signingPublicKey(const QByteArray &secretKey);
//! EdDSA signature (64 bytes) over \a message; empty for an invalid key
QByteArray sign(const QByteArray &secretKey, const QByteArray &message);
//! True only for a valid signature by \a publicKey over exactly \a message
bool verify(const QByteArray &publicKey, const QByteArray &message, const QByteArray &signature);
QByteArray x25519PublicKey(const QByteArray &secretKey);
//! Shared key from our secret and their public key (hashed, ready to use); empty for a bad key
QByteArray x25519Shared(const QByteArray &secretKey, const QByteArray &theirPublicKey);
//! Raw X25519: the secret (scalar) times a curve point; empty if the result is the neutral point
QByteArray x25519(const QByteArray &secretKey, const QByteArray &point);
//! A curve point derived from data (BLAKE2b, then Elligator 2): nobody knows its discrete logarithm
QByteArray hashToPoint(const QByteArray &data);

//! Overwrites a secret in memory
void wipe(QByteArray &secret);

} // namespace Qupil::Crypto
