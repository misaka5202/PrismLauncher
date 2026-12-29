// SPDX-License-Identifier: GPL-3.0-only
#include "MirrorTable.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <algorithm>

#ifdef LAUNCHER_APPLICATION
#include "Application.h"
#include "settings/SettingsObject.h"
#endif

namespace Mirror {

namespace {

// A mirror is dropped from the front of the candidate list once it failed this
// many times in a row. Same idea as OpenLauncher's Failures[host] >= 3.
constexpr int kFailureThreshold = 3;

QHash<QString, int>& failures()
{
    static QHash<QString, int> map;
    return map;
}

QVector<Rule>& cache()
{
    static QVector<Rule> rules;
    return rules;
}

bool& cacheValid()
{
    static bool valid = false;
    return valid;
}

QString normalized(QString prefix)
{
    prefix = prefix.trimmed();
    if (prefix.isEmpty()) {
        return prefix;
    }
    if (!prefix.endsWith(QLatin1Char('/'))) {
        prefix += QLatin1Char('/');
    }
    return prefix;
}

Mode currentMode()
{
#ifdef LAUNCHER_APPLICATION
    auto value = APPLICATION->settings()->get("MirrorsMode").toString().toLower();
    if (value == QLatin1String("officialonly")) {
        return Mode::OfficialOnly;
    }
    if (value == QLatin1String("officialfirst")) {
        return Mode::OfficialFirst;
    }
#endif
    return Mode::MirrorFirst;
}

bool isEnabled()
{
#ifdef LAUNCHER_APPLICATION
    auto value = APPLICATION->settings()->get("MirrorsEnabled");
    // Unset key means on: this table is supposed to work out of the box.
    return value.isValid() ? value.toBool() : true;
#else
    return true;
#endif
}

QVector<Rule> userRules()
{
    QVector<Rule> out;
#ifdef LAUNCHER_APPLICATION
    auto raw = APPLICATION->settings()->get("MirrorsCustom").toString();
    if (raw.isEmpty()) {
        return out;
    }
    auto doc = QJsonDocument::fromJson(raw.toUtf8());
    for (auto const& entry : doc.array()) {
        auto obj = entry.toObject();
        auto from = normalized(obj.value("from").toString());
        auto to = normalized(obj.value("to").toString());
        if (!from.isEmpty() && !to.isEmpty()) {
            out.append(Rule{ QStringLiteral("custom"), from, to });
        }
    }
#endif
    return out;
}

QStringList disabledPrefixes()
{
    QStringList out;
#ifdef LAUNCHER_APPLICATION
    auto raw = APPLICATION->settings()->get("MirrorsDisabled").toString();
    for (auto const& part : raw.split(QLatin1Char(','), Qt::SkipEmptyParts)) {
        out.append(normalized(part));
    }
#endif
    return out;
}

// Longest prefix wins, so "resources.download.minecraft.net/" beats a shorter
// rule that happens to match the same URL.
bool ruleLess(Rule const& a, Rule const& b)
{
    return a.from.size() > b.from.size();
}

}  // namespace

QVector<Rule> const& builtin()
{
    static QVector<Rule> const rules = {
        // Game files: BMCLAPI mirrors the whole Mojang tree.
        { QStringLiteral("game"), QStringLiteral("https://piston-meta.mojang.com/"), QStringLiteral("https://bmclapi2.bangbang93.com/") },
        { QStringLiteral("game"), QStringLiteral("https://launchermeta.mojang.com/"), QStringLiteral("https://bmclapi2.bangbang93.com/") },
        { QStringLiteral("game"), QStringLiteral("https://piston-data.mojang.com/"), QStringLiteral("https://bmclapi2.bangbang93.com/") },
        { QStringLiteral("game"), QStringLiteral("https://launcher.mojang.com/"), QStringLiteral("https://bmclapi2.bangbang93.com/") },
        { QStringLiteral("game"),
          QStringLiteral("https://resources.download.minecraft.net/"),
          QStringLiteral("https://bmclapi2.bangbang93.com/assets/") },
        { QStringLiteral("game"), QStringLiteral("https://libraries.minecraft.net/"), QStringLiteral("https://bmclapi2.bangbang93.com/maven/") },
        { QStringLiteral("game"), QStringLiteral("https://maven.minecraftforge.net/"), QStringLiteral("https://bmclapi2.bangbang93.com/maven/") },
        { QStringLiteral("game"), QStringLiteral("https://files.minecraftforge.net/maven/"), QStringLiteral("https://bmclapi2.bangbang93.com/maven/") },
        { QStringLiteral("game"), QStringLiteral("https://maven.neoforged.net/releases/"), QStringLiteral("https://bmclapi2.bangbang93.com/maven/") },
        { QStringLiteral("game"), QStringLiteral("https://meta.fabricmc.net/"), QStringLiteral("https://bmclapi2.bangbang93.com/fabric-meta/") },
        { QStringLiteral("game"), QStringLiteral("https://maven.fabricmc.net/"), QStringLiteral("https://bmclapi2.bangbang93.com/maven/") },
        { QStringLiteral("game"),
          QStringLiteral("https://maven.quiltmc.org/repository/release/"),
          QStringLiteral("https://bmclapi2.bangbang93.com/maven/") },

        // Mod platforms: MCIM. Off by default, enable with MirrorsDisabled="" and
        // by adding these groups through MirrorsCustom if the mirror is healthy.
        { QStringLiteral("mod"), QStringLiteral("https://api.modrinth.com/"), QStringLiteral("https://mod.mcimirror.top/modrinth/") },
        { QStringLiteral("mod"), QStringLiteral("https://cdn.modrinth.com/"), QStringLiteral("https://mod.mcimirror.top/") },
        { QStringLiteral("mod"), QStringLiteral("https://api.curseforge.com/"), QStringLiteral("https://mod.mcimirror.top/curseforge/") },
        { QStringLiteral("mod"), QStringLiteral("https://edge.forgecdn.net/"), QStringLiteral("https://mod.mcimirror.top/") },
    };
    return rules;
}

QVector<Rule> const& active()
{
    if (cacheValid()) {
        return cache();
    }

    QVector<Rule> rules;
    auto const disabled = disabledPrefixes();
    auto const modEnabled = []() {
#ifdef LAUNCHER_APPLICATION
        return APPLICATION->settings()->get("MirrorsModPlatforms").toBool();
#else
        return false;
#endif
    }();

    for (auto const& rule : builtin()) {
        if (rule.group == QLatin1String("mod") && !modEnabled) {
            continue;
        }
        auto skip = std::any_of(disabled.cbegin(), disabled.cend(), [&rule](QString const& prefix) {
            return rule.from.startsWith(prefix);
        });
        if (!skip) {
            rules.append(rule);
        }
    }
    for (auto const& rule : userRules()) {
        rules.append(rule);
    }

    std::stable_sort(rules.begin(), rules.end(), ruleLess);

    cache() = std::move(rules);
    cacheValid() = true;
    return cache();
}

void reload()
{
    cacheValid() = false;
    failures().clear();
}

QUrl rewrite(QUrl const& url)
{
    if (url.isEmpty() || (url.scheme() != QLatin1String("https") && url.scheme() != QLatin1String("http"))) {
        return url;
    }
    if (!isEnabled()) {
        return url;
    }

    auto const mode = currentMode();
    if (mode == Mode::OfficialOnly) {
        return url;
    }

    // Local endpoints are never mirrored.
    auto const host = url.host();
    if (host == QLatin1String("localhost") || host == QLatin1String("127.0.0.1") || host == QLatin1String("::1")) {
        return url;
    }

    auto const encoded = url.toString(QUrl::FullyEncoded);
    for (auto const& rule : active()) {
        if (!encoded.startsWith(rule.from)) {
            continue;
        }
        if (encoded.startsWith(rule.to)) {
            // Already on the mirror, nothing to do.
            return url;
        }

        auto mirrored = QUrl::fromEncoded((rule.to + encoded.mid(rule.from.size())).toUtf8());
        if (!mirrored.isValid()) {
            return url;
        }
        if (mode == Mode::OfficialFirst) {
            // Stay on the official host until it has actually failed this session.
            return failures().value(host) >= kFailureThreshold ? mirrored : url;
        }
        // MirrorFirst: fall back to the official host once the mirror kept failing.
        return failures().value(mirrored.host()) >= kFailureThreshold ? url : mirrored;
    }

    return url;
}

void reportFailure(QUrl const& url)
{
    auto const host = url.host();
    if (host.isEmpty()) {
        return;
    }
    failures()[host] = failures().value(host) + 1;
}

void reportSuccess(QUrl const& url)
{
    auto const host = url.host();
    if (host.isEmpty()) {
        return;
    }
    failures().remove(host);
}

QStringList status()
{
    QStringList out;
    for (auto it = failures().cbegin(); it != failures().cend(); ++it) {
        out.append(QStringLiteral("%1: %2").arg(it.key()).arg(it.value()));
    }
    out.sort();
    return out;
}

}  // namespace Mirror
