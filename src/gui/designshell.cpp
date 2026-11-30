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
 * modify file(s), you may extend this exception to your version of the
 * file(s), but you are not obligated to do so. If you do not wish to do so,
 * delete this exception statement from your version.
 */

#include "designshell.h"

#include <cmath>
#include <iterator>
#include <utility>

#include <QApplication>
#include <QButtonGroup>
#include <QEnterEvent>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QProgressBar>
#include <QScrollArea>
#include <QSvgRenderer>
#include <QToolButton>
#include <QVBoxLayout>

#include "apptheme.h"
#include "base/bittorrent/torrent.h"
#include "transferlistmodel.h"

using namespace Qt::Literals::StringLiterals;

namespace
{
    QFont uiFont(const int pixelSize, const QFont::Weight weight = QFont::Normal)
    {
        QFont font = QApplication::font();
        font.setPixelSize(pixelSize);
        font.setWeight(weight);
        return font;
    }

    QFont monoFont(const int pixelSize, const QFont::Weight weight = QFont::Normal)
    {
        QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        font.setPixelSize(pixelSize);
        font.setWeight(weight);
        return font;
    }

    QString formatRate(const qint64 bytesPerSecond, QString &unit)
    {
        static const char *const units[] = {"B/s", "KB/s", "MB/s", "GB/s", "TB/s"};

        double value = static_cast<double>(bytesPerSecond);
        int index = 0;
        while ((value >= 1000.0) && (index < 4))
        {
            value /= 1000.0;
            ++index;
        }

        unit = QString::fromLatin1(units[index]);
        return QString::number(value, 'f', (index == 0) ? 0 : 1).replace(u'.', u',');
    }

    QString glyphPath(const DesignGlyph glyph, const QColor &color)
    {
        const QString stroke = color.name(QColor::HexRgb);
        switch (glyph)
        {
        case DesignGlyph::Folder:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"><path d="M4 7.5A2.5 2.5 0 0 1 6.5 5h3.2l1.8 2.2h6A2.5 2.5 0 0 1 20 9.7v6.8A2.5 2.5 0 0 1 17.5 19h-11A2.5 2.5 0 0 1 4 16.5z"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Download:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="M12 4v10"/><path d="m8 10.5 4 4 4-4"/><path d="M5 19.5h14"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Upload:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="M12 20V9.5"/><path d="m8 13.5 4-4 4 4"/><path d="M5 4.5h14"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Check:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="m5.5 12.5 4 4 9-9"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Pause:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.9" stroke-linecap="round"><path d="M9.5 6v12"/><path d="M14.5 6v12"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Play:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="%1"><path d="M8 5.6v12.8L19 12z"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Search:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.7" stroke-linecap="round"><circle cx="11" cy="11" r="6.2"/><path d="m15.8 15.8 4.2 4.2"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Rss:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.7" stroke-linecap="round"><path d="M5 19h.01"/><path d="M5 13.5A5.5 5.5 0 0 1 10.5 19"/><path d="M5 8a11 11 0 0 1 11 11"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Sliders:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.6" stroke-linecap="round"><path d="M4 8h9"/><path d="M17 8h3"/><path d="M4 16h4"/><path d="M12 16h8"/><circle cx="15" cy="8" r="2"/><circle cx="10" cy="16" r="2"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Warning:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="M12 4.5 20.5 19.5h-17z"/><path d="M12 10v4"/><path d="M12 17h.01"/></svg>)"_s.arg(stroke);
        case DesignGlyph::File:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"><path d="M14 4H8a2 2 0 0 0-2 2v12a2 2 0 0 0 2 2h8a2 2 0 0 0 2-2V8z"/><path d="M14 4v4h4"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Menu:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="%1"><circle cx="6" cy="12" r="1.4"/><circle cx="12" cy="12" r="1.4"/><circle cx="18" cy="12" r="1.4"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Plus:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.9" stroke-linecap="round"><path d="M12 5v14"/><path d="M5 12h14"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Sun:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.6" stroke-linecap="round"><circle cx="12" cy="12" r="4"/><path d="M12 3v2"/><path d="M12 19v2"/><path d="M3 12h2"/><path d="M19 12h2"/><path d="m5.6 5.6 1.4 1.4"/><path d="m17 17 1.4 1.4"/><path d="m18.4 5.6-1.4 1.4"/><path d="M7 17l-1.4 1.4"/></svg>)"_s.arg(stroke);
        case DesignGlyph::Moon:
            return uR"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="%1" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"><path d="M20.5 14.2A8.5 8.5 0 1 1 9.8 3.5a6.8 6.8 0 0 0 10.7 10.7Z"/></svg>)"_s.arg(stroke);
        }

