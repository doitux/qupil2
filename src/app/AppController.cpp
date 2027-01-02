// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#include "AppController.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QDateTime>
#include <QDate>
#include <QDir>
#include <QHash>
#include <QSqlError>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QQmlEngine>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSettings>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>
#include <QUuid>
#ifdef Q_OS_WIN
#include <QProcess>
#include <qt_windows.h>
#include <appmodel.h>
#include <shellapi.h>
#endif

#include <algorithm>
#include <memory>
#include <tuple>

#include "Clock.h"
#include "Database.h"
#include "DeviceMark.h"
#include "DemoData.h"
#include "SystemBars.h"
#include "FileExport.h"
#include "TextShare.h"
#include "FileImport.h"
#include "LanguageManager.h"
#include "LegacyImporter.h"
#include "NoteFormat.h"
#include "Schema.h"
#include "Store.h"
#include "TakeOver.h"
#include "TextPack.h"

using namespace Qt::StringLiterals;
using Qupil::Database;
using Qupil::LegacyImporter;
using Qupil::Store;
using Qupil::TakeOver::copyFile;
using Qupil::TakeOver::keepDatabaseFiles;
using Qupil::TakeOver::removeDatabaseFiles;
using Qupil::TakeOver::timestamp;

namespace {

AppController *s_instance = nullptr;

constexpr int kKeepAutoBackups = 14;
constexpr int kKeepSafetyBackups = 10;
constexpr int kKeepLegacyCopies = 5;

//! Path QFile can open: local files, Android content:// URIs, plain paths
QString openablePath(const QUrl &url)
{
    if (url.isLocalFile())
        return url.toLocalFile();
    if (url.scheme().isEmpty())
        return url.path();
    return url.toString();
}

} // namespace

// ---------------------------------------------------------------------------- lifecycle

AppController::AppController(const QString &dataDir, QObject *parent)
    : QObject(parent)
    , m_dataDir(dataDir)
    , m_db(std::make_unique<Database>())
    , m_store(std::make_unique<Store>(m_db.get()))
{
    Q_ASSERT_X(!s_instance, "AppController", "only one instance allowed");
    s_instance = this;
    // Whatever closes the open data (test mode on or off, restore, take-over, reset): the windows
    // are told first, while their data is still the open one (review round 11, B1)
    // counted first: a file asked for before belongs to the old data (round 12), and a window
    // that reads App.dataGeneration when it hears of the closing reads the new count
    connect(m_db.get(), &Database::aboutToClose, this, [this] {
        ++m_dataGeneration;
        emit dataClosing();
    });
    connect(m_db.get(), &Database::settled, this, [this](Database::Belongs belongs) {
        m_fromElsewhere = belongs == Database::Belongs::FromElsewhere;
        noteDeviceId();
    });
    QDir().mkpath(m_dataDir);
    QDir().mkpath(QDir(m_dataDir).filePath(u"backups"_s));
    // Test mode is off after every start; its isolated sample database stays on disk

    if (QFileInfo(databasePath()).size() > 0) {
        QString error;
        if (openDatabase(&error)) {
            m_phase = Ready;
            noteDeviceId();   // known from the start: replaced later, the old one leaves the folder's list
            QTimer::singleShot(5000, this, &AppController::autoBackupIfDue);
        } else {
            m_startupError = error;
        }
    }
    if (m_phase == Setup)
        refreshLegacyFolders();

    connect(m_store.get(), &Store::dataChanged, this, &AppController::infoChanged);
    connect(m_store.get(), &Store::cameBack, this, &AppController::tellStudentsBack, Qt::QueuedConnection);   // the window closes first
    // Phones and tablets: test mode ends when Qupil goes to the background (the real data is
    // there again for the lesson, and for the reminders scheduled meanwhile)
    if (qGuiApp) {
        connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
            if (m_testMode && !desktop() && (state == Qt::ApplicationSuspended || state == Qt::ApplicationHidden))
                setTestMode(false);
        });
    }
}

AppController::~AppController()
{
    if (m_db) {
        disconnect(m_db.get(), nullptr, this, nullptr);   // the windows are gone already
        m_db->close();
    }
    if (s_instance == this)
        s_instance = nullptr;
}

AppController *AppController::instance()
{
    return s_instance;
}

