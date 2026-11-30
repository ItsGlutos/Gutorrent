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

#pragma once

#include <functional>

#include <QAbstractButton>
#include <QHash>
#include <QPair>
#include <QPixmap>
#include <QStyledItemDelegate>
#include <QWidget>

#include "base/torrentfilter.h"

class QButtonGroup;
class QLabel;
class QProgressBar;
class QToolButton;
class QVBoxLayout;

// ─────────────────────────────────────────────────────────────────────────────
// DesignShell — a casca do protótipo (designs/gutorrent-nova-ui).
//
// A janela não é o qBittorrent repintado: é a composição do protótipo.
//   · sidebar de 252 px: marca, seções (Biblioteca, Categorias, Tags,
//     Ferramentas) com contadores e o bloco de armazenamento no pé;
//   · topo: título, contagem, busca, alternador de tema e o CTA;
//   · faixa viva de 56 px: download, upload, ativos e "Pausar tudo";
//   · filtros segmentados de 48 px;
//   · lista em cartão, com a linha pintada por TransferRowDelegate.
//
// As QActions originais continuam donas do estado (menus, atalhos, idiomas);
// um tema de UI customizado mantém a interface nativa intacta.
// ─────────────────────────────────────────────────────────────────────────────

// Ícones desenhados no mesmo traço do protótipo (16 px, 1.6).
enum class DesignGlyph
{
    Folder,
    Download,
    Upload,
    Check,
    Pause,
    Play,
    Search,
    Rss,
    Sliders,
    Warning,
    File,
    Menu,
    Plus,
    Sun,
    Moon
};

QPixmap designGlyph(DesignGlyph glyph, const QColor &color, int size = 16);

// Linha de navegação da sidebar: ícone, rótulo e contador à direita.
class DesignNavRow final : public QAbstractButton
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DesignNavRow)

public:
    DesignNavRow(DesignGlyph glyph, QString label, QWidget *parent = nullptr);

    void setCount(int count);
    void setGlyph(DesignGlyph glyph);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    DesignGlyph m_glyph;
    QString m_label;
    int m_count = -1;
    bool m_hovered = false;
};

class DesignSidebar final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DesignSidebar)

public:
    explicit DesignSidebar(QWidget *parent = nullptr);

    void setStatusCount(TorrentFilter::Status status, int count);
    void setCategories(const QList<QPair<QString, int>> &categories);
    void setTags(const QList<QPair<QString, int>> &tags);
    void setActiveStatus(int status);
    void setStorage(qint64 freeBytes, qint64 totalBytes);

signals:
    void statusSelected(int status);
    void categorySelected(const QString &category);
    void tagSelected(const QString &tag);
    void toolSelected(int index);

private:
    void rebuildRows(QVBoxLayout *layout, QList<DesignNavRow *> &rows
            , QButtonGroup *&group, const QList<QPair<QString, int>> &items, const QString &kind);
    QWidget *createSection(const QString &title, QVBoxLayout *&layout);

    QVBoxLayout *m_statusLayout = nullptr;
    QVBoxLayout *m_categoryLayout = nullptr;
    QVBoxLayout *m_tagLayout = nullptr;
    QWidget *m_categorySection = nullptr;
    QWidget *m_tagSection = nullptr;
    QHash<int, DesignNavRow *> m_statusRows;
    QList<DesignNavRow *> m_categoryRows;
    QList<DesignNavRow *> m_tagRows;
    QButtonGroup *m_categoryGroup = nullptr;
    QButtonGroup *m_tagGroup = nullptr;
    QList<QPair<QString, int>> m_lastCategories;
    QList<QPair<QString, int>> m_lastTags;
    QLabel *m_diskValue = nullptr;
    QLabel *m_diskSub = nullptr;
    QProgressBar *m_diskBar = nullptr;
};

class DesignTopBar final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DesignTopBar)

public:
    explicit DesignTopBar(QWidget *parent = nullptr);

    void setTitle(const QString &title);
    void setSubtitle(const QString &subtitle);
    void setSearchWidget(QWidget *search);
    void refreshTheme();

    QToolButton *themeButton() const { return m_themeButton; }
    QToolButton *menuButton() const { return m_menuButton; }
    QToolButton *primaryButton() const { return m_primaryButton; }

private:
    QLabel *m_title = nullptr;
    QLabel *m_subtitle = nullptr;
    QWidget *m_searchHost = nullptr;
    QToolButton *m_themeButton = nullptr;
    QToolButton *m_menuButton = nullptr;
    QToolButton *m_primaryButton = nullptr;
};

class DesignSessionBar final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DesignSessionBar)

public:
    explicit DesignSessionBar(QWidget *parent = nullptr);

    void setRates(qint64 downloadRate, qint64 uploadRate);
    void setActiveCount(int count);
    void refreshTheme();
    QToolButton *pauseButton() const { return m_pauseButton; }

private:
    QLabel *m_download = nullptr;
    QLabel *m_downloadUnit = nullptr;
    QLabel *m_upload = nullptr;
    QLabel *m_uploadUnit = nullptr;
    QLabel *m_active = nullptr;
    QLabel *m_downloadIcon = nullptr;
    QLabel *m_uploadIcon = nullptr;
    QToolButton *m_pauseButton = nullptr;
};

class DesignFilterBar final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DesignFilterBar)

public:
    explicit DesignFilterBar(QWidget *parent = nullptr);

    void setActiveStatus(int status);
    QToolButton *sortButton() const { return m_sortButton; }

signals:
    void statusSelected(int status);

private:
    QList<QToolButton *> m_buttons;
    QToolButton *m_sortButton = nullptr;
};

// Pinta a linha inteira da lista: ícone, nome + meta, progresso em peças,
// velocidades, estado e a ação de pausar/retomar.
class TransferRowDelegate final : public QStyledItemDelegate
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TransferRowDelegate)

public:
    explicit TransferRowDelegate(QObject *parent);

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    bool editorEvent(QEvent *event, QAbstractItemModel *model
            , const QStyleOptionViewItem &option, const QModelIndex &index) override;

signals:
    void actionClicked(const QModelIndex &index);
};