        return {};
    }

    QIcon glyphIcon(const DesignGlyph glyph, const QColor &color, const int size = 16)
    {
        return QIcon(designGlyph(glyph, color, size));
    }

    QLabel *makeLabel(QWidget *parent, const QString &objectName)
    {
        auto *label = new QLabel(parent);
        label->setObjectName(objectName);
        return label;
    }

    // Faixa fina de separação da faixa de sessão.
    QWidget *makeSeparator(QWidget *parent)
    {
        auto *line = new QWidget(parent);
        line->setObjectName(u"sessionSeparator"_s);
        line->setAttribute(Qt::WA_StyledBackground, true);
        line->setFixedSize(1, 16);
        return line;
    }

    QColor stateInk(const BitTorrent::TorrentState state, const AppTheme::Tokens &t)
    {
        using namespace BitTorrent;

        switch (state)
        {
        case TorrentState::Downloading:
        case TorrentState::ForcedDownloading:
        case TorrentState::DownloadingMetadata:
        case TorrentState::ForcedDownloadingMetadata:
        case TorrentState::StalledDownloading:
            return t.accentText;
        case TorrentState::Uploading:
        case TorrentState::ForcedUploading:
        case TorrentState::StalledUploading:
            return t.success;
        case TorrentState::CheckingDownloading:
        case TorrentState::CheckingUploading:
        case TorrentState::CheckingResumeData:
        case TorrentState::Moving:
            return t.warning;
        case TorrentState::Error:
        case TorrentState::MissingFiles:
            return t.danger;
        case TorrentState::QueuedDownloading:
        case TorrentState::QueuedUploading:
        case TorrentState::StoppedDownloading:
        case TorrentState::StoppedUploading:
        case TorrentState::Unknown:
            return t.ink4;
        }

        return t.ink4;
    }

    bool isDownloadingState(const BitTorrent::TorrentState state)
    {
        using namespace BitTorrent;

        switch (state)
        {
        case TorrentState::Downloading:
        case TorrentState::ForcedDownloading:
        case TorrentState::DownloadingMetadata:
        case TorrentState::ForcedDownloadingMetadata:
        case TorrentState::StalledDownloading:
            return true;
        default:
            return false;
        }
    }

    bool isStoppedState(const BitTorrent::TorrentState state)
    {
        using namespace BitTorrent;

        switch (state)
        {
        case TorrentState::StoppedDownloading:
        case TorrentState::StoppedUploading:
        case TorrentState::QueuedDownloading:
        case TorrentState::QueuedUploading:
        case TorrentState::Unknown:
            return true;
        default:
            return false;
        }
    }
}

QPixmap designGlyph(const DesignGlyph glyph, const QColor &color, const int size)
{
    const QString key = QString::number(static_cast<int>(glyph)) + color.name() + QString::number(size);
    static QHash<QString, QPixmap> cache;
    if (const auto it = cache.constFind(key); it != cache.constEnd())
        return it.value();

    const qreal ratio = qApp->devicePixelRatio();
    QPixmap pixmap(QSize(size, size) * ratio);
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);

    QSvgRenderer renderer(glyphPath(glyph, color).toUtf8());
    QPainter painter(&pixmap);
    renderer.render(&painter, QRectF(0, 0, size, size));

    cache.insert(key, pixmap);
    return pixmap;
}

// ─────────────────────────────────────────────────────────────────────────────
// DesignNavRow
// ─────────────────────────────────────────────────────────────────────────────

DesignNavRow::DesignNavRow(const DesignGlyph glyph, QString label, QWidget *parent)
    : QAbstractButton(parent)
    , m_glyph(glyph)
    , m_label(std::move(label))
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAttribute(Qt::WA_Hover, true);
    setFocusPolicy(Qt::NoFocus);
}

void DesignNavRow::setCount(const int count)
{
    if (m_count == count)
        return;
    m_count = count;
    update();
}

void DesignNavRow::setGlyph(const DesignGlyph glyph)
{
    m_glyph = glyph;
    update();
}

QSize DesignNavRow::sizeHint() const
{
    return {200, 34};
}

void DesignNavRow::enterEvent(QEnterEvent *event)
{
    m_hovered = true;
    update();
    QAbstractButton::enterEvent(event);
}

void DesignNavRow::leaveEvent(QEvent *event)
{
    m_hovered = false;
    update();
    QAbstractButton::leaveEvent(event);
}

