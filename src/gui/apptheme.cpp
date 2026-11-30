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
    // Valores do protótipo (designs/gutorrent-nova-ui): azul marinho como único
    // acento, neutros frios e três degraus de superfície. O modo claro é o
    // padrão; o escuro inverte a luminosidade sem trocar a matiz.
    Tokens tokens(const bool dark)
    {
        Tokens t {};

        if (dark)
        {
            // Fundo #070F18, cartões #0C1928, sidebar #091522.
            t.bg = QColor(0x070F18);
            t.chrome = QColor(0x0C1928);
            t.bar = QColor(0x0C1928);
            t.side = QColor(0x091522);
            t.main = QColor(0x0C1928);
            t.thead = QColor(0x0C1928);

            t.line = QColor(0x1E3046);
            t.lineSoft = QColor(0x172839);
            t.rowLine = QColor(0x172839);

            t.hover = QColor(0x0F2032);
            t.sel = QColor(0x142A40);
            t.selLine = QColor(0x2A4763);

            t.ink = QColor(0xE8EFF7);
            t.ink2 = QColor(0xCBD8E5);
            t.ink3 = QColor(0x9CB0C4);
            t.ink4 = QColor(0x8095AB);
            t.ink5 = QColor(0x71879D);

            t.accent = QColor(0x2E639C);
            t.accentText = QColor(0x9BC0E4);
            t.accentSoft = QColor(0x142A40);
            t.onAccent = QColor(0xF5F9FD);
            t.ctaBg = QColor(0x2E639C);
            t.ctaText = QColor(0xF5F9FD);
            t.ctaHover = QColor(0x3871AC);

            t.success = QColor(0x6FBE99);
            t.warning = QColor(0xD6A45E);
            t.danger = QColor(0xE08078);
            t.progressMuted = QColor(0x3C5065);

            t.track = QColor(0x1B2E42);
            t.alternate = QColor(0x0E1E2E);
            t.scroll = QColor(0x263A50);
            t.scrollHover = QColor(0x33495F);
        }
        else
        {
            // Papel frio: fundo #F2F5F9, superfícies brancas, tinta #0C1B2C.
            // Contraste sobre #FFFFFF: ink 16:1, ink2 10.4:1, ink3 6.6:1,
            // ink4 5.2:1, ink5 4.6:1, accentText 7.1:1, success 5.9:1,
            // warning 5.5:1, danger 5.3:1.
            t.bg = QColor(0xF2F5F9);
            t.chrome = QColor(0xFFFFFF);
            t.bar = QColor(0xFFFFFF);
            t.side = QColor(0xFFFFFF);
            t.main = QColor(0xFFFFFF);
            t.thead = QColor(0xFFFFFF);

            t.line = QColor(0xE4EAF2);
            t.lineSoft = QColor(0xEDF1F7);
            t.rowLine = QColor(0xEDF1F7);

            t.hover = QColor(0xF6F8FC);
            t.sel = QColor(0xECF2FA);
            t.selLine = QColor(0xCFDCEC);

            t.ink = QColor(0x0C1B2C);
            t.ink2 = QColor(0x2E4358);
            t.ink3 = QColor(0x4A5E76);
            t.ink4 = QColor(0x5B6E83);
            t.ink5 = QColor(0x66798E);

            t.accent = QColor(0x1B3F6D);
            t.accentText = QColor(0x1B3E6B);
            t.accentSoft = QColor(0xECF2FA);
            t.onAccent = QColor(0xFFFFFF);
            t.ctaBg = QColor(0x1B3F6D);
            t.ctaText = QColor(0xFFFFFF);
            t.ctaHover = QColor(0x153253);

            t.success = QColor(0x2C6F55);
            t.warning = QColor(0x8A5A12);
            t.danger = QColor(0xA63B33);
            t.progressMuted = QColor(0xC3CFDD);

            t.track = QColor(0xE9EEF6);
            t.alternate = QColor(0xFAFBFD);
            t.scroll = QColor(0xD3DDE9);
            t.scrollHover = QColor(0xB9C7D8);
        }

        // O protótipo usa linhas de 68 px e cartões de 14 px de raio.
        t.rowHeight = 68;
        t.radius = 14;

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

        const QColor disabledInk = dark ? tokens.ink4 : tokens.ink5;
        result.setColor(QPalette::Disabled, QPalette::WindowText, disabledInk);
        result.setColor(QPalette::Disabled, QPalette::Text, disabledInk);
        result.setColor(QPalette::Disabled, QPalette::ButtonText, disabledInk);
        result.setColor(QPalette::Disabled, QPalette::PlaceholderText, tokens.ink5);

        return result;
    }

    QString styleSheet(const Tokens &t)
    {
        QString qss = QString::fromUtf8(R"QSS(
/* Gutorrent — folha de estilo do protótipo (designs/gutorrent-nova-ui).
   Gerada por AppTheme::styleSheet(); cada {{marcador}} é trocado pelo valor
   de AppTheme::Tokens. Nada fora daqui define as cores da moldura. */

QMainWindow, QDialog { background: {{bg}}; }
QMainWindow::separator { background: {{lineSoft}}; width: 1px; height: 1px; }
QSplitter::handle { background: transparent; }
QSplitter::handle:horizontal { width: 0; }
QSplitter::handle:vertical { height: 0; }

/* ── Barra de menus nativa (oculta nesta casca) ─────────────────────────── */
QMenuBar { background: {{chrome}}; color: {{ink3}}; border: 0; padding: 2px 6px; }
QMenuBar::item { background: transparent; padding: 5px 9px; border-radius: 6px; }
QMenuBar::item:selected { background: {{hover}}; color: {{ink}}; }

QMenu { background: {{side}}; color: {{ink2}}; border: 1px solid {{line}}; padding: 6px; }
QMenu::item { background: transparent; padding: 6px 28px 6px 14px; border-radius: 6px; }
QMenu::item:selected { background: {{sel}}; color: {{ink}}; }
QMenu::item:disabled { color: {{ink5}}; }
QMenu::separator { height: 1px; background: {{lineSoft}}; margin: 6px 8px; }
QMenu::icon { padding-left: 6px; }

/* ── Topo: título, busca, tema e CTA ────────────────────────────────────── */
QWidget#designTopBar { background: {{chrome}}; border: 0; }
QLabel#designTitle { font-size: 24px; font-weight: 600; color: {{ink}}; }
QLabel#designSubtitle { font-size: 12px; color: {{ink4}}; }
QLineEdit#columnFilterEdit { background: {{hover}}; border: 1px solid {{line}}; border-radius: 9px;
    padding: 0 10px 0 12px; color: {{ink}}; font-size: 13px; min-height: 36px; max-height: 36px;
    selection-background-color: {{accent}}; selection-color: {{onAccent}}; }
QLineEdit#columnFilterEdit:focus { background: {{main}}; border-color: {{selLine}}; }
QToolButton#designIconButton { background: {{main}}; border: 1px solid {{line}}; border-radius: 9px;
    padding: 0; min-width: 36px; max-width: 36px; min-height: 36px; max-height: 36px; }
