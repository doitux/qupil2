// SPDX-FileCopyrightText: 2006-2026 Felix Hammer
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception
#pragma once

#include <QColor>
#include <QHash>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>
#include <memory>

class QQmlEngine;
class QJSEngine;

namespace Qupil {
class Database;
class Store;
namespace TakeOver {
struct Outcome;
}
}

/*!
    Owns the user's database and everything around its lifecycle:
    first start (take over Qupil 1.x data, restore a backup or start empty),
    backups (manual and automatic) and replacing the data at runtime.

    Available in QML as the singleton "App". Create exactly one instance in
    main() before the QML engine loads.
*/
class AppController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(App)
    QML_SINGLETON

    Q_PROPERTY(Phase phase READ phase NOTIFY phaseChanged FINAL)
    //! Why the existing data could not be opened (shown on the setup screen)
    Q_PROPERTY(QString startupError READ startupError NOTIFY phaseChanged FINAL)
    //! The data was saved by a newer Qupil: an older copy was started (old shortcut, old folder)
    Q_PROPERTY(bool dataTooNew READ dataTooNew NOTIFY phaseChanged FINAL)
    //! Folder this Qupil was started from (desktop), e.g. an old unpacked ZIP
    Q_PROPERTY(QString appFolder READ appFolder CONSTANT FINAL)
    //! Qupil installed with the Windows setup when this is another copy: { path, version }, else empty
    Q_PROPERTY(QVariantMap installedApp READ installedApp CONSTANT FINAL)
    //! Runs from the Microsoft Store package (MSIX), not from the setup or a folder
    Q_PROPERTY(bool storePackage READ storePackage CONSTANT FINAL)
    //! Store package only: Qupil from the Windows setup is still installed: { version }, else empty
    Q_PROPERTY(QVariantMap setupInstallation READ setupInstallation NOTIFY setupInstallationChanged FINAL)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged FINAL)
    Q_PROPERTY(int progress READ progress NOTIFY progressChanged FINAL)
    //! Step key of a running import: lookup, students, lessons, pieces, notes, …
    Q_PROPERTY(QString progressStep READ progressStep NOTIFY progressChanged FINAL)
    //! Qupil 1.x data folders found on this computer: [{ path, url, students }]
    Q_PROPERTY(QVariantList legacyFolders READ legacyFolders NOTIFY legacyFoldersChanged FINAL)
    //! Summary of the last import or restore, empty when dismissed
    Q_PROPERTY(QVariantMap lastTakeOver READ lastTakeOver NOTIFY lastTakeOverChanged FINAL)
    Q_PROPERTY(QVariantMap info READ info NOTIFY infoChanged FINAL)
    //! Desktop systems can pick folders and show hidden 1.x data folders
    Q_PROPERTY(bool desktop READ desktop CONSTANT FINAL)
    //! Version and build, e.g. "2.0.0 (0c34f48)" – shows which test build is installed
    Q_PROPERTY(QString versionText READ versionText CONSTANT FINAL)
    //! The commit this build was made from ("dev" for local builds)
    Q_PROPERTY(QString build READ build CONSTANT FINAL)
    //! Database layout of this version (Schema::Version): what this Qupil can show. The other
    //! devices tell theirs when they sync (Sync.devices, Wifi.peers)
    Q_PROPERTY(int schemaVersion READ schemaVersion CONSTANT FINAL)
    //! Qt's "save as" dialog works here (not on iOS: see exportPickerAvailable)
    Q_PROPERTY(bool saveDialogAvailable READ saveDialogAvailable CONSTANT FINAL)
    //! The system's own "Save to Files" picker chooses where a backup goes (iOS)
    Q_PROPERTY(bool exportPickerAvailable READ exportPickerAvailable CONSTANT FINAL)
    //! The system's own picker opens files as a copy (iOS): use pickFile instead of Qt's file dialog
    Q_PROPERTY(bool importPickerAvailable READ importPickerAvailable CONSTANT FINAL)
    Q_PROPERTY(QUrl backupFolder READ backupFolder CONSTANT FINAL)
    //! The safety copy resetDevice made, while the setup screen is shown after it:
    //! { url, date }, else empty
    Q_PROPERTY(QVariantMap resetBackup READ resetBackup NOTIFY phaseChanged FINAL)
    /*!
        Height of the on-screen keyboard over the window (device-independent pixels, 0 when
        closed). Android only: there the window keeps its size when the keyboard comes (a
        changing window size flickered), and the interface makes room itself. Elsewhere 0.
    */
    Q_PROPERTY(qreal keyboardHeight READ keyboardHeight NOTIFY keyboardHeightChanged FINAL)
    /*!
        Test mode: invented sample data instead of the real data, e.g. for screen recordings
        (More › About, tap the version seven times). The real database is not touched: the
        sample data lives in a folder of its own (testmode/) and is kept when test mode ends
        or Qupil closes. Sync (Nextcloud, Wi-Fi) is off meanwhile, no backups are made. It
        ends when Qupil goes to the background on phones and tablets, and is off after every
        start; switching it on again opens the saved sample database.
    */
    Q_PROPERTY(bool testMode READ testMode NOTIFY testModeChanged FINAL)
    //! Counts how often the open data closed: a file dialog takes a file only for the data
    //! that was open when it was asked for (AppFileDialog.qml, review round 12)
    Q_PROPERTY(int dataGeneration READ dataGeneration NOTIFY dataClosing FINAL)
    //! Why the saved sample database could not be opened (shown with a deliberate reset offer)
    Q_PROPERTY(QString testModeError READ testModeError NOTIFY testModeErrorChanged FINAL)