void DesignNavRow::paintEvent(QPaintEvent *)
{
    const AppTheme::Tokens t = AppTheme::tokens(AppTheme::isDark());
    const bool active = isChecked();

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (active || m_hovered)
    {
        painter.setPen(Qt::NoPen);
        painter.setBrush(active ? t.sel : t.hover);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0, 0, -1, -1), 8, 8);
    }

    painter.drawPixmap(QRect(10, (height() - 16) / 2, 16, 16)
            , designGlyph(m_glyph, (active ? t.accentText : t.ink4), 16));

    const QFont rowFont = uiFont(13, QFont::Medium);
    const QFontMetrics metrics(rowFont);

    QString countText;
    int countWidth = 0;
    if (m_count >= 0)
    {
        countText = QString::number(m_count);
        const QFont countFont = monoFont(11);
        countWidth = QFontMetrics(countFont).horizontalAdvance(countText) + 12;
    }

    const QRect labelRect(36, 0, width() - 36 - countWidth - 10, height());
    painter.setFont(rowFont);
    painter.setPen(active ? t.accentText : t.ink);
    painter.drawText(labelRect, (Qt::AlignLeft | Qt::AlignVCenter)
            , metrics.elidedText(m_label, Qt::ElideRight, labelRect.width()));

    if (!countText.isEmpty())
    {
        painter.setFont(monoFont(11));
        painter.setPen(active ? t.accentText : t.ink4);
        painter.drawText(QRect(0, 0, width() - 10, height()), (Qt::AlignRight | Qt::AlignVCenter), countText);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// DesignSidebar
// ─────────────────────────────────────────────────────────────────────────────

DesignSidebar::DesignSidebar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(u"designSidebar"_s);
    setAttribute(Qt::WA_StyledBackground, true);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 22, 14, 18);
    root->setSpacing(20);

    // Marca
    auto *brand = new QWidget(this);
    auto *brandLayout = new QHBoxLayout(brand);
    brandLayout->setContentsMargins(8, 0, 0, 0);
    brandLayout->setSpacing(10);

    auto *mark = makeLabel(brand, u"brandMark"_s);
    mark->setText(u"G"_s);
    mark->setAlignment(Qt::AlignCenter);
    mark->setFixedSize(30, 30);

    auto *brandText = new QWidget(brand);
    auto *brandTextLayout = new QVBoxLayout(brandText);
    brandTextLayout->setContentsMargins(0, 0, 0, 0);
    brandTextLayout->setSpacing(2);
    auto *brandName = makeLabel(brandText, u"brandName"_s);
    brandName->setText(u"Gutorrent"_s);
    auto *brandSub = makeLabel(brandText, u"brandSub"_s);
    brandSub->setText(tr("BitTorrent"));
    brandTextLayout->addWidget(brandName);
    brandTextLayout->addWidget(brandSub);

    brandLayout->addWidget(mark);
    brandLayout->addWidget(brandText, 1);
    root->addWidget(brand);

    // Navegação (rolável, porque categorias e tags crescem)
    auto *scroll = new QScrollArea(this);
    scroll->setObjectName(u"navScroll"_s);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setAutoFillBackground(false);

    auto *navContent = new QWidget(scroll);
    navContent->setAttribute(Qt::WA_TranslucentBackground, false);
    auto *navLayout = new QVBoxLayout(navContent);
    navLayout->setContentsMargins(0, 0, 0, 0);
    navLayout->setSpacing(18);

    // Biblioteca — os mesmos filtros de estado do aplicativo.
    QWidget *statusSection = createSection(tr("Biblioteca"), m_statusLayout);
    navLayout->addWidget(statusSection);

    const struct
    {
        TorrentFilter::Status status;
        DesignGlyph glyph;
        const char *label;
    } statuses[] = {
        {TorrentFilter::All, DesignGlyph::Folder, QT_TR_NOOP("Transferências")},
        {TorrentFilter::Downloading, DesignGlyph::Download, QT_TR_NOOP("Baixando")},
        {TorrentFilter::Seeding, DesignGlyph::Upload, QT_TR_NOOP("Semeando")},
        {TorrentFilter::Completed, DesignGlyph::Check, QT_TR_NOOP("Concluídos")},
        {TorrentFilter::Stopped, DesignGlyph::Pause, QT_TR_NOOP("Pausados")},
        {TorrentFilter::Errored, DesignGlyph::Warning, QT_TR_NOOP("Com erro")}
    };

    auto *statusGroup = new QButtonGroup(this);
    statusGroup->setExclusive(true);
    for (const auto &entry : statuses)
    {
        auto *row = new DesignNavRow(entry.glyph, tr(entry.label), navContent);
        row->setToolTip(tr(entry.label));
        m_statusRows.insert(static_cast<int>(entry.status), row);
        statusGroup->addButton(row);
        m_statusLayout->addWidget(row);
        const auto status = entry.status;
        connect(row, &QAbstractButton::clicked, this, [this, status]
        {
            emit statusSelected(static_cast<int>(status));
        });
    }
    m_statusRows.value(static_cast<int>(TorrentFilter::All))->setChecked(true);

    m_categorySection = createSection(tr("Categorias"), m_categoryLayout);
    navLayout->addWidget(m_categorySection);
    m_categorySection->hide();

    m_tagSection = createSection(tr("Tags"), m_tagLayout);
    navLayout->addWidget(m_tagSection);
    m_tagSection->hide();

    // Ferramentas: fecha a lista de navegação, como no protótipo.
    QVBoxLayout *toolsLayout = nullptr;
    QWidget *toolsSection = createSection(tr("Ferramentas"), toolsLayout);
    navLayout->addWidget(toolsSection);

    const struct
    {
        DesignGlyph glyph;
        const char *label;
    } tools[] = {
        {DesignGlyph::Search, QT_TR_NOOP("Pesquisar torrents")},
        {DesignGlyph::Rss, QT_TR_NOOP("Fontes RSS")},
        {DesignGlyph::Sliders, QT_TR_NOOP("Preferências")}
    };

    for (int i = 0; i < static_cast<int>(std::size(tools)); ++i)
    {
        auto *row = new DesignNavRow(tools[i].glyph, tr(tools[i].label), toolsSection);
        row->setToolTip(tr(tools[i].label));
        toolsLayout->addWidget(row);
        connect(row, &QAbstractButton::clicked, this, [this, i]
        {
            emit toolSelected(i);
        });
    }

    navLayout->addStretch(1);
    scroll->setWidget(navContent);
    root->addWidget(scroll, 1);

    // Armazenamento
    auto *disk = new QWidget(this);
    auto *diskLayout = new QVBoxLayout(disk);
    diskLayout->setContentsMargins(10, 14, 10, 0);
    diskLayout->setSpacing(7);

    auto *diskTop = new QWidget(disk);
    auto *diskTopLayout = new QHBoxLayout(diskTop);
    diskTopLayout->setContentsMargins(0, 0, 0, 0);
    diskTopLayout->setSpacing(8);
    auto *diskTitle = makeLabel(diskTop, u"diskTitle"_s);
    diskTitle->setText(tr("Armazenamento"));
    m_diskValue = makeLabel(diskTop, u"diskValue"_s);
    m_diskValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    diskTopLayout->addWidget(diskTitle);
    diskTopLayout->addWidget(m_diskValue, 1);

    m_diskBar = new QProgressBar(disk);
    m_diskBar->setObjectName(u"diskBar"_s);
    m_diskBar->setTextVisible(false);
    m_diskBar->setRange(0, 100);

    m_diskSub = makeLabel(disk, u"diskSub"_s);
    m_diskSub->setText(u"—"_s);

    diskLayout->addWidget(diskTop);
    diskLayout->addWidget(m_diskBar);
    diskLayout->addWidget(m_diskSub);
    root->addWidget(disk);
}

