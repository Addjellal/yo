// test_uifigure_styles.cpp — « uistyle » au bureau, sans ecran : les couleurs,
// la police, le cote, le TeX, le HTML et les icones, dans un tableau, un
// arbre, une liste et une liste deroulante.
#include <QComboBox>
#include <QImage>
#include <QListWidget>

#include "BancUifigure.h"
#include "PinceauStyle.h"
#include "TableauApp.h"
#include "Theme.h"
#include "WidgetsApp.h"

namespace {

// Combien de points de ZONE ont a peu pres cette couleur.
int points(QWidget* w, const QRect& zone, const QColor& c) {
    const QImage image = w->grab(zone).toImage();
    int n = 0;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x) {
            const QColor p = image.pixelColor(x, y);
            if (std::abs(p.red() - c.red()) + std::abs(p.green() - c.green()) +
                    std::abs(p.blue() - c.blue()) < 90)
                ++n;
        }
    return n;
}

QRect zone(QAbstractItemView* v, int i, int j = 0) {
    return v->visualRect(v->model()->index(i, j));
}

bool fond(QAbstractItemView* v, const QRect& z, const QColor& c) {
    return points(v->viewport(), z, c) > z.width() * z.height() / 2;
}

}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("--- uistyle au bureau ---\n");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    theme::appliquer();
    Banc b;
    if (!b.pret()) return 1;

    b.envoyer("f = uifigure('Name', 'Styles', 'Position', [100 100 620 380]);"
              "t = uitable(f, 'Tag', 't', 'Position', [10 200 600 170], "
              "'Data', {'x^2', 'gauche', 1; 'a_1', 'icone', 2; 'nu', 'long', 3; "
              "'<b>gras</b>', '<a href=\"https://exemple.test/\">lien</a>', 4}, "
              "'ColumnWidth', {100, 160, 100});"
              "addStyle(t, uistyle('BackgroundColor', 'cyan'), 'column', 1);"
              "addStyle(t, uistyle('BackgroundColor', 'yellow', 'FontWeight', 'bold'), 'row', 2);"
              "addStyle(t, uistyle('FontColor', 'red', 'HorizontalAlignment', 'center'), "
              "'cell', [1 2; 3 3]);"
              "addStyle(t, uistyle('Interpreter', 'tex'), 'cell', [1 1; 2 1]);"
              "addStyle(t, uistyle('Interpreter', 'html'), 'row', 4);"
              "addStyle(t, uistyle('Icon', 'info', 'IconAlignment', 'rightmargin'), "
              "'cell', [2 2]);"
              "a = uitree(f, 'Tag', 'a', 'Position', [10 10 200 180]);"
              "n1 = uitreenode(a, 'Text', 'Fruits'); n2 = uitreenode(n1, 'Text', 'Banane');"
              "n3 = uitreenode(a, 'Text', 'Legumes'); n4 = uitreenode(n3, 'Text', 'Poireau');"
              "expand(a, 'all');"
              "addStyle(a, uistyle('FontColor', 'red', 'FontWeight', 'bold'), 'level', 1);"
              "addStyle(a, uistyle('BackgroundColor', 'yellow'), 'subtree', n3);"
              "addStyle(a, uistyle('Icon', 'success'), 'node', n2);"
              "l = uilistbox(f, 'Tag', 'l', 'Position', [220 10 180 180], "
              "'Items', {'un', 'deux', 'trois'}, 'Value', {});"
              "addStyle(l, uistyle('FontAngle', 'italic'));"
              "addStyle(l, uistyle('BackgroundColor', 'green', 'Icon', 'error'), 'item', 2);"
              "d = uidropdown(f, 'Tag', 'd', 'Position', [410 160 200 26], "
              "'Items', {'rouge', 'bleu'});"
              "addStyle(d, uistyle('BackgroundColor', 'red'), 'item', 2);"
              "disp('<pret>')");
    b.verifier(b.ecrit("\n<pret>", 30000) &&
                   Banc::attendre([&] { return Banc::widget(b.fenetre("Styles"), "d"); }, 30000),
               "la fenetre s'ouvre");
    FenetreFigure* f = b.fenetre("Styles");
    auto* t = qobject_cast<TableauApp*>(Banc::widget(f, "t"));
    auto* a = qobject_cast<ArbreApp*>(Banc::widget(f, "a"));
    auto* l = qobject_cast<QListWidget*>(Banc::widget(f, "l"));
    auto* d = qobject_cast<QComboBox*>(Banc::widget(f, "d"));
    if (!t || !a || !l || !d) return 1;
    Banc::attendre([&] { return t->styleCase(1, 1).icone == "info"; });

    b.verifier(fond(t, zone(t, 0, 0), Qt::cyan) && fond(t, zone(t, 1, 0), Qt::yellow) &&
                   fond(t, zone(t, 1, 2), Qt::yellow) && !fond(t, zone(t, 0, 1), Qt::cyan),
               "une colonne et une ligne se colorent ; le dernier style l'emporte");
    b.verifier(t->styleCase(1, 0).fond == "#ffff00" || t->styleCase(1, 0).fond == "#FFFF00",
               "les styles se fondent, propriete par propriete");
    b.verifier(points(t->viewport(), zone(t, 0, 1), Qt::red) > 5 &&
                   points(t->viewport(), zone(t, 2, 2), Qt::red) > 2 &&
                   points(t->viewport(), zone(t, 1, 1), Qt::red) == 0,
               "FontColor ne touche que ses cases");
    // Le cote : un nombre centre laisse vide le bord droit de sa case.
    QRect bord = zone(t, 2, 2);
    bord.setLeft(bord.right() - 25);
    b.verifier(points(t->viewport(), bord, Qt::red) == 0, "HorizontalAlignment 'center'");
    QRect marge = zone(t, 1, 1);
    marge.setLeft(marge.right() - 24);
    // « info » et non « warning » : le triangle de Qt 6.12 est tout jaune, et
    // ne se verrait pas sur cette ligne jaune.
    b.verifier(marge.width() * marge.height() - points(t->viewport(), marge, Qt::yellow) > 50,
               "une icone se range a droite");

    // Le TeX et le HTML ne montrent pas leurs signes : leur largeur le dit.
    TexteStyle nu, tex;
    nu.texte = tex.texte = QStringLiteral("x^{2}");
    nu.police = tex.police = t->font();
    nu.widget = tex.widget = t;
    tex.style.interprete = "tex";
    b.verifier(tailleTexte(tex).width() < tailleTexte(nu).width(), "le TeX s'interprete");
    tex.texte = nu.texte = QStringLiteral("<a href='https://exemple.test/'>lien</a>");
    tex.style.interprete = "html";
    b.verifier(tailleTexte(tex).width() < tailleTexte(nu).width() &&
                   lienSous(QRect(0, 0, 200, 30), tex, QPoint(5, 15)) ==
                       "https://exemple.test/" &&
                   lienSous(QRect(0, 0, 200, 30), tex, QPoint(190, 15)).isEmpty(),
               "le HTML aussi, avec ses liens");

    auto ligne = [&](const char* texte) {
        const auto l0 = a->findItems(texte, Qt::MatchExactly | Qt::MatchRecursive);
        return l0.isEmpty() ? QRect() : a->visualItemRect(l0[0]);
    };
    b.verifier(points(a->viewport(), ligne("Fruits"), Qt::red) > 5 &&
                   points(a->viewport(), ligne("Banane"), Qt::red) == 0,
               "un niveau de l'arbre");
    b.verifier(fond(a, ligne("Legumes"), Qt::yellow) && fond(a, ligne("Poireau"), Qt::yellow) &&
                   !fond(a, ligne("Fruits"), Qt::yellow),
               "un noeud et ses enfants");
    b.verifier(fond(l, zone(l, 1), QColor(0, 255, 0)) && !fond(l, zone(l, 0), QColor(0, 255, 0)),
               "un element d'une liste");
    d->showPopup();
    b.verifier(Banc::attendre([&] { return fond(d->view(), zone(d->view(), 1), Qt::red); }, 3000),
               "un element d'une liste deroulante");
    d->hidePopup();
    b.capturer(f, "styles");

    b.envoyer("removeStyle(t); removeStyle(l, 2); removeStyle(a);");
    b.verifier(Banc::attendre([&] {
                   return !fond(t, zone(t, 0, 0), Qt::cyan) &&
                          !fond(l, zone(l, 1), QColor(0, 255, 0)) &&
                          !fond(a, ligne("Legumes"), Qt::yellow);
               }), "removeStyle les retire");
    return b.conclure("uistyle");
}