public:
    enum Phase {
        Setup,  //!< no data yet (or unreadable): welcome / take-over screen
        Ready   //!< database open, normal UI
    };
    Q_ENUM(Phase)

    //! dataDir holds qupil.db and the backups folder
    AppController(const QString &dataDir, QObject *parent);
    ~AppController() override;

    static AppController *instance();
    static AppController *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    Phase phase() const { return m_phase; }
    QString startupError() const { return m_startupError; }
    bool dataTooNew() const;
    QString appFolder() const;
    QVariantMap installedApp() const;
    //! Starts the installed Qupil (installedApp) and closes this copy
    Q_INVOKABLE bool startInstalled();
    bool storePackage() const;
    QVariantMap setupInstallation() const;
    //! Runs the uninstaller of the setup version (its data stays); setupRemoval tells the outcome
    Q_INVOKABLE bool removeSetupInstallation();
    //! Screenshot tour only: show the setup screen as if the data came from a newer Qupil
    void simulateNewerData(bool on);
    bool busy() const { return m_busy; }
    int progress() const { return m_progress; }
    QString progressStep() const { return m_progressStep; }
    QVariantList legacyFolders() const { return m_legacyFolders; }
    QVariantMap lastTakeOver() const { return m_lastTakeOver; }
    QVariantMap info() const;
    bool desktop() const;
    QString versionText() const;
    QString build() const;
    int schemaVersion() const;
    //! Puts text on the clipboard (e.g. the version for a bug report)
    Q_INVOKABLE void copyText(const QString &text) const;
    //! The system's share menu with the text (iOS, Android); elsewhere the text goes to the
    //! clipboard. true: the menu opened
    Q_INVOKABLE bool shareText(const QString &text, const QString &title) const;
    //! UI test: never open the system's menu (it would cover the app), and what was shared last
    void setShareToClipboard(bool clipboard) { m_shareToClipboard = clipboard; }
    QString lastShared() const { return m_lastShared; }
    //! Qupil's license (GPL 3 with the app store permission) and those of the bundled parts
    Q_INVOKABLE QString licenseText() const;
    bool saveDialogAvailable() const;
    bool exportPickerAvailable() const;
    bool importPickerAvailable() const;
    QUrl backupFolder() const;

    Qupil::Database *database() const { return m_db.get(); }
    Qupil::Store *store() const { return m_store.get(); }
    QString databasePath() const;

    /*!
        Takes over data from a Qupil 1.x data folder, a 1.x database file or a
        backup (1.x or 2). Runs in the background; existing data is backed up
        first and then replaced. Ends with lastTakeOverChanged or takeOverFailed.
    */
    Q_INVOKABLE void takeOver(const QUrl &source);
    //! Starts with an empty database (an unreadable old file is kept as a backup)
    Q_INVOKABLE bool startFresh();
    //! Starts empty and waits for the data of another device (Nextcloud or Wi-Fi)
    Q_INVOKABLE bool startForSync();
    //! Takes over invented sample data (in the UI language) to try Qupil out
    Q_INVOKABLE void loadDemo();
    //! Leaves the setup screen after the import summary
    Q_INVOKABLE void finishSetup();
    Q_INVOKABLE void dismissTakeOver();
    /*!
        Qupil on this device as if newly installed: a safety copy of the data first
        (resetBackup offers it on the setup screen), then the data, the Nextcloud
        login, the Wi-Fi pairings and the kept drafts are gone, and the setup screen
        comes. A new database also means a new device id for the sync. Appearance,
        language and alert sounds stay. The other devices and the Nextcloud folder
        are not touched. False (with resetFailed) when the copy could not be made:
        then nothing is deleted.
    */
    Q_INVOKABLE bool resetDevice();
    QVariantMap resetBackup() const;
    //! This device's id changed (a new database): the old one is put on the list of device
    //! files to delete (QSettings device/remove, done by the Nextcloud sync)
    void noteDeviceId();
    //! The number of the last change under this device's id, kept beside the data for every id it ever had
    //! here: what goes out with a sync has one of up to here. Data that do not know it are older ones put
    //! back (Database::belongTo)
    void noteWritten();

    //! "Qupil-Backup-2026-10-15.db"
    Q_INVOKABLE QString suggestedBackupName() const;
    /*!
        Writes a backup. With an empty target it goes to the documents folder
        (on iOS visible in the Files app). Returns { ok, file, message }.
    */
    Q_INVOKABLE QVariantMap createBackup(const QUrl &target = {});
    /*!
        iOS: writes a backup and lets the user choose where it goes ("Save to
        Files"). The result comes with backupExported.
    */
    Q_INVOKABLE void exportBackup();
    /*!
        iOS: lets the user choose a file with the system's picker, which brings
        a local copy. filePicked(purpose, file, error) follows (file empty when
        cancelled); purpose tells the caller its own pick apart ("backup",
        "legacy", "csv", "sound").
    */
    Q_INVOKABLE void pickFile(const QString &purpose);
    //! Automatic daily backup into the backups folder, keeps the last 14
    Q_INVOKABLE bool autoBackupIfDue();
    //! A checked safety backup before data is changed in place (archive upkeep, S2)
    bool backupBeforeRewrite(const QString &reason) { return safetyBackup(reason); }

    //! Readable path for a picked URL (content:// URIs show their file name)
    Q_INVOKABLE QString displayPath(const QUrl &url) const;
    //! Folder of a picked URL as far as it can be told ("Download" for content:// URIs)
    QString displayFolder(const QUrl &url) const;
    //! Looks again for Qupil 1.x data folders on this computer
    Q_INVOKABLE void refreshLegacyFolders();

    // ------------------------------------------------------------ for the sync
    //! A sync writes from its own connection: the data is not replaced meanwhile (counted)
    void beginSync();
    void endSync();
    bool syncRunning() const { return m_syncRunning > 0; }
    //! inWorker (BackgroundWork.h) only: its done() runs now, still holding the data. So a
    //! single hold then is the caller's own, not somebody else's (OP-70)
    void setFinishingHeldWork(bool on) { m_finishingHeldWork = on; }
    int dataGeneration() const { return int(m_dataGeneration); }
    /*!
        Replaces the data on this device with an empty database that waits for
        the first sync. The old data is kept as a backup.
    */
    bool replaceWithEmpty();
    /*!
        Puts the database at \a loaded (complete, see FolderSync::loadInto) in the place of the
        data, all or nothing, with a checked safety copy first. Only from work that holds the
        data (inWorker, BackgroundWork.h): exactly its own hold, no other (review rounds 14
        and 15). On any failure the data from before stay open and \a loaded is removed.
        \a ticket: from beginReplace() when the loading began. Nothing is replaced when it no
        longer holds: the data changed meanwhile – here or by a sync with another device – or
        the decision to replace was taken back (cancelReplace). So no change ends up only in
        the safety copy and no later decision is passed over (pre-check and review round 16).
    */
    //! The two ways of syncing. Removing a device, an account or the way itself takes back only
    //! its own replace; how the data go together (setPassword, resolveJoin) takes back both
    enum class ReplaceBy { Nextcloud, Wifi };
    struct ReplaceTicket
    {
        ReplaceBy by = ReplaceBy::Nextcloud;
        quint64 generation = 0;
        QHash<QString, qint64> data;   //!< every device's last change in the open data (VersionVector)
    };
    //! Changed: the ticket no longer holds, nothing was tried. Failed: tried or not possible,
    //! the reason went out with takeOverFailed or there is no hold of the caller
    enum class Replaced { Yes, Changed, Failed };
    Replaced replaceWithLoaded(const QString &loaded, const ReplaceTicket &ticket);
    bool replaceWithLoadedFromHeldWork(const QString &loaded, const ReplaceTicket &ticket)
    {
        return replaceWithLoaded(loaded, ticket) == Replaced::Yes;
    }
    //! Before loading what is to replace the data: a ticket the swap checks
    ReplaceTicket beginReplace(ReplaceBy by);
    //! A decision about replacing this way changed (another choice, the device or the account
    //! removed): a replace that is still loading will not swap
    void cancelReplace(ReplaceBy by);
