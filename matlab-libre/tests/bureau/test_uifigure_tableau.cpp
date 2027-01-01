// test_uifigure_tableau.cpp — « uitable » au bureau, sans ecran : corriger une
// case, cocher, choisir dans un menu, selectionner, et les largeurs.
#include <QComboBox>
#include <QHeaderView>
#include <QLineEdit>

#include "BancUifigure.h"
#include "TableauApp.h"
#include "Theme.h"

namespace {

QPointF centre(TableauApp* t, int i, int j) {
    return QPointF(t->visualRect(t->model()->index(i, j)).center());
}

// Double-clique une case, y tape TEXTE et valide.
template <class Champ>
bool taper(TableauApp* t, int i, int j, const QString& texte) {
    Banc::doubleCliquer(t->viewport(), centre(t, i, j));
    Champ* champ = nullptr;
    for (auto* c : t->viewport()->findChildren<Champ*>()) champ = c;
    if (!champ) return false;
    if (auto* m = qobject_cast<QComboBox*>(static_cast<QWidget*>(champ))) m->setEditText(texte);
    else static_cast<QLineEdit*>(static_cast<QWidget*>(champ))->setText(texte);
    QKeyEvent entree(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
    QCoreApplication::sendEvent(champ, &entree);
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("--- uitable au bureau ---\n");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication application(argc, argv);
    theme::appliquer();
    Banc b;
    if (!b.pret()) return 1;

    b.envoyer("f = uifigure('Name', 'Table', 'Position', [100 100 520 320]);"
              "T = table([10.5; 2; 1234567.8], {'Anne'; 'Bob'; 'Carl'}, "
              "categorical({'Bleu'; 'Rouge'; 'Bleu'}), [true; false; true], "
              "'VariableNames', {'Mesure', 'Nom', 'Teinte', 'Bon'});"
              "t = uitable(f, 'Tag', 't', 'Position', [10 170 500 140], 'Data', T, "
              "'ColumnEditable', [true true true true], 'CellEditCallback', "
              "@(s, e) fprintf('<case %d %d>\\n', e.Indices), 'SelectionChangedFcn', "
              "@(s, e) fprintf('<choix %s>\\n', mat2str(e.Selection)));"
              "u = uitable(f, 'Tag', 'u', 'Position', [10 10 500 140], 'Data', magic(4), "
              "'ColumnName', {'Un|deux', 'B', 'C', 'D'}, 'RowName', {}, "
              "'ColumnWidth', {64, '1x', '2x', 'fit'}, 'BackgroundColor', [1 1 0.8; 0.8 1 1], "
              "'SelectionType', 'row', 'Selection', 2);");
    b.verifier(Banc::attendre([&] { return Banc::widget(b.fenetre("Table"), "u"); }, 30000),
               "la fenetre s'ouvre");
    FenetreFigure* f = b.fenetre("Table");
    auto* t = qobject_cast<TableauApp*>(Banc::widget(f, "t"));
    auto* u = qobject_cast<TableauApp*>(Banc::widget(f, "u"));
    if (!t || !u) return 1;
    b.verifier(t->rowCount() == 3 && t->columnCount() == 4 &&
                   t->horizontalHeaderItem(0)->text() == "Mesure" &&
                   !t->verticalHeader()->isVisible(),
               "une table prete ses noms, et n'a pas d'en-tete de ligne");
    b.verifier(t->item(0, 0)->text() == "10.5000" && t->item(2, 0)->text() == "1.2346e+06" &&
                   t->sorte(0, 0) == 'n' && t->sorte(0, 1) == 't' && t->sorte(0, 3) == 'x',
               "chaque sorte de donnee a son aspect");

    b.verifier(taper<QLineEdit>(t, 1, 1, "Bernard") && b.ecrit("\n<case 2 2>"),
               "un double-clic corrige une case");
    b.verifier(Banc::attendre([&] { return t->item(1, 1)->text() == "Bernard"; }),
               "et le texte reste");
    b.envoyer("disp(T.Nom{2}); disp(t.Data.Nom{2});");
    b.verifier(b.ecrit("\nBernard"), "dans Data aussi");
    b.verifier(taper<QLineEdit>(t, 0, 0, "10.5000") && !b.ecrit("\n<case 1 1>", 400),
               "sans changement, rien ne part");
    b.verifier(taper<QLineEdit>(t, 1, 0, "abc") && b.ecrit("\n<case 2 1>") &&
                   Banc::attendre([&] { return t->item(1, 0)->text() == "NaN"; }),
               "un texte dans une colonne de nombres donne NaN");
    b.verifier(taper<QComboBox>(t, 1, 2, "Vert") && b.ecrit("\n<case 2 3>") &&
                   Banc::attendre([&] {
                       return t->modele().app.colonnesTableur[2].choix.size() == 3;
                   }),
               "une categorie se choisit ou s'ajoute");
    Banc::cliquer(t->viewport(), centre(t, 1, 3));
    b.verifier(b.ecrit("\n<case 2 4>") &&
                   Banc::attendre([&] { return t->sorte(1, 3) == 'x'; }),
               "un clic coche une case");
    b.verifier(b.ecrit("\n<choix [2 4]>"), "et la choisit");

    // La selection : un glisse n'en fait qu'une.
    t->clearSelection();
    b.ecrit("\n<choix []>");
    QMouseEvent bas(QEvent::MouseButtonPress, centre(t, 0, 0),
                    t->viewport()->mapToGlobal(centre(t, 0, 0)), Qt::LeftButton, Qt::LeftButton,
                    Qt::NoModifier);
    QCoreApplication::sendEvent(t->viewport(), &bas);
    for (int k : {0, 1}) {
        QMouseEvent va(QEvent::MouseMove, centre(t, k, 1),
                       t->viewport()->mapToGlobal(centre(t, k, 1)), Qt::NoButton, Qt::LeftButton,
                       Qt::NoModifier);
        QCoreApplication::sendEvent(t->viewport(), &va);
    }
    QMouseEvent haut(QEvent::MouseButtonRelease, centre(t, 1, 1),
                     t->viewport()->mapToGlobal(centre(t, 1, 1)), Qt::LeftButton, Qt::NoButton,
                     Qt::NoModifier);
    QCoreApplication::sendEvent(t->viewport(), &haut);
    b.verifier(b.ecrit("\n<choix [1 1;1 2;2 1;2 2]>"), "un glisse choisit des cases");
    // Finir un glisse sur une case a cocher ne la coche pas.
    const int cochees = b.fois("<case 1 4>");
    const auto tirer = [&](QEvent::Type type, int i, int j) {
        Banc::souris(t->viewport(), type, centre(t, i, j));
    };
    tirer(QEvent::MouseButtonPress, 0, 0);
    tirer(QEvent::MouseMove, 0, 1);
    tirer(QEvent::MouseMove, 0, 3);
    tirer(QEvent::MouseButtonRelease, 0, 3);
    b.verifier(b.ecrit("\n<choix [1 1;1 2;1 3;1 4]>") && b.fois("<case 1 4>") == cochees &&
                   t->sorte(0, 3) == 'x',
               "finir un glisse sur une case a cocher ne la change pas");
    b.envoyer("t.Selection = [3 2];");
    b.verifier(Banc::attendre([&] {
                   const auto s = t->selectionModel()->selectedIndexes();
                   return s.size() == 1 && s[0].row() == 2 && s[0].column() == 1;
               }), "Selection se montre");

    // L'autre tableau : largeurs, en-tetes, lignes choisies.
    b.verifier(u->columnWidth(0) == 64 && !u->verticalHeader()->isVisible() &&
                   std::abs(u->columnWidth(2) - 2 * u->columnWidth(1)) <= 1 &&
                   std::abs(u->horizontalHeader()->length() - u->viewport()->width()) <= 2,
               "ColumnWidth partage la place");
    b.verifier(u->horizontalHeaderItem(0)->text() == "Un\ndeux", "un nom sur deux lignes");
    b.verifier(u->selectionModel()->selectedRows().size() == 1 &&
                   u->selectionModel()->isRowSelected(1, QModelIndex()),
               "SelectionType 'row' choisit la ligne");
    b.verifier(!taper<QLineEdit>(u, 0, 0, "1"), "sans ColumnEditable, rien ne se tape");
    b.capturer(f, "tableau");
    b.envoyer("t.Enable = 'off'; u.ColumnName = {}; u.RowName = 'numbered';");
    b.verifier(Banc::attendre([&] {
                   return !t->isEnabled() && !u->horizontalHeader()->isVisible() &&
                          u->verticalHeader()->isVisible();
               }), "Enable, ColumnName et RowName suivent");
    b.envoyer("u.ColumnEditable = true; u.Data = {datetime(2024,1,2), 'a'; hours(2), "
              "categorical({'Bleu'})};");
    b.verifier(Banc::attendre([&] {
                   return u->rowCount() == 2 && u->item(0, 0)->text() == "02-Jan-2024" &&
                          u->item(1, 0)->text() == "2 hr" && u->item(1, 1)->text() == "Bleu";
               }) && !u->modifiable(0, 0) && u->modifiable(0, 1),
               "une date dans une cellule se montre par son texte");

    // Trier et deplacer les colonnes.
    b.envoyer("g = uifigure('Name', 'Tri', 'Position', [100 100 480 220]);"
              "r = uitable(g, 'Tag', 'r', 'Position', [10 10 460 200], 'Data', "
              "table({'Anne'; 'Bob'; 'Carl'; 'Dora'}, [35; 12; 58; 20], [true; false; true; "
              "false], 'VariableNames', {'Nom', 'Age', 'Actif'}), 'RowName', 'numbered', "
              "'ColumnEditable', true, 'ColumnSortable', true, 'ColumnRearrangeable', 'on', "
              "'CellEditCallback', @(s, e) fprintf('<corrige %s %s>\\n', mat2str(e.Indices), "
              "mat2str(e.DisplayIndices)), 'SelectionChangedFcn', @(s, e) fprintf("
              "'<vise %s %s>\\n', mat2str(e.Selection), mat2str(e.DisplaySelection)), "
              "'DisplayDataChangedFcn', @(s, e) fprintf('<%s %d %d>\\n', e.Interaction, "
              "e.InteractionColumn, e.InteractionDisplayColumn));"
              "addStyle(r, uistyle('BackgroundColor', [1 0.8 0.6]), 'cell', [2 2]);");
    b.verifier(Banc::attendre([&] { return Banc::widget(b.fenetre("Tri"), "r"); }),
               "le tableau a trier s'ouvre");
    FenetreFigure* g = b.fenetre("Tri");
    auto* r = qobject_cast<TableauApp*>(Banc::widget(g, "r"));
    if (!r) return 1;
    EntetesApp* h = r->entetes();
    const auto trier = [&](int j) {
        Banc::cliquer(h->viewport(), QPointF(h->fleches(j).center()));
    };
    b.verifier(!h->fleches(1).isEmpty() && t->entetes()->fleches(0).isEmpty(),
               "une colonne triable a ses fleches");
    trier(1);
    b.verifier(b.ecrit("\n<sort 2 2>") && Banc::attendre([&] {
                   return r->item(0, 0)->text() == "Bob" && r->item(3, 0)->text() == "Carl";
               }), "un clic sur les fleches trie les lignes");
    b.verifier(!b.ecrit("\n<vise", 400), "sans choisir la colonne");
    b.verifier(r->styleCase(0, 1).fond != r->styleCase(1, 1).fond &&
                   r->styleCase(1, 1).fond.empty() && r->sorte(0, 2) == 'o',
               "le style et la case a cocher suivent leur ligne");
    b.verifier(taper<QLineEdit>(r, 0, 1, "13") && b.ecrit("\n<corrige [2 2] [1 2]>") &&
                   b.ecrit("\n<edit 2 2>") &&
                   Banc::attendre([&] { return r->item(0, 1)->text() == "13"; }),
               "corriger une case triee ecrit dans sa ligne de Data");
    Banc::cliquer(r->viewport(), centre(r, 3, 0));
    b.verifier(b.ecrit("\n<vise [3 1] [4 1]>"), "la selection dit les deux places");

    // Tirer l'en-tete de la colonne 1 a droite de la 2.
    const auto milieu = [&](int j) {
        return QPointF(h->sectionViewportPosition(j) + 12, h->height() / 2.0);
    };
    const QPointF depart = milieu(0), arrivee = milieu(1) + QPointF(h->sectionSize(1) - 16, 0);
    Banc::souris(h->viewport(), QEvent::MouseButtonPress, depart);
    Banc::souris(h->viewport(), QEvent::MouseMove, depart + QPointF(30, 0));
    Banc::souris(h->viewport(), QEvent::MouseMove, arrivee);
    Banc::souris(h->viewport(), QEvent::MouseButtonRelease, arrivee);
    b.verifier(b.ecrit("\n<rearrange 1 2>") && Banc::attendre([&] {
                   return r->modele().app.ordreColonnes == std::vector<int>{2, 1, 3} &&
                          h->visualIndex(0) == 1;
               }), "tirer un en-tete deplace la colonne");
    b.verifier(!b.ecrit("\n<vise [1 1;", 400) && r->currentRow() == 3 &&
                   r->currentColumn() == 0,
               "sans la choisir");
    b.envoyer("fprintf('<vu %s %d>\\n', r.DisplayData.Properties.VariableNames{1}, "
              "r.DisplayData{1, 1});");
    b.verifier(b.ecrit("\n<vu Age 13>"), "DisplayData suit");
    Banc::souris(h->viewport(), QEvent::MouseMove, milieu(2));
    b.capturer(g, "tableau_trie");
    trier(1);
    b.verifier(b.ecrit("\n<sort 2 1>") && Banc::attendre([&] {
                   return r->item(0, 0)->text() == "Carl";
               }), "un second clic trie en decroissant");
    // Deux clics vite : Qt donne le second comme un double-clic.
    const QPointF fleches(h->fleches(0).center());
    Banc::doubleCliquer(h->viewport(), fleches);
    b.verifier(Banc::attendre([&] { return b.fois("<sort 1 2>") == 2; }) &&
                   Banc::attendre([&] { return r->item(0, 0)->text() == "Dora"; }),
               "deux clics vite trient deux fois");
    b.envoyer("r.Data = r.Data([4 3], :);");
    b.verifier(Banc::attendre([&] {
                   return r->rowCount() == 2 && r->item(0, 0)->text() == "Dora" &&
                          h->visualIndex(0) == 0;
               }), "ecrire Data rend son ordre");
    return b.conclure("uitable");
}