AppController *AppController::create(QQmlEngine *, QJSEngine *)
{
    Q_ASSERT_X(s_instance, "AppController", "create the instance in main() before loading QML");
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

QString AppController::databasePath() const
{
    return QDir(m_testMode ? testFolder() : m_dataDir).filePath(u"qupil.db"_s);
}

QString AppController::testFolder() const
{
    return QDir(m_dataDir).filePath(u"testmode"_s);
}

bool AppController::setTestMode(bool on)
{
    if (on == m_testMode)
        return true;
    // Busy, or a sync or work of the practice book runs: not now, and the caller says so
    if (m_busy || m_phase != Ready || m_syncRunning > 0)
        return false;
    if (on) {
        const QString testDb = QDir(testFolder()).filePath(u"qupil.db"_s);
        const bool testDataExists = QFileInfo::exists(testDb)
                                    || QFileInfo::exists(testDb + u"-wal"_s)
                                    || QFileInfo::exists(testDb + u"-shm"_s)
                                    || QFileInfo::exists(testDb + u"-journal"_s);
        if (testDataExists) {
            // Probe the sample database first. The real database stays open and untouched
            // when the saved sample database is damaged or incompatible.
            QString probeError;
            bool usable = false;
            {
                Qupil::Database probe;
                usable = probe.openTestModeDatabase(testDb, &probeError);
            }
            if (!usable) {
                m_testModeError = qtTrId("testmode.error.open").arg(probeError);
                emit testModeErrorChanged();
                return false;
            }
            m_db->close();
            m_testMode = true;
            QString error;
            if (!openDatabase(&error)) {
                m_testMode = false;
                QString realError;
                if (!openDatabase(&realError))
                    qWarning("Test mode: cannot open the data again: %s", qPrintable(realError));
                noteDeviceId();
                m_testModeError = error;
                emit testModeErrorChanged();
                emit testModeChanged();
                emit infoChanged();
                return false;
            }
            m_testModeError.clear();
            emit testModeErrorChanged();
            m_store->notifyReset();
            emit testModeChanged();
            emit infoChanged();
            return true;
        }
        // From here on sync stops and nothing is backed up; the real data stays open (and
        // untouched) until the sample data is ready, then Qupil switches to that
        m_testModeError.clear();
        emit testModeErrorChanged();
        QDir().mkpath(testFolder());
        m_testMode = true;
        m_testPending = true;
        m_testResetPending = false;
        emit testModeChanged();
        loadDemo();
        if (!m_busy)
            abandonTestMode();
        return true;
    }
    m_db->close();
    m_testMode = false;
    QString error;
    if (!openDatabase(&error))
        qWarning("Test mode: cannot open the data again: %s", qPrintable(error));
    noteDeviceId();
    // The sample database stays in testmode/ for the next time test mode is switched on.
    m_store->notifyReset();
    emit testModeChanged();
    emit infoChanged();
    return true;
}

void AppController::clearTestModeError()
{
    if (m_testModeError.isEmpty())
        return;
    m_testModeError.clear();
    emit testModeErrorChanged();
}

void AppController::resetTestData()
{
    if (m_busy || m_phase != Ready || m_syncRunning > 0)
        return;
    m_testModeError.clear();
    emit testModeErrorChanged();
    // Only the isolated sample database is closed and removed; the real database is never
    // touched here.
    const QString testDb = QDir(testFolder()).filePath(u"qupil.db"_s);
    if (m_db->isOpen() && m_db->path() == testDb)
        m_db->close();
    QDir(testFolder()).removeRecursively();
    QDir().mkpath(testFolder());
    m_testMode = true;
    m_testPending = true;
    m_testResetPending = true;
    emit testModeChanged();
    loadDemo();
    if (!m_busy)
        abandonTestMode();
}

void AppController::abandonTestMode()
{
    m_testPending = false;
    m_testResetPending = false;
    if (!m_testMode)
        return;
    const QString testDb = QDir(testFolder()).filePath(u"qupil.db"_s);
    if (m_db->isOpen() && m_db->path() == testDb)
        m_db->close();
    m_testMode = false;
    if (!m_db->isOpen()) {
        QString error;
        if (!openDatabase(&error))
            qWarning("Test mode: cannot open the data again: %s", qPrintable(error));
        noteDeviceId();
    }
    // Keep testmode/ so a later activation reopens the sample database.
    m_store->notifyReset();
    emit testModeChanged();
    emit infoChanged();
}

bool AppController::openDatabase(QString *error)
{
    const QString path = databasePath();
    // An older layout is updated when opened: keep a copy of it first (not of sample data)
    const QString backup = m_testMode ? QString()
                                      : QDir(m_dataDir).filePath(u"backups/before-update-%1.db"_s.arg(timestamp()));
    if (!backup.isEmpty())
        QDir().mkpath(QFileInfo(backup).absolutePath());
    m_db->setMigrationBackup(backup);
    const bool opened = m_testMode ? m_db->openTestModeDatabase(path, error) : m_db->open(path, error);
    m_db->setMigrationBackup({});
    if (!backup.isEmpty() && QFileInfo::exists(backup))
        rotate(u"before-update-"_s, kKeepSafetyBackups);
    if (opened) {
        belong();   // before anything is written
        // "Nur für mich" in notes: only the test-mode database until the release (decision A)
        NoteFormat::setPrivateRanges(m_testMode);
        // Changes for data this device did not know before the update (e.g. lesson plans)
        m_store->catchUp();
        markPreparations();
        // What came from a newer Qupil and is not shown here (counted again after an update)
        m_store->recountHeldBack();
        // Compact notes and archives of older versions, then give the space back
        if (upgradeNotes() + upgradeArchives() > 0)
            QSqlQuery(m_db->connection()).exec(u"VACUUM"_s);
        return true;
    }
    const int version = Database::schemaVersionOf(path);
    m_dataVersion = version;
    if (m_testMode) {
        //: %1 = technical error message
        *error = qtTrId("testmode.error.open").arg(*error);
    } else if (version > Qupil::Schema::Version) {
        //: %1 = data version number
        *error = qtTrId("db.newer_version").arg(version);
    } else {
        //: %1 = technical error message
        *error = qtTrId("setup.error.open").arg(*error);
    }
    return false;
}

/*!
    Sample data of the version before: "Vorbereiten" (nothing else) wrote marks ("dran") into the
    lesson, but not that it is only prepared (DataService::onlyPrepared). Done once, when they
    open for the first time with this version: later a lesson with marks and without a note may
    be one saved in the lesson window (review round 1 of PR #30). Only lessons still to come: one
    of today or before may have been held and saved without a note, that version did not tell
    them apart – it stays a lesson (review round 2).
*/
void AppController::markPreparations()
{
    const QString done = u"preparations_marked"_s;
    if (!m_testMode || m_db->schemaVersion() < 9 || !m_db->meta(done).isEmpty())
        return;
    QStringList entries;
    QSqlQuery q(m_db->connection());
    bool ok = q.exec(u"SELECT id FROM lesson_entry WHERE deleted = 0 AND state = 0 AND COALESCE(dran, '') <> '' "
                     u"AND COALESCE(note_id, '') = '' AND COALESCE(preparation, '') = '' AND date > '%1'"_s
                         .arg(Qupil::Clock::today().toString(Qt::ISODate)));
    while (ok && q.next())
        entries << q.value(0).toString();
    q.finish();
    m_store->beginBatch();
    for (const QString &id : std::as_const(entries))
        ok = ok && m_store->update(u"lesson_entry"_s, id, { { u"preparation"_s, u"prepared"_s } });
    if (m_store->endBatch(ok) && ok)
        m_db->setMeta(done, u"1"_s);
}

/*!
    Lesson notes of Qupil 1.x and of earlier test builds are whole HTML documents.
    They are converted once to the compact format (NoteFormat), in the notes and
    in the change log, and the file is shrunk. Notes that come later from a
    device with an older version are converted the next time.
*/
int AppController::upgradeNotes()
{
    QSqlDatabase db = m_db->connection();
    QHash<QString, QString> converted;   // copies of group notes and log entries are the same
    const auto convert = [&converted](const QString &html) {
        auto it = converted.constFind(html);
        if (it == converted.constEnd())
            it = converted.insert(html, NoteFormat::fromHtml(html));
        return *it;
    };
    QList<QPair<QString, QString>> notes;   // id, content
    QList<std::tuple<int, qint64, QString>> log;   // origin, seq, data
    {
        QSqlQuery q(db);
        q.exec(u"SELECT id, content FROM note WHERE content LIKE '%<%'"_s);
        while (q.next()) {
            const QString content = q.value(1).toString();
            if (NoteFormat::isHtml(content))
                notes.append({ q.value(0).toString(), convert(content) });
        }
        q.exec(u"SELECT origin, seq, data FROM change_log WHERE entity = 'note' AND data LIKE '%<%'"_s);
        while (q.next()) {
            QVariantMap fields = Qupil::Store::decodeFields(q.value(2).toString());
            const QVariant content = fields.value(u"content"_s);
            if (content.typeId() == QMetaType::QString && NoteFormat::isHtml(content.toString())) {
                fields.insert(u"content"_s, convert(content.toString()));
                log.append({ q.value(0).toInt(), q.value(1).toLongLong(), Qupil::Store::encodeFields(fields) });
            }
        }
    }
    if (notes.isEmpty() && log.isEmpty())
        return 0;

    if (!safetyBackup(u"before-notes"_s))
        return 0;   // no checked backup: the notes stay as they are (tried again at the next start)
    if (!m_db->transaction())
        return 0;   // tried again at the next start
    bool ok = true;
    QSqlQuery note(db);
    note.prepare(u"UPDATE note SET content = ? WHERE id = ?"_s);
    for (const auto &[id, content] : std::as_const(notes)) {
        note.addBindValue(content);
        note.addBindValue(id);
        ok = ok && note.exec();
    }
    QSqlQuery entry(db);
    entry.prepare(u"UPDATE change_log SET data = ? WHERE origin = ? AND seq = ?"_s);
    for (const auto &[origin, seq, value] : std::as_const(log)) {
        entry.addBindValue(value);
        entry.addBindValue(origin);
        entry.addBindValue(seq);
        ok = ok && entry.exec();
    }
    if (!ok) {
        qWarning("Could not convert the lesson notes: %s", qPrintable(db.lastError().text()));
        m_db->rollback();
        return 0;
    }
    m_db->commit();
    return int(notes.size());
}

/*!
    Archive entries are stored packed (TextPack): in the tables and in the change
    log. Entries of Qupil 1.x and of earlier test builds are packed once here; the
    compact layout follows in the background (DocumentService::convertLegacyArchives).
*/
int AppController::upgradeArchives()
{
    QSqlDatabase db = m_db->connection();
    QList<QPair<QString, QString>> rows;   // entity, id
    QList<QPair<int, qint64>> log;         // origin, seq
    {
        QSqlQuery q(db);
        for (const QString &entity : { u"student_archive"_s, u"event_archive"_s }) {
            q.exec(u"SELECT id FROM %1 WHERE content <> '' AND content NOT LIKE 'qz1:%'"_s.arg(entity));
            while (q.next())
                rows.append({ entity, q.value(0).toString() });
        }
        // Candidates without anything packed; then exactly (whatever the JSON looks like)
        QList<QPair<int, qint64>> candidates;
        q.exec(u"SELECT origin, seq FROM change_log WHERE entity IN ('student_archive', 'event_archive') "
               u"AND data LIKE '%\"content\"%' AND data NOT LIKE '%qz1:%'"_s);
        while (q.next())
            candidates.append({ q.value(0).toInt(), q.value(1).toLongLong() });
        q.prepare(u"SELECT data FROM change_log WHERE origin = ? AND seq = ?"_s);
        for (const auto &entry : std::as_const(candidates)) {
            q.addBindValue(entry.first);
            q.addBindValue(entry.second);
            if (!q.exec() || !q.next())
                continue;
            const QString content = Qupil::Store::decodeFields(q.value(0).toString()).value(u"content"_s).toString();
            if (!content.isEmpty() && !TextPack::isPacked(content))
                log.append(entry);
        }
    }
    if (rows.isEmpty() && log.isEmpty())
        return 0;

    if (!safetyBackup(u"before-archives"_s))
        return 0;   // no checked backup: the entries stay as they are (tried again at the next start)
    if (!m_db->transaction())
        return 0;   // tried again at the next start
    bool ok = true;
    // One at a time: the entries can be large
    QSqlQuery read(db);
    QSqlQuery write(db);
    for (const auto &[entity, id] : std::as_const(rows)) {
        read.prepare(u"SELECT content FROM %1 WHERE id = ?"_s.arg(entity));
        read.addBindValue(id);
        if (!read.exec() || !read.next())
            continue;
        const QString packed = TextPack::pack(read.value(0).toString());
        read.finish();
        write.prepare(u"UPDATE %1 SET content = ? WHERE id = ?"_s.arg(entity));
        write.addBindValue(packed);
        write.addBindValue(id);
        ok = ok && write.exec();
    }
    read.prepare(u"SELECT data FROM change_log WHERE origin = ? AND seq = ?"_s);
    write.prepare(u"UPDATE change_log SET data = ? WHERE origin = ? AND seq = ?"_s);
    for (const auto &[origin, seq] : std::as_const(log)) {
        read.addBindValue(origin);
        read.addBindValue(seq);
        if (!read.exec() || !read.next())
            continue;
        QVariantMap fields = Qupil::Store::decodeFields(read.value(0).toString());
        read.finish();
        fields.insert(u"content"_s, TextPack::pack(fields.value(u"content"_s).toString()));
        write.addBindValue(Qupil::Store::encodeFields(fields));
        write.addBindValue(origin);
        write.addBindValue(seq);
        ok = ok && write.exec();
    }
    if (!ok) {
        qWarning("Could not pack the archive entries: %s", qPrintable(db.lastError().text()));
        m_db->rollback();
        return 0;
    }
    m_db->commit();
    return int(rows.size() + log.size());
}

void AppController::setPhase(Phase phase)
{
    if (m_phase == phase)
        return;
    m_phase = phase;
    // The data is there again (restored, taken over or new): the copy from before a
    // reset is no longer offered on the setup screen (it stays in the backups folder)
    if (phase == Ready) {
        QSettings().remove(u"reset"_s);
        noteDeviceId();
    }
    emit phaseChanged();
    emit infoChanged();
}

void AppController::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void AppController::setProgress(int percent, const QString &step)
{
    m_progress = percent;
    m_progressStep = step;
    emit progressChanged();
}

void AppController::refreshLegacyFolders()
{
    QVariantList found;
    for (const QString &folder : LegacyImporter::defaultDataFolders()) {
        QString count;
        Database::detectFormat(LegacyImporter::findDatabase(folder), &count);
        found << QVariantMap { { u"path"_s, folder },
                               { u"url"_s, QUrl::fromLocalFile(folder) },
                               { u"students"_s, count.toInt() } };
    }
    if (found != m_legacyFolders) {
        m_legacyFolders = found;
        emit legacyFoldersChanged();
    }
}

bool AppController::dataTooNew() const
{
    return !m_startupError.isEmpty() && m_dataVersion > Qupil::Schema::Version;
}

QString AppController::appFolder() const
{
    if (!desktop())
        return {};
    QDir dir(QCoreApplication::applicationDirPath());
#ifdef Q_OS_MACOS
    dir.cd(u"../.."_s);   // Qupil.app/Contents/MacOS → Qupil.app
#else
    if (dir.dirName().compare(u"bin"_s, Qt::CaseInsensitive) == 0)
        dir.cdUp();       // <folder>/bin/qupil → <folder>
#endif
    return QDir::toNativeSeparators(dir.absolutePath());
}

/*!
    The Windows setup always uses the same AppId (platform/windows/qupil.iss) and
    records where it installed Qupil. When this Qupil runs from somewhere else (an
    old ZIP folder, an old shortcut), the installed one is offered instead.
*/
QVariantMap AppController::installedApp() const
{
#ifdef Q_OS_WIN
    const QString key = u"\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
                        u"{70C98A36-44FC-4D45-9D00-3B795E3A8E87}_is1"_s;
    const QString self = QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath();
    for (const QString &root : { u"HKEY_CURRENT_USER"_s, u"HKEY_LOCAL_MACHINE"_s }) {
        const QSettings reg(root + key, QSettings::Registry64Format);
        // DisplayIcon is the setup's {app}\<exe>; InstallLocation the folder
        QString icon = reg.value(u"DisplayIcon"_s).toString().remove(u'"');
        icon.remove(QRegularExpression(u",-?\\d+$"_s));
        QStringList candidates { icon };
        if (const QString folder = reg.value(u"InstallLocation"_s).toString(); !folder.isEmpty())
            candidates << QDir(folder).filePath(u"bin/Qupil.exe"_s) << QDir(folder).filePath(u"Qupil.exe"_s);
        QString exe;
        for (const QString &candidate : std::as_const(candidates)) {
            const QFileInfo file(candidate);
            if (!candidate.isEmpty() && file.isAbsolute() && file.isFile()) {
                exe = file.canonicalFilePath();
                break;
            }
        }
        if (exe.isEmpty() || exe.compare(self, Qt::CaseInsensitive) == 0)
            continue;
        return { { u"path"_s, QDir::toNativeSeparators(exe) },
                 { u"version"_s, reg.value(u"DisplayVersion"_s).toString() } };
    }
#endif
    return {};
}

/*!
    True inside the Microsoft Store package (platform/windows/msix). The package sees
    the same data as the setup version (%APPDATA%\Qupil, HKCU\Software\Qupil).
*/
bool AppController::storePackage() const
{
#ifdef Q_OS_WIN
    UINT32 length = 0;
    return GetCurrentPackageFullName(&length, nullptr) != APPMODEL_ERROR_NO_PACKAGE;
#else
    return false;
#endif
}

namespace {
#ifdef Q_OS_WIN
// Uninstall entry of the Windows setup (platform/windows/qupil.iss, fixed AppId)
const QString kSetupUninstallKey = u"\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
                                   u"{70C98A36-44FC-4D45-9D00-3B795E3A8E87}_is1"_s;

// { version, uninstaller, allUsers } of the setup version, empty if it is not installed
QVariantMap setupEntry()
{
    for (const QString &root : { u"HKEY_CURRENT_USER"_s, u"HKEY_LOCAL_MACHINE"_s }) {
        const QSettings reg(root + kSetupUninstallKey, QSettings::Registry64Format);
        QString uninstaller = reg.value(u"UninstallString"_s).toString().trimmed();
        if (uninstaller.startsWith(u'"'))
            uninstaller = uninstaller.section(u'"', 1, 1);
        if (uninstaller.isEmpty() || !QFileInfo::exists(uninstaller))
            continue;
        return { { u"version"_s, reg.value(u"DisplayVersion"_s).toString() },
                 { u"uninstaller"_s, uninstaller },
                 { u"allUsers"_s, root == u"HKEY_LOCAL_MACHINE"_s } };
    }
    return {};
}
#endif
} // namespace

QVariantMap AppController::setupInstallation() const
{
#ifdef Q_OS_WIN
    if (!storePackage())
        return {};
    QVariantMap entry = setupEntry();
    entry.remove(u"uninstaller"_s);
    return entry;
#else
    return {};
#endif
}

bool AppController::removeSetupInstallation()
{
#ifdef Q_OS_WIN
    const QVariantMap entry = storePackage() ? setupEntry() : QVariantMap();
    const QString uninstaller = entry.value(u"uninstaller"_s).toString();
    if (uninstaller.isEmpty())
        return false;
    // ShellExecute: an installation for all users asks for admin rights (UAC) itself.
    // The uninstaller never touches Qupil's data (qupil.iss).
    const std::wstring file = QDir::toNativeSeparators(uninstaller).toStdWString();
    const std::wstring params = L"/VERYSILENT /SUPPRESSMSGBOXES /NORESTART";
    SHELLEXECUTEINFOW info {};
    info.cbSize = sizeof(info);
    info.fMask = SEE_MASK_NOASYNC;
    info.lpVerb = L"open";
    info.lpFile = file.c_str();
    info.lpParameters = params.c_str();
    info.nShow = SW_HIDE;
    if (!ShellExecuteExW(&info))
        return false;
    // It hands over to a copy of itself in TEMP: watch the uninstall entry (up to 2 minutes)
    auto *timer = new QTimer(this);
    auto ticks = std::make_shared<int>(0);
    connect(timer, &QTimer::timeout, this, [this, timer, ticks] {
        const bool gone = setupEntry().isEmpty();
        if (gone || ++*ticks >= 120) {
            timer->deleteLater();
            emit setupInstallationChanged();
            emit setupRemoval(gone);
        }
    });
    timer->start(1000);
    return true;
#else
    return false;
#endif
}

void AppController::simulateNewerData(bool on)
{
    m_dataVersion = on ? Qupil::Schema::Version + 1 : 0;
    m_startupError = on ? qtTrId("db.newer_version").arg(m_dataVersion) : QString();
    emit phaseChanged();
}

bool AppController::startInstalled()
{
#ifdef Q_OS_WIN
    const QString exe = installedApp().value(u"path"_s).toString();
    if (exe.isEmpty() || !QProcess::startDetached(exe, {}, QFileInfo(exe).absolutePath()))
        return false;
    QTimer::singleShot(0, qApp, &QCoreApplication::quit);
    return true;
#else
    return false;
#endif
}

void AppController::setKeyboardHeight(qreal height)
{
    height = qMax<qreal>(0, height);
    if (qFuzzyCompare(height + 1, m_keyboardHeight + 1))
        return;
    m_keyboardHeight = height;
    emit keyboardHeightChanged();
}

bool AppController::desktop() const
{
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    return false;
#else
    return true;
#endif
}

bool AppController::saveDialogAvailable() const
{
#ifdef Q_OS_IOS
    return false;
#else
    return true;
#endif
}

bool AppController::exportPickerAvailable() const
{
    return FileExport::available();
}

bool AppController::importPickerAvailable() const
{
    return FileImport::available();
}

namespace {
//! Where picked files are copied to (iOS); emptied with every pick and after a take-over
QString importFolder()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation)).filePath(u"import"_s);
}
} // namespace

