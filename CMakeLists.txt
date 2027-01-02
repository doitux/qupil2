# SPDX-FileCopyrightText: 2006-2026 Felix Hammer
# SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Qupil-AppStore-exception

cmake_minimum_required(VERSION 3.21)

project(qupil
    VERSION 2.0.0
    DESCRIPTION "Lesson management for music teachers"
    HOMEPAGE_URL "https://qupil.de"
    LANGUAGES C CXX)

# Objective-C++ for the system notifications on iOS
if(IOS)
    enable_language(OBJCXX)
    # Xcode archives (TestFlight, App Store) may only contain the app itself:
    # no static libraries or Qt plugins (the app target switches this back on below)
    set(CMAKE_XCODE_ATTRIBUTE_SKIP_INSTALL YES)
endif()

# CFBundleVersion: every upload to TestFlight/App Store needs a higher one, so the
# TestFlight workflow passes its run number; otherwise it is the project version
set(QUPIL_BUILD_NUMBER "" CACHE STRING "Build number (CFBundleVersion) for App Store uploads")
if(QUPIL_BUILD_NUMBER)
    set(QUPIL_BUNDLE_VERSION ${QUPIL_BUILD_NUMBER})
else()
    set(QUPIL_BUNDLE_VERSION ${PROJECT_VERSION})
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Sources contain UTF-8 text (language names, note names)
if(MSVC)
    add_compile_options(/utf-8)
endif()

# Test: the in-app UI test touches with a finger (QTest::touchEvent, UiTest.cpp)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Sql Qml Quick QuickControls2 Multimedia Network LinguistTools Test)
qt_standard_project_setup(REQUIRES 6.5)

# ---------------------------------------------------------------------------- data core
# Database, change log for sync, import of Qupil 1.x – no GUI, unit tested

qt_add_library(qupilcore STATIC
    src/core/Ids.h
    src/core/Ids.cpp
    src/core/Clock.h
    src/core/Clock.cpp
    src/core/Birthday.h
    src/core/Birthday.cpp
    src/core/Performers.h
    src/core/Performers.cpp
    src/core/Schema.h
    src/core/Schema.cpp
    src/core/Database.h
    src/core/Database.cpp
    src/core/DeviceMark.h
    src/core/DeviceMark.cpp
    src/core/Store.h
    src/core/Store.cpp
    src/core/LegacyImporter.h
    src/core/LegacyImporter.cpp
    src/core/TakeOver.h
    src/core/TakeOver.cpp
    src/core/DemoData.h
    src/core/DemoData.cpp
    src/core/WifiSession.h
    src/core/WifiSession.cpp
    src/core/Mdns.h
    src/core/Mdns.cpp
    src/core/Csv.h
    src/core/Csv.cpp
    src/core/Wav.h
    src/core/Wav.cpp
    src/core/LessonAlerts.h
    src/core/LessonAlerts.cpp
    src/core/Crypto.h
    src/core/Crypto.cpp
    src/core/FolderSync.h
    src/core/FolderSync.cpp
    src/core/TextPack.h
    src/core/TextPack.cpp
    src/core/Inventory.h
    src/core/Inventory.cpp
    src/core/InstanceLock.h
    src/core/InstanceLock.cpp
    3rdparty/monocypher/monocypher.c
    3rdparty/monocypher/monocypher.h)
# src/shared: the rule which word about a practice day counts (AnswerMerge.h)
target_include_directories(qupilcore PUBLIC src/core PRIVATE src/shared 3rdparty/monocypher)
target_link_libraries(qupilcore PUBLIC Qt6::Core Qt6::Sql)

# ---------------------------------------------------------------------------- app

qt_add_executable(qupil src/main.cpp src/app/ScreenshotTour.h src/app/ScreenshotTour.cpp
    src/app/UiTest.h src/app/UiTest.cpp src/app/UiTestDialogs.cpp src/app/UiTestNoteMenu.cpp
    src/app/UiTestIdea.cpp)

