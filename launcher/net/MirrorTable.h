// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QHash>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVector>

namespace Mirror {

enum class Mode { OfficialOnly, OfficialFirst, MirrorFirst };

struct Rule {
    QString group;  // "game" | "mod" | "custom"
    QString from;   // URL prefix, always ends with '/'
    QString to;     // URL prefix, always ends with '/'
};

// Built-in table: BMCLAPI for game assets/libraries, MCIM for mod platforms.
QVector<Rule> const& builtin();

// Built-in table plus user rules, minus disabled prefixes. Cached until reload().
QVector<Rule> const& active();

// Drop the cached rule list so the next call re-reads the settings.
void reload();

// Rewrite a URL to its best candidate. Returns the input untouched when no rule
// matches, when mirroring is disabled, or when the mode says official only.
QUrl rewrite(QUrl const& url);

// Per-host health so rewrite() can stop picking a mirror that keeps failing.
void reportFailure(QUrl const& url);
void reportSuccess(QUrl const& url);

// "host: failures" lines for diagnostics.
QStringList status();

}  // namespace Mirror