void AppController::pickFile(const QString &purpose)
{
    const quint64 asked = m_dataGeneration;
    FileImport::pickFile(importFolder(), [this, purpose, asked](const QString &path, const QString &name, const QString &error) {
        // Asked while other data was open (test mode on or off meanwhile): it opens nothing,
        // the caller stops waiting as if cancelled (review round 12)
        if (asked != m_dataGeneration) {
            emit filePicked(purpose, {}, QString());
            return;
        }
        if (!error.isEmpty()) {
            //: %1 = file, %2 = technical reason
            emit filePicked(purpose, {}, qtTrId("setup.error.read").arg(name, error));
            return;
        }
        // Cancelled: an empty file, so the caller stops waiting
        emit filePicked(purpose, path.isEmpty() ? QUrl() : QUrl::fromLocalFile(path), QString());
    });
}

QUrl AppController::backupFolder() const
{
    return QUrl::fromLocalFile(QDir(m_dataDir).filePath(u"backups"_s));
}

QString AppController::build() const
{
#ifdef QUPIL_BUILD
    return QStringLiteral(QUPIL_BUILD);
#else
    return u"dev"_s;
#endif
}

int AppController::schemaVersion() const
{
    return Qupil::Schema::Version;
}

QString AppController::versionText() const
{
    return QCoreApplication::applicationVersion() + u" ("_s + build() + u')';
}

