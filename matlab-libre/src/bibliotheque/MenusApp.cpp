// MenusApp.cpp — « uimenu » et « uicontextmenu » : les menus d'une figure,
// ordinaire ou d'application, en haut de sa fenêtre ou sous un clic droit.
//
// Un menu est un contrôle comme les autres (Controle, Graphique.h), sans
// place ni widget : le bureau en fait des QMenu (MenusFigure.cpp). Un clic
// droit passe par ici avant que rien ne s'ouvre, car le programme peut
// changer le menu dans ContextMenuOpeningFcn : la fenêtre ouvre le menu
// quand son nombre d'ouvertures (app.rang) a changé.
//
// Les propriétés et les événements suivent les pages uimenu, Menu,
// uicontextmenu, ContextMenu et open (ContextMenu) de MathWorks.
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include "ControlesInternes.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

using namespace controles;

namespace {

const char* const CLASSE_MENU_CONTEXTE = "matlab.ui.container.ContextMenu";

[[noreturn]] void refuserMenu(const std::string& nom, const std::string& attendu) {
    erreur("MATLAB:hg:InvalidProperty",
           "Invalid value for '" + nom + "' property: " + attendu);
}

// Un menu, un outil d'une barre : ce que son parent garde dans un ordre.
bool seRange(GenreControle g) { return g == GenreControle::AppMenu || estOutil(g); }

// Les menus que PARENT porte, ou ses outils, dans l'ordre où ils se montrent.
std::vector<int> freres(const Figure& f, int parent) {
    std::vector<const Controle*> menus;
    for (const auto& c : f.controles)
        if (seRange(c.genre) && c.parent == parent) menus.push_back(&c);
    std::stable_sort(menus.begin(), menus.end(), [](const Controle* a, const Controle* b) {
        return a->app.rang < b->app.rang;
    });
    std::vector<int> sortie;
    for (const Controle* c : menus) sortie.push_back(c->identifiant);
    return sortie;
}

void ranger(Figure& f, const std::vector<int>& ordre) {
    for (std::size_t k = 0; k < ordre.size(); ++k)
        if (Controle* c = trouverControle(f, ordre[k])) {
            c->app.rang = (int)k + 1;
            ++c->revision;
        }
}

// Le menu, ou le menu contextuel, tout en haut de celui-ci.
const Controle* racineDuMenu(const Figure& f, const Controle& menu) {
    const Controle* c = &menu;
    while (c->parent) {
        const Controle* p = trouverControle(f, c->parent);
        if (!p) break;
        c = p;
    }
    return c;
}

// Montre le menu contextuel au point (X, Y) de la figure.
void ouvrir(Controle& c, double x, double y) {
    c.visible = true;
    c.position[0] = x;
    c.position[1] = y;
    ++c.app.rang;
    ++c.revision;
}

// Le menu contextuel de la figure F que désigne V, nul s'il n'y en a pas :
// il s'ouvre pour un objet « in the same figure » (page uicontextmenu).
int menuDesigne(const Figure& f, const Valeur& v) {
    if (v.classe != Classe::Objet || v.nelem() != 1) return 0;
    const Valeur p = elementPoignee(v, 0);
    if (!estPoigneeControle(p) || (int)p.champ("NumeroFigure").scal() != f.numero) return 0;
    const Controle* c = trouverControle(f, (int)p.champ("NumeroControle").scal());
    return c && c->genre == GenreControle::AppContexte ? c->identifiant : 0;
}

Valeur menuDuControle(const Figure& f, int identifiant) {
    if (!f.valeursInterface) return Valeur::vide();
    const auto v = f.valeursInterface->controles.find(identifiant);
    if (v == f.valeursInterface->controles.end()) return Valeur::vide();
    const auto m = v->second.autres.find("ContextMenu");
    return m == v->second.autres.end() ? Valeur::vide() : m->second;
}

Valeur communeOuVide(const Communes& c, const char* nom) {
    const auto v = c.autres.find(nom);
    return v == c.autres.end() ? Valeur::vide() : v->second;
}

// HitTest à 'off' : le clic va à ce qui porte l'objet.
bool prendLesClics(const Communes& c) {
    const Valeur v = communeOuVide(c, "hittest");
    return v.estVide() || v.versTexte() != "off";
}

// Ce qu'un clic droit a touché.
struct Touche {
    Valeur objet, menu;
    bool composant = false;   // un composant, non un objet graphique
    bool cache = false;       // HandleVisibility 'off'
    Valeur details;           // InteractionInformation
};

// Sa place : « relative to the bottom-left corner of the parent container of
// the ContextObject », puis de l'écran ; et la ligne, la case, le nœud.
Valeur detailsDuClic(const Figure& f, const Controle* c, const Controle* noeud,
                     const EvenementControle& e) {
    std::vector<double> l = e.valeur;
    l.resize(10, 0.0);
    auto rang = [](double x) { return x > 0 ? Valeur::scalaire(x) : Valeur::vide(); };
    Valeur d = Valeur::structureVide();
    const char* classe = "matlab.ui.eventdata.ComponentInteraction";
    if (c && c->genre == GenreControle::AppTableau) {
        classe = "matlab.ui.eventdata.TableInteraction";
        d.poserChamp("DisplayRow", rang(l[6]));
        d.poserChamp("DisplayColumn", rang(l[7]));
        d.poserChamp("Row", rang(rangDonnee(c->app.ordreLignes, l[6])));
        d.poserChamp("Column", rang(rangDonnee(c->app.ordreColonnes, l[7])));
        d.poserChamp("RowHeader", Valeur::booleen(l[8] != 0));
        d.poserChamp("ColumnHeader", Valeur::booleen(l[9] != 0));
    } else if (c && c->genre == GenreControle::AppArbre) {
        classe = "matlab.ui.eventdata.TreeInteraction";
        d.poserChamp("Node", noeud ? poigneeControle(f.numero, *noeud) : Valeur::vide());
        d.poserChamp("Level", noeud ? Valeur::scalaire(niveauNoeud(f, noeud)) : Valeur::vide());
    } else if (c && c->genre == GenreControle::AppListe) {
        classe = "matlab.ui.eventdata.ListBoxInteraction";
        d.poserChamp("Item", rang(l[6]));
    }
    d.poserChamp("ScreenLocation", Valeur::ligne({l[2], l[3]}));
    d.poserChamp("Location", Valeur::ligne({l[0], l[1]}));
    d.classe = Classe::Objet;
    d.nomObjet = classe;
    return d;
}

// L'axe, ou la courbe, sous le clic.
bool toucherAxe(const Figure& f, int axe, int serie, Touche& t) {
    for (const auto& a : f.axes) {
        if (!a || a->identifiant != axe) continue;
        for (const auto& s : a->series) {
            if (s.identifiant != serie || !prendLesClics(s.communes)) continue;
            // Un objet en plusieurs tracés répond par le premier.
            const int maitre = s.maitre ? s.maitre : s.identifiant;
            t.objet = poigneeTrace(f.numero, *a, maitre);
            for (const auto& m : a->series)
                if (m.identifiant == maitre) {
                    t.menu = communeOuVide(m.communes, "contextmenu");
                    t.cache = m.communes.visibilitePoignee != "on";
                }
            return true;
        }
        if (a->application) {   // « uiaxes » : le menu est à son composant
            t.objet = poigneeAxe(f.numero, axe, CLASSE_UIAXES);
            t.menu = menuDuControle(f, axe);
            return true;
        }
        if (!prendLesClics(a->communes)) return false;
        t.objet = poigneeAxe(f.numero, axe, classeAxes(f, axe));
        t.menu = communeOuVide(a->communes, "contextmenu");
        t.cache = a->communes.visibilitePoignee != "on";
        return true;
    }
    return false;
}

}  // namespace

