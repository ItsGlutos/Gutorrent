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

#include "apptheme.h"

#include <QApplication>
#include <QFontDatabase>

#include "base/global.h"

using namespace Qt::Literals::StringLiterals;

namespace
{
    // Substitui os marcadores {{token}} da folha de estilo pelo valor do tema.
    void replaceToken(QString &styleSheet, const char *name, const QColor &color)
    {
        styleSheet.replace(u"{{"_s + QString::fromLatin1(name) + u"}}"_s
                , color.name(QColor::HexRgb));
    }
}

namespace AppTheme
{
    // Valores do protótipo (modo escuro) e do modo claro (padrão).
    // Ver o bloco de rastreabilidade em apptheme.h.
    Tokens tokens(const bool dark)
    {
        Tokens t {};

        if (dark)
        {
            t.bg = QColor(0x070E19);
            t.chrome = QColor(0x060B14);
            t.bar = QColor(0x0A1424);
            t.side = QColor(0x0A1526);
            t.main = QColor(0x0B1628);
            t.thead = QColor(0x091322);

            t.line = QColor(0x16273D);
            t.lineSoft = QColor(0x101E30);
            t.rowLine = QColor(0x0F1D2F);

            t.hover = QColor(0x0D1B2D);
            t.sel = QColor(0x0F2544);
            t.selLine = QColor(0x27569C);

            t.ink = QColor(0xF4F8FF);
            t.ink2 = QColor(0xD6E1F0);
            t.ink3 = QColor(0xA9BCD5);
            t.ink4 = QColor(0x7E92AC);
            t.ink5 = QColor(0x637690);

            t.accent = QColor(0x3B7BE8);
            t.accentText = QColor(0x7FA8FF);
            t.onAccent = QColor(0xFFFFFF);
            t.ctaBg = QColor(0x2F6FE4);
            t.ctaText = QColor(0xFFFFFF);
            t.ctaHover = QColor(0x3F7DF0);

            t.success = QColor(0x3ECF8E);
            t.warning = QColor(0xEFB55E);
            t.danger = QColor(0xF0776F);
            t.progressMuted = QColor(0x2B4767);

            t.track = QColor(0x132A44);
            t.alternate = QColor(0x0C1729);
            t.scroll = QColor(0x1B3352);
            t.scrollHover = QColor(0x2A4C77);
        }
        else
        {
            // Modo claro (padrão): o mesmo "console", agora em papel frio. A
            // hierarquia é a do protótipo invertida em luminosidade, não em
            // matiz: o azul continua sendo a única cor de acento e o branco
            // que era texto virou superfície (lista, barra de ferramentas).
            // Números de contraste sobre #FFFFFF: ink 18:1, ink2 12.8:1,
            // ink3 7.5:1, ink4 5.6:1, accentText 6:1, success 5.3:1,
            // warning 5.7:1, danger 6.2:1 (ink5 3.5:1 só em desabilitado).
            t.bg = QColor(0xEDF1F6);
            t.chrome = QColor(0xF8FAFD);
            t.bar = QColor(0xFFFFFF);
            t.side = QColor(0xF7F9FC);
            t.main = QColor(0xFFFFFF);
            t.thead = QColor(0xF7F9FC);

            t.line = QColor(0xDCE4EF);
            t.lineSoft = QColor(0xE9EEF6);
            t.rowLine = QColor(0xF0F4F9);

            t.hover = QColor(0xEDF3FC);
            t.sel = QColor(0xDEEBFF);
            t.selLine = QColor(0xB9D0F2);

            t.ink = QColor(0x0B1626);
            t.ink2 = QColor(0x22334A);
            t.ink3 = QColor(0x43566E);
            t.ink4 = QColor(0x57697F);
            t.ink5 = QColor(0x7A8B9F);

            t.accent = QColor(0x2F6FE4);
            t.accentText = QColor(0x1D5BD6);
            t.onAccent = QColor(0xFFFFFF);
            t.ctaBg = QColor(0x1D5BD6);
            t.ctaText = QColor(0xFFFFFF);
            t.ctaHover = QColor(0x1749AE);

            t.success = QColor(0x0F7A57);
            t.warning = QColor(0x925A00);
            t.danger = QColor(0xB3312A);
            t.progressMuted = QColor(0x9AAFCA);

            t.track = QColor(0xE3EAF3);
            t.alternate = QColor(0xFAFBFD);
            t.scroll = QColor(0xC9D6E6);
            t.scrollHover = QColor(0xA9BDD4);
        }

        t.rowHeight = 46;
        t.radius = 7;

        return t;
    }

