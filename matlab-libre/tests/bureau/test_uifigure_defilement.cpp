// test_uifigure_defilement.cpp — « Scrollable » et « scroll » au bureau, sans
// ecran : les barres, la molette, ce qui depasse, et les composants qui
// defilent d'eux-memes.
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QWheelEvent>

#include "BancUifigure.h"
#include "TableauApp.h"
#include "Theme.h"
#include "WidgetsApp.h"

namespace {

QScrollBar* barre(QWidget* w, Qt::Orientation sens) {
    for (auto* b : w->findChildren<QScrollBar*>(QString(), Qt::FindDirectChildrenOnly))
        if (b->orientation() == sens && !b->isHidden()) return b;
    return nullptr;
}

// Tourne la molette au-dessus de W, comme la main : vers le bas si CRANS < 0.
// Qt ne fait remonter vers les parents que les gestes venus de l'ecran : on
// remonte ici comme lui, jusqu'a celui qui le prend.
void molette(QWidget* w, int crans, QPoint tourne = QPoint()) {
    if (tourne.isNull()) tourne = QPoint(0, 120 * crans);
    const QPoint milieu = w->rect().center();
    for (QWidget* p = w; p; p = p->parentWidget()) {
        QWheelEvent e(QPointF(w->mapTo(p, milieu)), w->mapToGlobal(QPointF(milieu)), QPoint(),
                      tourne, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase,
                      false);
        QApplication::sendEvent(p, &e);
        if (e.isAccepted() || p->isWindow()) return;
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("--- defilement au bureau ---\n");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    theme::appliquer();
    Banc b;
    if (!b.pret()) return 1;

    // La fenetre, un panneau et une grille.
    b.envoyer("f = uifigure('Name', 'Defile', 'Position', [100 100 500 300], "
              "'Scrollable', 'on');"
              "h = uilabel(f, 'Text', 'Tout en haut', 'Tag', 'haut', 'Position', [20 440 120 22]);"
              "z = uibutton(f, 'Text', 'En bas', 'Tag', 'bas', 'Position', [20 10 100 22]);"
              "p = uipanel(f, 'Title', 'Panneau', 'Tag', 'p', 'Position', [20 250 200 135], "
              "'Scrollable', 'on');"
              "for k = 1:8, uibutton(p, 'Text', sprintf('Bouton %d', k), 'Tag', "
              "sprintf('b%d', k), 'Position', [10 30*k-25 220 24]); end;"
              "q = uipanel(f, 'Tag', 'q', 'Position', [240 250 220 180]);"
              "g = uigridlayout(q, 'Tag', 'g', 'Scrollable', 'on', "
              "'ColumnWidth', {'1x'}, 'RowHeight', repmat({40}, 1, 6));"
              "for k = 1:6, uieditfield(g, 'Tag', sprintf('c%d', k), "
              "'Value', sprintf('Champ %d', k)); end; disp('<pret>')");
    b.verifier(b.ecrit("\n<pret>", 30000) &&
                   Banc::attendre([&] { return Banc::widget(b.fenetre("Defile"), "c6"); }, 30000),
               "la fenetre s'ouvre");
    FenetreFigure* f = b.fenetre("Defile");
    QWidget *haut = Banc::widget(f, "haut"), *bas = Banc::widget(f, "bas"),
            *p = Banc::widget(f, "p"), *g = Banc::widget(f, "g");
    if (!haut || !bas || !p || !g) return 1;
    QWidget* hote = haut->parentWidget();
    QScrollBar* v = barre(hote, Qt::Vertical);
    b.verifier(v && v->value() == 0 && !barre(hote, Qt::Horizontal), "une barre, a droite");
    if (!v) return 1;
    b.verifier(haut->y() == 0 && bas->y() > hote->height() - 5, "on commence tout en haut");
    b.verifier(v->maximum() == 462 - hote->height(), "elle va jusqu'au bas de la fenetre");
    b.capturer(f, "defilement-haut");

    v->setValue(v->maximum());
    b.verifier(bas->geometry().bottom() == hote->height() - 11 && haut->y() < 0,
               "la tirer amene le bas");
    b.envoyer("fprintf('<vu %d %d>\\n', isInScrollView(f, z), isInScrollView(f, h));");
    b.verifier(b.ecrit("\n<vu 1 0>"), "et le programme le sait");
    b.envoyer("z.Text = 'Change';");
    Banc::attendre([&] { return qobject_cast<QPushButton*>(bas)->text() == "Change"; });
    b.verifier(v->value() == v->maximum(), "une ecriture du programme n'y touche pas");
    b.envoyer("scroll(f, 'top')");
    b.verifier(Banc::attendre([&] { return v->value() == 0 && haut->y() == 0; }),
               "scroll la ramene en haut");
    molette(hote, -1);
    b.verifier(v->value() == 60, "la molette aussi la bouge");
    molette(hote, 0, QPoint(-2, -40));
    b.verifier(v->value() == 80, "un pave tactile qui tremble aussi");
    for (int k = 0; k < 4; ++k) molette(hote, 0, QPoint(0, -1));
    b.verifier(v->value() == 82, "et ses plus petits pas s'ajoutent");
    b.envoyer("scroll(f, 'top')");
    Banc::attendre([&] { return v->value() == 0; });

    // Le panneau : ce qui depasse ne couvre ni son titre ni ses barres.
    QScrollBar *pv = barre(p, Qt::Vertical), *ph = barre(p, Qt::Horizontal);
    b.verifier(pv && ph && pv->value() == 0, "un panneau a ses deux barres");
    if (!pv || !ph) return 1;
    QWidget *b8 = Banc::widget(f, "b8"), *b1 = Banc::widget(f, "b1");
    pv->setValue(12);
    b.verifier(b8->geometry().y() < pv->y() && p->childAt(QPoint(100, pv->y() - 2)) != b8 &&
                   p->childAt(QPoint(100, pv->y() + 2)) == b8,
               "un bouton a demi sorti se coupe au bord");
    b.verifier(p->childAt(pv->geometry().center()) == pv &&
                   p->childAt(ph->geometry().center()) == ph,
               "les barres restent dessus");
    b.envoyer("scroll(p, findall(p, 'Tag', 'b1'))");
    b.verifier(Banc::attendre([&] {
                   return !b1->visibleRegion().isEmpty() && b1->geometry().bottom() < ph->y();
               }), "scroll montre un composant");
    pv->setValue(pv->maximum() - 5);
    molette(b1, -1);
    b.verifier(pv->value() == pv->maximum() && v->value() == 0,
               "la molette fait defiler le panneau qu'elle survole");
    molette(b1, -1);
    b.verifier(v->value() == 60, "et au bout, la fenetre");
    b.envoyer("scroll(f, 'top')");
    Banc::attendre([&] { return v->value() == 0; });

    // La grille : la barre prend sa place sur la colonne elastique.
    QScrollBar* gv = barre(g, Qt::Vertical);
    QWidget *c1 = Banc::widget(f, "c1"), *c6 = Banc::widget(f, "c6");
    b.verifier(gv && !barre(g, Qt::Horizontal) && c1->geometry().right() < gv->x() - 5 &&
                   c1->y() == 10,
               "une grille, en haut, a cote de sa barre");
    b.envoyer("scroll(g, 'bottom')");
    b.verifier(Banc::attendre([&] {
                   return c6->geometry().bottom() == g->height() - 11 &&
                          !c6->visibleRegion().isEmpty() && c1->visibleRegion().isEmpty();
               }), "scroll en montre la derniere rangee");
    b.capturer(f, "defilement");
    b.envoyer("f.Scrollable = 'off'; p.Scrollable = 'off';");
    b.verifier(Banc::attendre([&] {
                   return !barre(hote, Qt::Vertical) && !barre(p, Qt::Vertical) &&
                          b1->mask().isEmpty();
               }), "Scrollable 'off' retire les barres");

    // Les composants qui defilent d'eux-memes.
    b.envoyer("k = uifigure('Name', 'Listes', 'Position', [100 100 500 260]);"
              "x = uitextarea(k, 'Tag', 'x', 'Position', [10 10 100 60], "
              "'Value', repmat({'une ligne'}, 40, 1));"
              "l = uilistbox(k, 'Tag', 'l', 'Position', [120 10 100 80], "
              "'Items', arrayfun(@(i) sprintf('mot %d', i), 1:40, 'UniformOutput', false));"
              "a = uitree(k, 'Tag', 'a', 'Position', [230 10 100 80]);"
              "for i = 1:30, n(i) = uitreenode(a, 'Text', sprintf('noeud %d', i)); end;"
              "m = uitreenode(n(1), 'Text', 'cache');"
              "t = uitable(k, 'Tag', 't', 'Position', [10 110 300 140], 'Data', magic(30));"
              "scroll(x, 'bottom'); scroll(l, 'mot 30'); scroll(a, n(20)); "
              "scroll(t, 'cell', [25 20]); disp('<listes>')");
    b.ecrit("\n<listes>", 30000);
    Banc::attendre([&] { return Banc::widget(b.fenetre("Listes"), "t"); }, 30000);
    FenetreFigure* k = b.fenetre("Listes");
    auto* x = qobject_cast<QPlainTextEdit*>(Banc::widget(k, "x"));
    auto* l = qobject_cast<QListWidget*>(Banc::widget(k, "l"));
    auto* a = qobject_cast<ArbreApp*>(Banc::widget(k, "a"));
    auto* t = qobject_cast<TableauApp*>(Banc::widget(k, "t"));
    if (!x || !l || !a || !t) return 1;
    auto vu = [](QAbstractItemView* w, const QRect& r) {
        return !r.isEmpty() && w->viewport()->rect().contains(r.center());
    };
    b.verifier(Banc::attendre([&] {
                   return x->verticalScrollBar()->maximum() > 0 &&
                          x->verticalScrollBar()->value() == x->verticalScrollBar()->maximum();
               }), "un texte va a sa fin");
    b.verifier(Banc::attendre([&] { return vu(l, l->visualItemRect(l->item(29))); }),
               "une liste montre un element");
    auto noeud = [&](const char* texte) {
        const auto lignes = a->findItems(texte, Qt::MatchExactly | Qt::MatchRecursive);
        return lignes.isEmpty() ? QRect() : a->visualItemRect(lignes[0]);
    };
    b.verifier(Banc::attendre([&] { return vu(a, noeud("noeud 20")); }),
               "un arbre montre un noeud");
    b.verifier(Banc::attendre([&] { return vu(t, t->visualRect(t->model()->index(24, 19))); }),
               "un tableau montre une case");
    b.envoyer("scroll(t, 'row', 1); scroll(a, m); scroll(l, 'top');");
    b.verifier(Banc::attendre([&] {
                   return t->rowAt(2) == 0 && l->verticalScrollBar()->value() == 0;
               }) && t->columnAt(2) > 5,
               "une ligne ne bouge pas les colonnes");
    b.verifier(!a->ligne(0) && !a->topLevelItem(0)->isExpanded(),
               "un noeud replie ne deplie rien");
    b.envoyer("scroll(t, 'left'); scroll(t, 'bottom');");
    b.verifier(Banc::attendre([&] {
                   return t->columnAt(2) == 0 &&
                          vu(t, t->visualRect(t->model()->index(29, 0)));
               }), "un tableau va a ses bords");
    return b.conclure("defilement");
}