QWidget *DesignSidebar::createSection(const QString &title, QVBoxLayout *&layout)
{
    auto *section = new QWidget(this);
    auto *sectionLayout = new QVBoxLayout(section);
    sectionLayout->setContentsMargins(0, 0, 0, 0);
    sectionLayout->setSpacing(6);

    auto *label = makeLabel(section, u"navSection"_s);
    label->setText(title);
    label->setContentsMargins(10, 0, 0, 0);
    sectionLayout->addWidget(label);

    auto *rowsWidget = new QWidget(section);
    layout = new QVBoxLayout(rowsWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);
    sectionLayout->addWidget(rowsWidget);

    return section;
}

void DesignSidebar::setStatusCount(const TorrentFilter::Status status, const int count)
{
    if (DesignNavRow *row = m_statusRows.value(static_cast<int>(status)))
        row->setCount(count);
}

void DesignSidebar::setActiveStatus(const int status)
{
    if (DesignNavRow *row = m_statusRows.value(status))
        row->setChecked(true);
}

void DesignSidebar::rebuildRows(QVBoxLayout *layout, QList<DesignNavRow *> &rows
        , QButtonGroup *&group, const QList<QPair<QString, int>> &items, const QString &kind)
{
    for (DesignNavRow *row : std::as_const(rows))
    {
        layout->removeWidget(row);
        row->deleteLater();
    }
    rows.clear();

    delete group;
    group = new QButtonGroup(layout->parentWidget());
    group->setExclusive(true);

    for (const auto &item : items)
    {
        auto *row = new DesignNavRow((kind == u"category"_s) ? DesignGlyph::Folder : DesignGlyph::File
                , item.first, layout->parentWidget());
        row->setCount(item.second);
        row->setToolTip(item.first);
        group->addButton(row);
        layout->addWidget(row);
        rows.append(row);

        if (kind == u"category"_s)
        {
            const QString name = item.first;
            connect(row, &QAbstractButton::clicked, this, [this, name]
            {
                emit categorySelected(name);
            });
        }
        else
        {
            const QString name = item.first;
            connect(row, &QAbstractButton::clicked, this, [this, name]
            {
                emit tagSelected(name);
            });
        }
    }
}

void DesignSidebar::setCategories(const QList<QPair<QString, int>> &categories)
{
    if (categories == m_lastCategories)
        return;

    m_lastCategories = categories;
    if (categories.isEmpty())
    {
        m_categorySection->hide();
        return;
    }

    m_categorySection->show();
    rebuildRows(m_categoryLayout, m_categoryRows, m_categoryGroup, categories, u"category"_s);
}

void DesignSidebar::setTags(const QList<QPair<QString, int>> &tags)
{
    if (tags == m_lastTags)
        return;

    m_lastTags = tags;
    if (tags.isEmpty())
    {
        m_tagSection->hide();
        return;
    }

    m_tagSection->show();
    rebuildRows(m_tagLayout, m_tagRows, m_tagGroup, tags, u"tag"_s);
}