    bool isDark()
    {
        const QPalette appPalette = QApplication::palette();
        return (appPalette.color(QPalette::Active, QPalette::Base).lightness() < 127);
    }

    QPalette palette(const Tokens &tokens, const QPalette &basePalette)
    {
        // A mesma paleta serve aos dois modos; os papéis de sombra/realce
        // (Light..Shadow) é que precisam "virar" junto com o fundo, porque o
        // Fusion os usa para desenhar bordas e chanfros de botões e quadros.
        const bool dark = (tokens.main.lightness() < 127);

        QPalette result = basePalette;

        result.setColor(QPalette::Window, tokens.side);
        result.setColor(QPalette::WindowText, tokens.ink2);
        result.setColor(QPalette::Base, tokens.main);
        result.setColor(QPalette::AlternateBase, tokens.alternate);
        result.setColor(QPalette::Text, tokens.ink2);
        result.setColor(QPalette::Button, tokens.bar);
        result.setColor(QPalette::ButtonText, tokens.ink2);
        result.setColor(QPalette::BrightText, tokens.ink);
        result.setColor(QPalette::Highlight, tokens.accent);
        result.setColor(QPalette::HighlightedText, tokens.onAccent);
        result.setColor(QPalette::ToolTipBase, tokens.side);
        result.setColor(QPalette::ToolTipText, tokens.ink2);
        result.setColor(QPalette::PlaceholderText, tokens.ink5);
        result.setColor(QPalette::Link, tokens.accentText);
        result.setColor(QPalette::LinkVisited, tokens.accentText);

        // Qt >= 6.6 (nosso mínimo): deixa os controles nativos (checkbox, foco,
        // seleção de texto) usarem o mesmo azul do projeto.
#if (QT_VERSION >= QT_VERSION_CHECK(6, 6, 0))
        result.setColor(QPalette::Accent, tokens.accent);
#endif

        result.setColor(QPalette::Light, dark ? tokens.lineSoft : tokens.main);
        result.setColor(QPalette::Midlight, tokens.lineSoft);
        result.setColor(QPalette::Mid, tokens.line);
        result.setColor(QPalette::Dark, dark ? tokens.chrome : tokens.scroll);
        result.setColor(QPalette::Shadow, dark ? tokens.bg : tokens.scrollHover);

        // Texto desabilitado recua na direção do fundo: mais claro no escuro,
        // mais claro também no claro.
        const QColor disabledInk = dark ? tokens.ink4 : tokens.ink5;
        result.setColor(QPalette::Disabled, QPalette::WindowText, disabledInk);
        result.setColor(QPalette::Disabled, QPalette::Text, disabledInk);
        result.setColor(QPalette::Disabled, QPalette::ButtonText, disabledInk);
        result.setColor(QPalette::Disabled, QPalette::HighlightedText, disabledInk);
        result.setColor(QPalette::Disabled, QPalette::PlaceholderText, tokens.ink5);

        return result;
    }