private:
    bool replaceWith(int ownHolds, const QString &replacement);
    QHash<ReplaceBy, quint64> m_replaceGeneration;
    bool m_finishingHeldWork = false;
public:
    //! Empty data that waits for its first sync (no default lists yet)
    bool awaitingSync() const;
    //! The first sync is done: from now on this is normal data
    void syncArrived();
    //! After every sync, also a failed one, and at the start: who is back and was not told yet
    Q_INVOKABLE void tellStudentsBack();
    //! A sync brought changes: App.info again (e.g. heldBack), also when none could be shown
    void refreshInfo() { emit infoChanged(); }
    /*!
        Devices in this database's change log. Another device (or the Nextcloud
        folder) that knows one of them has the same data, synchronised before:
        joining it needs no question. Empty after a restored backup until the user
        decided once how that data goes together with the other devices.
    */
    QStringList syncHistory() const;
    //! The user decided how the data here goes together with another device or the folder
    void joinDecided();

    qreal keyboardHeight() const { return m_keyboardHeight; }
    bool testMode() const { return m_testMode; }
    QString testModeError() const { return m_testModeError; }
    //! Switches to the sample data (in the background, App.busy) or back to the real data
    //! Switches test mode; false when it cannot now (busy, a sync or practice book work runs)
    Q_INVOKABLE bool setTestMode(bool on);
    //! Dismisses the test-mode error without changing any data
    Q_INVOKABLE void clearTestModeError();
    //! Replaces only the isolated sample database with fresh invented sample data
    Q_INVOKABLE void resetTestData();
    void setKeyboardHeight(qreal height);
    //! iOS: an editor is open and makes room for the keyboard itself, the system must not
    //! move the whole view (KeyboardHeight::holdView); elsewhere nothing
    Q_INVOKABLE void holdViewForKeyboard(bool hold) { if (m_holdView) m_holdView(hold); }
    //! iOS: undo a move of the view by the system now (after the cursor moved)
    Q_INVOKABLE void keepViewInPlace() { if (m_keepView) m_keepView(); }
    //! Android: status bar (top) and navigation bar (bottom) in Qupil's colours; elsewhere nothing
    Q_INVOKABLE void setSystemBars(const QColor &top, const QColor &bottom, bool dark);
    //! Device-local draft (Nav.qml: the text of an open note editor), written to disk at once;
    //! an empty text removes it
    Q_INVOKABLE void keepDraft(const QString &name, const QString &text);
    Q_INVOKABLE QString keptDraft(const QString &name) const;
    void setKeyboardViewHooks(std::function<void(bool)> hold, std::function<void()> keep)
    {
        m_holdView = std::move(hold);
        m_keepView = std::move(keep);
    }