void DesignSidebar::setStorage(const qint64 freeBytes, const qint64 totalBytes)
{
    const QString freeText = (freeBytes < 0)
            ? tr("—")
            : (QString::number(static_cast<double>(freeBytes) / (1024.0 * 1024.0 * 1024.0), 'f', 0) + u" GB"_s);

    m_diskValue->setText(tr("%1 livres").arg(freeText));

    if (totalBytes > 0)
    {
        const qint64 used = std::max<qint64>(0, totalBytes - freeBytes);
        const int percent = static_cast<int>((used * 100) / totalBytes);
        m_diskBar->setValue(percent);
        m_diskSub->setText(tr("%1 de %2 em uso")
                .arg(QString::number(static_cast<double>(used) / (1024.0 * 1024.0 * 1024.0), 'f', 0) + u" GB"_s
                        , QString::number(static_cast<double>(totalBytes) / (1024.0 * 1024.0 * 1024.0), 'f', 0) + u" GB"_s));
    }
    else
    {
        m_diskBar->setValue(0);
        m_diskSub->setText(tr("espaço desconhecido"));
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// DesignTopBar
// ─────────────────────────────────────────────────────────────────────────────

DesignTopBar::DesignTopBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(u"designTopBar"_s);
    setAttribute(Qt::WA_StyledBackground, true);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(36, 24, 36, 18);
    root->setSpacing(0);

    auto *row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(8);

    auto *titles = new QVBoxLayout;
    titles->setContentsMargins(0, 0, 0, 0);
    titles->setSpacing(6);
    m_title = makeLabel(this, u"designTitle"_s);
    m_title->setText(tr("Transferências"));
    m_subtitle = makeLabel(this, u"designSubtitle"_s);
    m_subtitle->setText(u"—"_s);
    titles->addWidget(m_title);
    titles->addWidget(m_subtitle);

    row->addLayout(titles);
    row->addStretch(1);

    auto *searchHost = new QWidget(this);
    auto *searchLayout = new QHBoxLayout(searchHost);
    searchLayout->setContentsMargins(0, 0, 0, 0);
    searchLayout->setSpacing(0);
    row->addWidget(searchHost);
    m_searchHost = searchHost;

    m_themeButton = new QToolButton(this);
    m_themeButton->setObjectName(u"designIconButton"_s);
    m_themeButton->setCursor(Qt::PointingHandCursor);
    m_themeButton->setIconSize(QSize(16, 16));
    m_themeButton->setToolTip(tr("Esquema de cores"));
    row->addWidget(m_themeButton);

    m_primaryButton = new QToolButton(this);
    m_primaryButton->setObjectName(u"designPrimary"_s);
    m_primaryButton->setCursor(Qt::PointingHandCursor);
    m_primaryButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_primaryButton->setIconSize(QSize(16, 16));
    row->addWidget(m_primaryButton);

    m_menuButton = new QToolButton(this);
    m_menuButton->setObjectName(u"designIconButton"_s);
    m_menuButton->setCursor(Qt::PointingHandCursor);
    m_menuButton->setIconSize(QSize(16, 16));
    m_menuButton->setPopupMode(QToolButton::InstantPopup);
    m_menuButton->setToolTip(tr("Menu do aplicativo"));
    row->addWidget(m_menuButton);

    root->addLayout(row);

    const AppTheme::Tokens t = AppTheme::tokens(AppTheme::isDark());
    m_themeButton->setIcon(glyphIcon(AppTheme::isDark() ? DesignGlyph::Sun : DesignGlyph::Moon, t.ink3));
    m_menuButton->setIcon(glyphIcon(DesignGlyph::Menu, t.ink3));
    m_primaryButton->setIcon(glyphIcon(DesignGlyph::Plus, t.ctaText));
}

void DesignTopBar::setTitle(const QString &title)
{
    m_title->setText(title);
}

void DesignTopBar::setSubtitle(const QString &subtitle)
{
    m_subtitle->setText(subtitle);
}

void DesignTopBar::setSearchWidget(QWidget *search)
{
    search->setParent(m_searchHost);
    auto *layout = qobject_cast<QHBoxLayout *>(m_searchHost->layout());
    layout->addWidget(search);
    search->show();
}

void DesignTopBar::refreshTheme()
{
    const AppTheme::Tokens t = AppTheme::tokens(AppTheme::isDark());
    m_themeButton->setIcon(glyphIcon(AppTheme::isDark() ? DesignGlyph::Sun : DesignGlyph::Moon, t.ink3));
    m_menuButton->setIcon(glyphIcon(DesignGlyph::Menu, t.ink3));
    m_primaryButton->setIcon(glyphIcon(DesignGlyph::Plus, t.ctaText));
}

// ─────────────────────────────────────────────────────────────────────────────
// DesignSessionBar
// ─────────────────────────────────────────────────────────────────────────────

DesignSessionBar::DesignSessionBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(u"designSessionBar"_s);
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedHeight(56);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(36, 0, 36, 0);
    layout->setSpacing(18);

    const AppTheme::Tokens t = AppTheme::tokens(AppTheme::isDark());

    auto *downloadGroup = new QWidget(this);
    auto *downloadLayout = new QHBoxLayout(downloadGroup);
    downloadLayout->setContentsMargins(0, 0, 0, 0);
    downloadLayout->setSpacing(7);
    auto *downloadIcon = makeLabel(downloadGroup, QString());
    downloadIcon->setPixmap(designGlyph(DesignGlyph::Download, t.accentText, 16));
    m_downloadIcon = downloadIcon;
    m_download = makeLabel(downloadGroup, u"sessionNumber"_s);
    m_download->setText(u"0"_s);
    m_downloadUnit = makeLabel(downloadGroup, u"sessionUnit"_s);
    downloadLayout->addWidget(downloadIcon);
    downloadLayout->addWidget(m_download);
    downloadLayout->addWidget(m_downloadUnit);

    auto *uploadGroup = new QWidget(this);
    auto *uploadLayout = new QHBoxLayout(uploadGroup);
    uploadLayout->setContentsMargins(0, 0, 0, 0);
    uploadLayout->setSpacing(6);
    auto *uploadIcon = makeLabel(uploadGroup, QString());
    uploadIcon->setPixmap(designGlyph(DesignGlyph::Upload, t.ink4, 14));
    m_uploadIcon = uploadIcon;
    m_upload = makeLabel(uploadGroup, u"sessionValue"_s);
    m_upload->setText(u"0"_s);
    m_uploadUnit = makeLabel(uploadGroup, u"sessionUnit"_s);
    uploadLayout->addWidget(uploadIcon);
    uploadLayout->addWidget(m_upload);
    uploadLayout->addWidget(m_uploadUnit);

    auto *activeGroup = new QWidget(this);
    auto *activeLayout = new QHBoxLayout(activeGroup);
    activeLayout->setContentsMargins(0, 0, 0, 0);
    activeLayout->setSpacing(5);
    m_active = makeLabel(activeGroup, u"sessionValue"_s);
    m_active->setText(u"0"_s);
    auto *activeText = makeLabel(activeGroup, u"sessionText"_s);
    activeText->setText(tr("ativos"));
    activeLayout->addWidget(m_active);
    activeLayout->addWidget(activeText);

    m_pauseButton = new QToolButton(this);
    m_pauseButton->setObjectName(u"designGhost"_s);
    m_pauseButton->setCursor(Qt::PointingHandCursor);
    m_pauseButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_pauseButton->setIconSize(QSize(14, 14));
    m_pauseButton->setText(tr("Pausar tudo"));
    m_pauseButton->setIcon(glyphIcon(DesignGlyph::Pause, t.ink3, 14));

    layout->addWidget(downloadGroup);
    layout->addWidget(makeSeparator(this));
    layout->addWidget(uploadGroup);
    layout->addWidget(makeSeparator(this));
    layout->addWidget(activeGroup);
    layout->addStretch(1);
    layout->addWidget(m_pauseButton);
}