    QString styleSheet(const Tokens &t)
    {
        QString qss = QString::fromUtf8(R"QSS(
/* Gutorrent — temas claro e escuro ("console"). Gerado por
   AppTheme::styleSheet(); cada marcador de token é trocado pelo valor de
   AppTheme::Tokens (ver apptheme.h). */

QMainWindow { background: {{bg}}; }
QMainWindow::separator { background: {{lineSoft}}; width: 1px; height: 1px; }

QMenuBar { background: {{chrome}}; color: {{ink3}}; border: 0; border-bottom: 1px solid {{lineSoft}}; padding: 2px 6px; }
QMenuBar::item { background: transparent; padding: 5px 9px; border-radius: 5px; }
QMenuBar::item:selected { background: {{hover}}; color: {{ink}}; }
QMenuBar::item:pressed { background: {{sel}}; color: {{ink}}; }

QMenu { background: {{side}}; color: {{ink2}}; border: 1px solid {{line}}; padding: 6px; }
QMenu::item { background: transparent; padding: 6px 26px 6px 22px; border-radius: 5px; }
QMenu::item:selected { background: {{sel}}; color: {{ink}}; }
QMenu::item:disabled { color: {{ink5}}; }
QMenu::separator { height: 1px; background: {{lineSoft}}; margin: 6px 10px; }

QToolBar { background: {{bar}}; border: 0; border-bottom: 1px solid {{lineSoft}}; padding: 7px 12px; spacing: 6px; }
QToolBar::separator { background: {{line}}; width: 1px; margin: 4px 8px; }

QToolButton { background: transparent; border: 1px solid transparent; border-radius: 7px; padding: 6px 9px; color: {{ink3}}; }
QToolButton:hover { background: {{hover}}; border-color: {{line}}; color: {{ink}}; }
QToolButton:pressed { background: {{sel}}; border-color: {{selLine}}; color: {{ink}}; }
QToolButton:checked { background: {{sel}}; border-color: {{selLine}}; color: {{ink}}; }
QToolButton:disabled { color: {{ink5}}; }
QToolButton[primary="true"] { background: {{ctaBg}}; border-color: {{ctaBg}}; color: {{ctaText}}; font-weight: 600; padding: 6px 12px; }
QToolButton[primary="true"]:hover { background: {{ctaHover}}; border-color: {{ctaHover}}; color: {{ctaText}}; }
QToolButton[primary="true"]:pressed { background: {{ctaHover}}; border-color: {{ctaHover}}; }

QLineEdit#columnFilterEdit { background: {{main}}; border: 1px solid {{line}}; border-radius: 7px; padding: 5px 10px; color: {{ink2}}; selection-background-color: {{accent}}; selection-color: {{onAccent}}; }
QLineEdit#columnFilterEdit:focus { border-color: {{accent}}; }
QComboBox#columnFilterCombo { background: {{bar}}; border: 1px solid {{line}}; border-radius: 7px; padding: 4px 10px; color: {{ink3}}; }
QComboBox#columnFilterCombo:hover { color: {{ink}}; border-color: {{selLine}}; }
QComboBox#columnFilterCombo::drop-down { border: 0; width: 18px; }
QComboBox#columnFilterCombo QAbstractItemView { background: {{side}}; color: {{ink2}}; border: 1px solid {{line}}; outline: 0; selection-background-color: {{sel}}; selection-color: {{ink}}; }

QTabWidget#mainTabs::pane { border: 0; background: {{main}}; }
QTabWidget#mainTabs QTabBar { background: {{bg}}; }
QTabWidget#mainTabs QTabBar::tab { background: transparent; color: {{ink4}}; padding: 7px 14px; margin-right: 2px; border: 0; border-bottom: 2px solid transparent; }
QTabWidget#mainTabs QTabBar::tab:selected { color: {{ink}}; border-bottom-color: {{accent}}; }
QTabWidget#mainTabs QTabBar::tab:hover { color: {{ink2}}; }

QTreeView::item:selected { background: {{sel}}; color: {{ink}}; }

QTreeView#transferList { background: {{main}}; alternate-background-color: {{alternate}}; color: {{ink2}}; border: 0; outline: 0; selection-background-color: {{sel}}; selection-color: {{ink}}; }
QTreeView#transferList::item { border-bottom: 1px solid {{rowLine}}; }
QTreeView#transferList::item:hover { background: {{hover}}; }
QTreeView#transferList::item:selected { background: {{sel}}; color: {{ink}}; }
QTreeView#transferList QHeaderView::section { background: {{thead}}; color: {{ink4}}; border: 0; border-bottom: 1px solid {{line}}; border-right: 1px solid {{lineSoft}}; padding: 8px 8px; font-size: 11px; font-weight: 600; }

QStatusBar { background: {{chrome}}; color: {{ink4}}; border-top: 1px solid {{lineSoft}}; }
QStatusBar::item { border: 0; }
QStatusBar QLabel { color: {{ink4}}; }
QStatusBar QPushButton { background: transparent; border: 1px solid transparent; border-radius: 5px; color: {{ink3}}; padding: 2px 6px; }
QStatusBar QPushButton:hover { background: {{hover}}; border-color: {{line}}; color: {{ink}}; }
QStatusBar QPushButton:checked { background: {{sel}}; border-color: {{selLine}}; color: {{ink}}; }
QStatusBar QPushButton#dlSpeedLabel, QStatusBar QPushButton#upSpeedLabel { color: {{ink}}; font-weight: 500; }

QScrollBar:vertical { background: transparent; width: 12px; margin: 0; }
QScrollBar::handle:vertical { background: {{scroll}}; min-height: 28px; border-radius: 4px; margin: 2px 3px; }
QScrollBar::handle:vertical:hover { background: {{scrollHover}}; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 0; }
QScrollBar::handle:horizontal { background: {{scroll}}; min-width: 28px; border-radius: 4px; margin: 3px 2px; }
QScrollBar::handle:horizontal:hover { background: {{scrollHover}}; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }

QToolTip { background: {{side}}; color: {{ink2}}; border: 1px solid {{line}}; padding: 5px 7px; }
)QSS");

        replaceToken(qss, "bg", t.bg);
        replaceToken(qss, "chrome", t.chrome);
        replaceToken(qss, "bar", t.bar);
        replaceToken(qss, "side", t.side);
        replaceToken(qss, "main", t.main);
        replaceToken(qss, "thead", t.thead);
        replaceToken(qss, "lineSoft", t.lineSoft);
        replaceToken(qss, "line", t.line);
        replaceToken(qss, "rowLine", t.rowLine);
        replaceToken(qss, "hover", t.hover);
        replaceToken(qss, "selLine", t.selLine);
        replaceToken(qss, "sel", t.sel);
        replaceToken(qss, "ink5", t.ink5);
        replaceToken(qss, "ink4", t.ink4);
        replaceToken(qss, "ink3", t.ink3);
        replaceToken(qss, "ink2", t.ink2);
        replaceToken(qss, "ink", t.ink);
        replaceToken(qss, "accentText", t.accentText);
        replaceToken(qss, "accent", t.accent);
        replaceToken(qss, "onAccent", t.onAccent);
        replaceToken(qss, "ctaHover", t.ctaHover);
        replaceToken(qss, "ctaText", t.ctaText);
        replaceToken(qss, "ctaBg", t.ctaBg);
        replaceToken(qss, "success", t.success);
        replaceToken(qss, "warning", t.warning);
        replaceToken(qss, "danger", t.danger);
        replaceToken(qss, "progressMuted", t.progressMuted);
        replaceToken(qss, "track", t.track);
        replaceToken(qss, "alternate", t.alternate);
        replaceToken(qss, "scrollHover", t.scrollHover);
        replaceToken(qss, "scroll", t.scroll);

        return qss;
    }

    QFont numericFont()
    {
        QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        const qreal pointSize = QApplication::font().pointSizeF();
        if (pointSize > 0)
            font.setPointSizeF(pointSize);
        font.setWeight(QFont::Medium);
        return font;
    }

    void apply(QApplication *app, const bool dark)
    {
        const Tokens theme = tokens(dark);
        app->setPalette(palette(theme, app->palette()));
        app->setStyleSheet(styleSheet(theme));
    }
}