QToolButton#designIconButton:hover { background: {{hover}}; border-color: {{selLine}}; }
QToolButton#designIconButton:pressed { background: {{sel}}; }
QToolButton#designPrimary { background: {{ctaBg}}; border: 1px solid {{ctaBg}}; border-radius: 9px;
    color: {{ctaText}}; font-size: 13px; font-weight: 600; padding: 0 14px;
    min-height: 36px; max-height: 36px; }
QToolButton#designPrimary:hover { background: {{ctaHover}}; border-color: {{ctaHover}}; }
QToolButton#designPrimary:pressed { background: {{ctaHover}}; border-color: {{ctaHover}}; }
QToolButton#designPrimary::menu-indicator { image: none; width: 0; }
QToolButton#designGhost { background: transparent; border: 1px solid {{line}}; border-radius: 9px;
    color: {{ink3}}; font-size: 13px; padding: 0 13px; min-height: 36px; max-height: 36px; }
QToolButton#designGhost:hover { background: {{hover}}; color: {{ink}}; border-color: {{selLine}}; }
QToolButton#designIconButton::menu-indicator, QToolButton#designPrimary::menu-indicator,
QToolButton#designGhost::menu-indicator { image: none; width: 0; }

/* ── Estado vazio da lista ─────────────────────────────────────────────── */
QLabel#emptyTitle { font-size: 15px; font-weight: 600; color: {{ink}}; }
QLabel#emptyText { font-size: 12px; color: {{ink4}}; }

/* ── Faixa viva da sessão ───────────────────────────────────────────────── */
QWidget#designSessionBar { background: {{bar}}; border-top: 1px solid {{lineSoft}};
    border-bottom: 1px solid {{line}}; }
QLabel#sessionNumber { font-family: "Cascadia Mono", "Consolas", "DejaVu Sans Mono", monospace;
    font-size: 20px; font-weight: 500; color: {{ink}}; }
QLabel#sessionUnit { font-size: 11px; color: {{ink4}}; }
QLabel#sessionValue { font-family: "Cascadia Mono", "Consolas", "DejaVu Sans Mono", monospace;
    font-size: 12px; color: {{ink}}; }
QLabel#sessionText { font-size: 12px; color: {{ink3}}; }
QWidget#sessionSeparator { background: {{line}}; min-width: 1px; max-width: 1px; }

/* ── Filtros segmentados ────────────────────────────────────────────────── */
QWidget#designFilterBar { background: {{bg}}; }
QWidget#segmentBox { background: {{hover}}; border: 1px solid {{line}}; border-radius: 10px; }
QToolButton#segmentButton { background: transparent; border: 1px solid transparent; border-radius: 7px;
    color: {{ink3}}; font-size: 12px; font-weight: 500; padding: 0 11px;
    min-height: 28px; max-height: 28px; }
QToolButton#segmentButton:hover { color: {{ink}}; }
QToolButton#segmentButton:checked { background: {{main}}; border-color: {{line}}; color: {{ink}}; }
QToolButton#designLinkButton { background: transparent; border: 0; border-radius: 7px;
    color: {{ink3}}; font-size: 12px; padding: 0 8px; min-height: 30px; max-height: 30px; }
