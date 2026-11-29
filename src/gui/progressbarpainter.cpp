/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2025  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2020  Prince Gupta <jagannatharjun11@gmail.com>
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

#include "progressbarpainter.h"

#include <QApplication>
#include <QBrush>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyle>
#include <QStyleOptionProgressBar>
#include <QStyleOptionViewItem>

#if (defined(Q_OS_WIN) || defined(Q_OS_MACOS))
#include <QProxyStyle>
#endif

#include "base/global.h"
#include "apptheme.h"
#include "gui/uithememanager.h"

ProgressBarPainter::ProgressBarPainter(QObject *parent)
    : QObject(parent)
{
#if (defined(Q_OS_WIN) || defined(Q_OS_MACOS))
    auto *fusionStyle = new QProxyStyle(u"fusion"_s);
    fusionStyle->setParent(&m_dummyProgressBar);
    m_dummyProgressBar.setStyle(fusionStyle);
#endif

    applyUITheme();
    connect(UIThemeManager::instance(), &UIThemeManager::themeChanged, this, &ProgressBarPainter::applyUITheme);
}

void ProgressBarPainter::paint(QPainter *painter, const QStyleOptionViewItem &option, const QString &text, const int progress, const QColor &color) const
{
    // Gutorrent design layer (src/gui/apptheme.h): slim bar + percentage.
    // Custom UI themes keep the QProgressBar rendering (they style it via QSS),
    // and small cells (e.g. the file list) keep the compact default rendering.
    const bool useDesign = !UIThemeManager::instance()->isUsingCustomTheme()
            && (option.rect.height() >= 30) && (option.rect.width() >= 90);

    if (useDesign)
        paintDesign(painter, option, text, progress, color);
    else
        paintDefault(painter, option, text, progress, color);
}

void ProgressBarPainter::paintDefault(QPainter *painter, const QStyleOptionViewItem &option, const QString &text, const int progress, const QColor &color) const
{
    QStyleOptionProgressBar styleOption;
    styleOption.initFrom(&m_dummyProgressBar);
    // QStyleOptionProgressBar fields
    styleOption.maximum = 100;
    styleOption.minimum = 0;
    styleOption.progress = progress;
    styleOption.text = text;
    styleOption.textVisible = true;
    // QStyleOption fields
    styleOption.rect = option.rect.adjusted(0, 1, 0, -1);
    // Qt 6 requires QStyle::State_Horizontal to be set for correctly drawing horizontal progress bar
    styleOption.state = option.state | QStyle::State_Horizontal;

    const bool isEnabled = option.state.testFlag(QStyle::State_Enabled);
    styleOption.palette.setCurrentColorGroup(isEnabled ? QPalette::Active : QPalette::Disabled);

    if (color.isValid())
    {
        styleOption.palette.setColor(QPalette::Highlight, color);
    }
    else if (m_chunkColor.isValid())
    {
        styleOption.palette.setColor(QPalette::Highlight, m_chunkColor);
    }

    painter->save();
    const QStyle *style = m_dummyProgressBar.style();
    style->drawPrimitive(QStyle::PE_PanelItemViewItem, &option, painter, option.widget);
    style->drawControl(QStyle::CE_ProgressBar, &styleOption, painter, &m_dummyProgressBar);
    painter->restore();
}

void ProgressBarPainter::paintDesign(QPainter *painter, const QStyleOptionViewItem &option, const QString &text, const int progress, const QColor &color) const
{
    const AppTheme::Tokens tokens = AppTheme::tokens(AppTheme::isDark());

    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    const qreal pointSize = option.font.pointSizeF();
    font.setPointSizeF((pointSize > 0) ? (pointSize * 0.95) : 8.5);

    const QFontMetrics metrics(font);
    const int textWidth = metrics.horizontalAdvance(text);
    const QRect content = option.rect.adjusted(9, 0, -9, 0);
    const int barWidth = content.width() - textWidth - 14;
    const int barHeight = 6;

    if ((barWidth < 20) || (content.height() < (barHeight + 10)))
    {
        paintDefault(painter, option, text, progress, color);
        return;
    }

    const bool isEnabled = option.state.testFlag(QStyle::State_Enabled);
    const bool isSelected = option.state.testFlag(QStyle::State_Selected);

    const QStyle *style = (option.widget ? option.widget->style() : QApplication::style());
    style->drawPrimitive(QStyle::PE_PanelItemViewItem, &option, painter, option.widget);

    const QRect barRect(content.left(), option.rect.center().y() - (barHeight / 2) + 1, barWidth, barHeight);
    QRect fillRect = barRect;
    fillRect.setWidth(qRound(barWidth * (progress / 100.0)));

    QColor trackColor = isSelected ? tokens.selLine : tokens.track;
    QColor fillColor = color.isValid() ? color : tokens.accent;

    if (!isEnabled)
    {
        trackColor = tokens.line;
        fillColor = tokens.ink5;
    }

    const qreal radius = barHeight / 2.0;
    QPainterPath trackPath;
    trackPath.addRoundedRect(QRectF(barRect), radius, radius);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->fillPath(trackPath, QBrush(trackColor));

    if ((progress > 0) && (fillRect.width() > 0))
    {
        painter->save();
        painter->setClipPath(trackPath);
        painter->fillRect(fillRect, QBrush(fillColor));
        painter->restore();
    }

    // A cor do texto não pode vir de HighlightedText: no modo claro o branco
    // sobre a seleção clara sumiria. QSS e pintor usam o mesmo token.
    const QColor textColor = isSelected
            ? tokens.ink
            : option.palette.color(isEnabled ? QPalette::Active : QPalette::Disabled, QPalette::Text);

    painter->setFont(font);
    painter->setPen(textColor);
    painter->drawText(QRect(content.right() - textWidth, option.rect.top(), textWidth, option.rect.height())
            , (Qt::AlignRight | Qt::AlignVCenter), text);
    painter->restore();
}

void ProgressBarPainter::applyUITheme()
{
    m_chunkColor = UIThemeManager::instance()->getColor(u"ProgressBar"_s);
}
