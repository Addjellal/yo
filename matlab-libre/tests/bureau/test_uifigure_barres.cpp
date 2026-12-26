// test_uifigure_barres.cpp — « uitoolbar » et ses outils au bureau, sans
// ecran : leur place, leurs images, leurs clics.
#include <QAction>
#include <QContextMenuEvent>
#include <QFile>
#include <QImage>
#include <QMenu>
#include <QScrollBar>
#include <QToolBar>
#include <QToolButton>

#include "BancUifigure.h"
#include "BarresFigure.h"
#include "MenusFigure.h"
#include "Theme.h"

namespace {

// Le bouton d'un outil, par son Tag.
QToolButton* outil(FenetreFigure* f, const char* etiquette) {
    if (f)
        for (QToolButton* b : f->findChildren<QToolButton*>())
            if (b->property("etiquette").toString() == QLatin1String(etiquette)) return b;
    return nullptr;
}

QToolBar* barreDe(QToolButton* b) { return qobject_cast<QToolBar*>(b->parentWidget()); }

QColor couleurIcone(QToolButton* b, int x, int y) {
    const QImage i = b->icon().pixmap(QSize(16, 16), 1.0).toImage();
    return i.pixelColor(x * i.width() / 16, y * i.height() / 16);
}

}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("--- uitoolbar au bureau ---\n");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    theme::appliquer();
    Banc b;
    if (!b.pret()) return 1;

    b.envoyer("f = uifigure('Name', 'Barres', 'Position', [200 200 420 300]);"
              "bleu = cat(3, zeros(16), zeros(16), ones(16));"
              "grande = zeros(48, 48, 3); grande(17:32, 17:32, 1) = 1;"
              "u = uitoolbar(f);"
              "p = uipushtool(u, 'Tag', 'p', 'Tooltip', 'Pousser', "
              "'ClickedCallback', @(s, e) fprintf('<pousse>\\n'));"
              "t = uitoggletool(u, 'Tag', 't', 'Icon', bleu, 'Separator', 'on', "
              "'OnCallback', @(s, e) fprintf('<enfonce>\\n'), "
              "'OffCallback', @(s, e) fprintf('<releve>\\n'));"
              "c = uitoggletool(u, 'Tag', 'c', 'CData', grande, 'State', 'on');"
              "g = uipushtool(u, 'Tag', 'g', 'Icon', grande, 'Enable', 'off', 'Tooltip', 'Non');");
    b.verifier(Banc::attendre([&] { return outil(b.fenetre("Barres"), "g"); }, 30000),
               "la fenetre s'ouvre avec sa barre");
    FenetreFigure* f = b.fenetre("Barres");
    QToolButton *p = outil(f, "p"), *t = outil(f, "t"), *c = outil(f, "c"), *g = outil(f, "g");
    if (!p || !t || !c || !g) return 1;
    b.verifier(Banc::attendre([&] { return f->vue()->size() == QSize(420, 300); }),
               "la barre se prend hors de Position");
    b.verifier(p->x() < t->x() && t->x() < c->x() && c->x() < g->x(),
               "les outils vont de gauche a droite");
    b.verifier(t->x() - p->geometry().right() > c->x() - t->geometry().right(),
               "Separator les ecarte d'un trait");
    b.verifier(couleurIcone(t, 8, 8) == QColor(Qt::blue), "Icon se montre");
    b.verifier(couleurIcone(c, 1, 1) == QColor(Qt::red), "CData se coupe en son centre");
    const QImage reduite = BarresFigure::image([] {
        matlibre::Controle k;
        auto rouge = std::make_shared<matlibre::PixelsApp>();
        rouge->largeur = rouge->hauteur = 48;
        rouge->rvba.assign(4 * 48 * 48, 0);
        for (int i = 0; i < 48 * 48; ++i) {
            const bool dedans = i / 48 >= 16 && i / 48 < 32 && i % 48 >= 16 && i % 48 < 32;
            rouge->rvba[4 * i] = dedans ? 255 : 0;
            rouge->rvba[4 * i + 3] = 255;
        }
        k.app.pixels = rouge;
        k.app.miseEchelle = "scaledown";
        return k;
    }()).toImage();
    b.verifier(reduite.pixelColor(2, 2) == QColor(Qt::black) &&
                   reduite.pixelColor(16, 16) == QColor(Qt::red),
               "Icon se reduit pour tenir");
    b.verifier(p->toolTip() == "Pousser" && g->toolTip().isEmpty() && !g->isEnabled(),
               "la bulle d'un outil grise ne se montre pas");
    const auto bord = [](QToolButton* w) { return w->grab().toImage().pixelColor(3, 3); };
    b.verifier(c->isChecked() && !t->isChecked() && bord(c) != bord(t),
               "State dit lequel est enfonce, et cela se voit");
    Banc::capturer(f, "barres");

    // --- les clics ----------------------------------------------------------------
    Banc::cliquer(p, QPointF(8, 8));
    b.verifier(b.ecrit("<pousse>"), "un clic lance ClickedCallback");
    Banc::cliquer(t, QPointF(8, 8));
    b.verifier(b.ecrit("<enfonce>") && t->isChecked(), "un clic enfonce, et lance OnCallback");
    Banc::cliquer(t, QPointF(8, 8));
    b.verifier(b.ecrit("<releve>") && !t->isChecked(), "un autre releve, et lance OffCallback");

    // Un clic en route pendant qu'un rappel ecrit dans l'outil : la fenetre et
    // State finissent d'accord.
    b.envoyer("p.ClickedCallback = @(s, e) evalin('base', ['fprintf(''<attend>\\n''); ' "
              "'while ~isfile(''clic.txt''), end; t.Tooltip = ''Neuf'';']);"
              "t.ClickedCallback = @(s, e) fprintf('<etat %s>\\n', char(s.State));");
    Banc::attendre([&] { return b.libre(); });
    Banc::cliquer(p, QPointF(8, 8));
    b.verifier(b.ecrit("<attend>"), "un rappel est en cours");
    Banc::cliquer(t, QPointF(8, 8));
    QFile signal("clic.txt");
    b.verifier(signal.open(QIODevice::WriteOnly), "le clic est en route");
    signal.close();
    b.verifier(b.ecrit("<etat on>") &&
                   Banc::attendre([&] { return b.libre() && t->toolTip() == "Neuf" &&
                                               t->isChecked(); }),
               "un clic en route se garde, et se voit");
    b.envoyer("t.State = 'off'; p.ClickedCallback = ''; t.ClickedCallback = '';");
    b.verifier(Banc::attendre([&] { return !t->isChecked(); }), "State 'off' le releve");

    // --- le programme -------------------------------------------------------------
    b.envoyer("t.State = 'on'; u.Children = flipud(u.Children);");
    b.verifier(Banc::attendre([&] {
                   p = outil(f, "p");
                   t = outil(f, "t");
                   return p && t && p->x() > t->x() && t->isChecked();
               }),
               "Children range les outils autrement");
    b.envoyer("m = uicontextmenu(f); uimenu(m, 'Text', 'Un'); p.ContextMenu = m;");
    b.verifier(Banc::attendre([&] { return !f->menus()->findChildren<QObject*>().isEmpty() ||
                                           !f->vue()->findChildren<QMenu*>().isEmpty(); }),
               "un menu contextuel existe");
    p = outil(f, "p");
    QContextMenuEvent droit(QContextMenuEvent::Mouse, QPoint(8, 8), p->mapToGlobal(QPoint(8, 8)));
    QCoreApplication::sendEvent(p, &droit);
    const auto ouvert = [&] {
        for (QMenu* m : f->vue()->findChildren<QMenu*>())
            if (m->isVisible()) return m;
        return (QMenu*)nullptr;
    };
    b.verifier(Banc::attendre([&] { return ouvert() != nullptr; }),
               "un clic droit sur un outil ouvre son ContextMenu");
    if (QMenu* m = ouvert()) m->close();
    // La figure defile : le menu s'ouvre toujours sous la barre.
    b.envoyer("f.Scrollable = 'on'; "
              "uilabel(f, 'Tag', 'loin', 'Text', 'Loin', 'Position', [20 700 100 22]);");
    const auto glisse = [&]() -> QScrollBar* {
        for (auto* s : f->vue()->findChildren<QScrollBar*>())
            if (s->orientation() == Qt::Vertical && !s->isHidden()) return s;
        return nullptr;
    };
    b.verifier(Banc::attendre([&] { return glisse() && glisse()->maximum() > 300; }),
               "la figure defile");
    for (const bool fond : {false, true}) {
        if (QScrollBar* s = glisse()) s->setValue(fond ? s->maximum() : 0);
        p = outil(f, "p");
        const QPoint ici = p->mapToGlobal(QPoint(8, 8));
        QContextMenuEvent encore(QContextMenuEvent::Mouse, QPoint(8, 8), ici);
        QCoreApplication::sendEvent(p, &encore);
        const bool vu = Banc::attendre([&] { return ouvert() != nullptr; });
        const QPoint haut = f->vue()->mapToGlobal(QPoint(0, 0));
        b.verifier(vu && std::abs(ouvert()->y() - haut.y()) <= 2 &&
                       std::abs(ouvert()->x() - ici.x()) <= 2,
                   fond ? "le menu d'un outil s'ouvre sous lui, la figure en bas"
                        : "le menu d'un outil s'ouvre sous lui, la figure en haut");
        if (QMenu* m = ouvert()) m->close();
        Banc::attendre([&] { return !ouvert(); });
    }
    b.envoyer("f.Scrollable = 'off'; delete(findobj(f, 'Tag', 'loin'));");
    b.verifier(Banc::attendre([&] { return !glisse(); }), "elle ne defile plus");
    b.envoyer("v = uitoolbar(f, 'BackgroundColor', 'red'); q = uipushtool(v, 'Tag', 'q');");
    b.verifier(Banc::attendre([&] {
                   QToolButton* q = outil(f, "q");
                   return q && barreDe(q)->y() > barreDe(outil(f, "p"))->y() &&
                          f->vue()->size() == QSize(420, 300);
               }),
               "une seconde barre va dessous, et la zone de dessin garde sa taille");
    Banc::capturer(f, "barres_deux");
    b.envoyer("u.Visible = 'off'; delete(v); f.Position(3:4)");
    b.verifier(Banc::attendre([&] { return f->barres()->hauteur() == 0 && !outil(f, "q"); }),
               "une barre se cache, une autre s'en va");
    b.verifier(Banc::attendre([&] { return f->vue()->size() == QSize(420, 300); }),
               "la zone de dessin garde sa taille");

    // --- une figure ordinaire --------------------------------------------------------
    b.envoyer("h = figure('Name', 'Ordinaire', 'NumberTitle', 'off'); "
              "w = uitoolbar(h); uipushtool(w, 'Tag', 'w', 'ClickedCallback', "
              "@(s, e) fprintf('<ordinaire>\\n'));");
    b.verifier(Banc::attendre([&] { return outil(b.fenetre("Ordinaire"), "w"); }),
               "une figure ordinaire a sa barre aussi");
    FenetreFigure* h = b.fenetre("Ordinaire");
    QToolButton* w = outil(h, "w");
    if (!w) return 1;
    auto* office = h->findChild<QToolBar*>("outilsFigure");
    b.verifier(Banc::attendre([&] { return office && barreDe(w)->y() > office->y(); }),
               "sous celle d'office");
    Banc::capturer(h, "barres_figure");
    Banc::cliquer(w, QPointF(8, 8));
    b.verifier(b.ecrit("<ordinaire>"), "et son outil repond");
    b.envoyer("close(f); close(h);");
    b.verifier(Banc::attendre([&] {
                   return !b.fenetre("Barres") && !b.fenetre("Ordinaire");
               }),
               "les fenetres se ferment");
    return b.conclure("uitoolbar au bureau");
}