void AppController::copyText(const QString &text) const
{
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(text);
}

bool AppController::shareText(const QString &text, const QString &title) const
{
    // The UI test checks what would be shared without opening the system's menu
    m_lastShared = text;
    if (!m_shareToClipboard && TextShare::available() && TextShare::share(text, title))
        return true;
    copyText(text);
    return false;
}

QString AppController::licenseText() const
{
    // The texts come with line breaks for 80 columns: paragraphs flow on the screen
    const auto read = [](const QString &file) {
        QFile f(u":/qt/qml/Qupil/"_s + file);
        if (!f.open(QIODevice::ReadOnly))
            return QString();
        static const QRegularExpression blankLine(u"\\n\\s*\\n"_s);
        static const QRegularExpression underline(u"^[-=]{3,}$"_s);
        QStringList paragraphs;
        for (const QString &block : QString::fromUtf8(f.readAll()).split(blankLine)) {
            QStringList lines;
            for (const QString &line : block.split(u'\n')) {
                const QString trimmed = line.trimmed();
                if (!trimmed.isEmpty() && !underline.match(trimmed).hasMatch())
                    lines << trimmed;
            }
            if (!lines.isEmpty())
                paragraphs << lines.join(u' ');
        }
        return paragraphs.join(u"\n\n"_s);
    };
    const QString rule(20, u'─');
    return u"Qupil %1\n© 2006–%2 Felix Hammer · https://qupil.de\n"
           u"GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception\n\n"_s
               .arg(versionText())
               .arg(QDate::currentDate().year())
        + read(u"LICENSES/LicenseRef-Qupil-AppStore-exception.txt"_s) + u"\n\n"_s + rule + u"\n\n"_s
        + read(u"LICENSE"_s) + u"\n\n"_s + rule
        + u"\n\nFigtree font: © The Figtree Project Authors\n\n"_s + read(u"LICENSES/OFL-1.1.txt"_s)
        + u"\n\n"_s + rule + u"\n\nMonocypher: © 2017–2020 Loup Vaillant\n\n"_s
        + read(u"3rdparty/monocypher/LICENCE.md"_s) + u"\n\n"_s + rule
        + u"\n\nQR Code generator library: © Project Nayuki\n\n"_s
        + read(u"3rdparty/qrcodegen/LICENSE.md"_s) + u"\n\n"_s + rule
        + u"\n\nQt: © The Qt Company Ltd. and other contributors, used under the GNU Lesser General "
          u"Public License version 3 (https://www.gnu.org/licenses/lgpl-3.0.html). "
          u"Source code: https://code.qt.io\n"_s
#ifdef Q_OS_ANDROID
        + u"\n"_s + rule + u"\n\nOpenSSL: © The OpenSSL Project Authors, https://www.openssl.org "
                             u"(built by KDAB, https://github.com/KDAB/android_openssl)\n\n"_s
        + read(u"LICENSES/Apache-2.0.txt"_s) + u"\n"_s
#endif
        ;
}

