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

#include "MirrorPage.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "Application.h"
#include "net/MirrorTable.h"
#include "settings/SettingsObject.h"

MirrorPage::MirrorPage(QWidget* parent) : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    auto* general = new QGroupBox(tr("Mirrors"), this);
    auto* form = new QFormLayout(general);

    m_enabled = new QCheckBox(tr("Use mirrors for game downloads"), general);
    m_mode = new QComboBox(general);
    m_mode->addItem(tr("Mirror first (fall back to official on failure)"), QStringLiteral("mirrorfirst"));
    m_mode->addItem(tr("Official first (use mirror only after failures)"), QStringLiteral("officialfirst"));
    m_mode->addItem(tr("Official only (never rewrite URLs)"), QStringLiteral("officialonly"));
    m_modPlatforms = new QCheckBox(tr("Mirror mod platforms (Modrinth / CurseForge)"), general);
    m_concurrency = new QSpinBox(general);
    m_concurrency->setRange(1, 64);
    m_concurrency->setSuffix(tr(" parallel downloads"));

    form->addRow(m_enabled);
    form->addRow(tr("Download order"), m_mode);
    form->addRow(m_modPlatforms);
    form->addRow(tr("Concurrent downloads"), m_concurrency);
    layout->addWidget(general);

    auto* advanced = new QGroupBox(tr("Advanced"), this);
    auto* advancedLayout = new QVBoxLayout(advanced);
    advancedLayout->addWidget(new QLabel(tr("Disabled prefixes (comma separated):"), advanced));
    m_disabled = new QLineEdit(advanced);
    m_disabled->setPlaceholderText(QStringLiteral("https://maven.quiltmc.org/,https://example.com/"));
    advancedLayout->addWidget(m_disabled);
    advancedLayout->addWidget(new QLabel(tr("Custom rules (JSON array of {\"from\": ..., \"to\": ...}):"), advanced));
    m_custom = new QPlainTextEdit(advanced);
    m_custom->setPlaceholderText(QStringLiteral("[{\"from\":\"https://example.com/\",\"to\":\"https://mirror.example.com/\"}]"));
    m_custom->setMinimumHeight(90);
    advancedLayout->addWidget(m_custom);

    auto* reset = new QPushButton(tr("Forget mirror failure history"), advanced);
    connect(reset, &QPushButton::clicked, this, [this] {
        Mirror::reload();
        m_status->setText(Mirror::status().join(QStringLiteral("  |  ")));
    });
    advancedLayout->addWidget(reset);
    layout->addWidget(advanced);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    layout->addWidget(m_status);
    layout->addStretch();

    loadSettings();
}

void MirrorPage::loadSettings()
{
    auto* settings = APPLICATION->settings();
    m_enabled->setChecked(settings->get("MirrorsEnabled").toBool());
    m_modPlatforms->setChecked(settings->get("MirrorsModPlatforms").toBool());

    auto const mode = settings->get("MirrorsMode").toString();
    auto const index = m_mode->findData(mode);
    m_mode->setCurrentIndex(index < 0 ? 0 : index);

    m_concurrency->setValue(settings->get("NumberOfConcurrentDownloads").toInt());
    m_disabled->setText(settings->get("MirrorsDisabled").toString());
    m_custom->setPlainText(settings->get("MirrorsCustom").toString());
    m_status->setText(Mirror::status().join(QStringLiteral("  |  ")));
}

bool MirrorPage::apply()
{
    auto* settings = APPLICATION->settings();
    settings->set("MirrorsEnabled", m_enabled->isChecked());
    settings->set("MirrorsMode", m_mode->currentData().toString());
    settings->set("MirrorsModPlatforms", m_modPlatforms->isChecked());
    settings->set("NumberOfConcurrentDownloads", m_concurrency->value());
    settings->set("MirrorsDisabled", m_disabled->text());
    settings->set("MirrorsCustom", m_custom->toPlainText());

    // Re-read rules immediately so the next download uses the new settings.
    Mirror::reload();
    m_status->setText(Mirror::status().join(QStringLiteral("  |  ")));
    return true;
}