QToolButton#designLinkButton:hover { background: {{hover}}; color: {{ink}}; }

/* ── Sidebar ────────────────────────────────────────────────────────────── */
QWidget#designSidebar { background: {{side}}; border: 0; border-right: 1px solid {{line}}; }
QLabel#brandMark { background: {{accent}}; color: {{onAccent}}; border-radius: 8px;
    font-size: 14px; font-weight: 600; }
QLabel#brandName { font-size: 14px; font-weight: 600; color: {{ink}}; }
QLabel#brandSub { font-size: 11px; color: {{ink4}}; }
QLabel#navSection { font-size: 11px; color: {{ink4}}; }
QLabel#diskTitle { font-size: 11px; color: {{ink4}}; }
QLabel#diskValue { font-family: "Cascadia Mono", "Consolas", "DejaVu Sans Mono", monospace;
    font-size: 11px; color: {{ink}}; }
QLabel#diskSub { font-family: "Cascadia Mono", "Consolas", "DejaVu Sans Mono", monospace;
    font-size: 11px; color: {{ink4}}; }
QProgressBar#diskBar { background: {{track}}; border: 0; border-radius: 2px;
    min-height: 3px; max-height: 3px; }
QProgressBar#diskBar::chunk { background: {{accent}}; border-radius: 2px; }
QScrollArea#navScroll { background: transparent; border: 0; }
QScrollArea#navScroll > QWidget > QWidget { background: transparent; }
QScrollArea#navScroll QScrollBar:vertical { width: 6px; background: transparent; }
QScrollArea#navScroll QScrollBar::handle:vertical { background: {{line}}; border-radius: 3px;
    margin: 2px 1px; min-height: 24px; }
QScrollArea#navScroll QScrollBar::handle:vertical:hover { background: {{scroll}}; }

/* ── Lista de transferências ────────────────────────────────────────────── */
QWidget#listCard { background: {{main}}; border: 1px solid {{line}}; border-radius: 14px; }
QTreeView#transferList { background: transparent; border: 0; outline: 0;
    selection-background-color: {{sel}}; selection-color: {{ink}}; }
QTreeView#transferList::item { border: 0; }
QHeaderView { background: transparent; }
QHeaderView::section { background: {{main}}; color: {{ink4}}; border: 0;
    border-bottom: 1px solid {{line}}; padding: 0 8px; height: 36px;
    font-size: 11px; font-weight: 500; }
QWidget#listFooter { background: {{bg}}; }
QLabel#listFooterLabel { font-size: 12px; color: {{ink4}}; }

/* ── Abas, painel de propriedades, diálogos ─────────────────────────────── */
QTabWidget#mainTabs::pane { border: 0; background: {{bg}}; }
QTabWidget#mainTabs QTabBar { background: {{bg}}; }
QTabBar::tab { background: transparent; color: {{ink4}}; padding: 7px 14px; }
QTabBar::tab:selected { color: {{ink}}; }
QTabWidget::pane { border: 1px solid {{line}}; background: {{main}}; }

/* ── Controles genéricos ────────────────────────────────────────────────── */
QToolButton { background: transparent; border: 1px solid transparent; border-radius: 7px;
    padding: 6px 9px; color: {{ink3}}; }
QToolButton:hover { background: {{hover}}; border-color: {{line}}; color: {{ink}}; }
QToolButton:pressed { background: {{sel}}; border-color: {{selLine}}; color: {{ink}}; }
QToolButton:checked { background: {{sel}}; border-color: {{selLine}}; color: {{ink}}; }
QToolButton:disabled { color: {{ink5}}; }
QPushButton { background: {{main}}; border: 1px solid {{line}}; border-radius: 9px;
    padding: 6px 14px; color: {{ink2}}; }
QPushButton:hover { background: {{hover}}; border-color: {{selLine}}; }
QPushButton:pressed { background: {{sel}}; }
QPushButton:default { background: {{ctaBg}}; border-color: {{ctaBg}}; color: {{ctaText}}; }
QLineEdit, QSpinBox, QComboBox { background: {{main}}; border: 1px solid {{line}};
    border-radius: 8px; padding: 4px 8px; color: {{ink}}; }
QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border-color: {{selLine}}; }
QCheckBox { color: {{ink2}}; }
QGroupBox { color: {{ink2}}; border: 1px solid {{line}}; border-radius: 10px;
    margin-top: 10px; padding-top: 6px; }
QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; color: {{ink4}}; }

/* ── Barras de rolagem ──────────────────────────────────────────────────── */
QScrollBar:vertical { background: transparent; width: 12px; margin: 0; }
QScrollBar::handle:vertical { background: {{scroll}}; min-height: 28px;
    border-radius: 4px; margin: 2px 3px; }
QScrollBar::handle:vertical:hover { background: {{scrollHover}}; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 0; }
QScrollBar::handle:horizontal { background: {{scroll}}; min-width: 28px;
    border-radius: 4px; margin: 3px 2px; }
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
        replaceToken(qss, "accentSoft", t.accentSoft);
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