QVariantMap AppController::info() const
{
    QVariantMap m;
    m.insert(u"databasePath"_s, QDir::toNativeSeparators(databasePath()));
    m.insert(u"backupFolder"_s, QDir::toNativeSeparators(backupFolder().toLocalFile()));
    if (!m_db->isOpen())
        return m;
    m.insert(u"deviceId"_s, m_db->deviceId());
    m.insert(u"importedFrom"_s, m_db->meta(u"imported_from"_s));
    m.insert(u"importedAt"_s, m_db->meta(u"imported_at"_s));
    m.insert(u"restoredFrom"_s, m_db->meta(u"restored_from"_s));
    m.insert(u"restoredAt"_s, m_db->meta(u"restored_at"_s));
    m.insert(u"lastAutoBackup"_s, m_db->meta(u"last_auto_backup"_s));
    m.insert(u"demo"_s, m_db->meta(u"demo"_s) == u"1"_s);
    m.insert(u"awaitingSync"_s, m_db->meta(u"awaiting_sync"_s) == u"1"_s);
    m.insert(u"heldBack"_s, m_store->heldBack());
    static const std::pair<const char *, const char *> counted[] = {
        { "students", "student" }, { "lessons", "lesson" }, { "events", "event" },
        { "pieces", "piece" }, { "notes", "note" },
    };
    QSqlQuery q(m_db->connection());
    for (const auto &[key, table] : counted) {
        if (q.exec(u"SELECT COUNT(*) FROM %1 WHERE deleted = 0"_s.arg(QLatin1StringView(table))) && q.next())
            m.insert(QLatin1StringView(key), q.value(0).toInt());
    }
    return m;
}

QString AppController::displayPath(const QUrl &url) const
{
    if (url.isLocalFile())
        return QDir::toNativeSeparators(url.toLocalFile());
#ifdef Q_OS_ANDROID
    // The name the document provider shows (also for content://…/document/msf%3A123)
    if (const QString name = QFileInfo(url.toString()).fileName(); !name.isEmpty() && !name.contains(u'/'))
        return name;
#endif
    // content://…/document/primary%3ADownload%2Fqupil.db → qupil.db
    const QString last = QUrl::fromPercentEncoding(url.path().section(u'/', -1).toUtf8());
    return last.section(u'/', -1).section(u':', -1);
}

QString AppController::displayFolder(const QUrl &url) const
{
    if (url.isLocalFile())
        return QDir::toNativeSeparators(QFileInfo(url.toLocalFile()).absolutePath());
    // content://…/document/primary%3ADownload%2Fqupil.db → Download
    const QString document = QUrl::fromPercentEncoding(url.path().section(u'/', -1).toUtf8()).section(u':', -1);
    return document.contains(u'/') ? document.section(u'/', 0, -2) : displayPath(url);
}

// ---------------------------------------------------------------------------- take over

// Its own part of the work folder: a take-over cleans up there while the data of another device
// may be loading beside it (OP-76)
QString AppController::takeOverFolder() const
{
    return QDir(m_dataDir).filePath(u"work/take-over"_s);
}

void AppController::removeTakeOverFolder()
{
    QDir(takeOverFolder()).removeRecursively();
    QDir(m_dataDir).rmdir(u"work"_s);   // only when nothing else is in it
}

