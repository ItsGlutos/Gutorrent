/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  The Gutorrent authors
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If you
 * modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#include "programupdater.h"

#include <algorithm>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include "base/global.h"
#include "base/logger.h"
#include "base/net/downloadmanager.h"
#include "base/preferences.h"
#include "base/version.h"

namespace
{
    // Releases feed of the Gutorrent fork. The API returns releases newest first;
    // drafts are ignored and pre-releases participate in the version ordering.
    const QString RELEASES_URL = u"https://api.github.com/repos/ItsGlutos/Gutorrent/releases?per_page=30"_s;

    // Stages ordered from oldest to newest; a stable release wins over any
    // pre-release with the same numeric version.
    enum class ReleaseStage
    {
        Unknown = 0,
        Alpha = 1,
        Beta = 2,
        ReleaseCandidate = 3,
        Stable = 4
    };

    struct VersionInfo
    {
        QList<int> numbers;
        ReleaseStage stage = ReleaseStage::Unknown;
        int stageNumber = 0;
        bool valid = false;
    };

    VersionInfo parseVersion(QString version)
    {
        version = version.trimmed();
        if (version.startsWith(u'v', Qt::CaseInsensitive))
            version.remove(0, 1);

        static const QRegularExpression versionRegex {
            uR"RE(^(\d+(?:\.\d+){0,3})(?:[-_. ]?(alpha|beta|rc)[-_. ]?(\d*))?$)RE"_s,
            QRegularExpression::CaseInsensitiveOption
        };
        const QRegularExpressionMatch match = versionRegex.match(version);
        if (!match.hasMatch())
            return {};

        VersionInfo info;
        const QStringList numberParts = match.captured(1).split(u'.');
        for (const QString &part : numberParts)
            info.numbers.append(part.toInt());
        while (info.numbers.size() < 4)
            info.numbers.append(0);

        const QString stage = match.captured(2).toLower();
        if (stage == u"alpha")
            info.stage = ReleaseStage::Alpha;
        else if (stage == u"beta")
            info.stage = ReleaseStage::Beta;
        else if (stage == u"rc")
            info.stage = ReleaseStage::ReleaseCandidate;
        else
            info.stage = ReleaseStage::Stable;

        info.stageNumber = match.captured(3).toInt();
        info.valid = true;
        return info;
    }

    int compareVersions(const VersionInfo &lhs, const VersionInfo &rhs)
    {
        const qsizetype count = std::max(lhs.numbers.size(), rhs.numbers.size());
        for (qsizetype i = 0; i < count; ++i)
        {
            const int lhsPart = (i < lhs.numbers.size()) ? lhs.numbers.at(i) : 0;
            const int rhsPart = (i < rhs.numbers.size()) ? rhs.numbers.at(i) : 0;
            if (lhsPart != rhsPart)
                return lhsPart - rhsPart;
        }

        if (lhs.stage != rhs.stage)
            return static_cast<int>(lhs.stage) - static_cast<int>(rhs.stage);

        return lhs.stageNumber - rhs.stageNumber;
    }

    bool isInstallerAsset(const QString &name)
    {
        return name.endsWith(u"-x64-setup.exe", Qt::CaseInsensitive)
            || (name.endsWith(u".exe", Qt::CaseInsensitive)
                && name.contains(u"setup", Qt::CaseInsensitive));
    }
}

void ProgramUpdater::checkForUpdates()
{
    // `GUTORRENT_UPDATE_FEED` lets the release pipeline exercise the update
    // flow against a local JSON file without publishing a real release.
    const QString feedUrl = qEnvironmentVariable("GUTORRENT_UPDATE_FEED", RELEASES_URL);

    Net::DownloadManager::instance()->download(
            Net::DownloadRequest(feedUrl), Preferences::instance()->useProxyForGeneralPurposes()
            , this, &ProgramUpdater::handleReleases);
}

bool ProgramUpdater::hasUpdate() const
{
    return m_hasUpdate;
}

QString ProgramUpdater::newVersion() const
{
    return m_newVersion;
}

QString ProgramUpdater::releaseUrl() const
{
    return m_releaseUrl;
}

QString ProgramUpdater::installerUrl() const
{
    return m_installerUrl;
}

QString ProgramUpdater::installerName() const
{
    return m_installerName;
}

void ProgramUpdater::handleReleases(const Net::DownloadResult &result)
{
    m_hasUpdate = false;
    m_newVersion.clear();
    m_releaseUrl.clear();
    m_installerUrl.clear();
    m_installerName.clear();

    if (result.status != Net::DownloadStatus::Success)
    {
        LogMsg(tr("Falha ao verificar atualizações. URL: \"%1\". Erro: \"%2\"")
               .arg(result.url, result.errorString), Log::WARNING);
        emit updateCheckFinished();
        return;
    }

    const QJsonDocument jsonDocument = QJsonDocument::fromJson(result.data);
    QJsonArray releases;
    if (jsonDocument.isArray())
    {
        releases = jsonDocument.array();
    }
    else if (jsonDocument.isObject())
    {
        // GitHub replies with an object (instead of the release list) on errors,
        // for example when the rate limit is reached.
        if (jsonDocument.object().contains(u"tag_name"_s))
            releases.append(jsonDocument.object());
        else
            LogMsg(tr("Resposta inesperada ao verificar atualizações: \"%1\"")
                   .arg(QString::fromUtf8(result.data.left(200))), Log::WARNING);
    }

    const VersionInfo currentVersion = parseVersion(QStringLiteral(QBT_VERSION_2));

    VersionInfo bestVersion;
    QJsonObject bestRelease;
    QString bestTag;
    for (const QJsonValue &releaseValue : std::as_const(releases))
    {
        const QJsonObject release = releaseValue.toObject();
        if (release.value(u"draft"_s).toBool())
            continue;

        const QString tag = release.value(u"tag_name"_s).toString();
        const VersionInfo version = parseVersion(tag);
        if (!version.valid)
            continue;

        if (!bestVersion.valid || (compareVersions(version, bestVersion) > 0))
        {
            bestVersion = version;
            bestRelease = release;
            bestTag = tag;
        }
    }

    if (!bestVersion.valid || (compareVersions(bestVersion, currentVersion) <= 0))
    {
        emit updateCheckFinished();
        return;
    }

    m_hasUpdate = true;
    m_newVersion = bestTag;
    if (m_newVersion.startsWith(u'v', Qt::CaseInsensitive))
        m_newVersion.remove(0, 1);
    m_releaseUrl = bestRelease.value(u"html_url"_s).toString();

    // Prefer the Gutorrent installer; fall back to any setup executable so a
    // release with a slightly different asset name can still be installed.
    QString fallbackUrl;
    QString fallbackName;
    const QJsonArray assets = bestRelease.value(u"assets"_s).toArray();
    for (const QJsonValue &assetValue : assets)
    {
        const QJsonObject asset = assetValue.toObject();
        const QString name = asset.value(u"name"_s).toString();
        const QString url = asset.value(u"browser_download_url"_s).toString();
        if (url.isEmpty() || !isInstallerAsset(name))
            continue;

        if (name.endsWith(u"-x64-setup.exe", Qt::CaseInsensitive))
        {
            m_installerName = name;
            m_installerUrl = url;
            break;
        }

        if (fallbackUrl.isEmpty())
        {
            fallbackName = name;
            fallbackUrl = url;
        }
    }

    if (m_installerUrl.isEmpty() && !fallbackUrl.isEmpty())
    {
        m_installerName = fallbackName;
        m_installerUrl = fallbackUrl;
    }

    emit updateCheckFinished();
}
