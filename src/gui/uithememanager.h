/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2023-2024  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2019  Prince Gupta <jagannatharjun11@gmail.com>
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
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301,
 * USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If
 * you modify file(s), you may extend this exception to your version of the
 * file(s), but you are not obligated to do so. If you do not wish to do so,
 * delete this exception statement from your version.
 */

#pragma once

#include <QtSystemDetection>
#include <QtVersionChecks>
#include <QColor>
#include <QHash>
#include <QIcon>
#include <QObject>
#include <QPixmap>
#include <QString>

#include "base/settingvalue.h"
#include "colorscheme.h"
#include "trayiconstyle.h"
#include "uithemesource.h"

// Qt 6.8 is the first version that lets the application *override* the color
// scheme (QStyleHints::setColorScheme()). Reading the system scheme, and the
// colorSchemeChanged signal, exist since Qt 6.5 (our minimum is 6.6). The
// three-mode choice itself is version independent: the design layer paints the
// palette and the stylesheet, so Light/Dark work even when Qt cannot override
// the system hint.
#if (QT_VERSION >= QT_VERSION_CHECK(6, 8, 0))
#define QBT_HAS_COLORSCHEME_SETTER
#endif

class UIThemeManager final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(UIThemeManager)

public:
    static void initInstance();
    static void freeInstance();
    static UIThemeManager *instance();

    // Gutorrent design layer: the three-mode appearance choice.
    // Light is the default; System follows the OS.
    ColorScheme colorScheme() const;
    void setColorScheme(ColorScheme value);

    TrayIconStyle trayIconStyle() const;
    void setTrayIconStyle(TrayIconStyle value);

    QIcon getIcon(const QString &iconId, const QString &fallback = {}) const;
    // Forced color variant: for widgets whose own background is fixed (e.g. the
    // accent primary button needs the light icon in both modes).
    QIcon getIcon(const QString &iconId, const QString &fallback, ColorMode colorMode) const;
    QIcon getSystrayIcon() const;
    QIcon getFlagIcon(const QString &countryIsoCode) const;
    QPixmap getScaledPixmap(const QString &iconId, int height) const;

    QColor getColor(const QString &id) const;

    // Gutorrent design layer (src/gui/apptheme.h): tells painters whether the
    // built-in design is active, so custom UI themes keep their own rendering.
    bool isUsingCustomTheme() const;

#ifdef Q_OS_WIN
    void updateSystemColorMode();
#endif

signals:
    void themeChanged();

private:
    UIThemeManager(); // singleton class

    void applyPalette() const;
    void applyStyleSheet() const;
    void onColorSchemeChanged();

    // Gutorrent design layer: applies AppTheme when no custom UI theme is set.
    void applyDesignTheme();
    bool isDarkMode() const;

    // Only effective with Qt >= 6.8 (see QBT_HAS_COLORSCHEME_SETTER); on older
    // versions the palette/stylesheet path still honors the three modes.
    void applyColorScheme() const;

    static UIThemeManager *m_instance;
    const bool m_useCustomTheme;
    SettingValue<ColorScheme> m_colorSchemeSetting;
    SettingValue<TrayIconStyle> m_trayIconStyleSetting;
#if (defined(Q_OS_UNIX) && !defined(Q_OS_MACOS))
    const bool m_useSystemIcons;
#endif
    std::unique_ptr<UIThemeSource> m_themeSource;
    mutable QHash<QString, QIcon> m_icons;
    mutable QHash<QString, QIcon> m_darkModeIcons;
    mutable QHash<QString, QIcon> m_flags;

#ifdef Q_OS_WIN
    ColorMode m_systemColorMode = ColorMode::Light;
#endif
};