signals:
    //! Deleted here or elsewhere, but another device still had something of theirs (Store::bringBackHidden)
    void studentsCameBack(const QStringList &names);
    void eventsCameBack(const QStringList &titles);
    void keyboardHeightChanged();
    void testModeChanged();
    void testModeErrorChanged();
    void phaseChanged();
    void setupInstallationChanged();
    //! After removeSetupInstallation: the setup version is gone (true) or still there (false)
    void setupRemoval(bool removed);
    void busyChanged();
    void progressChanged();
    void legacyFoldersChanged();
    void lastTakeOverChanged();
    void infoChanged();
    void takeOverFailed(const QString &message);
    //! Result of exportBackup: { ok, cancelled, message }
    void backupExported(const QVariantMap &result);
    //! Result of pickFile: a local copy, nothing (cancelled) or an error message ready to show
    void filePicked(const QString &purpose, const QUrl &file, const QString &error);
    //! The whole database was replaced (import / restore): reload everything
    void dataReplaced();
    //! The open data is about to close (test mode on or off, restore, take-over, reset): every
    //! open window closes now, without saving, while the data it came from is still open
    void dataClosing();
    //! Test mode: the sample data was reset deliberately (fresh invented data is ready)
    void testDataReset();
    //! resetDevice: the data is gone; sync and Wi-Fi forget their accounts and pairings
    void deviceReset();
    //! resetDevice could not make its safety copy (nothing was deleted)
    void resetFailed(const QString &message);

