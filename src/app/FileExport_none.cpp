// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
//
// Desktop and Android: Qt's file dialog chooses where a file goes.

#include "FileExport.h"

namespace FileExport {

bool available()
{
    return false;
}

namespace {
bool s_defer = false;
std::function<void(bool, const QString &)> s_waiting;
} // namespace

void exportFile(const QString &path, std::function<void(bool saved, const QString &name)> done)
{
    (void)path;
    if (s_defer) {
        s_waiting = std::move(done);   // tests: answered later, like the system's dialog
        return;
    }
    if (done)
        done(false, QString());
}

void deferForTests(bool defer)
{
    s_defer = defer;
    if (!defer)
        s_waiting = nullptr;
}

void finishForTests(bool saved, const QString &name)
{
    auto done = std::move(s_waiting);
    s_waiting = nullptr;
    if (done)
        done(saved, name);
}

} // namespace FileExport
