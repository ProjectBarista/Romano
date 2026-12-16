// Copyright 2026 Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#include "citra_qt/configuration/configure_barista.h"
#include "common/settings.h"
#include "core/frontend/barista/gamepad.h"
#include "ui_configure_barista.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QTimer>

ConfigureBarista::ConfigureBarista(QWidget* parent)
    : QWidget(parent), ui(std::make_unique<Ui::ConfigureBarista>()),
      status_timer(std::make_unique<QTimer>(this)) {
    ui->setupUi(this);
#ifdef _WIN32
    // libbarista discovers the installed Windows service and authenticates locally.
    ui->label_socket->hide();
    ui->edit_socket_path->hide();
    ui->button_browse_socket->hide();
    ui->button_reset_socket->hide();
#endif

    connect(ui->button_browse_socket, &QPushButton::clicked, this,
            &ConfigureBarista::OnBrowseSocket);
    connect(ui->button_reset_socket, &QPushButton::clicked, this, &ConfigureBarista::OnResetSocket);
    connect(ui->button_reconnect, &QPushButton::clicked, this, &ConfigureBarista::OnReconnect);
    connect(ui->button_refresh, &QPushButton::clicked, this, &ConfigureBarista::OnRefresh);
    connect(ui->combo_screen_mode, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &ConfigureBarista::OnScreenModeChanged);

    connect(status_timer.get(), &QTimer::timeout, this, &ConfigureBarista::OnUpdateStatus);
    status_timer->start(500);

    connect(ui->checkbox_enabled, &QCheckBox::toggled, this, &ConfigureBarista::UpdateStatus);
    ui->label_status_conn->setTextFormat(Qt::PlainText);
    ui->label_status_sock->setTextFormat(Qt::PlainText);
    SetConfiguration();
}

ConfigureBarista::~ConfigureBarista() = default;

void ConfigureBarista::SetConfiguration() {
    ui->checkbox_enabled->setChecked(Settings::values.barista_enabled.GetValue());
    ui->checkbox_input->setChecked(Settings::values.barista_enable_input.GetValue());
    ui->edit_socket_path->setText(
        QString::fromStdString(Settings::values.barista_socket_path.GetValue()));
    ui->combo_screen_mode->setCurrentIndex(
        static_cast<int>(Settings::values.barista_screen_mode.GetValue()));

    UpdateModeDescription(ui->combo_screen_mode->currentIndex());
    UpdateStatus();
}

void ConfigureBarista::ApplyConfiguration() {
    Settings::values.barista_enabled.SetValue(ui->checkbox_enabled->isChecked());
    Settings::values.barista_enable_input.SetValue(ui->checkbox_input->isChecked());
    Settings::values.barista_socket_path.SetValue(
        ui->edit_socket_path->text().trimmed().toStdString());
    Settings::values.barista_screen_mode.SetValue(
        static_cast<Settings::BaristaScreenMode>(ui->combo_screen_mode->currentIndex()));

    Barista::Reconfigure(Settings::values.barista_socket_path.GetValue(),
                                Settings::values.barista_enabled.GetValue());
}

void ConfigureBarista::RetranslateUI() {
    ui->retranslateUi(this);
    UpdateModeDescription(ui->combo_screen_mode->currentIndex());
    UpdateStatus();
}

void ConfigureBarista::OnBrowseSocket() {
    QString startDir = QStringLiteral("/run/barista");
    const QString currentPath = ui->edit_socket_path->text().trimmed();
    if (!currentPath.isEmpty()) {
        QFileInfo fi(currentPath);
        if (fi.dir().exists()) {
            startDir = fi.dir().path();
        }
    }

    const QString path = QFileDialog::getOpenFileName(
        this, tr("Select Barista Socket File"), startDir,
        tr("Socket Files (*.sock);;All Files (*.*)"));
    if (!path.isEmpty()) {
        ui->edit_socket_path->setText(path);
        UpdateStatus();
    }
}

void ConfigureBarista::OnResetSocket() {
    ui->edit_socket_path->clear();
    UpdateStatus();
}

void ConfigureBarista::OnReconnect() {
    ApplyConfiguration();
    if (ui->checkbox_enabled->isChecked()) {
        Barista::Reconnect();
    }
    UpdateStatus();
}

void ConfigureBarista::OnRefresh() {
    UpdateStatus();
}

void ConfigureBarista::OnUpdateStatus() {
    if (isVisible()) {
        UpdateStatus();
    }
}