Valeur menuContexteOuErreur(const Valeur& v) {
    if (v.nelem() == 0) return poigneeVide();
    if (v.classe == Classe::Objet && v.nelem() == 1) {
        const Valeur p = elementPoignee(v, 0);
        if (p.nomObjet == CLASSE_MENU_CONTEXTE) return p;
    }
    refuserMenu("ContextMenu", "specify a ContextMenu object created with uicontextmenu.");
}

namespace controles {

bool estMenu(GenreControle g) {
    return g == GenreControle::AppMenu || g == GenreControle::AppContexte;
}

// « Use this property [...] to reorder the child menu items » (page Menu,
// Children) : les mêmes enfants dans un autre ordre, le dernier en tête.
void reordonnerEnfants(Figure& f, int parent, const Valeur& v) {
    std::vector<int> neufs;
    for (std::size_t k = 0; v.classe == Classe::Objet && k < v.nelem(); ++k) {
        const Valeur p = elementPoignee(v, k);
        if (estPoigneeControle(p) && (int)p.champ("NumeroFigure").scal() == f.numero)
            neufs.push_back((int)p.champ("NumeroControle").scal());
    }
    std::reverse(neufs.begin(), neufs.end());
    std::vector<int> a = neufs, b = freres(f, parent);
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    if (a != b)
        refuserMenu("Children", "it can only be set to a permutation of itself.");
    ranger(f, neufs);
}

void accueillirMenu(Figure& f, int identifiant) {
    Controle* c = trouverControle(f, identifiant);
    if (!c || !seRange(c->genre)) return;
    int dernier = 0;
    for (const auto& m : f.controles)
        if (seRange(m.genre) && m.parent == c->parent &&
            m.identifiant != identifiant)
            dernier = std::max(dernier, m.app.rang);
    c->app.rang = dernier + 1;
}

// Les noms d'avant R2017b et R2020a : ils marchent encore, sans se lister.
std::string ancienNomMenu(GenreControle g, const std::string& nom) {
    if (g == GenreControle::AppMenu) {
        if (memeNom(nom, "Label")) return "Text";
        if (memeNom(nom, "Callback")) return "MenuSelectedFcn";
        if (memeNom(nom, "Position")) return "Position";
    } else if (g == GenreControle::AppContexte) {
        if (memeNom(nom, "Callback")) return "ContextMenuOpeningFcn";
        if (memeNom(nom, "Position")) return "Position";
        if (memeNom(nom, "Visible")) return "Visible";
    }
    return "";
}

bool lireMenu(const Figure& f, const Controle& c, const std::string& nom, Valeur& sortie) {
    if (nom == "Accelerator") sortie = Valeur::texte(c.app.raccourci);
    else if (nom == "Separator") sortie = marche(c.app.separateur);
    else if (nom == "Checked") sortie = marche(c.app.coche != 0);
    else if (nom == "Position" && c.genre == GenreControle::AppContexte)
        sortie = Valeur::ligne({c.position[0], c.position[1]});
    else if (nom == "Position") {
        const auto tous = freres(f, c.parent);
        const auto ici = std::find(tous.begin(), tous.end(), c.identifiant);
        sortie = Valeur::scalaire((double)(ici - tous.begin()) + 1);
    } else return false;
    return true;
}

bool ecrireMenu(Figure& f, int identifiant, const std::string& nom, const Valeur& v) {
    Controle* c = trouverControle(f, identifiant);
    if (nom == "Children") {
        reordonnerEnfants(f, identifiant, v);
        return true;
    }
    if (c->genre == GenreControle::AppContexte) {
        if (nom == "Position") {
            const auto x = vecteur(v, nom);
            if (x.size() != 2) refuserMenu(nom, "specify a two-element vector [x y].");
            c->position[0] = x[0];
            c->position[1] = x[1];
            return true;
        }
        if (nom == "Visible") {
            const bool montre = lireMarche(v, nom);
            if (montre && !c->visible) ouvrir(*c, c->position[0], c->position[1]);
            c->visible = montre;
            return true;
        }
        return false;
    }
    if (nom == "Text") {
        // « If you must use a reserved word, then specify a backslash
        // character before the word » (page Menu).
        std::string t = texteOuErreur(v, nom);
        if (t == "\\default" || t == "\\remove" || t == "\\factory") t.erase(0, 1);
        c->chaine = {t};
        return true;
    }
    if (nom == "Accelerator") {
        const std::string t = v.estVide() ? std::string() : texteOuErreur(v, nom);
        std::size_t lettres = 0;
        for (unsigned char o : t) lettres += (o & 0xC0) != 0x80;
        if (lettres > 1) refuserMenu(nom, "specify a single character.");
        c->app.raccourci = t;
        return true;
    }
    if (nom == "Separator") { c->app.separateur = lireMarche(v, nom); return true; }
    if (nom == "Checked") { c->app.coche = lireMarche(v, nom) ? 1 : 0; return true; }
    if (nom == "MenuSelectedFcn") {
        const Valeur rappel = rappelOuErreur(v, nom);
        c->app.rappelPose = !rappel.estVide();
        valeursDe(f, identifiant).autres[nom] = rappel;
        return true;
    }
    if (nom == "Position") {
        const double x = scalaireOuErreur(v, nom);
        std::vector<int> ordre = freres(f, c->parent);
        if (!(x >= 1) || x != std::floor(x) || x > (double)ordre.size())
            refuserMenu(nom, "specify the position of the menu among its siblings.");
        ordre.erase(std::find(ordre.begin(), ordre.end(), identifiant));
        ordre.insert(ordre.begin() + (long)x - 1, identifiant);
        ranger(f, ordre);
        return true;
    }
    return false;
}

void oublierMenu(Interpreteur& it, int figure, int identifiant) {
    auto lui = [&](const Valeur& v) {
        return v.classe == Classe::Objet && v.nelem() == 1 && v.aChamp("NumeroControle") &&
               (int)v.champ("NumeroFigure").scal() == figure &&
               (int)v.champ("NumeroControle").scal() == identifiant;
    };
    auto purger = [&](std::map<std::string, Valeur>& autres, const char* nom) {
        const auto m = autres.find(nom);
        if (m == autres.end() || !lui(m->second)) return false;
        autres.erase(m);
        return true;
    };
    for (auto& kv : it.figures) {
        if (!kv.second) continue;
        Figure& f = *kv.second;
        if (f.valeursInterface) {
            purger(f.valeursInterface->autres, "ContextMenu");
            for (auto& v : f.valeursInterface->controles)
                if (purger(v.second.autres, "ContextMenu"))
                    if (Controle* c = trouverControle(f, v.first)) {
                        c->app.menuContexte = false;
                        ++c->revision;
                    }
        }
        for (auto& a : f.axes) {
            if (!a) continue;
            purger(a->communes.autres, "contextmenu");
            for (auto& s : a->series) purger(s.communes.autres, "contextmenu");
        }
    }
}

// Un menu choisi, ou qu'on déplie : « Left-clicking a menu expands that menu
// and triggers its callback » (page Menu).
void executerEvenementMenu(Interpreteur& it, const std::shared_ptr<Figure>& f,
                           const EvenementControle& e) {
    Controle* c = trouverControle(*f, e.controle);
    if (!c) return;
    if (c->genre == GenreControle::AppContexte) {
        if (e.action == "close" && c->visible) {
            c->visible = false;
            ++c->revision;
        }
        return;
    }
    const Valeur source = poigneeControle(f->numero, *c);
    Valeur donnees = donneesEvenement("matlab.ui.eventdata.ActionData", source, "Action");
    const Controle* racine = racineDuMenu(*f, *c);
    if (racine->genre == GenreControle::AppContexte) {
        const auto& gardees = valeursDe(*f, racine->identifiant).autres;
        const auto objet = gardees.find("MatLibreObjet");
        const auto details = gardees.find("MatLibreDetails");
        if (objet != gardees.end() && details != gardees.end()) {
            donnees = donneesEvenement("matlab.ui.eventdata.MenuSelectedData", source,
                                       "MenuSelected");
            donnees.poserChamp("ContextObject", objet->second);
            donnees.poserChamp("InteractionInformation", details->second);
        }
    }
    lancerRappelApp(it, f->numero, c->identifiant, "MenuSelectedFcn", source, donnees);
}

void executerClicDroit(Interpreteur& it, const std::shared_ptr<Figure>& f,
                       const EvenementControle& e) {
    Touche t;
    const Controle* c = e.controle ? trouverControle(*f, e.controle) : nullptr;
    if (e.controle && !c) return;
    if (c) {
        // Un composant grisé, ou que porte un parent grisé, ne répond pas.
        for (const Controle* p = c; p; p = p->parent ? trouverControle(*f, p->parent) : nullptr)
            if (p->actif != "on") return;
        const Controle* noeud = c->genre == GenreControle::AppArbre && e.cible
                                    ? trouverControle(*f, e.cible) : nullptr;
        // Le menu d'un nœud passe avant celui de son arbre.
        const Controle* quoi = noeud && menuDesigne(*f, menuDuControle(*f, noeud->identifiant))
                                   ? noeud : c;
        t.objet = poigneeControle(f->numero, *quoi);
        t.menu = menuDuControle(*f, quoi->identifiant);
        t.composant = true;
        t.details = detailsDuClic(*f, quoi, noeud, e);
        const auto& autres = valeursDe(*f, quoi->identifiant).autres;
        const auto visible = autres.find("HandleVisibility");
        t.cache = visible != autres.end() && visible->second.versTexte() == "off";
    } else if (!e.cible ||
               !toucherAxe(*f, e.cible, e.valeur.size() > 6 ? (int)e.valeur[6] : 0, t)) {
        t.objet = poigneeFigure(f->numero);
        lireFigureInterface(*f, "ContextMenu", t.menu);
        // « associated with a container that contains only UI components »
        // (page ContextMenu) : une fenêtre d'application sans axe.
        t.composant = f->axes.empty();
        t.details = detailsDuClic(*f, nullptr, nullptr, e);
    }
    f->typeSelection = "alt";
    valeursDe(*f).autres["CurrentObject"] = t.cache ? poigneeVide() : t.objet;
    const int menu = menuDesigne(*f, t.menu);
    if (!menu) return;
    ValeursControle& vals = valeursDe(*f, menu);
    const Controle* m = trouverControle(*f, menu);
    const Valeur source = poigneeControle(f->numero, *m);
    Valeur donnees;
    if (t.composant && f->application) {
        donnees = donneesEvenement("matlab.ui.eventdata.ContextMenuOpeningData", source,
                                   "ContextMenuOpening");
        donnees.poserChamp("ContextObject", t.objet);
        donnees.poserChamp("InteractionInformation", t.details);
        vals.autres["MatLibreObjet"] = t.objet;
        vals.autres["MatLibreDetails"] = t.details;
    } else {
        donnees = donneesEvenement("matlab.ui.eventdata.ActionData", source, "Action");
        vals.autres.erase("MatLibreObjet");
        vals.autres.erase("MatLibreDetails");
    }
    const double x = e.valeur.size() > 4 ? e.valeur[4] : 0;
    const double y = e.valeur.size() > 5 ? e.valeur[5] : 0;
    // Visible vaut 'on' pendant le rappel, qui peut y renoncer en le mettant
    // à 'off' (page uicontextmenu, l'exemple « hideMenu »).
    Controle* ici = trouverControle(*f, menu);
    ici->visible = true;
    ici->position[0] = x;
    ici->position[1] = y;
    const int numero = f->numero;
    lancerRappelApp(it, numero, menu, "ContextMenuOpeningFcn", source, donnees);
    const auto encore = it.figures.find(numero);
    if (encore == it.figures.end() || encore->second != f) return;
    ici = trouverControle(*f, menu);
    if (!ici || !ici->visible) return;
    // « Create at least one child Menu object within the context menu » (même
    // page) : sans enfant, rien ne s'ouvre.
    if (freres(*f, menu).empty()) ici->visible = false;
    else ouvrir(*ici, x, y);
}

EvenementControle gesteClicDroit(Interpreteur& it, const Valeur& objet,
                                 const std::vector<Valeur>& args) {
    EvenementControle e;
    e.action = "context";
    e.aValeur = true;
    e.valeur.assign(10, 0.0);
    e.figure = (int)objet.champ("NumeroFigure").scal();
    if (estPoigneeControle(objet)) {
        e.controle = (int)objet.champ("NumeroControle").scal();
        const auto f = it.figures.find(e.figure);
        const Controle* c = f == it.figures.end() ? nullptr
                                                  : trouverControle(*f->second, e.controle);
        if (c && c->genre == GenreControle::AppNoeud) {
            e.cible = c->identifiant;
            while (c && c->genre == GenreControle::AppNoeud)
                c = trouverControle(*f->second, c->parent);
            e.controle = c ? c->identifiant : 0;
        }
    } else if (objet.aChamp("NumeroAxe")) {
        e.cible = (int)objet.champ("NumeroAxe").scal();
        if (objet.aChamp("NumeroSerie")) e.valeur[6] = objet.champ("NumeroSerie").scal();
    }
    // [x y] dans la figure, puis ce que le composant y ajoute.
    if (!args.empty()) {
        const auto x = vecteur(args[0], "Location");
        if (x.size() >= 2) {
            e.valeur[0] = e.valeur[2] = e.valeur[4] = x[0];
            e.valeur[1] = e.valeur[3] = e.valeur[5] = x[1];
        }
        for (std::size_t k = 2; k < x.size() && k < 6; ++k) e.valeur[k + 4] = x[k];
    }
    return e;
}

}  // namespace controles

namespace {

// matlibre_ouvrir_menu(CM, X, Y) : « open(cm,x,y) » (page open de ContextMenu).
std::vector<Valeur> fnOuvrirMenu(Interpreteur& it, Arguments args, int nargout) {
    (void)nargout;
    exigerArguments(args, 3, 3, "matlibre_ouvrir_menu");
    const Valeur p = menuContexteOuErreur(args[0]);
    const Designe d = designe(it, p);
    if (!d.figure->application)
        erreur("MATLAB:ui:uifigure:UnsupportedAppDesignerFunctionality",
               "The context menu must be in a figure created with the uifigure function.");
    auto& vals = valeursDe(*d.figure, d.controle->identifiant).autres;
    vals.erase("MatLibreObjet");
    vals.erase("MatLibreDetails");
    ouvrir(*d.controle, scalaireOuErreur(args[1], "x"), scalaireOuErreur(args[2], "y"));
    return {};
}

}  // namespace

void enregistrerMenusApp(Interpreteur& it) {
    it.enregistrer("matlibre_ouvrir_menu", fnOuvrirMenu, "interface",
                   "matlibre_ouvrir_menu  (interne) Ouvre un menu contextuel ; voir OPEN.");
}

}  // namespace matlibre
