// test_uifigure_menu.cpp — les menus d'une figure au bureau : la barre,
// les raccourcis, le clic droit, open, et leurs rappels.
#include <QAction>
#include <QContextMenuEvent>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QTableWidget>
#include <QTreeWidget>

#include "BancUifigure.h"
#include "MenusFigure.h"
#include "matlibre/Toile.h"

namespace {

QAction* action(QMenu* menu, const char* texte) {
    if (menu)
        for (QAction* a : menu->actions())
            if (a->text().section(QLatin1Char('\t'), 0, 0) == QString::fromUtf8(texte)) return a;
    return nullptr;
}

QAction* dansBarre(FenetreFigure* f, const char* texte) {
    for (QAction* a : f->menuBar()->actions())
        if (a->text() == QString::fromUtf8(texte) && a->isVisible()) return a;
    return nullptr;
}

void clicDroit(QWidget* w, const QPoint& ou) {
    QContextMenuEvent e(QContextMenuEvent::Mouse, ou, w->mapToGlobal(ou));
    QCoreApplication::sendEvent(w, &e);
}

QMenu* ouvert() { return qobject_cast<QMenu*>(QApplication::activePopupWidget()); }

}  // namespace

int main(int argc, char** argv) {
    QApplication application(argc, argv);
    Banc banc;
    if (!banc.pret()) return 1;

    // --- la barre d'une fenetre d'application --------------------------------
    banc.envoyer(
        "f = uifigure('Name','Menus','Position',[100 100 400 300]);"
        "m = uimenu(f,'Text','&Dessin','MenuSelectedFcn',@(s,e) disp('DEPLIE'));"
        "a = uimenu(m,'Text','&Tracer','Accelerator','t','MenuSelectedFcn',@(s,e) disp('TRACE'));"
        "b = uimenu(m,'Text','Grille','Checked','on','Separator','on',"
        "'MenuSelectedFcn',@(s,e) disp('GRILLE'));"
        "c = uimenu(m,'Text','Couleur','ForegroundColor','r','Tooltip','La teinte');"
        "d = uimenu(c,'Text','Rouge','MenuSelectedFcn',@(s,e) disp('ROUGE'));"
        "s = uimenu(f,'Text','Seul','MenuSelectedFcn',@(s,e) disp('SEUL'));");
    banc.attendre([&] { return banc.fenetre("Menus") != nullptr; });
    FenetreFigure* f = banc.fenetre("Menus");
    banc.verifier(f && banc.attendre([&] { return f->menuBar()->isVisible(); }),
                  "un uimenu montre la barre d'une uifigure");
    if (!f) return banc.conclure("menus");
    banc.verifier(!dansBarre(f, "&Fichier"), "le menu d'office n'y est pas");
    banc.verifier(banc.attendre([&] { return f->vue()->height() == 300; }),
                  "la barre se prend hors de Position");
    QAction* dessin = dansBarre(f, "&Dessin");
    banc.verifier(dessin && dessin->menu(), "le menu Dessin est dans la barre");
    if (!dessin || !dessin->menu()) return banc.conclure("menus");
    QMenu* menu = dessin->menu();
    menu->popup(f->mapToGlobal(QPoint(10, 25)));
    banc.verifier(banc.ecrit("\nDEPLIE"), "le deplier lance son rappel");
    banc.capturer(f, "menus");
    banc.capturer(menu, "menu-deplie");
    menu->hide();
    QAction* tracer = action(menu, "&Tracer");
    banc.verifier(tracer && tracer->shortcut() == QKeySequence(QStringLiteral("Ctrl+T")),
                  "Accelerator est un raccourci");
    if (tracer) tracer->trigger();
    banc.verifier(banc.ecrit("\nTRACE"), "choisir une ligne lance son rappel");
    QAction* grille = action(menu, "Grille");
    banc.verifier(grille && grille->isChecked(), "Checked coche la ligne");
    if (grille) grille->trigger();
    banc.verifier(banc.ecrit("\nGRILLE") && grille && grille->isChecked(),
                  "un clic ne change pas Checked");
    QAction* couleur = action(menu, "Couleur");
    banc.verifier(couleur && couleur->menu() && action(couleur->menu(), "Rouge"),
                  "un sous-menu porte sa ligne");
    if (QAction* seul = dansBarre(f, "Seul")) seul->trigger();
    banc.verifier(banc.ecrit("\nSEUL"), "un menu sans ligne se choisit dans la barre");

    // Le changer sur place, puis le vider.
    banc.envoyer("a.Enable = 'off'; b.Checked = 'off'; b.Text = 'Quadrillage'; c.Visible = 'off';");
    banc.verifier(banc.attendre([&] { return action(menu, "Quadrillage") != nullptr; }),
                  "Text suit le programme");
    banc.verifier(!tracer->isEnabled() && !couleur->isVisible() &&
                      !action(menu, "Quadrillage")->isChecked(),
                  "Enable, Visible et Checked aussi");
    banc.envoyer("m.Children = m.Children([2 3 1]); a2 = uimenu(m,'Text','Neuf');");
    banc.verifier(banc.attendre([&] {
                      QAction* d = dansBarre(f, "&Dessin");
                      return d && d->menu() && action(d->menu(), "Neuf");
                  }), "une ligne ajoutee se montre");
    banc.envoyer("delete(m); delete(s);");
    banc.verifier(banc.attendre([&] { return !f->menuBar()->isVisible(); }) &&
                      banc.attendre([&] { return f->vue()->height() == 300; }),
                  "sans menu, la barre s'en va");

    // --- le clic droit ---------------------------------------------------------
    banc.envoyer(
        "btn = uibutton(f,'Position',[20 20 100 22],'Tag','bouton');"
        "ch = uieditfield(f,'Position',[20 60 100 22],'Tag','champ');"
        "t = uitree(f,'Position',[150 20 100 120],'Tag','arbre');"
        "n = uitreenode(t,'Text','Racine');"
        "u = uitable(f,'Position',[260 20 130 150],'Data',magic(3),'Tag','table');"
        "cm = uicontextmenu(f,'ContextMenuOpeningFcn',"
        "@(s,e) fprintf('OUVRE %s\\n', class(e.ContextObject)));"
        "m1 = uimenu(cm,'Text','Un','MenuSelectedFcn',"
        "@(s,e) fprintf('CHOISI %s %g\\n', class(e.ContextObject),"
        "e.InteractionInformation.Location(1)));"
        "btn.ContextMenu = cm; ch.ContextMenu = cm; t.ContextMenu = cm; u.ContextMenu = cm;"
        "f.ContextMenu = cm;");
    banc.attendre([&] { return Banc::widget(f, "table") && Banc::widget(f, "bouton"); });
    QWidget* bouton = Banc::widget(f, "bouton");
    banc.attendre([&] { return bouton && bouton->isVisible(); });
    if (!bouton) return banc.conclure("menus");
    clicDroit(bouton, QPoint(10, 5));
    banc.verifier(banc.ecrit("\nOUVRE matlab.ui.control.Button"),
                  "un clic droit lance ContextMenuOpeningFcn");
    banc.verifier(banc.attendre([] { return ouvert() != nullptr; }), "et le menu s'ouvre");
    QMenu* contexte = ouvert();
    if (contexte) {
        banc.verifier(contexte->pos() == bouton->mapToGlobal(QPoint(10, 5)),
                      "a l'endroit du clic");
        banc.capturer(contexte, "menu-contextuel");
        contexte->hide();
        if (QAction* un = action(contexte, "Un")) un->trigger();
    }
    banc.verifier(banc.ecrit("\nCHOISI matlab.ui.control.Button 30"),
                  "la ligne choisie sait ce qu'on a clique");
    banc.envoyer("fprintf('ETAT %s %s\\n', cm.Visible, f.SelectionType);");
    banc.verifier(banc.ecrit("\nETAT off alt"), "le menu ferme se dit");

    // Un champ de texte : le notre, non celui de Qt.
    clicDroit(Banc::widget(f, "champ"), QPoint(10, 5));
    banc.verifier(banc.ecrit("\nOUVRE matlab.ui.control.EditField") &&
                      banc.attendre([&] { return ouvert() == contexte && contexte; }),
                  "un champ de texte ouvre le menu du programme");
    if (ouvert()) ouvert()->hide();

    // Un nœud, puis une case et un en-tete du tableau.
    banc.envoyer("cm.ContextMenuOpeningFcn = @(s,e) fprintf('CASE %s %s %d\\n',"
                 "mat2str(e.InteractionInformation.Row),mat2str(e.InteractionInformation.Column),"
                 "e.InteractionInformation.ColumnHeader); disp('PRET 1')");
    banc.ecrit("\nPRET 1");
    auto* table = qobject_cast<QTableWidget*>(Banc::widget(f, "table"));
    if (table) {
        clicDroit(table->viewport(), table->visualItemRect(table->item(1, 1)).center());
        banc.attendre([] { return ouvert() != nullptr; });
        if (ouvert()) ouvert()->hide();
        banc.verifier(banc.ecrit("\nCASE 2 2 0"), "un clic droit dit la case d'un tableau");
        clicDroit(table->horizontalHeader()->viewport(), QPoint(5, 5));
        banc.verifier(banc.ecrit("\nCASE [] 1 1"), "et son en-tete");
        banc.attendre([] { return ouvert() != nullptr; });
        if (ouvert()) ouvert()->hide();
    }
    banc.envoyer("cm.ContextMenuOpeningFcn = @(s,e) disp(['NOEUD ' "
                 "e.InteractionInformation.Node.Text]); disp('PRET 2')");
    banc.ecrit("\nPRET 2");
    auto* arbre = qobject_cast<QTreeWidget*>(Banc::widget(f, "arbre"));
    if (arbre && arbre->topLevelItem(0))
        clicDroit(arbre->viewport(), arbre->visualItemRect(arbre->topLevelItem(0)).center());
    banc.verifier(banc.ecrit("\nNOEUD Racine"), "un clic droit sur un nœud le dit");
    banc.attendre([] { return ouvert() != nullptr; });
    if (ouvert()) ouvert()->hide();

    // open, puis hors de la fenetre.
    banc.envoyer("open(cm, 200, 250);");
    banc.verifier(banc.attendre([&] { return ouvert() == contexte && contexte; }) &&
                      contexte->pos() == f->vue()->mapToGlobal(QPoint(200, 50)),
                  "open ouvre le menu au point donne");
    if (ouvert()) ouvert()->hide();
    banc.envoyer("open(cm, 2000, 250); disp('LOIN');");
    banc.verifier(banc.ecrit("\nLOIN") && !banc.attendre([] { return ouvert() != nullptr; }, 300),
                  "hors de la fenetre, rien ne s'ouvre");

    // Un rappel qui renonce.
    banc.envoyer("cm.ContextMenuOpeningFcn = @(s,e) set(s,'Visible','off'); disp('RENONCE');");
    banc.ecrit("\nRENONCE");
    clicDroit(f->vue(), QPoint(5, 5));
    banc.verifier(!banc.attendre([] { return ouvert() != nullptr; }, 400),
                  "Visible a 'off' dans le rappel garde le menu ferme");

    // Un menu qui refait ses lignes quand on le deplie reste ouvert.
    banc.envoyer("mr = uimenu(f,'Text','Recents'); uimenu(mr,'Text','Vieux');"
                 "mr.MenuSelectedFcn = ['delete(mr.Children); drawnow; for k = 1:3,' "
                 "' uimenu(mr,''Text'',sprintf(''Fichier %d'',k)); end; disp(''REFAIT'')'];");
    banc.attendre([&] {
        QAction* r = dansBarre(f, "Recents");
        return r && r->menu() && action(r->menu(), "Vieux");
    });
    QAction* recents = dansBarre(f, "Recents");
    if (recents && recents->menu()) {
        const QPointer<QMenu> deplie = recents->menu();
        deplie->popup(f->mapToGlobal(QPoint(10, 25)));
        banc.verifier(banc.ecrit("\nREFAIT") &&
                          banc.attendre([&] { return deplie && action(deplie, "Fichier 3"); }) &&
                          !action(deplie, "Vieux") && deplie->isVisible() &&
                          dansBarre(f, "Recents") == recents,
                      "un menu qui refait ses lignes a l'ouverture reste ouvert");
        banc.capturer(deplie, "menu-recents");
        if (deplie) deplie->hide();
    }
    // Changer de parent, puis perdre ses lignes.
    banc.envoyer("ma = uimenu(f,'Text','Autre'); mb = uimenu(ma,'Text','Sous'); "
                 "uimenu(mb,'Text','Fond'); mb.Parent = mr; delete(ma);");
    banc.verifier(banc.attendre([&] {
                      QAction* r = dansBarre(f, "Recents");
                      QAction* sous = r ? action(r->menu(), "Sous") : nullptr;
                      return sous && action(sous->menu(), "Fond") && !dansBarre(f, "Autre");
                  }), "un sous-menu change de parent avec ses lignes");
    banc.envoyer("delete(mr.Children);");
    banc.verifier(banc.attendre([&] {
                      QAction* r = dansBarre(f, "Recents");
                      return r && !r->menu();
                  }), "sans ligne, il redevient un simple bouton");
    banc.envoyer("delete(mr);");

    // Dans une fenetre qui defile, le menu s'ouvre sous la souris.
    banc.envoyer("cm.ContextMenuOpeningFcn = ''; f.Scrollable = 'on'; "
                 "loin = uibutton(f,'Position',[20 500 100 22],'Tag','loin');");
    banc.attendre([&] { return Banc::widget(f, "loin") && Banc::widget(f, "loin")->y() == 0; });
    clicDroit(f->vue(), QPoint(200, 60));
    banc.verifier(banc.attendre([&] { return ouvert() == contexte && contexte; }) &&
                      contexte->pos() == f->vue()->mapToGlobal(QPoint(200, 60)),
                  "un clic droit dans une fenetre qui defile");
    if (ouvert()) ouvert()->hide();
    banc.envoyer("open(cm, 200, 512);");
    banc.verifier(banc.attendre([&] { return ouvert() == contexte && contexte; }) &&
                      contexte->pos() == f->vue()->mapToGlobal(QPoint(200, 10)),
                  "open compte comme CurrentPoint, depuis le bas de ce qui defile");
    if (ouvert()) ouvert()->hide();
    banc.envoyer("variable = 3; open variable; disp('VARIABLE')");
    banc.verifier(banc.ecrit("\nVARIABLE"), "open montre une variable");

    // --- une figure ordinaire --------------------------------------------------
    banc.envoyer(
        "g = figure('Name','Courbe','NumberTitle','off');"
        "p = plot(1:10); cg = uicontextmenu(g,'ContextMenuOpeningFcn',@(s,e) disp('COURBE'));"
        "uimenu(cg,'Text','Epaisse','MenuSelectedFcn',@(s,e) set(p,'LineWidth',3));"
        "p.ContextMenu = cg;"
        "mg = uimenu(g,'Text','Outils'); uimenu(mg,'Text','Un','Accelerator','S',"
        "'MenuSelectedFcn',@(s,e) disp('S'));");
    banc.attendre([&] { return banc.fenetre("Courbe") != nullptr; });
    FenetreFigure* g = banc.fenetre("Courbe");
    banc.verifier(g && banc.attendre([&] { return dansBarre(g, "Outils") != nullptr; }) &&
                      dansBarre(g, "&Fichier"),
                  "un uimenu s'ajoute aux menus d'une figure");
    if (g && dansBarre(g, "Outils")) {
        QAction* un = action(dansBarre(g, "Outils")->menu(), "Un");
        banc.verifier(un && un->shortcut().isEmpty(),
                      "un raccourci deja pris par la fenetre ne double pas");
        banc.capturer(g, "figure-menus");
        banc.attendre([&] { return !g->vue()->cadres().empty(); });
        if (!g->vue()->cadres().empty()) {
            const auto& c = g->vue()->cadres()[0];
            double x, y;
            matlibre::pixelDuPoint(c, 5.5, 5.5, 0, x, y);
            clicDroit(g->vue(), QPoint((int)x, (int)y));
            banc.verifier(banc.ecrit("\nCOURBE"), "un clic droit sur une courbe la trouve");
            banc.verifier(banc.attendre([] { return ouvert() != nullptr; }),
                          "et ouvre son menu");
            if (ouvert()) ouvert()->hide();
            clicDroit(g->vue(), QPoint((int)c.gauche + 15, (int)c.haut + 15));
            banc.verifier(!banc.attendre([] { return ouvert() != nullptr; }, 300),
                          "a cote, l'axe n'a pas de menu");
        }
        banc.envoyer("g.MenuBar = 'none';");
        banc.verifier(banc.attendre([&] { return !dansBarre(g, "&Fichier"); }) &&
                          g->menuBar()->isVisible() && dansBarre(g, "Outils"),
                      "MenuBar a 'none' laisse les menus du programme");
    }
    return banc.conclure("menus");
}