void ConfigureBarista::OnScreenModeChanged(int index) {
    UpdateModeDescription(index);
}

void ConfigureBarista::UpdateModeDescription(int index) {
    switch (static_cast<Settings::BaristaScreenMode>(index)) {
    case Settings::BaristaScreenMode::BottomScreen:
        ui->label_screen_mode_desc->setText(
            tr("Displays the 3DS bottom touchscreen on the Wii U GamePad display at 2x integer scale "
               "(640x480, centered on 854x480). Touches on the GamePad touchscreen map directly "
               "and accurately to 3DS touchscreen coordinates. Recommended for 3DS games."));
        break;
    case Settings::BaristaScreenMode::TopScreen:
        ui->label_screen_mode_desc->setText(
            tr("Displays the 3DS top screen on the Wii U GamePad display at 2x integer scale "
               "(800x480, centered on 854x480). Useful when focusing on the main 3D/gameplay display."));
        break;
    case Settings::BaristaScreenMode::SideBySide:
        ui->label_screen_mode_desc->setText(
            tr("Displays both top and bottom screens side-by-side on the GamePad display. "
               "Touches on the bottom screen region map to the 3DS touchscreen."));
        break;
    case Settings::BaristaScreenMode::TopBottom:
        ui->label_screen_mode_desc->setText(
            tr("Displays both screens stacked vertically on the GamePad display (top screen 400x240 "
               "above bottom screen 320x240, matching the GamePad's native 480 vertical resolution). "
               "Touches on the bottom screen region map to the 3DS touchscreen."));
        break;
    }
}

void ConfigureBarista::UpdateStatus() {
    const bool enabled = ui->checkbox_enabled->isChecked();
    ui->button_reconnect->setEnabled(enabled);
    const auto status = Barista::GetStatus();
#ifdef _WIN32
    ui->label_status_sock->setText(tr("Local Windows service"));
#else
    QString path = ui->edit_socket_path->text().trimmed();
    if (path.isEmpty()) {
        path = QString::fromStdString(status.endpoint);
    }
    if (path.isEmpty()) {
        ui->label_status_sock->setText(tr("Automatic discovery"));
    } else if (status.endpoint_available && path == QString::fromStdString(status.endpoint)) {
        ui->label_status_sock->setText(path);
    } else {
        ui->label_status_sock->setText(tr("%1 (socket unavailable)").arg(path));
    }
#endif
    if (!enabled) {
        ui->label_status_conn->setText(tr("Disabled"));
        ui->label_status_conn->setStyleSheet({});
        ui->label_status_stream->setText(tr("Inactive"));
        ui->label_status_input->setText(tr("Disabled"));
        ui->label_status_stats->setText(QStringLiteral("-"));
        return;
    }
    if (status.connected) {
        ui->label_status_conn->setText(tr("Connected to Barista"));
        ui->label_status_conn->setStyleSheet(QStringLiteral("color: green; font-weight: bold;"));
        ui->label_status_stream->setText(status.game_active ? tr("Streaming game video and audio")
                                                          : tr("Idle (showing the Romano logo)"));
        if (status.last_input_ms_ago < 0) {
            ui->label_status_input->setText(tr("Waiting for GamePad reports"));
        } else if (status.last_input_ms_ago < 500) {
            ui->label_status_input->setText(tr("Active (last report %1 ms ago)").arg(status.last_input_ms_ago));
        } else {
            ui->label_status_input->setText(tr("Idle (last report %1 ms ago)").arg(status.last_input_ms_ago));
        }
    } else {
        if (!status.rejection_reason.empty()) {
            ui->label_status_conn->setText(
                tr("Connection error (%1)").arg(QString::fromStdString(status.rejection_reason)));
        } else if (!status.lock_holder.empty()) {
            ui->label_status_conn->setText(
                tr("Barista is busy (%1)").arg(QString::fromStdString(status.lock_holder)));
        } else {
            ui->label_status_conn->setText(tr("Waiting for Barista"));
        }
        ui->label_status_conn->setStyleSheet(QStringLiteral("color: orange; font-weight: bold;"));
        ui->label_status_stream->setText(tr("Inactive"));
        ui->label_status_input->setText(tr("No GamePad connection"));
    }
    ui->label_status_stats->setText(
        tr("Frames sent: %1 | Audio chunks: %2 | Input reports: %3")
            .arg(status.frames_sent)
            .arg(status.audio_chunks_sent)
            .arg(status.input_reports));
}
