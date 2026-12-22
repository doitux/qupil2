// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Desktop and Android: Qt's file dialog opens files (Android: content:// URIs Qupil can read).

#include "FileImport.h"

namespace FileImport {

bool available()
{
    return false;
}

namespace {
bool s_defer = false;
std::function<void(const QString &, const QString &, const QString &)> s_waiting;
} // namespace

void pickFile(const QString &into,
              std::function<void(const QString &path, const QString &name, const QString &error)> done)
{
    (void)into;
    if (s_defer) {
        s_waiting = std::move(done);   // tests: answered later, like the system's picker
        return;
    }
    if (done)
        done(QString(), QString(), QString());
}

void deferForTests(bool defer)
{
    s_defer = defer;
    if (!defer)
        s_waiting = nullptr;
}

void finishForTests(const QString &path, const QString &name)
{
    auto done = std::move(s_waiting);
    s_waiting = nullptr;
    if (done)
        done(path, name, QString());
}

} // namespace FileImport
