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

#include <QColor>
#include <QFont>
#include <QPalette>
#include <QString>

class QApplication;

// ─────────────────────────────────────────────────────────────────────────────
// AppTheme — camada de design da interface gráfica.
//
// PROTÓTIPO (fonte da verdade visual):
//   designs/gutorrent-nova-ui/project/Main.dc.html      (claro)
//   designs/gutorrent-nova-ui/project/Desktop-Escuro.dc.html (escuro)
//   (canvas aprovado; tokens em :root naqueles arquivos)
//
// Cada campo de `Tokens` corresponde 1:1 a uma variável CSS do protótipo:
//   bg        -> --bg          chrome   -> --chrome     bar      -> --bar
//   side      -> --side        main     -> --main       thead    -> --thead
//   line      -> --line        lineSoft -> --line-soft  rowLine  -> --row-line
//   hover     -> --hover       sel      -> --sel        selLine  -> --sel-line
//   ink       -> --ink         ink2..4  -> --ink-2..4   ink5     -> --ink-5
//   accent    -> --blue        accentText -> --blue-text
//   success   -> --green       warning  -> --amber      danger   -> --red
//   track     -> (--track, derivado do protótipo)       alternate -> (zebra sutil)
//   scroll/scrollHover -> (scrollbar do protótipo)
//
// DOIS MODOS, TRÊS ESCOLHAS
//   O par de tokens é completo: `tokens(true)` = protótipo escuro,
//   `tokens(false)` = modo claro (o padrão). A escolha do usuário tem três
//   modos, em Opções ▸ Comportamento ▸ Esquema de cores:
//
//     Claro   (padrão) ... tokens(false)
//     Escuro  ........... tokens(true)
//     Sistema ........... segue a preferência do computador
//
//   O modo "Sistema" lê QStyleHints::colorScheme() (Qt >= 6.5) e, onde a
//   plataforma não responde (alguns desktops Linux), cai na luminosidade da
//   paleta do sistema (no Windows, também o registro). Em Qt >= 6.8 a escolha
//   também é repassada ao Qt (QStyleHints::setColorScheme), para que barras de
//   título e diálogos nativos acompanhem. Em Qt 6.6/6.7 o aplicativo pinta
//   tudo sozinho (paleta + folha de estilo) e os três modos continuam
//   funcionando.
//
//   A troca é aplicada no próximo início, de propósito: recarregar paleta,
//   folha e ícones em quente deixaria ícones com a variante errada.
//
// MUDANÇAS RASTREÁVEIS (todas apontam para este arquivo):
//   1. src/gui/apptheme.h/.cpp
//        Tokens (claro + escuro), paleta e folha de estilo (novo). Nada mais
//        define cores da moldura da janela: mudar aqui muda a interface toda.
//   2. src/gui/uithememanager.h/.cpp
//        Aplica o tema quando NÃO há tema de UI customizado; resolve os três
//        modos (padrão: claro); reage à troca de esquema de cor do sistema.
//   3. src/gui/transferlistwidget.cpp
//        objectName "transferList" (ancora as regras QSS da lista).
//   4. src/gui/transferlistdelegate.cpp
//        Altura de linha (46 px) e cor da barra de progresso por estado.
//   5. src/gui/progressbarpainter.cpp/.h
//        Barra fina (6 px) + porcentagem em fonte monoespaçada, como no
//        protótipo; temas customizados continuam usando o caminho antigo.
//   6. src/gui/mainwindow.cpp
//        objectNames das abas e do filtro, propriedade "primary" do botão
//        "Adicionar torrent" e ícone claro fixo nesse botão (o CTA é azul nos
//        dois modos).
//   7. src/gui/statusbar.cpp
//        objectNames e tipografia numérica das velocidades.
//   8. src/gui/optionsdialog.cpp
//        O seletor de esquema de cores passa a existir sempre (antes só em
//        Qt >= 6.8) e lista Claro ▸ Escuro ▸ Sistema.
//
// DESVIOS CONSCIENTES EM RELAÇÃO AO PROTÓTIPO (documentados para revisão):
//   - O CTA primário é o azul de acento, não o branco do protótipo: a barra de
//     ferramentas do qBittorrent é "somente ícones" e um botão branco deixaria
//     o ícone claro invisível. O azul vale nos dois modos e o ícone usa sempre
//     a variante clara.
//   - IBM Plex Sans/Mono não é empacotada (cobertura CJK/árabe incompleta e
//     +1 MB de recursos): a interface usa a fonte do sistema; somente números
//     (velocidades e porcentagem) usam a fonte monoespaçada do sistema.
//   - A "faixa de telemetria" do protótipo vive na barra de status existente,
//     que já exibe as velocidades de download/upload.
//   - Não há equivalente para o rodapé "Sessão" da barra lateral.
//   - O tema é paleta + folha de estilo, sem forçar um QStyle: no Windows o
//     padrão do qBittorrent já é Fusion (totalmente dirigido pela paleta); nos
//     demais sistemas o estilo escolhido pelo usuário é preservado.
// ─────────────────────────────────────────────────────────────────────────────

namespace AppTheme
{
    struct Tokens
    {
        // Superfícies
        QColor bg;          // fundo da janela
        QColor chrome;      // barra de menus / barra de status
        QColor bar;         // barra de ferramentas
        QColor side;        // barra lateral / janelas de diálogo
        QColor main;        // lista de transferências
        QColor thead;       // cabeçalho da lista

        // Traços
        QColor line;
        QColor lineSoft;
        QColor rowLine;

        // Estados de interação
        QColor hover;
        QColor sel;
        QColor selLine;

        // Texto
        QColor ink;         // texto primário / branco do projeto
        QColor ink2;
        QColor ink3;
        QColor ink4;
        QColor ink5;

        // Acentos
        QColor accent;
        QColor accentText;
        QColor accentSoft;
        QColor onAccent;
        QColor ctaBg;
        QColor ctaText;
        QColor ctaHover;

        // Semântica
        QColor success;
        QColor warning;
        QColor danger;
        QColor progressMuted;

        // Detalhes
        QColor track;
        QColor alternate;
        QColor scroll;
        QColor scrollHover;

        // Métricas
        int rowHeight;
        int radius;
    };

    // Tokens do modo escuro (protótipo) e do modo claro (padrão).
    Tokens tokens(bool dark);

    // true quando a paleta em vigor é escura. Reflete o resultado de `apply`,
    // então pintores que leem tokens (barra de progresso) acompanham o modo.
    bool isDark();

    QPalette palette(const Tokens &tokens, const QPalette &basePalette);

    QString styleSheet(const Tokens &tokens);

    // Fonte numérica (monoespaçada) usada em velocidades e porcentagens.
    QFont numericFont();

    // Aplica paleta + folha de estilo na aplicação, no modo pedido.
    void apply(QApplication *app, bool dark);
}