void DesignSessionBar::setRates(const qint64 downloadRate, const qint64 uploadRate)
{
    QString downloadUnit;
    QString uploadUnit;
    m_download->setText(formatRate(downloadRate, downloadUnit));
    m_downloadUnit->setText(downloadUnit);
    m_upload->setText(formatRate(uploadRate, uploadUnit));
    m_uploadUnit->setText(uploadUnit);
}

void DesignSessionBar::setActiveCount(const int count)
{
    m_active->setText(QString::number(count));
}

void DesignSessionBar::refreshTheme()
{
    const AppTheme::Tokens t = AppTheme::tokens(AppTheme::isDark());
    m_downloadIcon->setPixmap(designGlyph(DesignGlyph::Download, t.accentText, 16));
    m_uploadIcon->setPixmap(designGlyph(DesignGlyph::Upload, t.ink4, 14));
    m_pauseButton->setIcon(glyphIcon(DesignGlyph::Pause, t.ink3, 14));
}

// ─────────────────────────────────────────────────────────────────────────────
// DesignFilterBar
// ─────────────────────────────────────────────────────────────────────────────

DesignFilterBar::DesignFilterBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(u"designFilterBar"_s);
    setAttribute(Qt::WA_StyledBackground, true);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(36, 16, 36, 14);
    layout->setSpacing(12);

    auto *segmentBox = new QWidget(this);
    segmentBox->setObjectName(u"segmentBox"_s);
    segmentBox->setAttribute(Qt::WA_StyledBackground, true);
    auto *segmentLayout = new QHBoxLayout(segmentBox);
    segmentLayout->setContentsMargins(3, 3, 3, 3);
    segmentLayout->setSpacing(2);

    const struct
    {
        TorrentFilter::Status status;
        const char *label;
    } filters[] = {
        {TorrentFilter::All, QT_TR_NOOP("Tudo")},
        {TorrentFilter::Downloading, QT_TR_NOOP("Baixando")},
        {TorrentFilter::Seeding, QT_TR_NOOP("Semeando")},
        {TorrentFilter::Stopped, QT_TR_NOOP("Pausados")}
    };

    auto *group = new QButtonGroup(this);
    group->setExclusive(true);
    for (const auto &entry : filters)
    {
        auto *button = new QToolButton(segmentBox);
        button->setObjectName(u"segmentButton"_s);
        button->setText(tr(entry.label));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        segmentLayout->addWidget(button);
        group->addButton(button);
        m_buttons.append(button);

        const auto status = entry.status;
        connect(button, &QToolButton::clicked, this, [this, status]
        {
            emit statusSelected(static_cast<int>(status));
        });
    }

    m_buttons.first()->setChecked(true);
    layout->addWidget(segmentBox);
    layout->addStretch(1);

    m_sortButton = new QToolButton(this);
    m_sortButton->setObjectName(u"designLinkButton"_s);
    m_sortButton->setCursor(Qt::PointingHandCursor);
    m_sortButton->setPopupMode(QToolButton::InstantPopup);
    m_sortButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    m_sortButton->setText(tr("Adicionados"));
    layout->addWidget(m_sortButton);
}