target_compile_definitions(qupil PRIVATE QUPIL_VERSION="${PROJECT_VERSION}")
# The editor sheets (qml/editors, root "Sheet {"): the UI test has to cover each of them
file(GLOB qupil_editor_files CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/qml/editors/*.qml)
set(qupil_editor_sheets "")
foreach(f IN LISTS qupil_editor_files)
    file(STRINGS ${f} qupil_sheet_root REGEX "^Sheet \\{")
    if(qupil_sheet_root)
        get_filename_component(n ${f} NAME_WE)
        list(APPEND qupil_editor_sheets ${n})
    endif()
endforeach()
list(JOIN qupil_editor_sheets "," qupil_editor_sheets)
target_compile_definitions(qupil PRIVATE QUPIL_EDITOR_SHEETS="${qupil_editor_sheets}")
# Which build this is (shown under "About"): the commit on CI, "dev" otherwise
if(DEFINED ENV{GITHUB_SHA})
    string(SUBSTRING "$ENV{GITHUB_SHA}" 0 7 QUPIL_BUILD)
else()
    set(QUPIL_BUILD "dev")
endif()
target_compile_definitions(qupil PRIVATE QUPIL_BUILD="${QUPIL_BUILD}")
target_include_directories(qupil PRIVATE src src/core src/app src/shared 3rdparty/qrcodegen)
# Finding devices in the network: Bonjour on Apple systems, our own mDNS elsewhere
if(APPLE)
    target_sources(qupil PRIVATE src/app/BonjourDiscovery.h src/app/BonjourDiscovery.cpp)
else()
    target_sources(qupil PRIVATE src/app/MdnsDiscovery.h src/app/MdnsDiscovery.cpp)
endif()
# Lesson-end alerts: system notifications on iOS and Android (also in the background),
# Qupil plays them itself on desktop systems
if(IOS)
    target_sources(qupil PRIVATE src/app/SystemAlerts_ios.mm)
    set_source_files_properties(src/app/SystemAlerts_ios.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
    target_link_libraries(qupil PRIVATE "-framework UserNotifications" "-framework UIKit" "-framework AudioToolbox"
                                        "-framework AVFoundation")
elseif(ANDROID)
    target_sources(qupil PRIVATE src/app/SystemAlerts_android.cpp)
else()
    target_sources(qupil PRIVATE src/app/SystemAlerts_none.cpp)
endif()
# What only this device has, and a file no system backup takes along (DeviceMark)
target_sources(qupil PRIVATE src/app/ThisDevice.h)
if(APPLE)
    target_sources(qupil PRIVATE src/app/ThisDevice_apple.mm)
    set_source_files_properties(src/app/ThisDevice_apple.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
elseif(ANDROID)
    target_sources(qupil PRIVATE src/app/ThisDevice_android.cpp)
else()
    target_sources(qupil PRIVATE src/app/ThisDevice_none.cpp)
endif()
# The screen stays on while the metronome or the tone plays (phones and tablets)
target_sources(qupil PRIVATE src/app/ScreenAwake.h src/app/SystemBars.h)
if(IOS)
    target_sources(qupil PRIVATE src/app/ScreenAwake_ios.mm)
    set_source_files_properties(src/app/ScreenAwake_ios.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
    # Metronome: audio session for playing, also in the background
    target_sources(qupil PRIVATE src/app/AudioSession_ios.mm)
    set_source_files_properties(src/app/AudioSession_ios.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
    target_sources(qupil PRIVATE src/app/KeyboardHeight.h src/app/KeyboardHeight_ios.mm)
    set_source_files_properties(src/app/KeyboardHeight_ios.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
elseif(ANDROID)
    target_sources(qupil PRIVATE src/app/ScreenAwake_android.cpp)
    target_sources(qupil PRIVATE src/app/KeyboardHeight.h src/app/KeyboardHeight_android.cpp)
    # The status and navigation bar in Qupil's colours (light or dark of its own)
    target_sources(qupil PRIVATE src/app/SystemBars_android.cpp)
    # Milestones of the start in Android's log (main.cpp, QUPIL_BOOT)
    target_link_libraries(qupil PRIVATE log)
else()
    target_sources(qupil PRIVATE src/app/ScreenAwake_none.cpp)
endif()
# Linux: alert sounds through the system's player, in a process of its own
if(UNIX AND NOT APPLE AND NOT ANDROID)
    target_sources(qupil PRIVATE src/app/AlertPlayer.h src/app/AlertPlayer.cpp)
    # Light or dark from the desktop portal (SystemScheme.cpp)
    find_package(Qt6 REQUIRED COMPONENTS DBus)
    target_link_libraries(qupil PRIVATE Qt6::DBus)
    target_compile_definitions(qupil PRIVATE QUPIL_DBUS)
endif()
# iOS has its own pickers: "Save to Files" for backups (Qt's dialog cannot save there) and
# one for opening files of other apps as a copy (Qt's dialog gives paths Qupil may not read)
# Homework as a message: the system's share menu (iOS, Android); desktop copies the text
target_sources(qupil PRIVATE src/app/TextShare.h)
if(IOS)
    target_sources(qupil PRIVATE src/app/TextShare_ios.mm)
    set_source_files_properties(src/app/TextShare_ios.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
elseif(ANDROID)
    target_sources(qupil PRIVATE src/app/TextShare_android.cpp)
else()
    target_sources(qupil PRIVATE src/app/TextShare_none.cpp)
endif()
target_sources(qupil PRIVATE src/app/FileExport.h src/app/FileImport.h)
if(IOS)
    target_sources(qupil PRIVATE src/app/FileExport_ios.mm src/app/FileImport_ios.mm)
    set_source_files_properties(src/app/FileExport_ios.mm src/app/FileImport_ios.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
    # Opening files of other apps: the system's picker hands over a copy (FileImport_ios.mm)
    target_link_libraries(qupil PRIVATE "-framework UniformTypeIdentifiers")
else()
    target_sources(qupil PRIVATE src/app/FileExport_none.cpp src/app/FileImport_none.cpp)
endif()
target_link_libraries(qupil PRIVATE qupilcore Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test
    Qt6::Multimedia Qt6::Network)

if(APPLE OR WIN32)
    set_target_properties(qupil PROPERTIES OUTPUT_NAME Qupil)
endif()

set_target_properties(qupil PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME Qupil
    MACOSX_BUNDLE_GUI_IDENTIFIER de.qupil.app
    MACOSX_BUNDLE_BUNDLE_VERSION ${QUPIL_BUNDLE_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}
    MACOSX_BUNDLE_COPYRIGHT "© 2006–2026 Felix Hammer"
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER de.qupil.app)

if(IOS)
    # iPhone and iPad
    set_target_properties(qupil PROPERTIES XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2")
    # Home screen icon (single 1024 px image, Xcode renders all sizes)
    set(QUPIL_ASSET_CATALOG ${CMAKE_CURRENT_SOURCE_DIR}/platform/ios/Assets.xcassets)
    target_sources(qupil PRIVATE ${QUPIL_ASSET_CATALOG})
    set_source_files_properties(${QUPIL_ASSET_CATALOG} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(qupil PROPERTIES XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME AppIcon)
    # Translated permission texts
    foreach(_lang en de fr es)
        set(_strings ${CMAKE_CURRENT_SOURCE_DIR}/platform/ios/${_lang}.lproj/InfoPlist.strings)
        target_sources(qupil PRIVATE ${_strings})
        # Xcode keeps the <lang>.lproj folder of the source path itself
        # (Resources/<lang>.lproj would end up as <lang>.lproj/<lang>.lproj)
        set_source_files_properties(${_strings} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    endforeach()
    # Privacy manifest (required reason APIs of Qt and Qupil; no tracking, no data collected)
    set(_privacy ${CMAKE_CURRENT_SOURCE_DIR}/platform/ios/PrivacyInfo.xcprivacy)
    target_sources(qupil PRIVATE ${_privacy})
    set_source_files_properties(${_privacy} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    # Product › Archive: the app goes into the archive (Products/Applications)
    set_target_properties(qupil PROPERTIES
        XCODE_ATTRIBUTE_SKIP_INSTALL NO
        XCODE_ATTRIBUTE_INSTALL_PATH "$(LOCAL_APPS_DIR)")
    # Qupil only needs audio output (metronome): the native Darwin backend is enough
    # and keeps the FFmpeg libraries out of the app
    qt_import_plugins(qupil INCLUDE_BY_TYPE multimedia Qt6::QDarwinMediaPlugin)
    # Files app access, languages, Wi-Fi sync keys (added to Qt's generated Info.plist)
    # (the script takes the bundle path from Xcode's build settings)
    add_custom_command(TARGET qupil POST_BUILD
        COMMAND /bin/sh ${CMAKE_CURRENT_SOURCE_DIR}/platform/ios/patch-info-plist.sh
        VERBATIM)
endif()

if(APPLE AND NOT IOS)
    # macOS asks before an app may use the local network (Wi-Fi sync)
    set(_plist "$<TARGET_BUNDLE_CONTENT_DIR:qupil>/Info.plist")
    add_custom_command(TARGET qupil POST_BUILD
        COMMAND plutil -replace NSLocalNetworkUsageDescription -string
                "Qupil uses your local network to sync with your other devices over Wi-Fi." ${_plist}
        COMMAND plutil -replace NSBonjourServices -json "[\"_qupil-sync._tcp\"]" ${_plist}
        VERBATIM)
endif()

if(ANDROID)
    # Own manifest (Qt's template + Wi-Fi sync permissions, per-app language)
    set_target_properties(qupil PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/platform/android
        QT_ANDROID_PACKAGE_NAME de.qupil.app
        QT_ANDROID_VERSION_NAME ${PROJECT_VERSION})
    # Every CI build counts up, so Android installs it as an update; Android's app
    # info shows build number and commit (as in the file name of the test APK)
    if(DEFINED ENV{GITHUB_RUN_NUMBER})
        string(SUBSTRING "$ENV{GITHUB_SHA}" 0 7 _sha)
        set_target_properties(qupil PROPERTIES
            QT_ANDROID_VERSION_CODE $ENV{GITHUB_RUN_NUMBER}
            QT_ANDROID_VERSION_NAME "${PROJECT_VERSION} (build $ENV{GITHUB_RUN_NUMBER}, ${_sha})")
    endif()
    # HTTPS (the Nextcloud sync) needs OpenSSL, which Qt does not bring for Android:
    # the prebuilt libraries of https://github.com/KDAB/android_openssl go into the APK
    # Emulator test build (android-test.yml): takes command line arguments from the intent
    option(QUPIL_ANDROID_TEST_ARGS "Android: accept arguments from the launching intent (test builds only)" OFF)
    if(QUPIL_ANDROID_TEST_ARGS)
        target_compile_definitions(qupil PRIVATE QUPIL_ANDROID_TEST_ARGS)
    endif()
    set(QUPIL_ANDROID_OPENSSL "" CACHE PATH "Checkout of KDAB/android_openssl (HTTPS on Android)")
    set(_ssl "${QUPIL_ANDROID_OPENSSL}/ssl_3/${CMAKE_ANDROID_ARCH_ABI}")
    if(QUPIL_ANDROID_OPENSSL AND EXISTS "${_ssl}/libssl_3.so" AND EXISTS "${_ssl}/libcrypto_3.so")
        set_property(TARGET qupil APPEND PROPERTY QT_ANDROID_EXTRA_LIBS "${_ssl}/libcrypto_3.so" "${_ssl}/libssl_3.so")
        message(STATUS "OpenSSL for Android: ${_ssl}")
    else()
        message(WARNING "No OpenSSL for Android (QUPIL_ANDROID_OPENSSL): the Nextcloud sync cannot connect (HTTPS)")
    endif()
endif()

if(WIN32)
    # Icon and version information (product name and version, checked by code signing)
    set(QUPIL_RC_ICON ${CMAKE_CURRENT_SOURCE_DIR}/platform/windows/qupil.ico)
    configure_file(platform/windows/qupil.rc.in ${CMAKE_CURRENT_BINARY_DIR}/qupil.rc @ONLY)
    target_sources(qupil PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/qupil.rc)
    # ShellExecuteExW: removes the setup version from the Store package (AppController)
    target_link_libraries(qupil PRIVATE shell32)
elseif(APPLE AND NOT IOS)
    set(QUPIL_ICNS ${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/qupil.icns)
    set_source_files_properties(${QUPIL_ICNS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(qupil PRIVATE ${QUPIL_ICNS})
    set_target_properties(qupil PROPERTIES MACOSX_BUNDLE_ICON_FILE qupil.icns)
endif()

set(QUPIL_QML_FILES
    qml/Main.qml
    qml/Theme.qml
    qml/Nav.qml
    qml/Labels.qml
    qml/Icon.qml
    qml/NavButton.qml
    qml/ActionButton.qml
    qml/Card.qml
    qml/AppDialog.qml
    qml/AppFileDialog.qml
    qml/AppFolderDialog.qml
    qml/AppearanceSettings.qml
    qml/DataSettings.qml
    qml/LessonEndSettings.qml
    qml/TakeOverActions.qml
    qml/TakeOverSummary.qml
    qml/components/AppMenu.qml
    qml/components/AppMenuItem.qml
    qml/components/AppMenuSeparator.qml
    qml/components/Avatar.qml
    qml/components/BuildChip.qml
    qml/components/Chip.qml
    qml/components/ChoiceOption.qml
    qml/components/ChoiceField.qml
    qml/components/DateField.qml
    qml/components/EmptyHint.qml
    qml/components/Fab.qml
    qml/components/Foldable.qml
    qml/components/CardRowHighlight.qml
    qml/components/BirthdayTag.qml
    qml/components/MoreBadge.qml
    qml/components/FieldLabel.qml
    qml/components/IconButton.qml
    qml/components/ListRow.qml
    qml/components/InputField.qml
    qml/components/ListEditor.qml
    qml/components/MenuGroup.qml
    qml/components/MenuRow.qml
    qml/components/PageHeader.qml
    qml/components/SectionLabel.qml
    qml/components/SoundChooser.qml
    qml/components/Segmented.qml
    qml/components/Sheet.qml
    qml/components/StatusBadge.qml
    qml/components/Stepper.qml
    qml/components/SubPage.qml
    qml/components/StudentPicker.qml
    qml/components/LessonPicker.qml
    qml/components/LessonBadge.qml
    qml/components/TaskLessonCard.qml
    qml/components/PracticeTasksCard.qml
    qml/components/FeedbackBars.qml
    qml/components/PracticeAdapter.qml
    qml/components/PracticeHistoryCard.qml
    qml/components/LineScroll.qml
    qml/components/TextTouch.qml
    qml/components/SwitchRow.qml
    qml/components/SyncCard.qml
    qml/components/TimeField.qml
    qml/components/Tip.qml
    qml/editors/ActivityEditor.qml
    qml/editors/PairingSheet.qml
    qml/editors/LibraryItemEditor.qml
    qml/editors/DayOverviewSheet.qml
    qml/editors/CsvImportSheet.qml
    qml/editors/EventEditor.qml
    qml/editors/ExternalEditor.qml
    qml/editors/LessonEditor.qml
    qml/editors/NewStudent.qml
    qml/editors/NoteEditor.qml
    qml/editors/TaskEditor.qml
    qml/editors/BookletSheet.qml
    qml/editors/PlanFinish.qml
    qml/editors/PieceEditor.qml
    qml/editors/ReadyPiecesPicker.qml
    qml/editors/ReminderEditor.qml
    qml/pages/SetupPage.qml
    qml/pages/SchedulePage.qml
    qml/pages/ScheduleOverview.qml
    qml/pages/LessonDetail.qml
    qml/pages/StudentsPage.qml
    qml/pages/StudentDetail.qml
    qml/pages/StudentForm.qml
    qml/pages/EventsPage.qml
    qml/pages/EventDetail.qml
    qml/pages/MetronomePage.qml
    qml/pages/MorePage.qml
    qml/pages/RemindersPage.qml
    qml/pages/BirthdaysPage.qml
    qml/pages/CandidatesPage.qml
    qml/pages/SettingsPage.qml
    qml/pages/AppearancePage.qml
    qml/pages/AlertSettingsPage.qml
    qml/pages/LessonSettingsPage.qml
    qml/pages/ListsPage.qml
    qml/pages/DataPage.qml
    qml/pages/SyncPage.qml
    qml/pages/LibraryPage.qml
    qml/pages/InstrumentsPage.qml
    qml/pages/EnsembleCandidatesPage.qml
    qml/pages/AboutPage.qml
    qml/idea/IdeaModel.qml
    qml/idea/IdeaPage.qml
    qml/idea/IdeaStudentPage.qml
    qml/idea/IdeaLessonSheet.qml
    qml/idea/IdeaLessonTasks.qml
    qml/idea/IdeaPupilSheet.qml
    qml/idea/IdeaTaskSheet.qml
    qml/idea/IdeaEntrySheet.qml
    qml/idea/IdeaTask.qml
    qml/idea/IdeaTaskEdit.qml
    qml/idea/IdeaPoint.qml
    qml/idea/IdeaEntry.qml
    qml/idea/IdeaLink.qml
    qml/idea/IdeaFold.qml
    qml/pages/ArchivePage.qml
    qml/pages/LicensePage.qml
    qml/pages/ArchiveEntryPage.qml
    qml/pages/PlaceholderPage.qml
    qml/pages/ReadyPiecesPage.qml)

# All QML files sit next to the module's qmldir in the resources, so every file
# sees all types of the module (and the Theme singleton) without an import.
foreach(_qml IN LISTS QUPIL_QML_FILES)
    get_filename_component(_name "${_qml}" NAME)
    set_source_files_properties(${_qml} PROPERTIES QT_RESOURCE_ALIAS ${_name})
endforeach()

# Theme.qml is a singleton – must be set before qt_add_qml_module()
set_source_files_properties(qml/Theme.qml qml/Nav.qml qml/Labels.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(qupil
    URI Qupil
    VERSION 1.0
    QML_FILES ${QUPIL_QML_FILES}
    RESOURCES
        assets/fonts/Figtree-Regular.ttf
        assets/fonts/Figtree-SemiBold.ttf
        assets/fonts/Figtree-Bold.ttf
        assets/fonts/Figtree-ExtraBold.ttf
        assets/icons/qupil-16.png
        assets/icons/qupil-24.png
        assets/icons/qupil-32.png
        assets/icons/qupil-48.png
        assets/icons/qupil-64.png
        assets/icons/qupil-128.png
        assets/icons/qupil-256.png
        assets/sounds/lesson-end.wav
        assets/sounds/reminder.wav
        LICENSE
        LICENSES/LicenseRef-Qupil-AppStore-exception.txt
        LICENSES/OFL-1.1.txt
        LICENSES/Apache-2.0.txt
        3rdparty/monocypher/LICENCE.md
        3rdparty/qrcodegen/LICENSE.md
    SOURCES
        src/core/LanguageManager.h
        src/core/LanguageManager.cpp
        src/app/AppController.h
        src/app/BackgroundWork.h
        src/app/AppController.cpp
        src/app/BackKey.h
        src/app/BackKey.cpp
        src/app/DataService.h
        src/app/DataService.cpp
        src/app/DataServiceTasks.cpp
        src/app/DataServiceBooklet.cpp
        src/app/DataServicePractice.cpp
        src/app/Practice.h src/app/Practice.cpp
        src/app/BookletService.h
        src/app/BookletService.cpp
        src/shared/Booklet.h
        src/shared/OldAppName.h
        src/shared/AnswerMerge.h
        src/shared/Booklet.cpp
        src/shared/BookletInbox.h
        src/shared/BookletInbox.cpp
        src/shared/NextcloudShares.h
        src/shared/NextcloudShares.cpp
        src/shared/QrCode.h
        src/shared/QrCode.cpp
        3rdparty/qrcodegen/qrcodegen.hpp
        3rdparty/qrcodegen/qrcodegen.cpp
        src/app/NoteFormat.h
        src/app/NoteFormat.cpp
        src/app/ArchiveFormat.h
        src/app/ArchiveFormat.cpp
        src/app/Metronome.h
        src/app/Metronome.cpp
        src/app/ClickGenerator.h
        src/app/ClickGenerator.cpp
        src/app/SystemScheme.h
        src/app/SystemScheme.cpp
        src/app/TextFormatter.h
        src/app/TextFormatter.cpp
        src/app/TextFormatting.h
        src/app/TextFormatting.cpp
        src/app/WebDavFolder.h
        src/app/WebDavFolder.cpp
        src/app/SyncController.h
        src/app/SyncController.cpp
        src/app/WifiController.h
        src/app/WifiController.cpp
        src/app/SocketChannel.h
        src/app/Discovery.h
        src/app/DocumentService.h
        src/app/DocumentService.cpp
        src/app/AlertSound.h
        src/app/AlertSound.cpp
        src/app/LessonEndAlert.h
        src/app/LessonEndAlert.cpp
        src/app/ReminderAlert.h
        src/app/ReminderAlert.cpp
        src/app/SystemAlerts.h
        src/app/SystemAlerts.cpp
)

# ---------------------------------------------------------------------------- translations
# i18n/*.ts are generated from tools/i18n/catalog.py (see docs/i18n.md).
# Do not run the "update_translations" target: lupdate would rewrite them.

set(QUPIL_TS_FILES
    i18n/qupil_en.ts
    i18n/qupil_de.ts
    i18n/qupil_fr.ts
    i18n/qupil_es.ts)

set(_qupil_tr_extra "")
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.7)
    list(APPEND _qupil_tr_extra IMMEDIATE_CALL)
endif()

qt_add_translations(qupil
    TS_FILES ${QUPIL_TS_FILES}
    LUPDATE_OPTIONS -locations none
    LRELEASE_OPTIONS -idbased
    QM_FILES_OUTPUT_VARIABLE QUPIL_QM_FILES
    ${_qupil_tr_extra})

# LanguageManager loads :/i18n/qupil_<lang>.qm
qt_add_resources(qupil "qupil_translations"
    PREFIX "/i18n"
    BASE "${CMAKE_CURRENT_BINARY_DIR}"
    FILES ${QUPIL_QM_FILES})

# Qt's own strings (dialog buttons etc.) are not part of mobile installs
if(ANDROID OR IOS)
    set(_qt_tr_dir "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_TRANSLATIONS}")
    set(_qt_qm "")
    foreach(_lang de fr es)
        if(EXISTS "${_qt_tr_dir}/qtbase_${_lang}.qm")
            list(APPEND _qt_qm "${_qt_tr_dir}/qtbase_${_lang}.qm")
        endif()
    endforeach()
    if(_qt_qm)
        qt_add_resources(qupil "qt_translations" PREFIX "/i18n" BASE "${_qt_tr_dir}" FILES ${_qt_qm})
    endif()
endif()

# ---------------------------------------------------------------------------- install / deploy

include(GNUInstallDirs)
install(TARGETS qupil
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})

if(UNIX AND NOT APPLE AND NOT ANDROID)
    # Desktop entry and icon theme files (menus, docks; Wayland takes the window icon from here)
    install(FILES platform/linux/de.qupil.app.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    foreach(_size 16 24 32 48 64 128 256 512)
        install(FILES assets/icons/qupil-${_size}.png RENAME de.qupil.app.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${_size}x${_size}/apps)
    endforeach()
    install(FILES assets/icons/qupil.svg RENAME de.qupil.app.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
endif()

if(NOT ANDROID AND NOT IOS)
    qt_generate_deploy_qml_app_script(
        TARGET qupil
        OUTPUT_SCRIPT qupil_deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT ${qupil_deploy_script})
endif()

if(APPLE AND NOT IOS)
    # The deploy step changes the binaries (library paths) after the linker signed them, and
    # adds the Qt frameworks and plugins: on a Mac with Apple silicon macOS then ends Qupil
    # at its start ("Code Signature Invalid"). So the whole bundle is signed again at the end
    # (ad hoc, without an Apple certificate: Gatekeeper still asks once).
    install(CODE "execute_process(COMMAND codesign --force --deep --sign - \"\${CMAKE_INSTALL_PREFIX}/Qupil.app\" COMMAND_ERROR_IS_FATAL ANY)")
endif()

# ---------------------------------------------------------------------------- tests

option(QUPIL_BUILD_TESTS "Build the unit tests" ON)

if(QUPIL_BUILD_TESTS AND NOT ANDROID AND NOT IOS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)

    qt_add_executable(tst_languagemanager
        tests/tst_languagemanager.cpp
        src/core/LanguageManager.h
        src/core/LanguageManager.cpp)
    target_include_directories(tst_languagemanager PRIVATE src/core)
    target_link_libraries(tst_languagemanager PRIVATE Qt6::Core Qt6::Qml Qt6::Test)
    set_target_properties(tst_languagemanager PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    qt_add_resources(tst_languagemanager "tst_translations"
        PREFIX "/i18n"
        BASE "${CMAKE_CURRENT_BINARY_DIR}"
        FILES ${QUPIL_QM_FILES})
    add_test(NAME languagemanager COMMAND tst_languagemanager)

    # Data core: ids, clock, change log, sync merge, 1.x import, backup
    qt_add_executable(tst_core tests/tst_core.cpp tests/LegacyFixture.h)
    target_link_libraries(tst_core PRIVATE qupilcore Qt6::Test)
    set_target_properties(tst_core PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    add_test(NAME core COMMAND tst_core)

    # Separate process for a realistic V8 crash with an uncheckpointed WAL
    qt_add_executable(tst_v8_wal_writer tests/tst_v8_wal_writer.cpp)
    target_link_libraries(tst_v8_wal_writer PRIVATE qupilcore Qt6::Core Qt6::Sql)
    set_target_properties(tst_v8_wal_writer PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    add_dependencies(tst_core tst_v8_wal_writer)

    # Metronome: clicks at exact sample positions (tempo)
    qt_add_executable(tst_metronome tests/tst_metronome.cpp src/app/ClickGenerator.h src/app/ClickGenerator.cpp)
    target_include_directories(tst_metronome PRIVATE src/app)
    target_link_libraries(tst_metronome PRIVATE Qt6::Multimedia Qt6::Test)
    set_target_properties(tst_metronome PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    add_test(NAME metronome COMMAND tst_metronome)

    # Reminders popping up: which data a tick belongs to
    qt_add_executable(tst_reminders tests/tst_reminders.cpp
        src/app/ReminderAlert.h src/app/ReminderAlert.cpp src/app/AlertSound.h src/app/AlertSound.cpp
        src/app/SystemAlerts.h src/app/SystemAlerts.cpp src/app/SystemAlerts_none.cpp
        src/app/DataService.h src/app/DataService.cpp src/app/DataServiceTasks.cpp src/app/DataServiceBooklet.cpp src/app/DataServicePractice.cpp src/app/Practice.h src/app/Practice.cpp
        src/app/NoteFormat.h src/app/NoteFormat.cpp src/core/LanguageManager.h src/core/LanguageManager.cpp
        src/app/TextFormatting.h src/app/TextFormatting.cpp)
    if(LINUX)
        target_sources(tst_reminders PRIVATE src/app/AlertPlayer.h src/app/AlertPlayer.cpp)
    endif()
    target_include_directories(tst_reminders PRIVATE src/app src/core src/shared)
    target_link_libraries(tst_reminders PRIVATE qupilcore Qt6::Gui Qt6::Multimedia Qt6::Qml Qt6::Test)
    set_target_properties(tst_reminders PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    add_test(NAME reminders COMMAND tst_reminders)
    set_tests_properties(reminders PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Lesson notes and archive entries: the compact formats, old HTML of Qupil 1.x
    qt_add_executable(tst_notes tests/tst_notes.cpp src/app/NoteFormat.h src/app/NoteFormat.cpp
        src/app/TextFormatting.h src/app/TextFormatting.cpp
        src/app/ArchiveFormat.h src/app/ArchiveFormat.cpp src/core/TextPack.h src/core/TextPack.cpp)
    target_include_directories(tst_notes PRIVATE src/app src/core src/shared)
    target_link_libraries(tst_notes PRIVATE Qt6::Gui Qt6::Test)
    set_target_properties(tst_notes PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    add_test(NAME notes COMMAND tst_notes)
    set_tests_properties(notes PROPERTIES TIMEOUT 60)

    # Test mode: isolated sample database lifecycle, reset, damaged files
    qt_add_executable(tst_testmode
        tests/tst_testmode.cpp
        src/app/AppController.h src/app/AppController.cpp
        src/app/DataService.h src/app/DataService.cpp src/app/DataServiceTasks.cpp src/app/DataServiceBooklet.cpp src/app/DataServicePractice.cpp src/app/Practice.h src/app/Practice.cpp
        src/app/NoteFormat.h src/app/NoteFormat.cpp
        src/app/FileExport.h src/app/FileExport_none.cpp
        src/app/FileImport.h src/app/FileImport_none.cpp
        src/app/TextShare.h src/app/TextShare_none.cpp
        src/core/LanguageManager.h src/core/LanguageManager.cpp)
    target_include_directories(tst_testmode PRIVATE src/app src/core src/shared)
    target_link_libraries(tst_testmode PRIVATE qupilcore Qt6::Gui Qt6::Qml Qt6::Test)
    if(WIN32)
        target_link_libraries(tst_testmode PRIVATE shell32)
    endif()
    set_target_properties(tst_testmode PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    add_test(NAME testmode COMMAND tst_testmode)

    # The Nextcloud and Wi-Fi controllers against a WebDAV server and a second device in the test
    qt_add_executable(tst_controllers
        tests/tst_controllers.cpp
        src/app/AppController.h src/app/AppController.cpp
        src/app/SyncController.h src/app/SyncController.cpp
        src/app/WifiController.h src/app/WifiController.cpp
        src/app/Discovery.h src/app/SocketChannel.h
        src/app/WebDavFolder.h src/app/WebDavFolder.cpp
        src/app/DataService.h src/app/DataService.cpp src/app/DataServiceTasks.cpp src/app/DataServiceBooklet.cpp src/app/DataServicePractice.cpp src/app/Practice.h src/app/Practice.cpp
        src/app/NoteFormat.h src/app/NoteFormat.cpp
        src/app/FileExport.h src/app/FileExport_none.cpp
        src/app/FileImport.h src/app/FileImport_none.cpp
        src/app/TextShare.h src/app/TextShare_none.cpp
        src/app/BookletService.h src/app/BookletService.cpp
        src/shared/Booklet.h src/shared/Booklet.cpp src/shared/OldAppName.h src/shared/AnswerMerge.h
        src/shared/BookletInbox.h src/shared/BookletInbox.cpp
        src/shared/NextcloudShares.h src/shared/NextcloudShares.cpp
        src/shared/QrCode.h src/shared/QrCode.cpp
        3rdparty/qrcodegen/qrcodegen.hpp 3rdparty/qrcodegen/qrcodegen.cpp
        src/core/LanguageManager.h src/core/LanguageManager.cpp)
    target_include_directories(tst_controllers PRIVATE src/app src/core src/shared 3rdparty/qrcodegen)
    target_link_libraries(tst_controllers PRIVATE qupilcore Qt6::Gui Qt6::Network Qt6::Qml Qt6::Test)
    if(WIN32)
        target_link_libraries(tst_controllers PRIVATE shell32)
    endif()
    set_target_properties(tst_controllers PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    add_test(NAME controllers COMMAND tst_controllers)
    set_tests_properties(controllers PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 300)

    # Practice book: tasks of coupled students, moving on, group copies, feedback
    qt_add_executable(tst_tasks tests/tst_tasks.cpp src/app/DataService.h src/app/DataService.cpp
        src/app/DataServiceTasks.cpp src/app/DataServiceBooklet.cpp src/app/DataServicePractice.cpp src/app/Practice.h src/app/Practice.cpp src/app/NoteFormat.h src/app/NoteFormat.cpp
        src/core/LanguageManager.h src/core/LanguageManager.cpp
        src/app/TextFormatting.h src/app/TextFormatting.cpp
        src/shared/NextcloudShares.h src/shared/NextcloudShares.cpp)
    target_include_directories(tst_tasks PRIVATE src/app src/core src/shared)
    target_link_libraries(tst_tasks PRIVATE qupilcore Qt6::Gui Qt6::Network Qt6::Qml Qt6::Test)
    set_target_properties(tst_tasks PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    add_test(NAME tasks COMMAND tst_tasks)

    # The task model of schema 9: the acceptance cases of the concept (docs/tasks-model.md)
    qt_add_executable(tst_practice tests/tst_practice.cpp
        src/app/DataService.h src/app/DataService.cpp src/app/DataServiceTasks.cpp src/app/DataServiceBooklet.cpp src/app/DataServicePractice.cpp src/app/Practice.h src/app/Practice.cpp
        src/app/NoteFormat.h src/app/NoteFormat.cpp src/core/LanguageManager.h src/core/LanguageManager.cpp
        src/app/TextFormatting.h src/app/TextFormatting.cpp)
    target_include_directories(tst_practice PRIVATE src/app src/core src/shared)
    target_link_libraries(tst_practice PRIVATE qupilcore Qt6::Gui Qt6::Qml Qt6::Test)
    set_target_properties(tst_practice PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    add_test(NAME practice COMMAND tst_practice)

    # Phase 4: the student's practice book with the task model, there and back
    qt_add_executable(tst_studentbook tests/tst_studentbook.cpp
        src/app/DataService.h src/app/DataService.cpp src/app/DataServiceTasks.cpp src/app/DataServiceBooklet.cpp src/app/DataServicePractice.cpp src/app/Practice.h src/app/Practice.cpp
        src/app/NoteFormat.h src/app/NoteFormat.cpp src/core/LanguageManager.h src/core/LanguageManager.cpp
        src/app/TextFormatting.h src/app/TextFormatting.cpp)
    target_include_directories(tst_studentbook PRIVATE src/app src/core src/shared)
    target_link_libraries(tst_studentbook PRIVATE qupilcore Qt6::Gui Qt6::Qml Qt6::Test)
    set_target_properties(tst_studentbook PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    add_test(NAME studentbook COMMAND tst_studentbook)

    # Phase 3: the teacher's history per lesson and the feedback levels
    qt_add_executable(tst_practice_history tests/tst_practice_history.cpp
        src/app/DocumentService.h src/app/DocumentService.cpp src/app/ArchiveFormat.h src/app/ArchiveFormat.cpp
        src/app/FileExport.h src/app/FileExport_none.cpp
        src/app/DataService.h src/app/DataService.cpp src/app/DataServiceTasks.cpp src/app/DataServiceBooklet.cpp src/app/DataServicePractice.cpp src/app/Practice.h src/app/Practice.cpp
        src/app/NoteFormat.h src/app/NoteFormat.cpp src/core/LanguageManager.h src/core/LanguageManager.cpp
        src/app/TextFormatting.h src/app/TextFormatting.cpp)
    target_include_directories(tst_practice_history PRIVATE src/app src/core src/shared)
    target_link_libraries(tst_practice_history PRIVATE qupilcore Qt6::Gui Qt6::Qml Qt6::Test)
    set_target_properties(tst_practice_history PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    add_test(NAME practice_history COMMAND tst_practice_history)

    # Archiving a student: stored, read back, earlier content kept (D-29, I-20, S1)
    qt_add_executable(tst_archive tests/tst_archive.cpp tests/LegacyFixture.h src/app/DocumentService.h src/app/DocumentService.cpp
        src/app/DataService.h src/app/DataService.cpp src/app/DataServiceTasks.cpp src/app/DataServiceBooklet.cpp src/app/DataServicePractice.cpp src/app/Practice.h src/app/Practice.cpp
        src/app/NoteFormat.h src/app/NoteFormat.cpp src/app/TextFormatting.h src/app/TextFormatting.cpp
        src/app/ArchiveFormat.h src/app/ArchiveFormat.cpp src/app/FileExport.h src/app/FileExport_none.cpp
        src/core/LanguageManager.h src/core/LanguageManager.cpp)
    target_include_directories(tst_archive PRIVATE src/app src/core src/shared)
    target_link_libraries(tst_archive PRIVATE qupilcore Qt6::Gui Qt6::Qml Qt6::Test)
    set_target_properties(tst_archive PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    add_dependencies(tst_archive qupil)   # the .qm files next to it: the archive texts in German
    add_test(NAME archive COMMAND tst_archive)
    set_tests_properties(archive PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Loads the whole QML UI once and fails on any QML warning
    add_test(NAME qml_smoke COMMAND qupil --smoke-test)
    # Fixed project rules as fast static checks (tools/dev/check-rules.py)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        # (a build checkout may be shallow: commits named as evidence are checked by the CI job
        # "Project rules" and check-all.sh, which have the whole history)
        add_test(NAME rules COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/dev/check-rules.py --skip-commit-check)
        # … and its counter-tests: reports that must fail (review round 2)
        add_test(NAME rules_selftest COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/dev/test_check_rules.py)
        add_test(NAME sabotage_selftest COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/tools/dev/test_sabotage.py)
    endif()
    # Goes through the important flows by tapping and typing, phone and wide layout
    foreach(layout phone wide)
        set(_size 390x844)
        if(layout STREQUAL "wide")
            set(_size 1280x800)
        endif()
        add_test(NAME ui_test_${layout}
                 COMMAND ${CMAKE_COMMAND} -DQUPIL=$<TARGET_FILE:qupil> -DSIZE=${_size}
                         -DOUT=${CMAKE_BINARY_DIR}/ui-test/${layout} -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/ui-test.cmake)
    endforeach()
    # (the editor sheets with the keyboard only at the window's own size here: the nightly
    # UI test on real desktops also goes through an iPhone SE and a phone held sideways)
    set_tests_properties(languagemanager core testmode notes tasks qml_smoke ui_test_phone ui_test_wide
                         PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QUPIL_UITEST_OWN_SIZE=1")
endif()