void AppController::takeOver(const QUrl &source)
{
    if (m_busy)
        return;
    setBusy(true);
    setProgress(0, u"lookup"_s);
    const QString workDir = takeOverFolder();
    // The demo data needs no copy of its 1.x database
    const QString backupDir = m_demoPending ? QString() : QDir(m_dataDir).filePath(u"backups"_s);
    const QString from = openablePath(source);
    const QString shown = displayPath(source);
    // A copy the iOS picker brought: name the file, not the temporary folder
    const QString shownAs = QFileInfo(from).absolutePath() == QFileInfo(importFolder()).absoluteFilePath()
                                ? QFileInfo(from).fileName() : QString();

    QThread *thread = QThread::create([this, from, shown, shownAs, workDir, backupDir] {
        const auto progress = [this](int percent, const QString &step) {
            QMetaObject::invokeMethod(this, [this, percent, step] { setProgress(percent, step); }, Qt::QueuedConnection);
        };
        Qupil::TakeOver::Outcome outcome = Qupil::TakeOver::run(from, workDir, backupDir, progress, shownAs);
        if (outcome.source.isEmpty())
            outcome.source = shown;
        QMetaObject::invokeMethod(this, [this, outcome] { finishTakeOver(outcome); }, Qt::QueuedConnection);
    });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

void AppController::finishTakeOver(const Qupil::TakeOver::Outcome &o)
{
    if (o.ok && m_syncRunning > 0) {
        // Swap the files only when the sync no longer writes to them
        m_afterSync = [this, o] { finishTakeOver(o); };
        return;
    }
    // Stopped before anything was replaced: the same tidy end for every reason, so the app is
    // usable again and a second try can start (not busy, no work or import folder left)
    const auto abandon = [this](const QString &error) {
        m_demoPending = false;
        if (m_testPending)
            abandonTestMode();
        setBusy(false);
        removeTakeOverFolder();
        QDir(importFolder()).removeRecursively();
        emit takeOverFailed(error);
    };
    if (!o.ok) {
        abandon(o.error);
        return;
    }

    // Keep what was there before, then swap the files
    if (m_db->holdsData() && !m_testPending
        && !safetyBackup(o.kind == u"legacy"_s ? u"before-import"_s : u"before-restore"_s)) {
        // Without a checked copy of the data that is there, nothing is replaced (S1)
        abandon(qtTrId("setup.error.failed").arg(qtTrId("backup.safety_failed")));
        return;
    }
    // Data that is there but not open (unreadable, only a WAL, a failed reopen): kept as a
    // backup; if it cannot be moved, nothing is replaced (F1, S1)
    if (!keepFilesOfClosedData()) {
        abandon(qtTrId("setup.error.failed").arg(qtTrId("setup.error.keep_unreadable")));
        return;
    }
    if (o.kind == u"legacy"_s)
        rotate(u"qupil1-"_s, kKeepLegacyCopies);
    const bool wasOpen = m_db->isOpen();
    m_db->close();
    const QString live = databasePath();
    QString error;
    if (m_testPending)
        QDir().mkpath(QFileInfo(live).absolutePath());
    // All or nothing: the data from before is moved aside, not deleted, until the new data
    // is in place and opens; otherwise it comes back (S1)
    const QString held = QDir(takeOverFolder()).filePath(u"previous.db"_s);
    const QString stamp = timestamp();
    const QString notApplied = QDir(m_dataDir).filePath(u"backups/not-applied-%1.db"_s.arg(stamp));
    const Qupil::TakeOver::Swap swap = Qupil::TakeOver::swapInto(
        live, o.newDatabase, held, [this, &error] { return openDatabase(&error); }, notApplied);
    if (swap != Qupil::TakeOver::Swap::Swapped) {
        // Nothing of it may go with the work folder: the new data and, if it could not go
        // back, the data from before are kept in the backups
        if (QFileInfo::exists(o.newDatabase) && !QFileInfo::exists(notApplied))
            keepDatabaseFiles(o.newDatabase, notApplied);
        if (swap == Qupil::TakeOver::Swap::Held)
            keepDatabaseFiles(held, QDir(m_dataDir).filePath(u"backups/kept-%1.db"_s.arg(stamp)));
        QString reopenError;
        if (swap == Qupil::TakeOver::Swap::Restored && wasOpen && !m_testPending && !openDatabase(&reopenError))
            qWarning("Take-over: could not reopen the data: %s", qPrintable(reopenError));
        abandon(error.isEmpty() ? qtTrId("setup.error.failed").arg(live) : error);
        return;
    }
    removeDatabaseFiles(held);   // the data from before is in the checked safety backup
    removeTakeOverFolder();
    QDir(importFolder()).removeRecursively();   // a picked copy (iOS)

    if (m_testPending) {
        // Test mode: the sample data is open; no summary, and for sync nothing was replaced
        m_testPending = false;
        m_demoPending = false;
        m_testModeError.clear();
        emit testModeErrorChanged();
        m_db->setMeta(u"demo"_s, u"1"_s);
        Qupil::DemoData::addPlans(QDir(m_dataDir).filePath(u"demo-source"_s), m_store.get());
        QDir(QDir(m_dataDir).filePath(u"demo-source"_s)).removeRecursively();
        setBusy(false);
        m_store->notifyReset();
        emit infoChanged();
        emit testModeChanged();   // ready (default lists, alerts)
        if (m_testResetPending) {
            m_testResetPending = false;
            emit testDataReset();
        }
        return;
    }

    QVariantMap summary = o.summary;
    summary.insert(u"kind"_s, o.kind);
    summary.insert(u"source"_s, o.source);
    if (m_demoPending) {
        m_demoPending = false;
        m_db->setMeta(u"demo"_s, u"1"_s);
        m_db->setMeta(u"imported_from"_s, QString());
        m_db->setMeta(u"imported_at"_s, QString());
        Qupil::DemoData::addPlans(QDir(m_dataDir).filePath(u"demo-source"_s), m_store.get());
        QDir(QDir(m_dataDir).filePath(u"demo-source"_s)).removeRecursively();
        summary.insert(u"kind"_s, u"demo"_s);
        summary.insert(u"source"_s, QString());
    }
    m_lastTakeOver = summary;
    m_startupError.clear();
    setBusy(false);
    emit lastTakeOverChanged();
    noteDeviceId();   // (also while the setup still shows what was taken over)
    emit dataReplaced();
    m_store->notifyReset();
    emit infoChanged();
    if (m_phase == Setup)
        emit phaseChanged();   // startupError cleared; phase switches on finishSetup()
}

void AppController::loadDemo()
{
    if (m_busy)
        return;
    const QString folder = QDir(m_dataDir).filePath(u"demo-source"_s);
    QDir(folder).removeRecursively();
    const QString language = LanguageManager::instance() ? LanguageManager::instance()->effectiveLanguage() : u"en"_s;
    QString error;
    if (!Qupil::DemoData::writeLegacyFolder(folder, language, &error)) {
        emit takeOverFailed(qtTrId("setup.error.failed").arg(error));
        return;
    }
    m_demoPending = true;
    takeOver(QUrl::fromLocalFile(folder));
}

bool AppController::startFresh()
{
    return startEmpty(false);
}

bool AppController::keepFilesOfClosedData()
{
    // Open data is backed up by the caller (holdsData). Data that is there but not open
    // cannot be checked, so its files are kept as they are, with the WAL, where the data may
    // be alone (an empty main file and a WAL is how SQLite leaves it after a crash)
    const QString live = databasePath();
    if (m_db->isOpen())
        return true;
    bool there = QFileInfo(live).size() > 0;
    for (const char *suffix : { "-wal", "-journal" })
        there = there || QFileInfo(live + QLatin1StringView(suffix)).size() > 0;
    return !there || keepDatabaseFiles(live, QDir(m_dataDir).filePath(u"backups/unreadable-%1.db"_s.arg(timestamp())));
}

bool AppController::startForSync()
{
    return startEmpty(true);
}

bool AppController::startEmpty(bool awaitingSync)
{
    const QString live = databasePath();
    if (!keepFilesOfClosedData()) {
        emit takeOverFailed(qtTrId("setup.error.failed").arg(qtTrId("setup.error.keep_unreadable")));
        return false;
    }
    QString error;
    if (!m_db->isOpen() && !m_db->open(live, &error)) {
        emit takeOverFailed(qtTrId("setup.error.failed").arg(error));
        return false;
    }
    belong();
    if (awaitingSync && m_db->isEmpty())
        m_db->setMeta(u"awaiting_sync"_s, u"1"_s);
    m_startupError.clear();
    m_lastTakeOver.clear();
    emit lastTakeOverChanged();
    setPhase(Ready);
    m_store->notifyReset();
    return true;
}

void AppController::finishSetup()
{
    if (!m_db->isOpen())
        return;
    m_lastTakeOver.clear();
    emit lastTakeOverChanged();
    setPhase(Ready);
    QTimer::singleShot(5000, this, &AppController::autoBackupIfDue);
}

void AppController::dismissTakeOver()
{
    if (m_lastTakeOver.isEmpty())
        return;
    m_lastTakeOver.clear();
    emit lastTakeOverChanged();
}

// ---------------------------------------------------------------------------- device id

void AppController::belong()
{
    // Data from a system backup come with the id of the device they are of (OP-117). The sample data of the
    // test mode have an id of their own: not this device's
    if (m_testMode || !m_db->isOpen() || m_db->deviceId().isEmpty())
        return;
    using Belongs = Qupil::Database::Belongs;
    const Belongs belongs = m_db->belongTo(Qupil::DeviceMark::of(m_dataDir));
    m_fromElsewhere = belongs == Belongs::FromElsewhere;
    if (belongs == Belongs::Failed)
        qWarning("The data cannot get a device id of their own: nothing is written or synced until they do");
    else if (belongs != Belongs::Already)
        qInfo("The data get a device id of their own");
}

void AppController::noteDeviceId()
{
    if (m_testMode || !m_db->isOpen() || m_db->deviceId().isEmpty() || !m_db->isSettled())
        return;
    const bool fromElsewhere = std::exchange(m_fromElsewhere, false);
    QSettings s;
    const QString id = m_db->deviceId();
    const QString known = s.value(u"device/id"_s).toString();
    if (known == id)
        return;
    // A new database (restored, replaced, reset) is a new device for the sync: the file
    // of the old id in the Nextcloud folder goes at the next sync (SyncController)
    // (Not when they came from elsewhere: the device they are of may go on with it)
    if (!known.isEmpty() && !fromElsewhere) {
        QStringList remove = s.value(u"device/remove"_s).toStringList();
        if (!remove.contains(known))
            remove << known;
        while (remove.size() > 20)
            remove.removeFirst();
        s.setValue(u"device/remove"_s, remove);
        qInfo("Device id changed: the old one leaves the device list at the next sync");
    }
    s.setValue(u"device/id"_s, id);
}

// ---------------------------------------------------------------------------- reset

bool AppController::resetDevice()
{
    if (m_busy || m_syncRunning > 0 || m_testMode || m_phase != Ready)
        return false;
    // Data that is there but not open is kept as it is: never deleted (F1, S1)
    if (!keepFilesOfClosedData()) {
        emit resetFailed(qtTrId("reset.failed").arg(qtTrId("setup.error.keep_unreadable")));
        return false;
    }
    // First the safety copy: without it nothing is deleted
    QString backup;
    if (m_db->holdsData()) {
        backup = QDir(m_dataDir).filePath(u"backups/before-reset-%1.db"_s.arg(timestamp()));
        QString error;
        if (!m_db->verifiedBackupTo(backup, &error)) {
            QFile::remove(backup);
            //: %1 = technical error message
            emit resetFailed(qtTrId("reset.failed").arg(error));
            return false;
        }
        rotate(u"before-reset-"_s, kKeepSafetyBackups);
    }
    QSettings settings;
    settings.remove(u"reset"_s);
    if (!backup.isEmpty()) {
        settings.setValue(u"reset/backup"_s, backup);
        settings.setValue(u"reset/date"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    }
    setBusy(true);
    // After the caller's own handling: the page that asked goes away with the switch to
    // the setup screen
    QTimer::singleShot(0, this, [this] {
        QSettings settings;
        settings.remove(u"draft"_s);
        settings.sync();
        // Sync and Wi-Fi forget their accounts and pairings while the data is still open
        emit deviceReset();
        m_lastTakeOver.clear();
        emit lastTakeOverChanged();
        m_startupError.clear();
        setPhase(Setup);
        m_db->close();
        removeDatabaseFiles(databasePath());
        // Reminders and lesson-end alerts of the old data are taken back
        m_store->notifyReset();
        setBusy(false);
        emit infoChanged();
        refreshLegacyFolders();
        qInfo("Reset: Qupil on this device is as newly installed");
    });
    return true;
}

QVariantMap AppController::resetBackup() const
{
    if (m_phase != Setup)
        return {};
    QSettings settings;
    const QString file = settings.value(u"reset/backup"_s).toString();
    if (file.isEmpty() || !QFileInfo::exists(file))
        return {};
    return { { u"url"_s, QUrl::fromLocalFile(file) },
             { u"date"_s, settings.value(u"reset/date"_s).toString() } };
}

// ---------------------------------------------------------------------------- sync

void AppController::beginSync()
{
    m_db->settle();   // a sync with the id of another device is refused (FolderSync, WifiSync)
    ++m_syncRunning;
}

void AppController::endSync()
{
    m_syncRunning = std::max(0, m_syncRunning - 1);
    if (m_syncRunning == 0 && m_afterSync) {
        const auto pending = std::move(m_afterSync);
        m_afterSync = nullptr;
        pending();
    }
}

AppController::Replaced AppController::replaceWithLoaded(const QString &loaded, const ReplaceTicket &ticket)
{
    if (loaded.isEmpty())
        return Replaced::Failed;
    // Still the decision and the data it was taken for: otherwise a later choice would be passed
    // over, or a change made meanwhile (here or synced from another device) would end up only
    // in the safety copy
    // … and nothing else at work beside the caller's own hold (a sync with another device began
    // meanwhile): told like a change, there is no other message for it
    const bool stillHolds = ticket.generation == m_replaceGeneration.value(ticket.by) && m_db->isOpen()
        && m_store->versionVector() == ticket.data && !(m_finishingHeldWork && (m_busy || m_syncRunning != 1));
    const bool replaced = stillHolds && m_finishingHeldWork && replaceWith(1, loaded);
    if (!replaced)
        Qupil::TakeOver::removeDatabaseFiles(loaded);   // a refused or failed swap keeps nothing of it
    return replaced ? Replaced::Yes : stillHolds ? Replaced::Failed : Replaced::Changed;
}

AppController::ReplaceTicket AppController::beginReplace(ReplaceBy by)
{
    return ReplaceTicket { by, ++m_replaceGeneration[by], m_db->isOpen() ? m_store->versionVector() : QHash<QString, qint64>() };
}

void AppController::cancelReplace(ReplaceBy by)
{
    ++m_replaceGeneration[by];
}

bool AppController::replaceWithEmpty()
{
    return replaceWith(0, QString());
}

bool AppController::replaceWith(int ownHolds, const QString &replacement)
{
    // Exactly the holds of the caller: none from outside, its own from held work (round 15);
    // never the sample data (OP-77)
    if (m_busy || m_testMode || m_syncRunning != ownHolds)
        return false;
    if (m_db->holdsData() && !safetyBackup(u"before-sync"_s)) {
        // Without a checked copy the data is not replaced by the folder's (S1)
        emit takeOverFailed(qtTrId("backup.safety_failed"));
        return false;
    }
    if (!keepFilesOfClosedData()) {
        emit takeOverFailed(qtTrId("setup.error.failed").arg(qtTrId("setup.error.keep_unreadable")));
        return false;
    }
    m_db->close();
    const QString live = databasePath();
    QString error;
    // All or nothing: the data from before comes back if the new data do not open (S1)
    const QString held = QDir(m_dataDir).filePath(u"work/before-sync.db"_s);
    const Qupil::TakeOver::Swap swap = Qupil::TakeOver::swapInto(live, replacement, held, [this, &error] { return openDatabase(&error); });
    if (swap != Qupil::TakeOver::Swap::Swapped) {
        if (swap == Qupil::TakeOver::Swap::Held)
            keepDatabaseFiles(held, QDir(m_dataDir).filePath(u"backups/kept-%1.db"_s.arg(timestamp())));
        QString reopenError;
        if (swap == Qupil::TakeOver::Swap::Restored && !openDatabase(&reopenError))
            qWarning("Replace: could not reopen the data: %s", qPrintable(reopenError));
        emit takeOverFailed(error.isEmpty() ? qtTrId("setup.error.failed").arg(live) : error);
        return false;
    }
    removeDatabaseFiles(held);   // the data from before is in the checked safety backup
    if (replacement.isEmpty())
        m_db->setMeta(u"awaiting_sync"_s, u"1"_s);   // loaded data are the folder's already
    m_lastTakeOver.clear();
    emit lastTakeOverChanged();
    setPhase(Ready);
    if (m_phase == Ready)
        noteDeviceId();
    emit dataReplaced();
    m_store->notifyReset();
    emit infoChanged();
    return true;
}

bool AppController::awaitingSync() const
{
    return m_db->isOpen() && m_db->meta(u"awaiting_sync"_s) == u"1"_s;
}

QStringList AppController::syncHistory() const
{
    if (!m_db->isOpen() || !m_db->meta(u"ask_before_joining"_s).isEmpty())
        return {};
    // With the ids these data had before: data from a backup that was never synced know no other one in common
    QStringList ids = m_store->versionVector().keys();
    for (const QString &before : m_db->meta(u"device_ids_before"_s).split(u',', Qt::SkipEmptyParts))
        if (const QString id = before.section(u':', 0, 0); !ids.contains(id))
            ids << id;
    return ids;
}

void AppController::joinDecided()
{
    if (m_db->isOpen() && !m_db->meta(u"ask_before_joining"_s).isEmpty())
        m_db->setMeta(u"ask_before_joining"_s, QString());
}

void AppController::tellStudentsBack()
{
    if (m_phase != Ready || !m_store)
        return;
    const QStringList names = m_store->takeBroughtBack(), events = m_store->takeBroughtBack(true);
    if (m_store->takeViewsOutdated())
        m_store->notifyReset();   // brought back by the sync's own connection, perhaps by one that brought nothing else
    if (!names.isEmpty())
        emit studentsCameBack(names);
    if (!events.isEmpty())
        emit eventsCameBack(events);
}

void AppController::syncArrived()
{
    if (!awaitingSync())
        return;
    m_db->setMeta(u"awaiting_sync"_s, QString());
    emit infoChanged();
}

// ---------------------------------------------------------------------------- backups

QString AppController::suggestedBackupName() const
{
    return u"Qupil-Backup-%1.db"_s.arg(QDate::currentDate().toString(Qt::ISODate));
}

QVariantMap AppController::createBackup(const QUrl &target)
{
    QVariantMap result { { u"ok"_s, false } };
    if (!m_db->isOpen())
        return result;

    QString destination;
    if (target.isEmpty()) {
        const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        QDir().mkpath(docs);
        destination = QDir(docs).filePath(suggestedBackupName());
    } else {
        destination = openablePath(target);
    }

    // VACUUM INTO needs a real file; content:// targets get a copy of it
    const QString temp = QDir(m_dataDir).filePath(u"backup-%1.tmp"_s.arg(timestamp()));
    QString error;
    bool ok = m_db->verifiedBackupTo(temp, &error);
    if (ok) {
        if (QFileInfo(destination).isAbsolute() && !destination.contains(u"://"_s)) {
            QFile::remove(destination);
            ok = QFile::rename(temp, destination) || copyFile(temp, destination, &error);
        } else {
            ok = copyFile(temp, destination, &error);
        }
    }
    QFile::remove(temp);

    const QString shown = target.isEmpty() ? QDir::toNativeSeparators(destination) : displayPath(target);
    result.insert(u"ok"_s, ok);
    result.insert(u"file"_s, shown);
    if (ok) {
        m_db->setMeta(u"last_backup"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
        //: %1 = file name
        result.insert(u"message"_s, qtTrId("backup.create.success").arg(shown));
        emit infoChanged();
    } else {
        //: %1 = folder
        const QString folder = target.isEmpty() ? QFileInfo(destination).absolutePath() : displayFolder(target);
        result.insert(u"message"_s, qtTrId("backup.create.failed").arg(QDir::toNativeSeparators(folder))
                                        + u"\n\n"_s + error);
    }
    return result;
}

void AppController::exportBackup()
{
    if (!m_db->isOpen())
        return;
    // A copy under its final name: the picker shows and keeps that name
    const QString dir = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation)).filePath(u"export"_s);
    QDir(dir).removeRecursively();
    QDir().mkpath(dir);
    const QString file = QDir(dir).filePath(suggestedBackupName());
    QString error;
    if (!m_db->verifiedBackupTo(file, &error)) {
        QFile::remove(file);
        emit backupExported({ { u"ok"_s, false },
                              { u"message"_s, qtTrId("backup.create.failed").arg(QDir::toNativeSeparators(dir))
                                                  + u"\n\n"_s + error } });
        return;
    }
    const quint64 asked = m_dataGeneration;
    FileExport::exportFile(file, [this, file, asked](bool saved, const QString &name) {
        QFile::remove(file);
        // Saved after other data was opened (iOS "Save to Files" answers later): the file holds
        // the old data, the new data is not marked as backed up (review round 13)
        if (!saved || asked != m_dataGeneration) {
            emit backupExported({ { u"ok"_s, false }, { u"cancelled"_s, true } });
            return;
        }
        m_db->setMeta(u"last_backup"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
        emit infoChanged();
        //: %1 = file name
        emit backupExported({ { u"ok"_s, true },
                              { u"message"_s, qtTrId("backup.create.success").arg(name.isEmpty() ? QFileInfo(file).fileName()
                                                                                                  : name) } });
    });
}

bool AppController::safetyBackup(const QString &reason)
{
    if (m_testMode)
        return true;   // sample data: nothing to keep
    const QString file = QDir(m_dataDir).filePath(u"backups/%1-%2.db"_s.arg(reason, timestamp()));
    // Checked (datenbewahrung §2); a failed one is removed and must stop what needs it
    QString error;
    const bool ok = m_db->verifiedBackupTo(file, &error);
    if (!ok)
        qWarning("Safety backup %s failed: %s", qPrintable(reason), qPrintable(error));
    rotate(reason + u"-"_s, kKeepSafetyBackups);
    return ok;
}

bool AppController::autoBackupIfDue()
{
    if (m_testMode || !m_db->holdsData())
        return false;
    const QDateTime last = QDateTime::fromString(m_db->meta(u"last_auto_backup"_s), Qt::ISODate);
    if (last.isValid() && last.secsTo(QDateTime::currentDateTimeUtc()) < 20 * 3600)
        return false;
    const QString file = QDir(m_dataDir).filePath(
        u"backups/auto-%1.db"_s.arg(QDate::currentDate().toString(Qt::ISODate)));
    QFile::remove(file);
    if (!m_db->verifiedBackupTo(file))
        return false;
    m_db->setMeta(u"last_auto_backup"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    rotate(u"auto-"_s, kKeepAutoBackups);
    emit infoChanged();
    return true;
}

void AppController::rotate(const QString &prefix, int keep)
{
    QDir dir(QDir(m_dataDir).filePath(u"backups"_s));
    QStringList files = dir.entryList({ prefix + u"*.db"_s }, QDir::Files, QDir::Name);
    while (files.size() > keep)
        dir.remove(files.takeFirst());   // names sort by date: oldest first
}

void AppController::setSystemBars(const QColor &top, const QColor &bottom, bool dark)
{
    SystemBars::set(top, bottom, dark);
}

void AppController::keepDraft(const QString &name, const QString &text)
{
    QSettings settings;
    const QString key = u"draft/"_s + name;
    if (text.isEmpty()) {
        if (!settings.contains(key))
            return;
        settings.remove(key);
    } else {
        settings.setValue(key, text);
    }
    // At once: Android and iOS may end Qupil soon after it went to the background
    settings.sync();
    qInfo("Draft %s: %s", qPrintable(name), text.isEmpty() ? "removed" : qPrintable(u"kept, %1 characters"_s.arg(text.size())));
}

QString AppController::keptDraft(const QString &name) const
{
    return QSettings().value(u"draft/"_s + name).toString();
}
