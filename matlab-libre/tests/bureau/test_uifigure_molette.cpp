// test_uifigure_molette.cpp — « uiknob » et le curseur a deux pouces au
// bureau, sans ecran : les tourner, les tirer, et ce que les rappels recoivent.
#include <cmath>

#include "BancUifigure.h"
#include "Theme.h"
#include "WidgetsApp.h"

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("--- uiknob au bureau ---\n");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    theme::appliquer();
    Banc b;
    if (!b.pret()) return 1;

    b.envoyer("f = uifigure('Name', 'Molettes', 'Position', [200 200 460 320]);"
              "k = uiknob(f, 'Tag', 'k', 'Position', [70 190 60 60], "
              "'ValueChangingFcn', @(s, e) fprintf('<tourne %g, garde %g>\\n', e.Value, s.Value), "
              "'ValueChangedFcn', @(s, e) fprintf('<lache %g, avant %g>\\n', e.Value, "
              "e.PreviousValue));"
              "d = uiknob(f, 'discrete', 'Tag', 'd', 'Position', [300 180 80 80], "
              "'ValueChangedFcn', @(s, e) fprintf('<choix %s>\\n', e.Value));"
              "r = uislider(f, 'range', 'Tag', 'r', 'Position', [50 80 200 3], 'Value', [20 70], "
              "'Step', 5, "
              "'ValueChangingFcn', @(s, e) fprintf('<tire %g-%g>\\n', e.Value), "
              "'ValueChangedFcn', @(s, e) fprintf('<plage %g-%g>\\n', e.Value));"
              "v = uislider(f, 'range', 'Orientation', 'vertical', 'Tag', 'v', 'Position', "
              "[320 40 3 90], 'Value', [30 60], 'Enable', 'off');");
    b.verifier(Banc::attendre([&] { return Banc::widget(b.fenetre("Molettes"), "v"); }, 30000),
               "la fenetre s'ouvre");
    FenetreFigure* f = b.fenetre("Molettes");
    auto* k = qobject_cast<MoletteApp*>(Banc::widget(f, "k"));
    auto* d = qobject_cast<MoletteApp*>(Banc::widget(f, "d"));
    auto* r = qobject_cast<CurseurApp*>(Banc::widget(f, "r"));
    if (!k || !d || !r) return 1;
    Banc::capturer(f, "molettes");
    b.verifier(k->mapTo(f->vue(), k->rect().center()) == QPoint(99, 99) ||
                   k->mapTo(f->vue(), k->rect().center()) == QPoint(100, 100),
               "le corps est a sa Position");

    // --- tourner --------------------------------------------------------------
    Banc::souris(k, QEvent::MouseButtonPress, k->point(0));
    Banc::souris(k, QEvent::MouseMove, k->point(30));
    b.verifier(b.ecrit("<tourne 30, garde 0>"), "tourner lance ValueChangingFcn");
    b.envoyer("k.Limits = [0 90]; k.Limits = [0 100]; disp('<regle>')");
    b.verifier(b.ecrit("<regle>") && k->valeur() == 30,
               "ce que le programme ecrit ne l'arrache pas de la main");
    Banc::souris(k, QEvent::MouseMove, k->point(75));
    Banc::souris(k, QEvent::MouseMove, k->point(100));
    Banc::souris(k, QEvent::MouseMove, k->point(0));
    b.verifier(k->valeur() == 100, "il bute : il ne saute pas de 100 a 0 par le bas");
    Banc::souris(k, QEvent::MouseMove, k->point(60));
    Banc::souris(k, QEvent::MouseButtonRelease, k->point(60));
    b.verifier(b.ecrit("<lache 60, avant 0>"), "le lacher lance ValueChangedFcn");
    Banc::touche(k, Qt::Key_Left);
    b.verifier(b.ecrit("<lache 59, avant 60>"), "une fleche le tourne d'un cran");
    b.envoyer("k.Value = 25;");
    b.verifier(Banc::attendre([&] { return k->valeur() == 25; }), "k.Value le tourne");

    // --- les positions ------------------------------------------------------------
    Banc::cliquer(d, d->point(3));
    b.verifier(b.ecrit("<choix Medium>"), "cliquer une position la choisit");
    Banc::touche(d, Qt::Key_Right);
    b.verifier(b.ecrit("<choix High>"), "une fleche passe a la suivante");
    Banc::touche(d, Qt::Key_Right);
    b.verifier(d->valeur() == 4, "et s'arrete a la derniere");
    b.envoyer("d.Items = {'a', 'b'}; d.Value = 'b';");
    b.verifier(Banc::attendre([&] { return d->valeur() == 2; }), "d'autres Items se montrent");
    // De l'une a l'autre par le haut ; par le bas, il bute.
    const QPointF milieu = QRectF(d->rect()).center();
    auto autour = [&](double degres) {
        const double a = degres * 3.14159265358979 / 180;
        return milieu + 30 * QPointF(std::cos(a), -std::sin(a));
    };
    Banc::souris(d, QEvent::MouseButtonPress, autour(-45));
    for (int a : {-80, 260, 225}) Banc::souris(d, QEvent::MouseMove, autour(a));
    b.verifier(d->valeur() == 2, "deux positions : par le bas, il bute");
    for (int a : {-45, 0, 45, 85, 95, 150}) Banc::souris(d, QEvent::MouseMove, autour(a));
    b.verifier(d->valeur() == 1, "deux positions : par le haut, il passe");
    Banc::souris(d, QEvent::MouseButtonRelease, autour(150));
    b.verifier(b.ecrit("<choix a>"), "et le dit");

    // --- deux pouces ----------------------------------------------------------------
    Banc::souris(r, QEvent::MouseButtonPress, r->point(24));
    Banc::souris(r, QEvent::MouseMove, r->point(41));
    b.verifier(b.ecrit("<tire 40-70>"), "le pouce le plus proche suit, au pas pres");
    Banc::souris(r, QEvent::MouseMove, r->point(95));
    b.verifier(r->pouces() == std::vector<double>({70, 70}), "il s'arrete contre l'autre");
    Banc::souris(r, QEvent::MouseButtonRelease, r->point(95));
    b.verifier(b.ecrit("<plage 70-70>"), "le lacher lance ValueChangedFcn");
    Banc::cliquer(r, r->point(90));
    b.verifier(b.ecrit("<plage 70-90>"), "au-dela, c'est l'autre pouce qui part");
    Banc::touche(r, Qt::Key_Left);
    b.verifier(b.ecrit("<plage 70-85>"), "les fleches menent le dernier pouce tire");
    b.envoyer("r.Value = [10 30];");
    b.verifier(Banc::attendre([&] {
                   return r->pouces() == std::vector<double>({10, 30});
               }), "r.Value les place");
    // Deux pouces au meme endroit : le mouvement dit lequel part.
    for (int bout : {0, 100}) {
        b.envoyer(bout ? "r.Value = [100 100];" : "r.Value = [0 0];");
        Banc::attendre([&] { return r->pouces() == std::vector<double>(2, bout); });
        Banc::souris(r, QEvent::MouseButtonPress, r->point(bout));
        Banc::souris(r, QEvent::MouseMove, r->point(50));
        Banc::souris(r, QEvent::MouseButtonRelease, r->point(50));
        b.verifier(r->pouces() == (bout ? std::vector<double>({50, 100})
                                        : std::vector<double>({0, 50})),
                   bout ? "confondus en haut, le premier descend"
                        : "confondus en bas, le second monte");
    }
    // Revenir au depart sans lacher : ValueChangingFcn le dit.
    b.ecrit("<plage 50-100>");
    Banc::souris(r, QEvent::MouseButtonPress, r->point(50));
    Banc::souris(r, QEvent::MouseMove, r->point(35));
    b.verifier(b.ecrit("<tire 35-100>"), "le pouce s'ecarte");
    const int retours = b.fois("<tire 50-100>");
    Banc::souris(r, QEvent::MouseMove, r->point(50));
    b.verifier(Banc::attendre([&] { return b.fois("<tire 50-100>") == retours + 1; }),
               "revenir au depart se dit aussi");
    Banc::souris(r, QEvent::MouseButtonRelease, r->point(50));
    b.envoyer("close(f);");
    b.verifier(Banc::attendre([&] { return b.fenetre("Molettes") == nullptr; }),
               "la fenetre se ferme");
    return b.conclure("uiknob au bureau");
}
