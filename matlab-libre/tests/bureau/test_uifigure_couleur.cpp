// test_uifigure_couleur.cpp — « uicolorpicker » et « focus » au bureau, sans
// ecran : le bouton, son nuancier, les couleurs toutes faites, le degrade, le
// clavier.
#include <cmath>

#include <QPushButton>

#include "BancUifigure.h"
#include "CouleurApp.h"
#include "Theme.h"

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("--- uicolorpicker au bureau ---\n");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    theme::appliquer();
    Banc b;
    if (!b.pret()) return 1;

    b.envoyer("f = uifigure('Name', 'Couleurs', 'Position', [200 200 420 300]);"
              "dire = @(s, e) fprintf('<%s %d %d %d>\\n', s.Tag, round(255 * e.Value));"
              "c = uicolorpicker(f, 'Tag', 'c', 'ValueChangedFcn', dire);"
              "uicolorpicker(f, 'Tag', 'fill', 'Position', [20 200 60 40], 'Icon', 'fill', "
              "'Value', 'g');"
              "uicolorpicker(f, 'Tag', 'line', 'Position', [100 200 60 40], 'Icon', 'line');"
              "uicolorpicker(f, 'Tag', 'text', 'Position', [180 200 60 40], 'Icon', 'text', "
              "'Value', 'b');"
              "uicolorpicker(f, 'Tag', 'petit', 'Position', [260 200 38 22], 'Icon', 'line');"
              "uicolorpicker(f, 'Tag', 'image', 'Position', [320 200 60 40], "
              "'Icon', cat(3, eye(9), zeros(9), ones(9)));"
              "uicolorpicker(f, 'Tag', 'eteint', 'Position', [20 100 38 22], 'Enable', 'off');"
              "champ = uieditfield(f, 'Tag', 'champ', 'Position', [20 40 100 22]);");
    b.verifier(Banc::attendre([&] { return Banc::widget(b.fenetre("Couleurs"), "champ"); },
                              30000),
               "la fenetre s'ouvre");
    FenetreFigure* f = b.fenetre("Couleurs");
    auto* c = qobject_cast<CouleurApp*>(Banc::widget(f, "c"));
    if (!c) return 1;
    NuancierApp* n = c->nuancier();
    auto attend = [&](const QColor& q) {
        return Banc::attendre([&] { return b.libre() && c->couleur().rgb() == q.rgb(); });
    };
    b.verifier(c->size() == QSize(38, 22) && c->couleur() == QColor(Qt::red),
               "replie, il fait 38 sur 22 et montre sa couleur");
    b.verifier(c->grab().toImage().pixelColor(12, 11) == QColor(Qt::red), "au milieu, en plein");
    Banc::capturer(f, "couleur");

    // --- une couleur toute faite -----------------------------------------------
    Banc::cliquer(c, {10, 10});
    b.verifier(n->isVisible() && n->couleur() == QColor(Qt::red), "un clic deplie le nuancier");
    Banc::capturer(n, "nuancier");
    int bleu = -1, blanc = -1;
    for (int k = 0; k < NuancierApp::nombre(); ++k) {
        if (NuancierApp::couleurDe(k) == QColor(Qt::blue)) bleu = k;
        if (NuancierApp::couleurDe(k) == QColor(Qt::white)) blanc = k;
    }
    b.verifier(bleu >= 0 && blanc >= 0, "les couleurs de MATLAB y sont");
    Banc::cliquer(n, QPointF(NuancierApp::caseDe(bleu).center()));
    b.verifier(!n->isVisible() && b.ecrit("<c 0 0 255>") && attend(Qt::blue),
               "une couleur toute faite se prend d'un clic");
    Banc::cliquer(c, {10, 10});
    Banc::cliquer(n, QPointF(NuancierApp::caseDe(bleu).center()));
    b.envoyer("disp('<fait 1>')");
    b.verifier(b.ecrit("<fait 1>") && b.fois("<c ") == 1, "la meme ne lance pas le rappel");

    // --- le degrade ---------------------------------------------------------------
    Banc::cliquer(c, {10, 10});
    const QRect d = NuancierApp::degrade(), t = NuancierApp::teintes();
    Banc::souris(n, QEvent::MouseButtonPress, d.center());
    Banc::souris(n, QEvent::MouseMove, QPointF(d.left() - 30, d.top() - 30));
    b.verifier(n->couleur() == QColor(Qt::white), "la souris tenue va au bord du degrade");
    Banc::souris(n, QEvent::MouseMove, QPointF(d.right() + 40, d.top() - 5));
    b.verifier(n->couleur().rgb() == QColor(Qt::blue).rgb() && b.fois("<c ") == 1,
               "rien ne part avant qu'on la lache");
    Banc::souris(n, QEvent::MouseMove, QPointF(d.right(), d.bottom()));
    Banc::souris(n, QEvent::MouseButtonRelease, QPointF(d.right(), d.bottom()));
    b.verifier(b.ecrit("<c 0 0 0>") && n->isVisible(), "lachee, la couleur est choisie");
    // La teinte survit au noir : en remontant, on retrouve du bleu.
    Banc::cliquer(n, QPointF(d.topRight()));
    b.verifier(Banc::attendre([&] { return b.fois("<c 0 0 255>") == 2; }),
               "la teinte d'un noir se garde");
    Banc::cliquer(n, QPointF(t.left(), t.center().y()));
    b.verifier(b.ecrit("<c 255 0 0>") && attend(Qt::red), "la bande change la teinte");
    Banc::cliquer(n, {-50, -50});
    b.verifier(!n->isVisible(), "un clic a cote replie le nuancier");

    // --- au clavier ------------------------------------------------------------------
    Banc::touche(c, Qt::Key_Space);
    b.verifier(n->isVisible(), "la barre d'espace le deplie");
    Banc::touche(n, Qt::Key_Right);
    Banc::touche(n, Qt::Key_Return);
    b.verifier(!n->isVisible() && b.ecrit("<c 0 255 0>"), "les fleches, puis Entree");
    Banc::touche(c, Qt::Key_Space);
    Banc::touche(n, Qt::Key_Down);
    Banc::touche(n, Qt::Key_Escape);
    b.verifier(!n->isVisible() && attend(Qt::green), "Echap laisse la couleur");

    // Une autre propriete qui change ne defait pas la couleur qu'on compose.
    Banc::touche(c, Qt::Key_Space);
    QKeyEvent tab(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier);
    QCoreApplication::sendEvent(n, &tab);
    for (int k = 0; k < 5; ++k) Banc::touche(n, Qt::Key_Down);
    const QRgb composee = n->couleur().rgb();
    b.verifier(composee != QColor(Qt::green).rgb(), "le clavier compose une couleur");
    b.envoyer("c.Tooltip = 'neuf';");
    b.verifier(Banc::attendre([&] { return b.libre() && c->toolTip().contains("neuf"); }) &&
                   n->couleur().rgb() == composee,
               "une autre propriete qui change la laisse");

    // Replie pendant un glisse, le nuancier oublie la souris.
    Banc::souris(n, QEvent::MouseButtonPress, d.center());
    Banc::touche(n, Qt::Key_Escape);
    Banc::cliquer(c, {10, 10});
    const int bleus = b.fois("<c 0 0 255>");
    Banc::cliquer(n, QPointF(NuancierApp::caseDe(bleu).center()));
    b.verifier(!n->isVisible() && Banc::attendre([&] {
                   return b.fois("<c 0 0 255>") == bleus + 1;
               }), "apres un glisse interrompu, une couleur toute faite se prend");

    // --- inactif, et les autres ---------------------------------------------------
    auto* eteint = qobject_cast<CouleurApp*>(Banc::widget(f, "eteint"));
    if (eteint) Banc::cliquer(eteint, {10, 10});
    b.verifier(eteint && !eteint->nuancier()->isVisible(), "inactif, il ne se deplie pas");
    b.envoyer("c.Value = [0.5 0.5 0.5]; c.Enable = 'off'; focus(champ)");
    b.verifier(attend(QColor(128, 128, 128)), "la couleur que donne le programme se montre");
    // Sans ecran, la fenetre active est celle que Qt dit telle.
    b.verifier(Banc::attendre([&] {
                   return f->focusWidget() == Banc::widget(f, "champ");
               }),
               "focus donne le clavier au champ");

    // Une boite modale garde le clavier, et le rend au composant demande.
    b.envoyer("uialert(f, 'Attention', 'Titre'); focus(champ); disp('<boite>')");
    auto boite = [&] { return f->findChild<BoiteApp*>(); };
    b.verifier(b.ecrit("<boite>") && Banc::attendre([&] { return boite() && b.libre(); }) &&
                   boite()->isAncestorOf(f->focusWidget()),
               "devant une boite modale, focus attend");
    if (auto* ok = boite() ? boite()->findChild<QPushButton*>() : nullptr) ok->click();
    b.verifier(Banc::attendre([&] { return f->focusWidget() == Banc::widget(f, "champ"); }),
               "la boite fermee, le champ a le clavier");
    b.envoyer("d = uiprogressdlg(f); focus(c); c.Enable = 'on'; focus(c); close(d);");
    b.verifier(Banc::attendre([&] { return b.libre() && f->focusWidget() == c; }),
               "de meme quand le programme ferme la boite");
    return b.conclure("uicolorpicker au bureau");
}
