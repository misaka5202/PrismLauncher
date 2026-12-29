// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 */

#pragma once

#include <QIcon>
#include <QWidget>

#include "ui/pages/BasePage.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;

// Download / mirror settings: which host serves game assets and mod files.
class MirrorPage : public QWidget, public BasePage {
    Q_OBJECT

   public:
    explicit MirrorPage(QWidget* parent = nullptr);
    ~MirrorPage() override = default;

    QString displayName() const override { return tr("Download"); }
    QIcon icon() const override { return QIcon::fromTheme("applications-internet"); }
    QString id() const override { return "mirror-settings"; }
    QString helpPage() const override { return "Download-settings"; }
    bool apply() override;
    void retranslate() override {}

   private:
    void loadSettings();

   private:
    QCheckBox* m_enabled = nullptr;
    QComboBox* m_mode = nullptr;
    QCheckBox* m_modPlatforms = nullptr;
    QSpinBox* m_concurrency = nullptr;
    QLineEdit* m_disabled = nullptr;
    QPlainTextEdit* m_custom = nullptr;
    QLabel* m_status = nullptr;
};