void DesignFilterBar::setActiveStatus(const int status)
{
    const struct
    {
        TorrentFilter::Status status;
        int button;
    } mapping[] = {
        {TorrentFilter::All, 0},
        {TorrentFilter::Downloading, 1},
        {TorrentFilter::Seeding, 2},
        {TorrentFilter::Stopped, 3}
    };

    for (const auto &entry : mapping)
    {
        if (static_cast<int>(entry.status) != status)
            continue;

        if (QToolButton *button = m_buttons.value(entry.button))
            button->setChecked(true);
        return;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// TransferRowDelegate
// ─────────────────────────────────────────────────────────────────────────────

namespace
{
    // Colunas fixas à direita; o nome ocupa o resto. As larguras encolhem com
    // a janela para o nome nunca ficar ilegível.
    struct RowMetrics
    {
        int progress;
        int speed;
        int state;
        int action;
        int gap;
        int pad;
    };

    RowMetrics metricsForWidth(const int width)
    {
        if (width >= 1150)
            return {176, 108, 96, 32, 20, 18};
        if (width >= 900)
            return {140, 96, 86, 32, 16, 16};
        if (width >= 760)
            return {120, 0, 78, 32, 14, 14};
        return {96, 0, 0, 32, 12, 12};
    }

    QRect actionRectFor(const QRect &row, const RowMetrics &metrics)
    {
        return {row.right() - metrics.pad - metrics.action, row.center().y() - 15, metrics.action, 30};
    }
}

TransferRowDelegate::TransferRowDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QSize TransferRowDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const
{
    return {200, AppTheme::tokens(AppTheme::isDark()).rowHeight};
}

void TransferRowDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    if (index.column() != TransferListModel::TR_NAME)
        return;

    const AppTheme::Tokens t = AppTheme::tokens(AppTheme::isDark());
    const QRect row = option.rect;
    const bool selected = option.state.testFlag(QStyle::State_Selected);
    const bool hovered = option.state.testFlag(QStyle::State_MouseOver);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setClipRect(row);

    if (selected)
        painter->fillRect(row, t.sel);
    else if (hovered)
        painter->fillRect(row, t.hover);

    painter->setPen(t.lineSoft);
    painter->drawLine(row.left(), row.bottom(), row.right(), row.bottom());

    const QModelIndex nameIndex = index;
    const QModelIndex stateIndex = index.siblingAtColumn(TransferListModel::TR_STATUS);
    const QModelIndex progressIndex = index.siblingAtColumn(TransferListModel::TR_PROGRESS);

    const QString name = nameIndex.data().toString();
    const auto state = stateIndex.data(TransferListModel::UnderlyingDataRole).value<BitTorrent::TorrentState>();
    const QString stateText = stateIndex.data().toString();
    const double progress = progressIndex.data(TransferListModel::UnderlyingDataRole).toDouble();
    const QString sizeText = index.siblingAtColumn(TransferListModel::TR_SIZE).data().toString();
    const QString etaText = index.siblingAtColumn(TransferListModel::TR_ETA).data().toString();
    QString seedsText = index.siblingAtColumn(TransferListModel::TR_SEEDS).data().toString();
    // O modelo mostra "sementes (pares)"; aqui só o número de sementes importa.
    if (const int space = seedsText.indexOf(u' '); space > 0)
        seedsText = seedsText.left(space);
    const QString downText = index.siblingAtColumn(TransferListModel::TR_DLSPEED).data().toString();
    const QString upText = index.siblingAtColumn(TransferListModel::TR_UPSPEED).data().toString();

    const RowMetrics metrics = metricsForWidth(row.width());

    int right = row.right() - metrics.pad;
    const QRect actionRect = actionRectFor(row, metrics);
    right -= metrics.action + metrics.gap;

    QRect stateRect;
    if (metrics.state > 0)
    {
        stateRect = QRect(right - metrics.state, row.top(), metrics.state, row.height());
        right -= metrics.state + metrics.gap;
    }

    QRect speedRect;
    if (metrics.speed > 0)
    {
        speedRect = QRect(right - metrics.speed, row.top(), metrics.speed, row.height());
        right -= metrics.speed + metrics.gap;
    }

    const QRect progressRect(right - metrics.progress, row.top(), metrics.progress, row.height());
    right -= metrics.progress + metrics.gap;

    constexpr int kIconSize = 32;
    constexpr int kIconGap = 14;
    const int nameLeft = row.left() + metrics.pad + kIconSize + kIconGap;
    const QRect nameRect(nameLeft, row.top(), std::max(0, right - nameLeft), row.height());

    // Ícone do arquivo
    const QRect iconRect(row.left() + metrics.pad, row.center().y() - (kIconSize / 2), kIconSize, kIconSize);
    painter->setPen(t.line);
    painter->setBrush(t.hover);
    painter->drawRoundedRect(QRectF(iconRect).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);
    painter->drawPixmap(QRect(iconRect.center().x() - 8, iconRect.center().y() - 8, 16, 16)
            , designGlyph(DesignGlyph::File, t.ink4, 16));

    // Nome e linha de meta
    if (nameRect.width() > 40)
    {
        const QFont nameFont = uiFont(13, QFont::Medium);
        const QFontMetrics nameMetrics(nameFont);
        painter->setFont(nameFont);
        painter->setPen(t.ink);
        painter->drawText(QRect(nameRect.left(), nameRect.center().y() - 19, nameRect.width(), 20)
                , (Qt::AlignLeft | Qt::AlignVCenter)
                , nameMetrics.elidedText(name, Qt::ElideRight, nameRect.width()));

        QStringList meta;
        meta << sizeText;
        if (isDownloadingState(state) && !etaText.isEmpty())
            meta << tr("%1 restantes").arg(etaText);
        if (!seedsText.isEmpty() && (seedsText != u"0"_s))
            meta << ((seedsText == u"1"_s) ? tr("1 semente") : tr("%1 sementes").arg(seedsText));

        painter->setFont(uiFont(12));
        painter->setPen(t.ink4);
        const QString metaText = meta.join(u" · "_s);
        painter->drawText(QRect(nameRect.left(), nameRect.center().y() + 1, nameRect.width(), 18)
                , (Qt::AlignLeft | Qt::AlignVCenter)
                , QFontMetrics(uiFont(12)).elidedText(metaText, Qt::ElideRight, nameRect.width()));
    }

    // Barra de progresso: em peças enquanto baixa, inteira nos demais estados.
    if (progressRect.width() > 40)
    {
        const QRect track(progressRect.left(), progressRect.center().y() - 2, progressRect.width() - 46, 4);
        const QRect pctRect(progressRect.right() - 40, progressRect.top(), 40, progressRect.height());

        painter->setPen(Qt::NoPen);
        painter->setBrush(t.track);
        painter->drawRoundedRect(QRectF(track), 2, 2);

        const int fillWidth = qRound(track.width() * (progress / 100.0));
        if (fillWidth > 0)
        {
            painter->save();
            painter->setClipRect(QRect(track.left(), track.top(), fillWidth, track.height()));
            painter->setBrush(stateInk(state, t));
            if (isDownloadingState(state))
            {
                for (int x = track.left(); x < (track.left() + fillWidth); x += 8)
                    painter->drawRect(QRect(x, track.top(), 6, track.height()));
            }
            else
            {
                painter->drawRoundedRect(QRectF(track), 2, 2);
            }
            painter->restore();
        }

        painter->setFont(monoFont(11));
        painter->setPen(t.ink4);
        painter->drawText(pctRect, Qt::AlignRight | Qt::AlignVCenter
                , QStringLiteral("%1%").arg(QString::number(progress, 'f', 0)));
    }

    // Velocidades
    if (metrics.speed > 0)
    {
        painter->setFont(monoFont(12));
        painter->setPen(t.ink);
        const QString down = isStoppedState(state) ? tr("—") : tr("↓ %1").arg(downText);
        painter->drawText(QRect(speedRect.left(), speedRect.center().y() - 17, speedRect.width(), 16)
                , (Qt::AlignLeft | Qt::AlignVCenter), down);

        painter->setPen(t.ink4);
        const QString up = isStoppedState(state)
                ? tr("—")
                : (downText == upText ? QString() : tr("↑ %1").arg(upText));
        painter->drawText(QRect(speedRect.left(), speedRect.center().y() + 1, speedRect.width(), 16)
                , (Qt::AlignLeft | Qt::AlignVCenter), up);
    }

    // Estado
    if (metrics.state > 0)
    {
        const QColor ink = stateInk(state, t);
        painter->setPen(Qt::NoPen);
        painter->setBrush(ink);
        painter->drawEllipse(QPointF(stateRect.left() + 3, stateRect.center().y()), 3, 3);

        painter->setFont(uiFont(12));
        painter->setPen(isStoppedState(state) ? t.ink3 : t.ink);
        painter->drawText(QRect(stateRect.left() + 13, stateRect.top(), stateRect.width() - 13, stateRect.height())
                , (Qt::AlignLeft | Qt::AlignVCenter), stateText);
    }

    // Ação: pausar / retomar
    painter->setPen(t.line);
    painter->setBrush(Qt::NoBrush);
    painter->drawRoundedRect(QRectF(actionRect).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);
    painter->drawPixmap(QRect(actionRect.center().x() - 8, actionRect.center().y() - 8, 16, 16)
            , designGlyph(isStoppedState(state) ? DesignGlyph::Play : DesignGlyph::Pause, t.ink4, 16));

    painter->restore();
}

bool TransferRowDelegate::editorEvent(QEvent *event, QAbstractItemModel *, const QStyleOptionViewItem &option
        , const QModelIndex &index)
{
    if ((event->type() != QEvent::MouseButtonRelease) || (index.column() != TransferListModel::TR_NAME))
        return false;

    auto *mouseEvent = static_cast<QMouseEvent *>(event);
    if (!actionRectFor(option.rect, metricsForWidth(option.rect.width())).contains(mouseEvent->position().toPoint()))
        return false;

    emit actionClicked(index);
    return true;
}