private:
    //! Counts how often the open data closed (picks asked before that open nothing)
    quint64 m_dataGeneration = 0;
    void finishTakeOver(const Qupil::TakeOver::Outcome &outcome);
    QString takeOverFolder() const;
    void removeTakeOverFolder();
    bool startEmpty(bool awaitingSync);

    bool openDatabase(QString *error);
    //! Files of data that is there but not open moved to backups/unreadable-…; false if
    //! they cannot be moved (then nothing may replace or delete them)
    bool keepFilesOfClosedData();
    void markPreparations();
    int upgradeNotes();
    int upgradeArchives();
    bool safetyBackup(const QString &reason);
    void rotate(const QString &prefix, int keep);
    void setPhase(Phase phase);
    void setBusy(bool busy);
    void setProgress(int percent, const QString &step);

    QString m_dataDir;
    qreal m_keyboardHeight = 0;
    std::function<void(bool)> m_holdView;
    std::function<void()> m_keepView;
    std::unique_ptr<Qupil::Database> m_db;
    std::unique_ptr<Qupil::Store> m_store;
    Phase m_phase = Setup;
    QString m_startupError;
    int m_dataVersion = 0;   //!< schema version of a file that could not be opened
    bool m_busy = false;
    int m_progress = 0;
    QString m_progressStep;
    QVariantList m_legacyFolders;
    QVariantMap m_lastTakeOver;
    bool m_demoPending = false;
    bool m_testMode = false;
    QString m_testModeError;
    bool m_shareToClipboard = false;
    mutable QString m_lastShared;
    //! The sample data for test mode is being made (no summary, no "data replaced")
    bool m_testPending = false;
    bool m_testResetPending = false;
    QString testFolder() const;
    void abandonTestMode();
    int m_syncRunning = 0;
    std::function<void()> m_afterSync;   // a take-over that waits for the sync to finish
};
