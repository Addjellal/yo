// test_uifigure_arbre.cpp — « uitree » au bureau, sans ecran : on deplie un
// noeud a la fleche, on en choisit un a la souris, on en coche, on corrige
// un texte, et les rappels partent dans le fil de calcul.
#include <QLineEdit>

#include "BancUifigure.h"
#include "Theme.h"
#include "WidgetsApp.h"

namespace {

QTreeWidgetItem* ligne(ArbreApp* a, const char* texte) {
    const auto trouvees = a->findItems(QString::fromUtf8(texte),
                                       Qt::MatchExactly | Qt::MatchRecursive);
    return trouvees.isEmpty() ? nullptr : trouvees.first();
}

QPointF milieu(ArbreApp* a, const char* texte) {
    QTreeWidgetItem* l = ligne(a, texte);
    const QRect r = l ? a->visualItemRect(l) : QRect();
    return QPointF(r.left() + 40, r.center().y());
}

}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("--- uitree au bureau ---\n");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    theme::appliquer();
    Banc b;
    if (!b.pret()) return 1;

    b.envoyer("f = uifigure('Name', 'Arbres', 'Position', [200 200 420 300]);"
              "t = uitree(f, 'Tag', 't', 'Position', [20 20 180 260]);"
              "n1 = uitreenode(t, 'Text', 'Coureurs'); n2 = uitreenode(t, 'Text', 'Cyclistes');"
              "n11 = uitreenode(n1, 'Text', 'Jeanne', 'NodeData', 31);"
              "n12 = uitreenode(n1, 'Text', 'Paul', 'NodeData', 42);"
              "n21 = uitreenode(n2, 'Text', 'Rachid');"
              "t.SelectionChangedFcn = @(s, e) fprintf('<choix %s>\\n', "
              "strjoin({e.SelectedNodes.Text}, '+'));"
              "t.NodeExpandedFcn = @(s, e) fprintf('<deplie %s>\\n', e.Node.Text);"
              "t.NodeCollapsedFcn = @(s, e) fprintf('<replie %s>\\n', e.Node.Text);"
              "t.NodeTextChangedFcn = @(s, e) fprintf('<nomme %s apres %s>\\n', e.Text, "
              "e.PreviousText);"
              "c = uitree(f, 'checkbox', 'Tag', 'c', 'Position', [220 20 180 260], 'Enable', "
              "'on', 'CheckedNodesChangedFcn', @(s, e) fprintf('<coches %d, partiels %d>\\n', "
              "numel(e.CheckedNodes), numel(e.IndeterminateCheckedNodes)));"
              "c1 = uitreenode(c, 'Text', 'Fruits'); c11 = uitreenode(c1, 'Text', 'Pomme');"
              "c12 = uitreenode(c1, 'Text', 'Poire'); c2 = uitreenode(c, 'Text', 'Autres');"
              "c.SelectionChangedFcn = @(s, e) fprintf('<case choisie %s>\\n', "
              "e.SelectedNodes.Text); expand(c)");
    b.verifier(Banc::attendre([&] { return Banc::widget(b.fenetre("Arbres"), "c"); }, 30000),
               "la fenetre s'ouvre avec ses deux arbres");
    FenetreFigure* f = b.fenetre("Arbres");
    auto* t = qobject_cast<ArbreApp*>(Banc::widget(f, "t"));
    auto* c = qobject_cast<ArbreApp*>(Banc::widget(f, "c"));
    if (!t || !c) return 1;
    b.verifier(t->geometry() == QRect(20, 300 - 280, 180, 260), "a leur Position");
    b.verifier(t->topLevelItemCount() == 2 && ligne(t, "Coureurs")->childCount() == 2 &&
                   !ligne(t, "Coureurs")->isExpanded(),
               "les noeuds y sont, replies");
    b.verifier(ligne(c, "Fruits")->isExpanded(), "expand(c) les deplie");

    // --- deplier, choisir ---------------------------------------------------
    // La fleche est a gauche du texte, dans la marge de l'indentation.
    const QRect r = t->visualItemRect(ligne(t, "Coureurs"));
    Banc::cliquer(t->viewport(), QPointF(r.left() - t->indentation() / 2.0, r.center().y()));
    b.verifier(b.ecrit("<deplie Coureurs>"), "la fleche deplie et lance NodeExpandedFcn");
    b.verifier(b.fois("<choix") == 0, "sans choisir le noeud");
    Banc::cliquer(t->viewport(), milieu(t, "Paul"));
    b.verifier(b.ecrit("<choix Paul>"), "cliquer un noeud lance SelectionChangedFcn");
    b.envoyer("fprintf('<donnee %d>\\n', t.SelectedNodes.NodeData);");
    b.verifier(b.ecrit("<donnee 42>"), "SelectedNodes suit");
    b.envoyer("t.Multiselect = 'on';");
    b.verifier(Banc::attendre([&] {
                   return t->selectionMode() == QAbstractItemView::ExtendedSelection;
               }), "Multiselect permet d'en choisir plusieurs");
    Banc::cliquer(t->viewport(), milieu(t, "Jeanne"), Qt::ControlModifier);
    b.verifier(b.ecrit("<choix Jeanne+Paul>"), "Ctrl et un clic, dans l'ordre de l'arbre");
    t->setCurrentItem(ligne(t, "Coureurs"), 0, QItemSelectionModel::NoUpdate);
    Banc::touche(t, Qt::Key_Left);
    b.verifier(b.ecrit("<replie Coureurs>"), "la touche gauche replie");

    // --- ce que le programme change ----------------------------------------
    b.envoyer("move(n2, n1, 'before'); expand(t, 'all'); n21.Text = 'Omar'; "
              "uitreenode(n2, 'Text', 'Lucie'); t.SelectedNodes = n21;");
    b.verifier(Banc::attendre([&] {
                   return ligne(t, "Lucie") && t->topLevelItem(0)->text(0) == "Cyclistes" &&
                          ligne(t, "Omar") && ligne(t, "Omar")->isSelected() &&
                          ligne(t, "Coureurs")->isExpanded();
               }), "ajouter, deplacer, renommer et choisir se voient");
    b.verifier(b.fois("<choix") == 2 && b.fois("<deplie") == 1,
               "sans lancer les rappels de l'utilisateur");

    // --- corriger un texte --------------------------------------------------
    b.envoyer("t.Editable = 'on';");
    b.verifier(Banc::attendre([&] {
                   return t->editTriggers().testFlag(QAbstractItemView::DoubleClicked);
               }), "Editable laisse corriger les textes");
    t->setFocus();
    Banc::doubleCliquer(t->viewport(), milieu(t, "Lucie"));
    auto* champ = t->viewport()->findChild<QLineEdit*>();
    b.verifier(champ != nullptr, "un double-clic ouvre un champ");
    if (champ) {
        b.envoyer("n11.Text = 'Zoe';");
        b.envoyer("disp('<pendant>')");
        b.verifier(b.ecrit("<pendant>") && t->enEdition(),
                   "ce que le programme ecrit ne ferme pas le champ");
        champ->setText(QStringLiteral("Lucile"));
        Banc::touche(champ, Qt::Key_Return);
        b.verifier(b.ecrit("<nomme Lucile apres Lucie>"), "Entree lance NodeTextChangedFcn");
        b.verifier(Banc::attendre([&] { return ligne(t, "Zoe") != nullptr; }),
                   "et ce qui attendait se montre");
    }

    // --- les cases ----------------------------------------------------------
    const auto caseDe = [&](const char* texte) {
        return QPointF(c->caseDe(ligne(c, texte)).center());
    };
    Banc::cliquer(c->viewport(), caseDe("Pomme"));
    b.verifier(b.ecrit("<coches 1, partiels 1>"), "cocher un noeud lance le rappel");
    b.verifier(Banc::attendre([&] {
                   return ligne(c, "Fruits")->checkState(0) == Qt::PartiallyChecked &&
                          ligne(c, "Pomme")->checkState(0) == Qt::Checked;
               }), "son parent est coche a moitie");
    b.verifier(b.fois("<case choisie") == 0, "sans le choisir");
    Banc::capturer(f, "arbres");
    Banc::cliquer(c->viewport(), caseDe("Fruits"));
    b.verifier(b.ecrit("<coches 3, partiels 0>") && Banc::attendre([&] {
                   return ligne(c, "Poire")->checkState(0) == Qt::Checked;
               }), "cocher un parent coche ses enfants");
    Banc::cliquer(c->viewport(), milieu(c, "Autres") + QPointF(20, 0));
    b.verifier(b.ecrit("<case choisie Autres>"), "cliquer le texte choisit");
    Banc::touche(c, Qt::Key_Space, QStringLiteral(" "));
    b.verifier(b.ecrit("<coches 4, partiels 0>"), "la barre d'espace coche");

    // --- le clic --------------------------------------------------------------
    b.envoyer("c.ClickedFcn = @(s, e) fprintf('<clic %d en %d %d>\\n', "
              "isempty(e.InteractionInformation.Node), e.InteractionInformation.Location);"
              "c.DoubleClickedFcn = @(s, e) fprintf('<double %s, niveau %d>\\n', "
              "e.InteractionInformation.Node.Text, e.InteractionInformation.Level); "
              "disp('<pose>')");
    b.verifier(b.ecrit("<pose>"), "ClickedFcn et DoubleClickedFcn");
    const QPoint fond = c->viewport()->mapTo(f->vue(), QPoint(100, 200));
    Banc::cliquer(c->viewport(), QPointF(100, 200));
    char attendu[60];
    std::snprintf(attendu, sizeof attendu, "<clic 1 en %d %d>", fond.x(), 300 - fond.y());
    b.verifier(b.ecrit(attendu), "un clic a cote dit ou, compte depuis le bas a gauche");
    b.verifier(ligne(c, "Autres")->isSelected(), "et le noeud choisi le reste");
    Banc::doubleCliquer(c->viewport(), milieu(c, "Poire") + QPointF(10, 0));
    b.verifier(b.ecrit("<double Poire, niveau 2>"), "un double-clic dit quel noeud");

    // --- suppression ----------------------------------------------------------
    b.envoyer("delete(n1); c.Enable = 'off';");
    b.verifier(Banc::attendre([&] { return !ligne(t, "Coureurs") && !ligne(t, "Paul") &&
                                           !c->isEnabled(); }),
               "un noeud supprime disparait avec les siens");
    b.envoyer("delete(t);");
    b.verifier(Banc::attendre([&] { return !Banc::widget(f, "t"); }), "et l'arbre aussi");
    b.envoyer("close(f);");
    b.verifier(Banc::attendre([&] { return b.fenetre("Arbres") == nullptr; }),
               "la fenetre se ferme");
    return b.conclure("uitree au bureau");
}
