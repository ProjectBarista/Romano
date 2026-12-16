// Copyright 2025-2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#include <QMessageBox>
#include <QPushButton>
#include <QString>
#include "citra_qt/util/util.h"
#include "common/file_util.h"
#include "user_data_migration.h"

// Needs to be included at the end due to https://bugreports.qt.io/browse/QTBUG-73263
#include <filesystem>

namespace fs = std::filesystem;

UserDataMigrator::UserDataMigrator(QMainWindow* main_window) {
    // Paths are initialized before logging and before Qt opens the configuration file.
    using FileUtil::UserPath;
    const auto path = [](UserPath key) { return PathFromUTF8(FileUtil::GetUserPath(key)); };
    if (fs::is_directory(path(UserPath::UserDir))) {
        return;
    }

    // Only offer profiles that exist. An existing portable user/ directory always wins.
    struct Profile {
        QString name;
        UserPath data;
        UserPath config;
        const QAbstractButton* button = nullptr;
    };
    Profile profiles[] = {
        {QStringLiteral("Azahar"), UserPath::LegacyAzaharUserDir, UserPath::LegacyAzaharConfigDir},
        {QStringLiteral("Lime3DS"), UserPath::LegacyLime3DSUserDir, UserPath::LegacyLime3DSConfigDir},
        {QStringLiteral("Citra"), UserPath::LegacyCitraUserDir, UserPath::LegacyCitraConfigDir},
    };

    QMessageBox prompt(main_window);
    prompt.setWindowTitle(main_window->tr("Import a profile"));
    prompt.setIcon(QMessageBox::Question);
    prompt.setText(main_window->tr(
        "Copy saves, installed applications and settings into Romano? This may take a while. "
        "Your original profile will stay in place."));
    for (auto& profile : profiles) {
        if (fs::is_directory(path(profile.data))) {
            profile.button = prompt.addButton(profile.name, QMessageBox::YesRole);
        }
    }
    if (prompt.buttons().isEmpty()) {
        return;
    }
    prompt.setDefaultButton(
        prompt.addButton(main_window->tr("Start fresh"), QMessageBox::RejectRole));
    prompt.exec();

    for (const auto& profile : profiles) {
        if (!profile.button || profile.button != prompt.clickedButton()) {
            continue;
        }
        // Windows keeps settings under the user directory. Linux uses a separate XDG path.
        // Never overwrite a pre-existing Romano configuration or follow directory links.
        const auto options = fs::copy_options::skip_existing | fs::copy_options::recursive |
                             fs::copy_options::skip_symlinks;
        try {
            fs::copy(path(profile.data), path(UserPath::UserDir), options);
            if (fs::is_directory(path(profile.config))) {
                fs::copy(path(profile.config), path(UserPath::ConfigDir), options);
            }
            QMessageBox::information(
                main_window, main_window->tr("Import complete"),
                main_window->tr("Romano copied your %1 profile. Your original files are unchanged.")
                    .arg(profile.name));
        } catch (const fs::filesystem_error& error) {
            QMessageBox::warning(
                main_window, main_window->tr("Incomplete import"),
                main_window->tr("Romano could not copy all files from %1. Your original files are "
                                "unchanged.\n\n%2")
                    .arg(profile.name, QString::fromLocal8Bit(error.what())));
        }
        break;
    }
}
