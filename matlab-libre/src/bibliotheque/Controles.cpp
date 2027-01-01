// Controles.cpp — « uicontrol », « uipanel », « uibuttongroup » dans une
// figure, leurs propriétés, leurs rappels, et ce qui les retrouve :
// « gcbo », « gcbf », « guidata », « findobj ».
//
// Les poignées graphiques existantes (PoigneesGraphiques.cpp) ne sont pas
// touchées : ce fichier s'enregistre après elles, garde leurs fonctions
// « set », « get », « figure », « clf » et leurs crochets, et les enveloppe.
// Ce qui ne concerne pas l'interface leur est rendu tel quel.
#include "matlibre/Controles.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "ControlesInternes.h"
#include "Mosaiques.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Unites.h"

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
#include <cstdio>

namespace matlibre {

const char* styleTexte(GenreControle g) {
    switch (g) {
        case GenreControle::Bouton: return "pushbutton";
        case GenreControle::Bascule: return "togglebutton";
        case GenreControle::Radio: return "radiobutton";
        case GenreControle::Case: return "checkbox";
        case GenreControle::Saisie: return "edit";
        case GenreControle::Texte: return "text";
        case GenreControle::Curseur: return "slider";
        case GenreControle::Liste: return "listbox";
        case GenreControle::Menu: return "popupmenu";
        case GenreControle::Cadre: return "frame";
        case GenreControle::Panneau: return "uipanel";
        case GenreControle::GroupeBoutons: return "uibuttongroup";
        default: break;   // les composants d'application n'ont pas de Style
    }
    return "pushbutton";
}

bool estConteneur(GenreControle g) {
    return g == GenreControle::Panneau || g == GenreControle::GroupeBoutons ||
           g == GenreControle::AppGrille || g == GenreControle::AppOnglets ||
           g == GenreControle::AppOnglet;
}

const Controle* trouverControle(const Figure& f, int identifiant) {
    for (const auto& c : f.controles)
        if (c.identifiant == identifiant) return &c;
    return nullptr;
}

Controle* trouverControle(Figure& f, int identifiant) {
    for (auto& c : f.controles)
        if (c.identifiant == identifiant) return &c;
    return nullptr;
}

namespace controles {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

const char* CLASSE_CONTROLE = "matlab.ui.control.UIControl";
const char* CLASSE_PANNEAU = "matlab.ui.container.Panel";
const char* CLASSE_GROUPE = "matlab.ui.container.ButtonGroup";
const char* CLASSE_FIGURE = "matlab.ui.Figure";
const char* CLASSE_RACINE = "matlab.ui.Root";
const char* CLASSE_AXES = "matlab.graphics.axis.Axes";
const char* CLASSE_UIAXES = "matlab.ui.control.UIAxes";
// Un tableau qui réunit des poignées de sortes différentes (ce que rend
// « findobj(f) ») : MATLAB le range sous la classe commune. Chaque élément
// y garde sa vraie classe dans un champ caché.
const char* CLASSE_GRAPHIQUE = "matlab.graphics.Graphics";
const char* CHAMP_CLASSE = "ClasseElement";

// Les natives qu'on enveloppe, telles qu'elles étaient avant nous.
Builtin precedentSet = nullptr, precedentGet = nullptr, precedentFigure = nullptr,
        precedentClf = nullptr, precedentDrawnow = nullptr, precedentPause = nullptr;
std::function<bool(Interpreteur&, const Valeur&, const std::string&, Valeur&)>
    precedentLire;
std::function<bool(Interpreteur&, const Valeur&, const std::string&, const Valeur&)>
    precedentEcrire;
std::function<bool(Interpreteur&, const Valeur&)> precedentSupprimer;
std::function<bool(Interpreteur&, const Valeur&, Valeur&)> precedentVue;

std::string minuscules(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

bool memeNom(const std::string& a, const char* b) { return minuscules(a) == minuscules(b); }

// --- poignées -------------------------------------------------------------

const char* classeDuGenre(GenreControle g) {
    if (g == GenreControle::Panneau) return CLASSE_PANNEAU;
    if (g == GenreControle::GroupeBoutons) return CLASSE_GROUPE;
    return CLASSE_CONTROLE;
}

Valeur poigneeAxe(int figure, int axe, const char* classe) {
    Valeur v = Valeur::structureVide();
    v.poserChamp("NumeroFigure", Valeur::scalaire(figure));
    v.poserChamp("NumeroAxe", Valeur::scalaire(axe));
    v.classe = Classe::Objet;
    v.nomObjet = classe;
    return v;
}

Valeur poigneeControle(int figure, const Controle& c) {
    // Un composant « uiaxes » se manie par la poignée de son axe.
    if (c.genre == GenreControle::AppAxes) return poigneeAxe(figure, c.identifiant, CLASSE_UIAXES);
    Valeur v = Valeur::structureVide();
    v.poserChamp("NumeroFigure", Valeur::scalaire(figure));
    v.poserChamp("NumeroControle", Valeur::scalaire(c.identifiant));
    v.classe = Classe::Objet;
    v.nomObjet = estComposantApp(c.genre) ? classeApp(c) : classeDuGenre(c.genre);
    return v;
}

Valeur poigneeFigure(int numero) {
    Valeur v = Valeur::structureVide();
    v.poserChamp("NumeroFigure", Valeur::scalaire(numero));
    v.poserChamp("NumeroAxe", Valeur::scalaire(0));
    v.classe = Classe::Objet;
    v.nomObjet = CLASSE_FIGURE;
    return v;
}

bool estClasseControle(const std::string& nom) {
    return nom != CLASSE_UIAXES && (nom.compare(0, 18, "matlab.ui.control.") == 0 ||
                                    nom.compare(0, 20, "matlab.ui.container.") == 0 ||
                                    nom.compare(0, 17, "matlab.ui.dialog.") == 0);
}

// L'élément K d'un tableau de poignées, rendu scalaire et sous sa vraie
// classe : c'est sous cette forme que tout le reste le traite.
Valeur elementPoignee(const Valeur& p, std::size_t k) {
    if (p.nelem() == 1 && !p.aChamp(CHAMP_CLASSE)) return p;
    Valeur e = Valeur::structureVide();
    std::string classe = p.nomObjet;
    for (const auto& nom : p.champs()) {
        Valeur v = p.champ(nom, k);
        if (nom == CHAMP_CLASSE) {
            if (!v.estVide()) classe = v.versTexte();
            continue;
        }
        if (!v.estVide()) e.poserChamp(nom, v);
    }
    e.classe = Classe::Objet;
    e.nomObjet = classe;
    return e;
}

bool estPoigneeControle(const Valeur& p) {
    return p.classe == Classe::Objet && estClasseControle(p.nomObjet) &&
           p.aChamp("NumeroControle");
}

bool estPoigneeFigure(const Valeur& p) {
    return p.classe == Classe::Objet && p.nomObjet == CLASSE_FIGURE &&
           p.aChamp("NumeroFigure");
}

// Un tableau de poignées qui demande qu'on le prenne élément par élément :
// des contrôles, ou un mélange de sortes.
bool demandeElements(const Valeur& p) {
    if (p.classe != Classe::Objet) return false;
    if (p.nomObjet == CLASSE_GRAPHIQUE && p.aChamp(CHAMP_CLASSE)) return true;
    return estClasseControle(p.nomObjet) && p.aChamp("NumeroControle");
}

// Réunit des poignées scalaires en une colonne : de même classe, elle la
// garde ; mêlées, elles passent sous la classe commune, chacune avec la
// sienne en champ caché.
Valeur tableauPoignees(const std::vector<Valeur>& elements) {
    if (elements.empty()) return Valeur::vide();
    bool homogene = true;
    for (const auto& e : elements)
        if (e.nomObjet != elements[0].nomObjet || e.champs() != elements[0].champs())
            homogene = false;
    Valeur r = Valeur::structureVide();
    r.dims = {(int)elements.size(), 1};
    std::vector<std::string> noms;
    for (const auto& e : elements)
        for (const auto& nom : e.champs())
            if (std::find(noms.begin(), noms.end(), nom) == noms.end()) noms.push_back(nom);
    for (std::size_t k = 0; k < elements.size(); ++k) {
        for (const auto& nom : noms)
            r.poserChamp(nom, elements[k].aChamp(nom) ? elements[k].champ(nom)
                                                      : Valeur::vide(), k);
        if (!homogene) r.poserChamp(CHAMP_CLASSE, Valeur::texte(elements[k].nomObjet), k);
    }
    r.classe = Classe::Objet;
    r.nomObjet = homogene ? elements[0].nomObjet : CLASSE_GRAPHIQUE;
    return r;
}

std::shared_ptr<Figure> figureDuNumero(Interpreteur& it, int numero) {
    auto f = it.figures.find(numero);
    if (f == it.figures.end() || !f->second)
        erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    return f->second;
}

ValeursInterface& valeursDe(Figure& f) {
    if (!f.valeursInterface) f.valeursInterface = std::make_shared<ValeursInterface>();
    return *f.valeursInterface;
}

ValeursControle& valeursDe(Figure& f, int identifiant) {
    return valeursDe(f).controles[identifiant];
}

// Une poignée périmée lève l'erreur de MATLAB.
Designe designe(Interpreteur& it, const Valeur& p) {
    Designe d;
    d.figure = figureDuNumero(it, (int)p.champ("NumeroFigure").scal());
    d.controle = trouverControle(*d.figure, (int)p.champ("NumeroControle").scal());
    if (!d.controle) erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    return d;
}

// --- unités ---------------------------------------------------------------

// Pixels par unité, à 96 points par pouce. Les « characters » de MATLAB
// se mesurent sur la police par défaut : une largeur et une hauteur de
// caractère approchées pour 8 points.
void facteursUnite(const std::string& unite, double largeurParent, double hauteurParent,
                   double& fx, double& fy) {
    const std::string u = minuscules(unite);
    if (u == "normalized") { fx = largeurParent; fy = hauteurParent; }
    else if (u == "points") { fx = fy = 96.0 / 72.0; }
    else if (u == "inches") { fx = fy = 96.0; }
    else if (u == "centimeters") { fx = fy = 96.0 / 2.54; }
    else if (u == "characters") { fx = 5.0; fy = 13.0; }
    else { fx = fy = 1.0; }
}

bool uniteConnue(const std::string& unite) {
    const std::string u = minuscules(unite);
    return u == "pixels" || u == "normalized" || u == "points" || u == "inches" ||
           u == "centimeters" || u == "characters";
}

// La taille en pixels de la zone qu'occupe le parent d'un contrôle.
void tailleParent(const Figure& f, const Controle& c, double& largeur, double& hauteur) {
    largeur = f.largeur;
    hauteur = f.hauteur;
    if (c.parent == 0) return;
    const Controle* p = trouverControle(f, c.parent);
    if (!p) return;
    if (f.application) {
        const auto places = disposerControles(f.controles, f.largeur, f.hauteur);
        auto place = places.find(p->identifiant);
        if (place == places.end()) return;
        const RectangleApp zone =
            zoneConteneur(*p, place->second.largeur, place->second.hauteur);
        largeur = zone.largeur;
        hauteur = zone.hauteur;
        return;
    }
    double pl, ph;
    tailleParent(f, *p, pl, ph);
    if (p->genre == GenreControle::AppOnglet) {
        largeur = pl;   // une page remplit la zone de son groupe
        hauteur = ph;
        return;
    }
    double rect[4];
    positionPixels(*p, pl, ph, rect);
    largeur = rect[2];
    hauteur = rect[3];
    if (p->genre == GenreControle::AppOnglets) {
        const RectangleApp zone = zoneConteneur(*p, largeur, hauteur);
        largeur = zone.largeur;
        hauteur = zone.hauteur;
    }
}

}  // namespace controles
using namespace controles;

bool poigneeVisible(const Figure& f) {
    if (!f.valeursInterface) return true;
    auto v = f.valeursInterface->autres.find("HandleVisibility");
    return v == f.valeursInterface->autres.end() || memeNom(v->second.versTexte(), "on");
}

void positionPixels(const Controle& c, double largeurParent, double hauteurParent,
                    double sortie[4]) {
    double fx, fy;
    facteursUnite(c.unites, largeurParent, hauteurParent, fx, fy);
    sortie[0] = c.position[0] * fx;
    sortie[1] = c.position[1] * fy;
    sortie[2] = c.position[2] * fx;
    sortie[3] = c.position[3] * fy;
}

namespace controles {

// --- lecture et écriture des propriétés -----------------------------------

std::string texteOuErreur(const Valeur& v, const std::string& nom) {
    if (v.estTexte() || (v.estChaine() && v.nelem() == 1)) return v.versTexte();
    erreur("MATLAB:hg:InvalidProperty", "Invalid value for '" + nom + "' property.");
}

bool lireMarche(const Valeur& v, const std::string& nom) {
    if (v.estTexte() || v.estChaine()) {
        const std::string t = minuscules(v.versTexte());
        if (t == "on") return true;
        if (t == "off") return false;
    } else if ((v.estNumerique() || v.classe == Classe::Logique) && v.estScalaire()) {
        return v.re[0] != 0;
    }
    erreur("MATLAB:datatypes:onoffboolean:IncorrectValue",
           "Invalid value for '" + nom + "' property. Specify 'on' or 'off'.");
}

Valeur marche(bool b) { return Valeur::texte(b ? "on" : "off"); }

std::vector<double> vecteur(const Valeur& v, const std::string& nom) {
    if (!(v.estNumerique() || v.classe == Classe::Logique) || v.estComplexe())
        erreur("MATLAB:hg:InvalidProperty", "Invalid value for '" + nom + "' property.");
    return std::vector<double>(v.re.begin(), v.re.end());
}

double scalaireOuErreur(const Valeur& v, const std::string& nom) {
    auto x = vecteur(v, nom);
    if (x.size() != 1)
        erreur("MATLAB:hg:InvalidProperty",
               "Invalid value for '" + nom + "' property: it must be a scalar.");
    return x[0];
}

Valeur tripletDe(const std::string& hex, const double defaut[3]) {
    unsigned r = 0, g = 0, b = 0;
    if (hex.size() == 7 && std::sscanf(hex.c_str() + 1, "%2x%2x%2x", &r, &g, &b) == 3)
        return Valeur::ligne({r / 255.0, g / 255.0, b / 255.0});
    return Valeur::ligne({defaut[0], defaut[1], defaut[2]});
}

// Un rappel accepté par MATLAB : vide, une poignée de fonction, une cellule
// qui commence par une poignée, ou un texte à évaluer.
Valeur rappelOuErreur(const Valeur& v, const std::string& nom) {
    if (v.estVide() || v.estFonction() || v.estTexte() || (v.estChaine() && v.nelem() == 1))
        return v;
    if (v.estCellule() && v.nelem() >= 1 && v.cellules[0].estFonction()) return v;
    erreur("MATLAB:hg:InvalidProperty",
           "Invalid value for '" + nom + "' property: specify a function handle, a cell "
           "array whose first element is a function handle, or a character vector.");
}

// Les lignes d'un texte de contrôle : une chaîne, une matrice de
// caractères (une ligne par rangée), une cellule, un tableau de chaînes.
// Une liste ou un menu coupent aussi « 'Un|Deux' » à la barre.
std::vector<std::string> lignesDe(const Valeur& v, GenreControle genre) {
    std::vector<std::string> lignes;
    if (v.estTexte()) {
        for (std::string& s : lignesDeTexte(v)) {
            if (v.nlignes() > 1)
                while (!s.empty() && s.back() == ' ') s.pop_back();
            lignes.push_back(s);
        }
    } else if (v.estChaine()) {
        lignes = v.chaines;
    } else if (v.estCellule()) {
        for (const auto& e : v.cellules) lignes.push_back(e.versTexte());
    }
    if ((genre == GenreControle::Liste || genre == GenreControle::Menu) && lignes.size() == 1 &&
        lignes[0].find('|') != std::string::npos) {
        std::vector<std::string> coupees;
        std::string morceau;
        for (char c : lignes[0]) {
            if (c == '|') { coupees.push_back(morceau); morceau.clear(); }
            else morceau += c;
        }
        coupees.push_back(morceau);
        lignes = coupees;
    }
    return lignes;
}

bool genreDepuisStyle(const std::string& style, GenreControle& g) {
    static const std::pair<const char*, GenreControle> styles[] = {
        {"pushbutton", GenreControle::Bouton},   {"togglebutton", GenreControle::Bascule},
        {"radiobutton", GenreControle::Radio},   {"checkbox", GenreControle::Case},
        {"edit", GenreControle::Saisie},         {"text", GenreControle::Texte},
        {"slider", GenreControle::Curseur},      {"listbox", GenreControle::Liste},
        {"popupmenu", GenreControle::Menu},      {"frame", GenreControle::Cadre}};
    const std::string s = minuscules(style);
    for (const auto& e : styles)
        if (s == e.first) {
            g = e.second;
            return true;
        }
    return false;
}

const char* nomCourtClasse(GenreControle g) {
    if (g == GenreControle::Panneau) return "Panel";
    if (g == GenreControle::GroupeBoutons) return "ButtonGroup";
    return "UIControl";
}

[[noreturn]] void proprieteInconnue(const std::string& nom, GenreControle g) {
    erreur("MATLAB:hg:InvalidProperty", "Unrecognized property '" + nom + "' for class '" +
                                            nomCourtClasse(g) + "'.");
}

// Les propriétés acceptées et rendues telles quelles, avec la valeur que
// MATLAB leur donne par défaut.
const std::pair<const char*, const char*>* proprietesSimples(std::size_t& n) {
    static const std::pair<const char*, const char*> table[] = {
        {"Interruptible", "on"}, {"BusyAction", "queue"}, {"HandleVisibility", "on"},
        {"KeyPressFcn", ""},     {"KeyReleaseFcn", ""},   {"ButtonDownFcn", ""},
        {"CreateFcn", ""},       {"FontAngle", "normal"}, {"FontUnits", "points"},
        {"HitTest", "on"},       {"FontName", ""},        {"ContextMenu", ""},
        {"CData", ""},           {"BorderType", "line"},  {"BorderWidth", ""},
        {"TitlePosition", "lefttop"}, {"HighlightColor", ""},
        {"ShadowColor", ""},     {"Clipping", "on"},      {"ListboxTop", ""},
        {"BorderColor", ""},     {"Scrollable", "off"},   {"AutoResizeChildren", "on"},
        {"SizeChangedFcn", ""}};
    n = sizeof(table) / sizeof(table[0]);
    return table;
}

const char* nomSimple(const std::string& nom) {
    std::size_t n;
    auto table = proprietesSimples(n);
    for (std::size_t k = 0; k < n; ++k)
        if (memeNom(nom, table[k].first)) return table[k].first;
    // Le nom d'avant R2020a.
    if (memeNom(nom, "UIContextMenu")) return "ContextMenu";
    return nullptr;
}

const char* defautSimple(const char* nom) {
    std::size_t n;
    auto table = proprietesSimples(n);
    for (std::size_t k = 0; k < n; ++k)
        if (std::string(nom) == table[k].first) return table[k].second;
    return "";
}

bool estBouton(GenreControle g) {
    return g == GenreControle::Radio || g == GenreControle::Bascule || estBoutonApp(g);
}

// Dans un groupe, un seul bouton est choisi : poser celui-ci relâche les
// autres. Le programme qui le fait ne lance pas SelectionChangedFcn.
void choisirDansGroupe(Figure& f, Controle& groupe, int choisi) {
    groupe.selection = choisi;
    ++groupe.revision;
    for (auto& c : f.controles) {
        if (c.parent != groupe.identifiant || !estBouton(c.genre)) continue;
        double voulu = c.identifiant == choisi ? c.maximum : c.minimum;
        if (c.valeur.size() != 1 || c.valeur[0] != voulu) {
            c.valeur = {voulu};
            ++c.revision;
        }
    }
}

Valeur lireChaine(const Figure& f, const Controle& c) {
    if (f.valeursInterface) {
        auto v = f.valeursInterface->controles.find(c.identifiant);
        if (v != f.valeursInterface->controles.end() && !v->second.chaine.estVide())
            return v->second.chaine;
    }
    if (c.chaine.size() == 1) return Valeur::texte(c.chaine[0]);
    if (c.chaine.empty()) return Valeur::texte("");
    Valeur cellule = Valeur::celluleDims({(int)c.chaine.size(), 1});
    for (std::size_t k = 0; k < c.chaine.size(); ++k)
        cellule.cellules[k] = Valeur::texte(c.chaine[k]);
    return cellule;
}

void ecrireControle(Interpreteur& it, Figure& f, int identifiant, const std::string& nom,
                    const Valeur& v);

bool lireControle(Interpreteur& it, const Figure& f, const Controle& c,
                  const std::string& nom, Valeur& sortie) {
    if (estComposantApp(c.genre)) return lireApp(it, f, c, nom, sortie);
    const bool conteneur = estConteneur(c.genre);
    // Dans une fenêtre d'application, le fond de MATLAB depuis R2025a.
    static const double gris[3] = {0.94, 0.94, 0.94}, noir[3] = {0, 0, 0},
                        clair[3] = {245 / 255.0, 245 / 255.0, 245 / 255.0};
    const ValeursControle* vals = nullptr;
    if (f.valeursInterface) {
        auto v = f.valeursInterface->controles.find(c.identifiant);
        if (v != f.valeursInterface->controles.end()) vals = &v->second;
    }
    if (memeNom(nom, "Type")) { sortie = Valeur::texte(conteneur ? styleTexte(c.genre)
                                                               : "uicontrol"); return true; }
    if (memeNom(nom, "Parent")) {
        if (c.parent == 0) sortie = poigneeFigure(f.numero);
        else if (const Controle* p = trouverControle(f, c.parent))
            sortie = poigneeControle(f.numero, *p);
        return true;
    }
    if (memeNom(nom, "Children")) {
        sortie = enfantsDuConteneur(f, c.identifiant);
        return true;
    }
    if (conteneur && memeNom(nom, "Layout")) { sortie = lireLayout(f, c); return true; }
    if (conteneur && memeNom(nom, "Enable")) { sortie = Valeur::texte(c.actif); return true; }
    if (conteneur && memeNom(nom, "Tooltip")) {
        sortie = Valeur::texte(c.infobulle);
        return true;
    }
    if (c.genre == GenreControle::GroupeBoutons && memeNom(nom, "Buttons")) {
        std::vector<Valeur> boutons;
        for (const auto& e : f.controles)
            if (e.parent == c.identifiant && estBouton(e.genre))
                boutons.push_back(poigneeControle(f.numero, e));
        sortie = tableauPoignees(boutons);
        return true;
    }
    if (memeNom(nom, "Position") || memeNom(nom, "InnerPosition") ||
        memeNom(nom, "OuterPosition")) {
        if (f.application) {
            sortie = positionApp(f, c, memeNom(nom, "InnerPosition"));
            return true;
        }
        sortie = Valeur::ligne({c.position[0], c.position[1], c.position[2], c.position[3]});
        return true;
    }
    if (memeNom(nom, "Units")) { sortie = Valeur::texte(c.unites); return true; }
    if (memeNom(nom, "Visible")) { sortie = marche(c.visible); return true; }
    if (memeNom(nom, "Tag")) { sortie = Valeur::texte(c.etiquette); return true; }
    if (memeNom(nom, "UserData")) {
        sortie = vals ? vals->donneesUtilisateur : Valeur::vide();
        return true;
    }
    if (memeNom(nom, "BackgroundColor")) {
        sortie = tripletDe(c.couleurFond, f.application ? clair : gris);
        return true;
    }
    if (memeNom(nom, "ForegroundColor")) {
        sortie = tripletDe(c.couleurTexte, noir);
        return true;
    }
    if (memeNom(nom, "FontSize")) { sortie = Valeur::scalaire(c.taillePolice); return true; }
    if (memeNom(nom, "FontWeight")) { sortie = Valeur::texte(c.graisse); return true; }
    if (memeNom(nom, "DeleteFcn")) {
        sortie = vals && !vals->rappelSuppression.estVide() ? vals->rappelSuppression
                                                             : Valeur::texte("");
        return true;
    }
    if (memeNom(nom, "BeingDeleted")) { sortie = marche(false); return true; }
    if (const char* simple = nomSimple(nom)) {
        if (vals) {
            auto a = vals->autres.find(simple);
            if (a != vals->autres.end()) { sortie = a->second; return true; }
        }
        if (std::string(simple) == "ContextMenu") { sortie = poigneeVide(); return true; }
        if (std::string(simple) == "ListboxTop") { sortie = Valeur::scalaire(1); return true; }
        if (std::string(simple) == "FontUnits" && f.application) {
            sortie = Valeur::texte("pixels");
            return true;
        }
        sortie = Valeur::texte(defautSimple(simple));
        return true;
    }
    if (conteneur) {
        if (memeNom(nom, "Title")) { sortie = Valeur::texte(c.titre); return true; }
        if (c.genre == GenreControle::GroupeBoutons) {
            if (memeNom(nom, "SelectedObject")) {
                const Controle* choisi = c.selection ? trouverControle(f, c.selection) : nullptr;
                sortie = choisi ? poigneeControle(f.numero, *choisi) : Valeur::vide();
                return true;
            }
            if (memeNom(nom, "SelectionChangedFcn")) {
                sortie = vals && !vals->rappelSelection.estVide() ? vals->rappelSelection
                                                                   : Valeur::texte("");
                return true;
            }
        }
        proprieteInconnue(nom, c.genre);
    }
    if (memeNom(nom, "Style")) { sortie = Valeur::texte(styleTexte(c.genre)); return true; }
    if (memeNom(nom, "String")) { sortie = lireChaine(f, c); return true; }
    if (memeNom(nom, "Value")) {
        sortie = c.valeur.size() == 1 ? Valeur::scalaire(c.valeur[0]) : Valeur::ligne(c.valeur);
        if (c.valeur.empty()) sortie = Valeur::vide();
        return true;
    }
    if (memeNom(nom, "Min")) { sortie = Valeur::scalaire(c.minimum); return true; }
    if (memeNom(nom, "Max")) { sortie = Valeur::scalaire(c.maximum); return true; }
    if (memeNom(nom, "Callback")) {
        sortie = vals && !vals->rappel.estVide() ? vals->rappel : Valeur::texte("");
        return true;
    }
    if (memeNom(nom, "Enable")) { sortie = Valeur::texte(c.actif); return true; }
    if (memeNom(nom, "HorizontalAlignment")) {
        sortie = Valeur::texte(c.alignement);
        return true;
    }
    if (memeNom(nom, "Tooltip") || memeNom(nom, "TooltipString")) {
        sortie = Valeur::texte(c.infobulle);
        return true;
    }
    if (memeNom(nom, "SliderStep")) {
        sortie = Valeur::ligne({c.pasPetit, c.pasGrand});
        return true;
    }
    // L'étendue du texte, approchée : la police n'est pas mesurée dans le
    // fil de calcul (hors-fonctions.md).
    if (memeNom(nom, "Extent")) {
        std::size_t longueur = 0;
        for (const auto& l : c.chaine) longueur = std::max(longueur, l.size());
        const double pixels = c.taillePolice * 96.0 / 72.0;
        sortie = Valeur::ligne({0.0, 0.0, std::ceil(0.6 * pixels * (double)longueur) + 4,
                                std::ceil(1.5 * pixels * (double)std::max<std::size_t>(
                                                             1, c.chaine.size()))});
        return true;
    }
    (void)it;
    proprieteInconnue(nom, c.genre);
}

// « Parent » : une autre place dans la même figure.
void changerParent(Figure& f, Controle& c, const Valeur& v) {
    Valeur p = v;
    int nouveau = -1;
    if (estPoigneeFigure(p) && (int)p.champ("NumeroFigure").scal() == f.numero)
        nouveau = 0;
    else if (estPoigneeControle(p) && (int)p.champ("NumeroFigure").scal() == f.numero) {
        const Controle* cible = trouverControle(f, (int)p.champ("NumeroControle").scal());
        if (cible && peutPorter(cible->genre)) nouveau = cible->identifiant;
    }
    if (nouveau < 0)
        erreur("MATLAB:hg:InvalidProperty",
               "MatLibre moves a control only to its own figure or to one of its panels "
               "or button groups.");
    if (nouveau == c.parent) return;
    exigerParentApp(c.genre, nouveau ? trouverControle(f, nouveau) : nullptr);
    // Un conteneur ne peut devenir l'enfant de lui-même ni d'un de ses
    // descendants : l'arbre deviendrait un cycle.
    for (int ancetre = nouveau; ancetre != 0;) {
        if (ancetre == c.identifiant)
            erreur("MATLAB:hg:InvalidParent",
                   "A container cannot be its own parent or the child of one of its "
                   "children.");
        const Controle* a = trouverControle(f, ancetre);
        ancetre = a ? a->parent : 0;
    }
    // Le bouton choisi qui quitte son groupe n'y est plus choisi ; celui
    // qui arrive dans un groupe sans choix le devient.
    if (Controle* ancien = trouverControle(f, c.parent))
        if (ancien->selection == c.identifiant) {
            ancien->selection = 0;
            ++ancien->revision;
            // Un groupe d'onglets montre toujours une page.
            if (ancien->genre == GenreControle::AppOnglets)
                for (const auto& e : f.controles)
                    if (e.parent == ancien->identifiant && e.identifiant != c.identifiant) {
                        ancien->selection = e.identifiant;
                        break;
                    }
        }
    const int quitte = c.parent;
    c.parent = nouveau;
    if (Controle* groupe = trouverControle(f, nouveau))
        if (groupe->genre == GenreControle::GroupeBoutons && estBouton(c.genre)) {
            // « only one button in the group can be selected at a time »
            // (page RadioButton) : le bouton choisi du groupe le reste.
            if (groupe->selection == 0) choisirDansGroupe(f, *groupe, c.identifiant);
            else c.valeur = {c.minimum};
        }
    accueillirApp(f, c.identifiant);
    if (c.genre == GenreControle::AppNoeud) departNoeud(f, quitte);
}

void ecrireControle(Interpreteur& it, Figure& f, int identifiant, const std::string& nom,
                    const Valeur& v) {
    (void)it;
    Controle* c = trouverControle(f, identifiant);
    if (!c) erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    if (estComposantApp(c->genre)) {
        ecrireApp(it, f, identifiant, nom, v);
        return;
    }
    ValeursControle& vals = valeursDe(f, identifiant);
    const bool conteneur = estConteneur(c->genre);
    ++c->revision;
    if (conteneur && memeNom(nom, "Layout")) { ecrireLayout(f, *c, v); return; }
    if (conteneur && memeNom(nom, "Enable")) {
        c->actif = lireMarche(v, nom) ? "on" : "off";
        return;
    }
    if (conteneur && memeNom(nom, "Tooltip")) {
        c->infobulle = texteOuErreur(v, nom);
        return;
    }
    if (f.application && estEnfantDeGrille(f, *c) &&
        (memeNom(nom, "Position") || memeNom(nom, "OuterPosition")))
        erreur("MATLAB:hg:propswch:PropertyReadOnly",
               "Unable to set the '" + nom + "' property: the grid layout places the object. "
               "Set its Layout property instead.");
    // Pages Panel et ButtonGroup : InnerPosition, « Read-only ».
    if (conteneur && memeNom(nom, "InnerPosition"))
        erreur("MATLAB:hg:propswch:PropertyReadOnly",
               "Unable to set the 'InnerPosition' property: it is read-only. Set the "
               "'Position' property instead.");
    if (memeNom(nom, "Position") || memeNom(nom, "InnerPosition") ||
        memeNom(nom, "OuterPosition")) {
        auto x = vecteur(v, "Position");
        if (x.size() != 4)
            erreur("MATLAB:hg:shaped_arrays", "Position must have four elements.");
        for (int k = 0; k < 4; ++k) c->position[k] = x[(std::size_t)k];
        return;
    }
    if (memeNom(nom, "Units")) {
        const std::string unite = minuscules(texteOuErreur(v, "Units"));
        if (!uniteConnue(unite))
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'Units' property: '" + v.versTexte() + "'.");
        // La position garde sa place à l'écran : elle se récrit dans la
        // nouvelle unité, comme MATLAB le fait.
        double pl, ph, rect[4], fx, fy;
        tailleParent(f, *c, pl, ph);
        positionPixels(*c, pl, ph, rect);
        facteursUnite(unite, pl, ph, fx, fy);
        c->unites = unite;
        if (fx > 0 && fy > 0) {
            c->position[0] = rect[0] / fx;
            c->position[1] = rect[1] / fy;
            c->position[2] = rect[2] / fx;
            c->position[3] = rect[3] / fy;
        }
        return;
    }
    if (memeNom(nom, "Visible")) { c->visible = lireMarche(v, "Visible"); return; }
    if (memeNom(nom, "Tag")) { c->etiquette = texteOuErreur(v, "Tag"); return; }
    if (memeNom(nom, "UserData")) { vals.donneesUtilisateur = v; return; }
    if (memeNom(nom, "BackgroundColor") || memeNom(nom, "ForegroundColor")) {
        std::string couleur = couleurDepuisValeur(v);
        if (couleur.empty() || couleur == "none")
            erreur("MATLAB:hg:ColorSpec_InvalidSpec",
                   "Invalid color specification for property '" + nom + "'.");
        (memeNom(nom, "BackgroundColor") ? c->couleurFond : c->couleurTexte) = couleur;
        return;
    }
    if (memeNom(nom, "FontSize")) {
        double t = scalaireOuErreur(v, "FontSize");
        if (!(t > 0))
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'FontSize' property: it must be positive.");
        c->taillePolice = t;
        return;
    }
    if (memeNom(nom, "FontWeight")) {
        const std::string g = minuscules(texteOuErreur(v, "FontWeight"));
        if (g != "normal" && g != "bold")
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'FontWeight' property: specify 'normal' or 'bold'.");
        c->graisse = g;
        return;
    }
    if (memeNom(nom, "DeleteFcn")) { vals.rappelSuppression = rappelOuErreur(v, nom); return; }
    if (memeNom(nom, "Type") || memeNom(nom, "Children") || memeNom(nom, "Extent") ||
        memeNom(nom, "BeingDeleted"))
        erreur("MATLAB:hg:propswch:PropertyReadOnly",
               "Unable to set the '" + nom + "' property: it is read-only.");
    if (memeNom(nom, "Parent")) {
        changerParent(f, *c, v);
        return;
    }
    if (const char* simple = nomSimple(nom)) {
        if (std::string(simple).find("Fcn") != std::string::npos)
            vals.autres[simple] = rappelOuErreur(v, simple);
        else if (memeNom(simple, "ContextMenu")) {
            vals.autres[simple] = menuContexteOuErreur(v);
            c->app.menuContexte = !vals.autres[simple].estVide();
        } else if (memeNom(simple, "Scrollable")) {
            c->app.defilement.permis = lireMarche(v, simple);
            vals.autres[simple] = marche(c->app.defilement.permis);
        } else
            vals.autres[simple] = v;
        return;
    }
    if (conteneur) {
        if (memeNom(nom, "Title")) {
            c->titre = lignesDe(v, c->genre).empty() ? std::string()
                                                     : lignesDe(v, c->genre)[0];
            return;
        }
        if (c->genre == GenreControle::GroupeBoutons) {
            if (memeNom(nom, "SelectedObject")) {
                const Controle* choisi =
                    estPoigneeControle(v) ? trouverControle(f, (int)v.champ(
                                                                   "NumeroControle").scal())
                                          : nullptr;
                if (!choisi || choisi->parent != c->identifiant || !estBouton(choisi->genre))
                    erreur("MATLAB:hg:InvalidProperty",
                           "SelectedObject must be a radio button or toggle button of the "
                           "button group.");
                choisirDansGroupe(f, *c, choisi->identifiant);
                return;
            }
            if (memeNom(nom, "SelectionChangedFcn")) {
                vals.rappelSelection = rappelOuErreur(v, nom);
                return;
            }
        }
        proprieteInconnue(nom, c->genre);
    }
    if (memeNom(nom, "Style")) {
        GenreControle g;
        if (!genreDepuisStyle(texteOuErreur(v, "Style"), g))
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'Style' property: '" + v.versTexte() + "'.");
        if (!estBouton(g))
            if (Controle* groupe = trouverControle(f, c->parent))
                if (groupe->selection == c->identifiant) groupe->selection = 0;
        c->genre = g;
        if (!vals.chaine.estVide()) c->chaine = lignesDe(vals.chaine, g);
        return;
    }
    if (memeNom(nom, "String")) {
        if (!(v.estTexte() || v.estChaine() || v.estCellule()) && !v.estVide())
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'String' property: specify a character vector, a cell "
                   "array of character vectors or a string array.");
        vals.chaine = v;
        c->chaine = lignesDe(v, c->genre);
        return;
    }
    if (memeNom(nom, "Value")) {
        c->valeur = vecteur(v, "Value");
        // Un bouton de groupe qu'on choisit relâche les autres.
        if (estBouton(c->genre) && c->parent != 0 && c->valeur.size() == 1 &&
            c->valeur[0] == c->maximum) {
            if (Controle* groupe = trouverControle(f, c->parent))
                if (groupe->genre == GenreControle::GroupeBoutons)
                    choisirDansGroupe(f, *groupe, c->identifiant);
        }
        return;
    }
    if (memeNom(nom, "Min")) { c->minimum = scalaireOuErreur(v, "Min"); return; }
    if (memeNom(nom, "Max")) { c->maximum = scalaireOuErreur(v, "Max"); return; }
    if (memeNom(nom, "Callback")) { vals.rappel = rappelOuErreur(v, nom); return; }
    if (memeNom(nom, "Enable")) {
        std::string e;
        if ((v.estNumerique() || v.classe == Classe::Logique) && v.estScalaire())
            e = v.re[0] != 0 ? "on" : "off";
        else
            e = minuscules(texteOuErreur(v, "Enable"));
        if (e != "on" && e != "off" && e != "inactive")
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'Enable' property: specify 'on', 'off' or 'inactive'.");
        c->actif = e;
        return;
    }
    if (memeNom(nom, "HorizontalAlignment")) {
        const std::string a = minuscules(texteOuErreur(v, nom));
        if (a != "left" && a != "center" && a != "right")
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'HorizontalAlignment' property: specify 'left', "
                   "'center' or 'right'.");
        c->alignement = a;
        return;
    }
    if (memeNom(nom, "Tooltip") || memeNom(nom, "TooltipString")) {
        c->infobulle = texteOuErreur(v, nom);
        return;
    }
    if (memeNom(nom, "SliderStep")) {
        auto x = vecteur(v, "SliderStep");
        if (x.size() != 2 || !(x[0] > 1e-6) || !(x[1] > 1e-6) || x[0] > x[1])
            erreur("MATLAB:hg:InvalidProperty",
                   "SliderStep must be [minorstep majorstep], both greater than 1e-6, with "
                   "minorstep not greater than majorstep.");
        c->pasPetit = x[0];
        c->pasGrand = x[1];
        return;
    }
    proprieteInconnue(nom, c->genre);
}

// --- figure : ce que l'interface y ajoute ----------------------------------

// Les propriétés de figure que l'interface tient elle-même : la figure du
// graphique ne les connaît pas. UserData, si : c'est elle qui le range.
const char* proprieteFigureInterface(const std::string& nom) {
    static const char* noms[] = {
        "CloseRequestFcn", "SelectionType", "WindowStyle", "KeyPressFcn",
        "KeyReleaseFcn", "WindowButtonDownFcn", "WindowButtonUpFcn",
        "WindowButtonMotionFcn", "WindowKeyPressFcn", "WindowKeyReleaseFcn",
        "WindowScrollWheelFcn", "DeleteFcn", "CreateFcn", "HandleVisibility",
        "IntegerHandle", "Resize", "ResizeFcn", "SizeChangedFcn", "MenuBar", "ToolBar",
        "Pointer", "DockControls", "ButtonDownFcn", "Interruptible", "BusyAction",
        "Scrollable", "AutoResizeChildren", "Icon", "ContextMenu", "WindowState",
        "CurrentObject"};
    if (memeNom(nom, "UIContextMenu")) return "ContextMenu";
    for (const char* n : noms)
        if (memeNom(nom, n)) return n;
    return nullptr;
}

const char* defautFigure(const std::string& nom) {
    if (nom == "CloseRequestFcn") return "closereq";
    if (nom == "SelectionType") return "normal";
    if (nom == "WindowStyle") return "normal";
    if (nom == "HandleVisibility") return "on";
    if (nom == "IntegerHandle") return "on";
    if (nom == "Resize") return "on";
    if (nom == "MenuBar") return "figure";
    if (nom == "ToolBar") return "auto";
    if (nom == "Pointer") return "arrow";
    if (nom == "DockControls") return "on";
    if (nom == "Interruptible") return "on";
    if (nom == "BusyAction") return "queue";
    if (nom == "Scrollable") return "off";
    if (nom == "WindowState") return "normal";
    return "";
}

bool lireFigureInterface(Figure& f, const std::string& nom, Valeur& sortie) {
    const char* propre = proprieteFigureInterface(nom);
    if (!propre) return false;
    const std::string n = propre;
    if (n == "CloseRequestFcn") {
        sortie = f.valeursInterface ? f.valeursInterface->rappelFermeture
                                    : Valeur::texte("closereq");
        return true;
    }
    if (n == "SelectionType") { sortie = Valeur::texte(f.typeSelection); return true; }
    if (f.valeursInterface) {
        auto a = f.valeursInterface->autres.find(n);
        if (a != f.valeursInterface->autres.end()) {
            sortie = a->second;
            return true;
        }
    }
    if (n == "ContextMenu" || n == "CurrentObject") {
        sortie = poigneeVide();
        return true;
    }
    // « 'on' [...] is the default for figures created using the uifigure
    // function », 'off' pour celles de figure (page Figure).
    if (n == "AutoResizeChildren") sortie = Valeur::texte(f.application ? "on" : "off");
    else sortie = Valeur::texte(defautFigure(n));
    return true;
}

bool ecrireFigureInterface(Figure& f, const std::string& nom, const Valeur& v) {
    const char* propre = proprieteFigureInterface(nom);
    if (!propre) return false;
    const std::string n = propre;
    ValeursInterface& vals = valeursDe(f);
    if (n == "SelectionType")
        erreur("MATLAB:hg:propswch:PropertyReadOnly",
               "Unable to set the '" + n + "' property: it is read-only.");
    if (n == "CurrentObject") {
        // « Current object, specified as a child object of the figure ».
        const bool objet = v.classe == Classe::Objet && v.nelem() == 1 &&
                           v.aChamp("NumeroFigure") &&
                           (int)v.champ("NumeroFigure").scal() == f.numero;
        if (!objet && v.nelem() != 0)
            erreur("MATLAB:hg:InvalidProperty",
                   "Invalid value for 'CurrentObject' property: specify a child object of the "
                   "figure.");
        vals.autres[n] = objet ? v : poigneeVide();
        return true;
    }
    if (n == "ContextMenu") {
        vals.autres[n] = menuContexteOuErreur(v);
        return true;
    }
    if (n == "CloseRequestFcn") {
        vals.rappelFermeture = rappelOuErreur(v, n);
        f.fermetureGeree = !(v.estTexte() && v.versTexte() == "closereq");
        return true;
    }
    if (n.find("Fcn") != std::string::npos) {
        vals.autres[n] = rappelOuErreur(v, n);
        return true;
    }
    if (n == "MenuBar" || n == "ToolBar") {
        const std::string t = minuscules(texteOuErreur(v, n));
        const bool ok = n == "MenuBar" ? (t == "figure" || t == "none")
                                       : (t == "figure" || t == "none" || t == "auto");
        if (!ok)
            erreur("MATLAB:hg:InvalidProperty", "Invalid value for '" + n + "' property.");
        (n == "MenuBar" ? f.sansMenu : f.sansOutils) = t == "none";
        vals.autres[n] = Valeur::texte(t);
        return true;
    }
    if (n == "WindowState") {
        const std::string t = minuscules(texteOuErreur(v, n));
        if (t != "normal" && t != "maximized" && t != "minimized" && t != "fullscreen")
            erreur("MATLAB:hg:InvalidProperty", "Invalid value for 'WindowState' property: "
                   "specify 'normal', 'maximized', 'minimized' or 'fullscreen'.");
        f.etatFenetre = t;
        vals.autres[n] = Valeur::texte(t);
        return true;
    }
    if (n == "Scrollable") {
        f.defilement.permis = lireMarche(v, n);
        vals.autres[n] = marche(f.defilement.permis);
        return true;
    }
    vals.autres[n] = v;
    return true;
}

// Les enfants d'une figure qui porte des contrôles : axes et contrôles de
// premier niveau, le plus récent en tête — l'ordre d'empilement de MATLAB,
// que les identifiants, tirés d'un même compteur, donnent tout seuls.
//
// Ceux du conteneur CONTENEUR, ou de la figure s'il est nul : l'identifiant
// de chacun, et 0 pour un axe, une mosaïque ou un titre commun, 1 pour un
// contrôle.
std::vector<std::pair<int, int>> rangerEnfants(const Figure& f, int conteneur) {
    std::vector<std::pair<int, int>> enfants;
    for (const auto& a : f.axes)
        if (a && !a->application && !a->mosaique && a->conteneur == conteneur)
            enfants.push_back({a->identifiant, 0});
    for (const auto& m : f.mosaiques)
        if (m && !m->mosaique && m->conteneur == conteneur)
            enfants.push_back({m->identifiant, 0});
    for (const auto& t : f.titresCommuns)
        if (t && t->conteneur == conteneur) enfants.push_back({t->identifiant, 0});
    for (const auto& c : f.controles)
        if (c.parent == conteneur && c.genre != GenreControle::AppDialogue)
            enfants.push_back({c.identifiant, 1});
    std::sort(enfants.begin(), enfants.end(),
              [](const auto& a, const auto& b) { return a.first > b.first; });
    // Les menus d'un menu ont l'ordre qu'on leur donne (page Menu, Children),
    // les outils d'une barre aussi, le plus à droite en tête (page uitoolbar).
    const Controle* porteur = conteneur ? trouverControle(f, conteneur) : nullptr;
    if (porteur && (estMenu(porteur->genre) || porteur->genre == GenreControle::AppBarre))
        std::stable_sort(enfants.begin(), enfants.end(), [&](const auto& a, const auto& b) {
            return trouverControle(f, a.first)->app.rang > trouverControle(f, b.first)->app.rang;
        });
    return enfants;
}

Valeur enfantsDuConteneur(const Figure& f, int conteneur, bool premierEnTete) {
    std::vector<Valeur> poignees;
    for (const auto& e : rangerEnfants(f, conteneur))
        poignees.push_back(e.second == 0 ? poigneeAxe(f.numero, e.first, classeAxes(f, e.first))
                                         : poigneeControle(f.numero, *trouverControle(f, e.first)));
    if (premierEnTete) std::reverse(poignees.begin(), poignees.end());
    return tableauPoignees(poignees);
}

// --- suppression ------------------------------------------------------------

void lancerRappel(Interpreteur& it, const Valeur& rappel, const Valeur& source,
                  const Valeur& evenement, int figure, const std::string& libelle);

void supprimerControle(Interpreteur& it, int numeroFigure, int identifiant) {
    auto trouve = it.figures.find(numeroFigure);
    if (trouve == it.figures.end() || !trouve->second) return;
    std::shared_ptr<Figure> f = trouve->second;
    const Controle* c = trouverControle(*f, identifiant);
    if (!c) return;
    const bool progres = estProgres(*c);
    trouverControle(*f, identifiant)->app.suppression = true;
    // Les enfants d'abord, du plus récent au plus ancien.
    std::vector<int> enfants;
    for (const auto& e : f->controles)
        if (e.parent == identifiant) enfants.push_back(e.identifiant);
    for (auto e = enfants.rbegin(); e != enfants.rend(); ++e)
        supprimerControle(it, numeroFigure, *e);
    std::vector<Valeur> axes;
    for (const auto& a : f->axes)
        if (a && !a->mosaique && a->conteneur == identifiant)
            axes.push_back(poigneeAxe(numeroFigure, a->identifiant, CLASSE_AXES));
    for (const auto& t : f->titresCommuns)
        if (t && t->conteneur == identifiant)
            axes.push_back(poigneeAxe(numeroFigure, t->identifiant, CLASSE_TITRE_COMMUN));
    for (const auto& m : f->mosaiques)
        if (m && !m->mosaique && m->conteneur == identifiant)
            axes.push_back(poigneeAxe(numeroFigure, m->identifiant, CLASSE_MOSAIQUE));
    for (auto a = axes.rbegin(); a != axes.rend() && precedentSupprimer; ++a)
        precedentSupprimer(it, *a);
    c = trouverControle(*f, identifiant);
    if (!c) return;
    if (f->valeursInterface) {
        auto v = f->valeursInterface->controles.find(identifiant);
        if (v != f->valeursInterface->controles.end() && !v->second.rappelSuppression.estVide()) {
            Valeur rappel = v->second.rappelSuppression;
            v->second.rappelSuppression = Valeur::vide();
            lancerRappel(it, rappel, poigneeControle(numeroFigure, *c), Valeur::vide(),
                         numeroFigure, "UIControl DeleteFcn");
        }
    }
    // Une boîte d'uialert qu'on emporte avec sa figure lance CloseFcn.
    adieuApp(it, numeroFigure, identifiant);
    // Le rappel a pu tout changer : on relit.
    auto encore = it.figures.find(numeroFigure);
    if (encore == it.figures.end() || !encore->second) return;
    auto& liste = encore->second->controles;
    for (std::size_t k = 0; k < liste.size(); ++k)
        if (liste[k].identifiant == identifiant) {
            // Un groupe qui perd son bouton choisi n'en a plus. Un groupe
            // d'onglets montre toujours une page : la première qui reste.
            const int parent = liste[k].parent;
            liste.erase(liste.begin() + (long)k);
            if (Controle* p = parent ? trouverControle(*encore->second, parent) : nullptr) {
                ++p->revision;
                if (estDansArbre(p->genre)) departNoeud(*encore->second, parent);
                if (p->selection == identifiant) p->selection = 0;
                if (p->genre == GenreControle::AppOnglets && p->selection == 0)
                    for (const auto& c2 : liste)
                        if (c2.parent == parent) { p->selection = c2.identifiant; break; }
            }
            break;
        }
    if (encore->second->valeursInterface)
        encore->second->valeursInterface->controles.erase(identifiant);
    // L'onglet montré a pu changer, une grille se resserrer.
    if (encore->second->application) actualiserAxesApp(*encore->second);
    // La boîte d'uiprogressdlg quitte l'écran avant le calcul qui suit.
    if (progres && it.crochetMontrerFigures) it.crochetMontrerFigures(it);
}

// --- rappels ----------------------------------------------------------------

// gcbo et gcbf, posés le temps d'un rappel et rendus ensuite : un rappel
// peut en interrompre un autre (uiwait dans un rappel), chacun retrouve
// les siens.
struct GardeRappel {
    Interpreteur& it;
    Valeur objet, figure;
    GardeRappel(Interpreteur& i, const Valeur& o, const Valeur& f)
        : it(i), objet(i.objetRappel), figure(i.figureRappel) {
        it.objetRappel = o;
        it.figureRappel = f;
    }
    ~GardeRappel() {
        it.objetRappel = objet;
        it.figureRappel = figure;
    }
};

void lancerRappel(Interpreteur& it, const Valeur& rappel, const Valeur& source,
                  const Valeur& evenement, int figure, const std::string& libelle) {
    if (rappel.estVide()) return;
    GardeRappel garde(it, source, poigneeFigure(figure));
    try {
        if (rappel.estFonction()) {
            it.appelerValeur(rappel, {source, evenement}, 0);
        } else if (rappel.estCellule()) {
            std::vector<Valeur> arguments = {source, evenement};
            for (std::size_t k = 1; k < rappel.cellules.size(); ++k)
                arguments.push_back(rappel.cellules[k]);
            it.appelerValeur(rappel.cellules[0], arguments, 0);
        } else if (rappel.estTexte() || rappel.estChaine()) {
            // Un texte s'évalue dans l'espace de base, comme MATLAB.
            const std::string code = rappel.versTexte();
            if (!code.empty())
                it.appeler("evalin", {Valeur::texte("base"), Valeur::texte(code)}, 0);
        }
    } catch (const ErreurMatlab& erreurRappel) {
        // Le rapport de l'erreur, puis la ligne de MATLAB qui dit d'où elle
        // vient. Le programme qui attend continue. Un rappel écrit en texte
        // n'est pas un appel d'« evalin » pour qui l'a écrit : ce nom-là
        // n'a rien à faire dans le rapport.
        ErreurMatlab e = erreurRappel;
        if ((rappel.estTexte() || rappel.estChaine()) && e.fonctionNative == "evalin")
            e.fonctionNative.clear();
        it.sortie() << rapportErreur(e);
        it.sortie() << "Error while evaluating " << libelle << ".\n";
        it.sortie().flush();
    } catch (const RuptureBoucle&) {
    } catch (const ContinuerBoucle&) {
    } catch (const RetourFonction&) {
    }
}

// Les données d'un événement de MATLAB : un objet dont les champs sont
// Source et EventName, et ce que l'événement y ajoute.
Valeur donneesEvenement(const char* classe, const Valeur& source, const char* nom) {
    Valeur e = Valeur::structureVide();
    e.poserChamp("Source", source);
    e.poserChamp("EventName", Valeur::texte(nom));
    e.classe = Classe::Objet;
    e.nomObjet = classe;
    return e;
}

}  // namespace controles
using namespace controles;

// La fenêtre d'application a pris une taille : Position et la grille
// suivent, puis SizeChangedFcn. Elle « executes when the figure becomes
// visible for the first time [...] is visible while its size changes », et
// « will not execute unless the AutoResizeChildren property of the figure is
// set to 'off' » (page Figure).
void prendreTaille(Interpreteur& it, const std::shared_ptr<Figure>& f,
                   const EvenementControle& e) {
    // Partie avant que le programme n'écrive Position : elle ne vaut plus,
    // la fenêtre redira la sienne.
    if (e.valeur.size() != 2 || e.revisionPlace != f->revisionPlace || !f->application) return;
    const int largeur = (int)e.valeur[0], hauteur = (int)e.valeur[1];
    if (largeur < 1 || hauteur < 1) return;
    if (largeur != f->largeur || hauteur != f->hauteur) {
        const bool placee = f->placee;
        const unsigned revision = f->revisionPlace;
        // On tire le bord du bas : celui du haut ne bouge pas.
        const double p[4] = {(double)f->gauche, (double)f->bas + f->hauteur - hauteur,
                             (double)largeur, (double)hauteur};
        placerFigure(*f, p);
        f->placee = placee;
        f->revisionPlace = revision;
        actualiserAxesApp(*f);
    }
    if (f->tailleMontree[0] == largeur && f->tailleMontree[1] == hauteur) return;
    f->tailleMontree[0] = largeur;
    f->tailleMontree[1] = hauteur;
    Valeur ajuste, rappel;
    lireFigureInterface(*f, "AutoResizeChildren", ajuste);
    lireFigureInterface(*f, "SizeChangedFcn", rappel);
    if (lireMarche(ajuste, "AutoResizeChildren")) return;
    const Valeur poignee = poigneeFigure(f->numero);
    Valeur donnees = Valeur::structureVide();
    donnees.poserChamp("Source", poignee);
    donnees.poserChamp("EventName", Valeur::texte("SizeChanged"));
    donnees.classe = Classe::Objet;
    donnees.nomObjet = "matlab.ui.eventdata.SizeChangedData";
    lancerRappel(it, rappel, poignee, donnees, f->numero, "Figure SizeChangedFcn");
}

void executerEvenementControle(Interpreteur& it, const EvenementControle& e) {
    auto trouve = it.figures.find(e.figure);
    if (trouve == it.figures.end() || !trouve->second) return;
    std::shared_ptr<Figure> f = trouve->second;
    if (e.taille) {
        prendreTaille(it, f, e);
        return;
    }
    if (e.action == "context") {
        executerClicDroit(it, f, e);
        return;
    }
    if (e.action == "scroll") {
        // La barre d'un conteneur : aucun rappel, seule sa position change.
        Controle* c = e.controle ? trouverControle(*f, e.controle) : nullptr;
        if (e.valeur.size() == 2 && (c || !e.controle)) {
            EtatDefilement& d = c ? c->app.defilement : f->defilement;
            d.x = e.valeur[0];
            d.y = e.valeur[1];
        }
        return;
    }
    Controle* c = trouverControle(*f, e.controle);
    // Un contrôle effacé entre le geste et son traitement, ou rendu
    // inopérant : le geste se perd, comme dans MATLAB.
    if (!c || c->actif != "on") return;
    if (estComposantApp(c->genre)) {
        executerEvenementApp(it, e);
        return;
    }
    f->typeSelection = e.doubleClic ? "open" : "normal";
    valeursDe(*f).autres["CurrentObject"] = poigneeControle(e.figure, *c);
    if (e.aTexte) {
        // Le texte d'un champ : une ligne est une chaîne, plusieurs une
        // cellule en colonne.
        c->chaine = e.texte;
        Valeur v;
        if (e.texte.size() == 1) {
            v = Valeur::texte(e.texte[0]);
        } else {
            v = Valeur::celluleDims({(int)e.texte.size(), 1});
            for (std::size_t k = 0; k < e.texte.size(); ++k)
                v.cellules[k] = Valeur::texte(e.texte[k]);
        }
        valeursDe(*f, c->identifiant).chaine = v;
    }
    // Le geste est la dernière écriture : la fenêtre se remet d'accord avec
    // le modèle, même si le programme avait écrit pendant qu'on tapait.
    if (e.aTexte || e.aValeur) ++c->revision;
    int groupeChange = 0, ancien = 0;
    bool dansGroupe = false;
    if (e.aValeur) {
        c->valeur = e.valeur;
        if (estBouton(c->genre) && c->parent != 0) {
            Controle* groupe = trouverControle(*f, c->parent);
            if (groupe && groupe->genre == GenreControle::GroupeBoutons) {
                dansGroupe = true;
                // Dans un groupe, cliquer un bouton le choisit toujours : on
                // ne relâche pas le bouton choisi en le recliquant.
                ancien = groupe->selection;
                c->valeur = {c->maximum};
                if (ancien != c->identifiant) {
                    choisirDansGroupe(*f, *groupe, c->identifiant);
                    groupeChange = groupe->identifiant;
                }
            }
        }
    }
    const Valeur source = poigneeControle(e.figure, *c);
    if (groupeChange) {
        const Controle* groupe = trouverControle(*f, groupeChange);
        const Controle* avant = ancien ? trouverControle(*f, ancien) : nullptr;
        Valeur rappel;
        if (f->valeursInterface) rappel = f->valeursInterface->controles[groupeChange]
                                              .rappelSelection;
        if (groupe && !rappel.estVide()) {
            const Valeur poigneeGroupe = poigneeControle(e.figure, *groupe);
            Valeur donnees = donneesEvenement("matlab.ui.eventdata.SelectionChangedData",
                                              poigneeGroupe, "SelectionChanged");
            donnees.poserChamp("OldValue", avant ? poigneeControle(e.figure, *avant)
                                                 : Valeur::vide());
            donnees.poserChamp("NewValue", source);
            lancerRappel(it, rappel, poigneeGroupe, donnees, e.figure,
                         "ButtonGroup SelectionChangedFcn");
        }
        return;
    }
    // Un bouton d'un groupe n'a pas de rappel à lui : c'est le groupe qui
    // répond (page uibuttongroup : « You cannot define callbacks for the
    // individual buttons »), que la sélection change ou non.
    if (dansGroupe) return;
    Valeur rappel;
    if (f->valeursInterface) {
        auto v = f->valeursInterface->controles.find(e.controle);
        if (v != f->valeursInterface->controles.end()) rappel = v->second.rappel;
    }
    lancerRappel(it, rappel, source,
                 donneesEvenement("matlab.ui.eventdata.ActionData", source, "Action"),
                 e.figure, "UIControl Callback");
}

void supprimerFigure(Interpreteur& it, int numero) {
    auto trouve = it.figures.find(numero);
    if (trouve == it.figures.end() || !trouve->second) return;
    // Les DeleteFcn des contrôles d'abord, comme MATLAB quand la figure est
    // détruite. Un rappel peut avoir fermé la figure : on relit.
    std::vector<int> premiers;
    for (const auto& c : trouve->second->controles)
        if (c.parent == 0) premiers.push_back(c.identifiant);
    for (auto c = premiers.rbegin(); c != premiers.rend(); ++c)
        supprimerControle(it, numero, *c);
    trouve = it.figures.find(numero);
    if (trouve != it.figures.end() && trouve->second) {
        for (const auto& a : tousLesCadres(*trouve->second)) prevenirSuppression(it, numero, a);
    }
    it.figures.erase(numero);
    if (!it.figures.count(it.figureCourante))
        it.figureCourante = figureSuivante(it);
}

void demanderFermetureFigure(Interpreteur& it, int numero) {
    auto trouve = it.figures.find(numero);
    if (trouve == it.figures.end() || !trouve->second) return;
    std::shared_ptr<Figure> f = trouve->second;
    if (f->fermetureGeree && f->valeursInterface) {
        const Valeur rappel = f->valeursInterface->rappelFermeture;
        const Valeur figure = poigneeFigure(numero);
        // closereq supprime la figure courante : c'est celle qu'on ferme.
        it.figureCourante = numero;
        lancerRappel(it, rappel, figure, Valeur::vide(), numero, "Figure CloseRequestFcn");
        return;
    }
    supprimerFigure(it, numero);
}

namespace controles {

// --- création ---------------------------------------------------------------

// Le parent donné en tête des arguments ou par 'Parent' : une figure (son
// objet ou son numéro), un panneau, un groupe.
bool lireParent(Interpreteur& it, const Valeur& v, std::shared_ptr<Figure>& f, int& parent) {
    if (estPoigneeFigure(v)) {
        f = figureDuNumero(it, (int)v.champ("NumeroFigure").scal());
        parent = 0;
        return true;
    }
    if (estPoigneeControle(v)) {
        Designe d = designe(it, v);
        if (!peutPorter(d.controle->genre))
            erreur("MATLAB:hg:InvalidParent",
                   "A UIControl cannot be the parent of another component.");
        f = d.figure;
        parent = d.controle->identifiant;
        return true;
    }
    if (v.estNumerique() && v.estScalaire() && v.re[0] >= 1 && v.re[0] == std::floor(v.re[0]) &&
        it.figures.count((int)v.re[0])) {
        f = it.figures[(int)v.re[0]];
        parent = 0;
        return true;
    }
    return false;
}

Valeur creer(Interpreteur& it, std::vector<Valeur>& args, bool conteneur, GenreControle genre,
             const char* fonction) {
    std::shared_ptr<Figure> f;
    int parent = 0;
    std::size_t debut = 0;
    if (!args.empty() && !(args[0].estTexte() || args[0].estChaine())) {
        if (!lireParent(it, args[0], f, parent))
            erreur("MATLAB:hg:InvalidParent", std::string("Invalid parent for ") + fonction +
                                                  ".");
        debut = 1;
    }
    if ((args.size() - debut) % 2 != 0)
        erreur("MATLAB:hg:PairedArgs", "Invalid parameter/value pair arguments.");
    for (std::size_t k = debut; k < args.size(); k += 2) {
        if (!(args[k].estTexte() || args[k].estChaine()))
            erreur("MATLAB:hg:PairedArgs", "Invalid parameter/value pair arguments.");
        const std::string nom = args[k].versTexte();
        if (memeNom(nom, "Parent")) {
            if (!lireParent(it, args[k + 1], f, parent))
                erreur("MATLAB:hg:InvalidParent",
                       std::string("Invalid parent for ") + fonction + ".");
        } else if (!conteneur && memeNom(nom, "Style")) {
            if (!genreDepuisStyle(texteOuErreur(args[k + 1], "Style"), genre))
                erreur("MATLAB:hg:InvalidProperty",
                       "Invalid value for 'Style' property: '" + args[k + 1].versTexte() + "'.");
        }
    }
    if (!f) f = figureCourante(it);
    if (f->application && !conteneur)
        erreur("MATLAB:ui:uifigure:UnsupportedAppDesignerFunctionality",
               std::string(fonction) + " cannot be placed in a figure created with uifigure: "
                                       "use uibutton, uieditfield, uicheckbox...");
    exigerParentApp(genre, parent ? trouverControle(*f, parent) : nullptr);
    Controle c;
    c.identifiant = f->prochainIdentifiant++;
    c.parent = parent;
    c.genre = genre;
    if (conteneur && f->application) {
        // Dans une fenêtre d'application, un conteneur se mesure en pixels
        // (pages Panel et ButtonGroup : « 'pixels' (default in uifigure-based
        // apps) »), et sa police aussi.
        c.position[0] = 20;
        c.position[1] = 20;
        c.position[2] = 260;
        c.position[3] = 221;
        c.taillePolice = 12;
    } else if (conteneur) {
        // Dans une figure « figure », un conteneur se mesure en fractions
        // de son parent ; sans position, il l'occupe tout entier.
        c.unites = "normalized";
        c.position[0] = 0;
        c.position[1] = 0;
        c.position[2] = 1;
        c.position[3] = 1;
    }
    // Une liste et un menu choisissent leur premier élément : Value vaut 1
    // par défaut (page uicontrol).
    if (genre == GenreControle::Liste || genre == GenreControle::Menu) c.valeur = {1};
    f->controles.push_back(c);
    valeursDe(*f, c.identifiant);
    accueillirApp(*f, c.identifiant);
    const int numero = f->numero;
    const int identifiant = c.identifiant;
    for (std::size_t k = debut; k < args.size(); k += 2) {
        const std::string nom = args[k].versTexte();
        if (memeNom(nom, "Parent") || (!conteneur && memeNom(nom, "Style"))) continue;
        try {
            ecrireControle(it, *f, identifiant, nom, args[k + 1]);
        } catch (...) {
            supprimerControle(it, numero, identifiant);
            throw;
        }
    }
    Controle* cree = trouverControle(*f, identifiant);
    cree->revision = 0;
    // Le premier bouton posé dans un groupe y est choisi.
    if (estBouton(cree->genre) && parent != 0) {
        Controle* groupe = trouverControle(*f, parent);
        if (groupe && groupe->genre == GenreControle::GroupeBoutons && groupe->selection == 0)
            choisirDansGroupe(*f, *groupe, identifiant);
    }
    return poigneeControle(numero, *trouverControle(*f, identifiant));
}

FONCTION(fnUicontrol) {
    (void)nargout;
    std::vector<Valeur> a(args.begin(), args.end());
    // « uicontrol(c) » donne le regard à un contrôle existant : la fenêtre
    // du bureau ne le reçoit pas d'ici, la poignée est rendue telle quelle.
    if (a.size() == 1 && estPoigneeControle(a[0]) &&
        a[0].nomObjet == std::string(CLASSE_CONTROLE)) {
        designe(it, a[0]);
        return {a[0]};
    }
    return {creer(it, a, false, GenreControle::Bouton, "uicontrol")};
}

FONCTION(fnUiconteneur) {
    (void)nargout;
    exigerArguments(args, 1, 1000, "matlibre_uiconteneur");
    const std::string quoi = args[0].versTexte();
    std::vector<Valeur> a(args.begin() + 1, args.end());
    if (quoi == "uibuttongroup") return {creer(it, a, true, GenreControle::GroupeBoutons,
                                               "uibuttongroup")};
    if (quoi == "uipanel") return {creer(it, a, true, GenreControle::Panneau, "uipanel")};
    erreur("MatLibre:interface:Conteneur", "Conteneur inconnu : " + quoi);
}

// --- gcbo, gcbf, guidata ----------------------------------------------------

FONCTION(fnRappelCourant) {
    (void)args;
    (void)nargout;
    auto vide = [](const Valeur& v) { return v.estVide() ? Valeur::vide() : v; };
    // Le rappel peut avoir fermé sa figure : gcbf rend alors l'objet tel
    // qu'il était, comme MATLAB rend une poignée effacée.
    return {vide(it.objetRappel), vide(it.figureRappel)};
}

int numeroFigureDe(Interpreteur& it, const Valeur& h, const char* fonction) {
    Valeur p = h;
    if (p.estNumerique() && p.estScalaire() && it.figures.count((int)p.re[0]))
        return (int)p.re[0];
    if (p.classe == Classe::Objet && p.nelem() == 1) p = elementPoignee(p, 0);
    if (p.classe == Classe::Objet && p.aChamp("NumeroFigure")) {
        const int n = (int)p.champ("NumeroFigure").scal();
        if (it.figures.count(n)) return n;
    }
    erreur(std::string("MATLAB:") + fonction + ":InvalidInput",
           "H must be the handle to a figure or figure descendent.");
}

FONCTION(fnGuidata) {
    (void)nargout;
    exigerArguments(args, 1, 2, "guidata");
    const int numero = numeroFigureDe(it, args[0], "guidata");
    Figure& f = *it.figures[numero];
    if (args.size() == 2) {
        valeursDe(f).donneesGui = args[1];
        return {};
    }
    return {f.valeursInterface ? f.valeursInterface->donneesGui : Valeur::vide()};
}

// --- findobj : le parcours de l'arbre -------------------------------------

void descendantsAxe(const Figure& f, const Axes& a, std::vector<Valeur>& sortie) {
    for (auto s = a.series.rbegin(); s != a.series.rend(); ++s) {
        if (s->maitre) continue;
        sortie.push_back(poigneeTrace(f.numero, a, s->identifiant));
        // Les bulles de données, enfants de leur série.
        enfantsBulles(f, a, *s, sortie);
    }
}

// Ceux d'un axe, d'une mosaïque ou d'un titre commun de la figure.
void descendantsCadre(const Figure& f, int identifiant, int profondeur,
                      std::vector<Valeur>& sortie) {
    if (profondeur <= 0) return;
    if (const auto m = mosaiqueDe(f, identifiant)) {
        for (int e : enfantsMosaique(f, *m)) {
            sortie.push_back(poigneeAxe(f.numero, e, classeAxes(f, e)));
            descendantsCadre(f, e, profondeur - 1, sortie);
        }
        return;
    }
    for (const auto& a : f.axes)
        if (a && a->identifiant == identifiant) descendantsAxe(f, *a, sortie);
}

// Ceux du conteneur CONTENEUR, ou de la figure s'il est nul.
void descendantsConteneur(const Figure& f, int conteneur, int profondeur,
                          std::vector<Valeur>& sortie) {
    if (profondeur <= 0) return;
    const Controle* porteur = conteneur ? trouverControle(f, conteneur) : nullptr;
    if (porteur && estDansArbre(porteur->genre)) {
        // Les nœuds d'un arbre viennent niveau après niveau, comme les rend
        // findall (page CheckBoxTree, CheckedNodesChangedData).
        for (int id : descendantsArbre(f, conteneur, profondeur))
            sortie.push_back(poigneeControle(f.numero, *trouverControle(f, id)));
        return;
    }
    for (const auto& e : rangerEnfants(f, conteneur)) {
        const Controle* c = e.second ? trouverControle(f, e.first) : nullptr;
        sortie.push_back(c ? poigneeControle(f.numero, *c)
                           : poigneeAxe(f.numero, e.first, classeAxes(f, e.first)));
        if (!c || c->genre == GenreControle::AppAxes)
            descendantsCadre(f, e.first, profondeur - 1, sortie);
        if (c && peutPorter(c->genre))
            descendantsConteneur(f, c->identifiant, profondeur - 1, sortie);
    }
}

// matlibre_descendants(H, profondeur) : les objets H et leurs descendants,
// dans l'ordre de MATLAB — la racine, les figures (la courante en tête),
// puis les enfants du plus récent au plus ancien. Profondeur Inf : tout.
FONCTION(fnDescendants) {
    (void)nargout;
    exigerArguments(args, 1, 2, "matlibre_descendants");
    int profondeur = 1000;
    if (args.size() > 1 && std::isfinite(args[1].scal()))
        profondeur = std::max(0, (int)args[1].scal());
    std::vector<Valeur> sortie;
    const Valeur& h = args[0];
    std::size_t n = h.nelem();
    for (std::size_t k = 0; k < n; ++k) {
        Valeur p;
        if (h.estNumerique()) {
            const int numero = (int)h.re[k];
            if (numero == 0) {
                p = Valeur::structureVide();
                p.poserChamp("Racine", Valeur::scalaire(1));
                p.classe = Classe::Objet;
                p.nomObjet = CLASSE_RACINE;
            } else if (it.figures.count(numero)) {
                p = poigneeFigure(numero);
            } else {
                continue;
            }
        } else if (h.classe == Classe::Objet) {
            p = elementPoignee(h, k);
        } else {
            continue;
        }
        sortie.push_back(p);
        if (p.nomObjet == CLASSE_RACINE) {
            if (profondeur == 0) continue;
            std::vector<int> numeros;
            if (it.figures.count(it.figureCourante)) numeros.push_back(it.figureCourante);
            for (auto f = it.figures.rbegin(); f != it.figures.rend(); ++f)
                if (f->second && f->first != it.figureCourante) numeros.push_back(f->first);
            for (int numero : numeros) {
                sortie.push_back(poigneeFigure(numero));
                descendantsConteneur(*it.figures[numero], 0, profondeur - 1, sortie);
            }
        } else if (estPoigneeFigure(p)) {
            auto f = it.figures.find((int)p.champ("NumeroFigure").scal());
            if (f != it.figures.end() && f->second)
                descendantsConteneur(*f->second, 0, profondeur, sortie);
        } else if (estPoigneeControle(p)) {
            auto f = it.figures.find((int)p.champ("NumeroFigure").scal());
            if (f == it.figures.end() || !f->second) continue;
            const Controle* c = trouverControle(*f->second,
                                                (int)p.champ("NumeroControle").scal());
            if (c && peutPorter(c->genre))
                descendantsConteneur(*f->second, c->identifiant, profondeur, sortie);
        } else if ((estClasseAxes(p.nomObjet) || estPoigneeMosaique(p)) &&
                   !p.aChamp("NumeroSerie")) {
            auto f = it.figures.find((int)p.champ("NumeroFigure").scal());
            if (f == it.figures.end() || !f->second) continue;
            descendantsCadre(*f->second, (int)p.champ("NumeroAxe").scal(), profondeur, sortie);
        }
    }
    return {tableauPoignees(sortie)};
}

// Les poignées d'un tableau, chacune sous sa classe, réunies en colonne :
// homogène si possible. findobj s'en sert pour rendre ce qu'il a gardé.
FONCTION(fnHomogeneiser) {
    (void)it;
    (void)nargout;
    exigerArguments(args, 1, 1, "matlibre_homogeneiser");
    const Valeur& h = args[0];
    if (h.classe != Classe::Objet || h.nelem() == 0) return {h.nelem() ? h : Valeur::vide()};
    std::vector<Valeur> elements;
    for (std::size_t k = 0; k < h.nelem(); ++k) elements.push_back(elementPoignee(h, k));
    return {tableauPoignees(elements)};
}

// Une valeur de propriété comparée à celle que findobj cherche : un texte
// sans égard à la casse, une couleur en texte ou en triplet, une poignée
// par ce qu'elle désigne, le reste par isequal.
FONCTION(fnProprieteEgale) {
    (void)nargout;
    exigerArguments(args, 2, 2, "matlibre_propriete_egale");
    const Valeur& a = args[0];
    const Valeur& b = args[1];
    const bool texteA = a.estTexte() || (a.estChaine() && a.nelem() == 1);
    const bool texteB = b.estTexte() || (b.estChaine() && b.nelem() == 1);
    if (texteA && texteB) return {Valeur::booleen(minuscules(a.versTexte()) ==
                                                  minuscules(b.versTexte()))};
    const bool tripletA = a.estNumerique() && a.nelem() == 3;
    const bool tripletB = b.estNumerique() && b.nelem() == 3;
    if ((texteA && tripletB) || (tripletA && texteB)) {
        std::string ca, cb;
        try {
            ca = couleurDepuisValeur(a);
            cb = couleurDepuisValeur(b);
        } catch (const ErreurMatlab&) {
            return {Valeur::booleen(false)};
        }
        return {Valeur::booleen(!ca.empty() && minuscules(ca) == minuscules(cb))};
    }
    if (a.classe == Classe::Objet && b.classe == Classe::Objet) {
        if (a.nelem() != b.nelem()) return {Valeur::booleen(false)};
        static const char* identite[] = {"NumeroFigure", "NumeroAxe", "NumeroSerie",
                                          "NumeroControle", "Cible", "Racine", "Cote",
                                          "NumeroBulle", "Curseur"};
        for (std::size_t k = 0; k < a.nelem(); ++k) {
            const Valeur x = elementPoignee(a, k), y = elementPoignee(b, k);
            if (x.nomObjet != y.nomObjet) return {Valeur::booleen(false)};
            for (const char* nom : identite) {
                const bool dansX = x.aChamp(nom), dansY = y.aChamp(nom);
                if (dansX != dansY) return {Valeur::booleen(false)};
                if (dansX && x.champ(nom).versTexte() != y.champ(nom).versTexte() &&
                    !(x.champ(nom).estNumerique() && y.champ(nom).estNumerique() &&
                      x.champ(nom).scal() == y.champ(nom).scal()))
                    return {Valeur::booleen(false)};
            }
        }
        return {Valeur::booleen(true)};
    }
    return it.appeler("isequal", {a, b}, 1);
}

// --- le geste simulé : ce que fait le clic, sans fenêtre -----------------

FONCTION(fnDeclencherControle) {
    (void)nargout;
    exigerArguments(args, 1, 4, "matlibre_declencher_controle");
    Valeur p = args[0].classe == Classe::Objet ? elementPoignee(args[0], 0) : args[0];
    if (args.size() > 1 && p.classe == Classe::Objet && p.aChamp("NumeroFigure") &&
        args[1].estTexte() && args[1].versTexte() == "context") {
        // Un clic droit : sur n'importe quel objet, figure et courbe comprises.
        executerEvenementControle(it, gesteClicDroit(it, p, {args.begin() + 2, args.end()}));
        return {};
    }
    if (args.size() == 3 && args[1].estTexte() && args[1].versTexte() == "scroll") {
        // La barre de défilement d'un conteneur, poussée jusqu'en [x y].
        EvenementControle e;
        e.figure = (int)p.champ("NumeroFigure").scal();
        e.controle = p.aChamp("NumeroControle") ? (int)p.champ("NumeroControle").scal() : 0;
        e.action = "scroll";
        e.valeur = vecteur(args[2], "Value");
        executerEvenementControle(it, e);
        return {};
    }
    if (estPoigneeFigure(p)) {
        // La réponse à la boîte d'uialert ou d'uiconfirm que la figure montre.
        const auto f = figureDuNumero(it, (int)p.champ("NumeroFigure").scal());
        EvenementControle reponse;
        reponse.figure = f->numero;
        for (const auto& c : f->controles)
            if (c.genre == GenreControle::AppDialogue && !estProgres(c))
                reponse.controle = c.identifiant;
        reponse.aValeur = true;
        reponse.valeur = {args.size() > 1 ? args[1].scal() : 1.0};
        executerEvenementControle(it, reponse);
        return {};
    }
    if (!estPoigneeControle(p))
        erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    Designe d = designe(it, p);
    if (estComposantApp(d.controle->genre)) {
        std::vector<Valeur> reste(args.begin() + 1, args.end());
        executerEvenementControle(it, gesteApp(it, *d.figure, *d.controle, reste));
        return {};
    }
    EvenementControle e;
    e.figure = d.figure->numero;
    e.controle = d.controle->identifiant;
    if (args.size() > 1) {
        const Valeur& v = args[1];
        if (v.estTexte() || v.estChaine() || v.estCellule()) {
            e.aTexte = true;
            e.texte = lignesDe(v, GenreControle::Saisie);
        } else {
            e.aValeur = true;
            e.valeur = vecteur(v, "Value");
        }
    } else if (d.controle->genre == GenreControle::Case ||
               d.controle->genre == GenreControle::Radio ||
               d.controle->genre == GenreControle::Bascule) {
        // Un clic sur une case la bascule.
        const bool coche = d.controle->valeur.size() == 1 &&
                           d.controle->valeur[0] == d.controle->maximum;
        e.aValeur = true;
        e.valeur = {coche ? d.controle->minimum : d.controle->maximum};
    }
    executerEvenementControle(it, e);
    return {};
}

// --- enveloppes -------------------------------------------------------------

std::vector<Valeur> appelerPrecedent(Builtin precedent, Interpreteur& it,
                                     std::vector<Valeur> a, int nargout) {
    Arguments arguments(a);
    return precedent(it, arguments, nargout);
}

// Une poignée scalaire que l'interface traite : un contrôle, ou une figure
// dont on lit ou écrit une propriété d'interface.
//
// L'axe d'« uiaxes » : sa place, son parent, son étiquette viennent de son
// composant ; ses bornes, ses graduations, ses courbes, de l'axe.
Controle* composantDeLAxe(Interpreteur& it, const Valeur& p, const std::string& nom,
                          std::shared_ptr<Figure>& f) {
    if (p.classe != Classe::Objet || p.nomObjet != CLASSE_UIAXES || p.nelem() != 1)
        return nullptr;
    static const char* noms[] = {"Position", "InnerPosition", "OuterPosition", "Units",
                                 "TightInset", "Layout", "Parent", "Visible", "Tag", "Type",
                                 "BackgroundColor", "DeleteFcn", "HandleVisibility",
                                 "BeingDeleted", "ContextMenu"};
    bool siennes = nom.empty();
    for (const char* n : noms)
        if (memeNom(nom, n)) siennes = true;
    if (!siennes) return nullptr;
    f = figureDuNumero(it, (int)p.champ("NumeroFigure").scal());
    return trouverControle(*f, (int)p.champ("NumeroAxe").scal());
}

bool lireInterface(Interpreteur& it, const Valeur& p, const std::string& nom,
                   Valeur& sortie) {
    std::shared_ptr<Figure> figureAxe;
    if (const Controle* c = composantDeLAxe(it, p, nom, figureAxe))
        return lireApp(it, *figureAxe, *c, nom, sortie);
    if (estPoigneeControle(p)) {
        Designe d = designe(it, p);
        return lireControle(it, *d.figure, *d.controle, nom, sortie);
    }
    if (estPoigneeFigure(p)) {
        auto f = it.figures.find((int)p.champ("NumeroFigure").scal());
        if (f == it.figures.end() || !f->second) return false;
        if (memeNom(nom, "Number") && f->second->application) {
            sortie = Valeur::vide();   // IntegerHandle vaut 'off'
            return true;
        }
        if (memeNom(nom, "Children") && !f->second->controles.empty()) {
            sortie = enfantsDuConteneur(*f->second, 0);
            return true;
        }
        if (!lireFigureInterface(*f->second, nom, sortie)) return false;
        // L'objet courant a pu être supprimé depuis le clic.
        if (memeNom(nom, "CurrentObject") && sortie.nelem() == 1) {
            const auto la = it.appeler("isgraphics", {sortie}, 1);
            if (la.empty() || !la[0].vrai()) sortie = poigneeVide();
        }
        return true;
    }
    return false;
}

bool ecrireInterface(Interpreteur& it, const Valeur& p, const std::string& nom,
                     const Valeur& v) {
    std::shared_ptr<Figure> figureAxe;
    if (const Controle* c = composantDeLAxe(it, p, nom, figureAxe)) {
        ecrireApp(it, *figureAxe, c->identifiant, nom, v);
        actualiserAxesApp(*figureAxe);
        return true;
    }
    if (estPoigneeControle(p)) {
        Designe d = designe(it, p);
        // Un panneau qui change de taille laisse à leur place les axes qu'il
        // porte et qui se mesurent en pixels.
        const TaillesConteneurs avant = taillesConteneurs(*d.figure);
        ecrireControle(it, *d.figure, d.controle->identifiant, nom, v);
        if (!avant.empty()) garderPlacesFixes(*d.figure, avant);
        if (d.figure->application) actualiserAxesApp(*d.figure);
        return true;
    }
    if (estPoigneeFigure(p)) {
        auto f = it.figures.find((int)p.champ("NumeroFigure").scal());
        if (f == it.figures.end() || !f->second) return false;
        if (memeNom(nom, "Position") && f->second->application && precedentEcrire) {
            const bool ecrite = precedentEcrire(it, p, nom, v);
            actualiserAxesApp(*f->second);
            return ecrite;
        }
        return ecrireFigureInterface(*f->second, nom, v);
    }
    return false;
}

Valeur lireElement(Interpreteur& it, const Valeur& p, const std::string& nom) {
    Valeur sortie;
    if (lireInterface(it, p, nom, sortie)) return sortie;
    auto r = appelerPrecedent(precedentGet, it, {p, Valeur::texte(nom)}, 1);
    return r.empty() ? Valeur::vide() : r[0];
}

// Toutes les propriétés d'un contrôle, pour « get(h) ».
Valeur toutesProprietes(Interpreteur& it, const Valeur& p) {
    Designe d = designe(it, p);
    if (estComposantApp(d.controle->genre)) {
        Valeur s = Valeur::structureVide();
        for (const auto& nom : proprietesApp(*d.controle)) {
            Valeur v;
            lireApp(it, *d.figure, *d.controle, nom, v);
            s.poserChamp(nom, v);
        }
        return s;
    }
    std::vector<const char*> noms = {"BackgroundColor", "BusyAction", "Callback", "Children",
                                     "DeleteFcn", "Enable", "Extent", "FontSize",
                                     "FontWeight", "ForegroundColor", "HandleVisibility",
                                     "HorizontalAlignment", "Interruptible", "Max", "Min",
                                     "Parent", "Position", "SliderStep", "String", "Style",
                                     "Tag", "Tooltip", "Type", "Units", "UserData", "Value",
                                     "Visible"};
    if (estConteneur(d.controle->genre)) {
        noms = {"BackgroundColor", "BorderType", "Children", "DeleteFcn", "FontSize",
                "FontWeight", "ForegroundColor", "HandleVisibility", "Parent", "Position",
                "Tag", "Title", "Type", "Units", "UserData", "Visible"};
        if (d.controle->genre == GenreControle::GroupeBoutons) {
            noms.push_back("SelectedObject");
            noms.push_back("SelectionChangedFcn");
            std::sort(noms.begin(), noms.end(),
                      [](const char* a, const char* b) { return std::string(a) < b; });
        }
    }
    Valeur s = Valeur::structureVide();
    for (const char* nom : noms) {
        Valeur v;
        lireControle(it, *d.figure, *d.controle, nom, v);
        s.poserChamp(nom, v);
    }
    return s;
}

FONCTION(fnGet) {
    if (args.empty() || args[0].classe != Classe::Objet ||
        !(demandeElements(args[0]) || estPoigneeFigure(args[0])))
        return precedentGet(it, args, nargout);
    const Valeur& h = args[0];
    if (args.size() == 1) {
        if (h.nelem() == 1 && estPoigneeControle(elementPoignee(h, 0)))
            return {toutesProprietes(it, elementPoignee(h, 0))};
        return precedentGet(it, args, nargout);
    }
    // get(h, {'String','Style'}) : une ligne par objet, une colonne par
    // propriété.
    if (args[1].estCellule()) {
        const std::size_t n = std::max<std::size_t>(1, h.nelem()), m = args[1].nelem();
        Valeur cellule = Valeur::celluleDims({(int)n, (int)m});
        for (std::size_t k = 0; k < n; ++k)
            for (std::size_t j = 0; j < m; ++j)
                cellule.cellules[j * n + k] =
                    lireElement(it, elementPoignee(h, k), args[1].cellules[j].versTexte());
        return {cellule};
    }
    const std::string nom = args[1].versTexte();
    if (h.nelem() == 1) {
        const Valeur p = elementPoignee(h, 0);
        Valeur sortie;
        if (lireInterface(it, p, nom, sortie)) return {sortie};
        return appelerPrecedent(precedentGet, it, {p, args[1]}, nargout);
    }
    // Plusieurs poignées : une cellule, une ligne par objet, comme MATLAB.
    Valeur cellule = Valeur::celluleDims({(int)h.nelem(), 1});
    for (std::size_t k = 0; k < h.nelem(); ++k)
        cellule.cellules[k] = lireElement(it, elementPoignee(h, k), nom);
    return {cellule};
}

FONCTION(fnSet) {
    if (args.empty() || args[0].classe != Classe::Objet ||
        !(demandeElements(args[0]) || estPoigneeFigure(args[0])))
        return precedentSet(it, args, nargout);
    const Valeur h = args[0];
    if ((args.size() - 1) % 2 != 0)
        erreur("MATLAB:hg:PairedArgs", "Invalid parameter/value pair arguments.");
    for (std::size_t e = 0; e < std::max<std::size_t>(1, h.nelem()); ++e) {
        const Valeur p = elementPoignee(h, e);
        for (std::size_t k = 1; k + 1 < args.size(); k += 2) {
            const std::string nom = args[k].versTexte();
            if (!ecrireInterface(it, p, nom, args[k + 1]))
                appelerPrecedent(precedentSet, it, {p, args[k], args[k + 1]}, 0);
        }
    }
    return {};
}

// « figure('CloseRequestFcn', @f, 'UserData', s, ...) » : la figure du
// graphique pose ce qu'elle connaît, l'interface le reste.
FONCTION(fnFigure) {
    std::vector<Valeur> garde, propres;
    std::size_t debut = 0;
    if (!args.empty() && !(args[0].estTexte() || args[0].estChaine())) debut = 1;
    for (std::size_t k = 0; k < debut; ++k) garde.push_back(args[k]);
    for (std::size_t k = debut; k < args.size(); k += 2) {
        const bool texte = args[k].estTexte() || args[k].estChaine();
        if (texte && k + 1 < args.size() && proprieteFigureInterface(args[k].versTexte())) {
            propres.push_back(args[k]);
            propres.push_back(args[k + 1]);
        } else {
            garde.push_back(args[k]);
            if (k + 1 < args.size()) garde.push_back(args[k + 1]);
        }
    }
    // « figure(f) » sur une fenêtre d'application la montre ; sa poignée
    // étant cachée, elle ne devient pas la figure courante.
    const int avant = it.figureCourante;
    auto r = appelerPrecedent(precedentFigure, it, garde, propres.empty() ? nargout : 1);
    if (!propres.empty()) {
        Figure& f = *figureCourante(it);
        for (std::size_t k = 0; k + 1 < propres.size(); k += 2)
            ecrireFigureInterface(f, propres[k].versTexte(), propres[k + 1]);
        if (nargout == 0) r.clear();
    }
    auto designee = it.figures.find(it.figureCourante);
    if (designee != it.figures.end() && designee->second && designee->second->application) {
        Valeur visibilite;
        lireFigureInterface(*designee->second, "HandleVisibility", visibilite);
        if (minuscules(visibilite.versTexte()) == "off") it.figureCourante = avant;
    }
    // figure n'est pas un point où MATLAB traite les rappels (page drawnow) :
    // y publier les figures montrait une figure à moitié construite au
    // milieu de la commande (« figure(11); patch(...) » paraissait sans ses
    // patchs).
    return r;
}

int figureDesignee(Interpreteur& it, const Valeur& v);

FONCTION(fnClf) {
    // clf(f) vise la figure f : celle-là devient courante le temps du clf
    // d'origine, qui ne lit que la figure courante.
    int numero = it.figureCourante;
    for (const auto& a : args)
        if (!(a.estTexte() || a.estChaine())) {
            const int n = figureDesignee(it, a);
            if (n) numero = n;
        }
    const int avant = it.figureCourante;
    it.figureCourante = numero;
    std::vector<Valeur> reste;
    for (const auto& a : args)
        if (a.estTexte() || a.estChaine()) reste.push_back(a);
    auto r = appelerPrecedent(precedentClf, it, reste, nargout);
    // Zéro : aucune figure courante, quand il n'y a que des fenêtres
    // d'UIFIGURE ; effacer l'une d'elles ne la rend pas courante.
    if (it.figures.count(avant) || (avant == 0 && numero != 0)) it.figureCourante = avant;
    // clf efface aussi les contrôles de la figure, enfants comme les axes.
    // Le numéro, non l'itérateur : un DeleteFcn peut fermer la figure.
    auto f = it.figures.find(numero);
    if (f != it.figures.end() && f->second) {
        std::vector<int> premiers;
        for (const auto& c : f->second->controles)
            if (c.parent == 0) premiers.push_back(c.identifiant);
        for (auto c = premiers.rbegin(); c != premiers.rend(); ++c)
            supprimerControle(it, numero, *c);
    }
    return r;
}

// drawnow : le dessin, puis les gestes en attente, que le bureau traite.
FONCTION(fnDrawnow) {
    auto r = precedentDrawnow(it, args, nargout);
    const bool sansRappels = !args.empty() && (args[0].estTexte() || args[0].estChaine()) &&
                             minuscules(args[0].versTexte()).find("nocallbacks") !=
                                 std::string::npos;
    if (!sansRappels) traiterRappels(it);
    if (!sansRappels && it.crochetTraiterEvenements) it.crochetTraiterEvenements(it);
    return r;
}

// DELAI secondes après DEBUT, un an au plus : au-delà, la durée convertie
// déborderait.
std::chrono::steady_clock::time_point apres(std::chrono::steady_clock::time_point debut,
                                            double delai) {
    return debut + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                       std::chrono::duration<double>(std::min(delai, 3.2e7)));
}

// Dort jusqu'au prochain rappel, 50 ms au plus — un Ctrl-C se voit entre
// deux sommes. Rend faux passé FIN. Ce que le programme a écrit paraît
// d'abord : la console garde sa sortie dans un tampon, et « disp(k), pause(1) »
// dans une boucle ne montrait rien avant la fin.
bool sommeiller(Interpreteur& it, std::chrono::steady_clock::time_point fin) {
    const auto maintenant = std::chrono::steady_clock::now();
    if (maintenant >= fin) return false;
    it.sortiePrincipale().flush();
    const auto reveil = std::min({fin, maintenant + std::chrono::milliseconds(50),
                                  prochainRappel(it, std::chrono::milliseconds(5))});
    if (reveil > maintenant) std::this_thread::sleep_for(reveil - maintenant);
    return true;
}

// pause : au bureau, l'attente traite les gestes, comme dans MATLAB ; en
// console, elle dort par tranches, pour qu'un Ctrl-C l'interrompe.
FONCTION(fnPause) {
    if (args.empty() || !args[0].estNumerique() || args[0].estVide())
        return precedentPause(it, args, nargout);
    const double s = args[0].scal();
    if (!(s >= 0) || !std::isfinite(s)) return precedentPause(it, args, nargout);
    const auto debut = std::chrono::steady_clock::now();
    if (it.crochetAttenteInterface) {
        if (s == 0) {
            traiterRappels(it);
            if (it.crochetTraiterEvenements) it.crochetTraiterEvenements(it);
        } else {
            it.crochetAttenteInterface(it, [] { return false; }, s);
        }
        return {};
    }
    if (s >= 3600 && !rappelsASuivre(it)) return precedentPause(it, args, nargout);
    const auto fin = apres(debut, s);
    do {
        verifierInterruption();
        traiterRappels(it, fin);
    } while (sommeiller(it, fin));
    return {};
}

// close : CloseRequestFcn d'abord, comme MATLAB (« eval(get(f,
// 'CloseRequestFcn')) ») ; 'force' l'ignore ; « close all » ne prend que
// les figures dont la poignée est visible, « close all hidden » et « close
// all force » toutes (« closes all figures », page close).
FONCTION(fnClose) {
    bool tout = false, force = false, cachees = false, boite = false;
    std::vector<int> numeros;
    auto ajouter = [&](int n) {
        if (it.figures.count(n) && std::find(numeros.begin(), numeros.end(), n) ==
                                       numeros.end())
            numeros.push_back(n);
    };
    for (const auto& a : args) {
        if (a.estTexte() || a.estChaine()) {
            const std::string t = minuscules(a.versTexte());
            if (t == "all") tout = true;
            else if (t == "force") force = true;
            else if (t == "hidden") cachees = true;
            else
                for (const auto& f : it.figures)
                    if (f.second && f.second->nom == a.versTexte()) ajouter(f.first);
        } else if (a.classe == Classe::Objet) {
            for (std::size_t k = 0; k < a.nelem(); ++k) {
                const Valeur p = elementPoignee(a, k);
                if (p.aChamp("NumeroFigure") && !p.aChamp("NumeroControle"))
                    ajouter((int)p.champ("NumeroFigure").scal());
                // « call the close function after completing your calculations »
                // (page ProgressDialog).
                if (!estPoigneeControle(p)) continue;
                const Designe d = designe(it, p);
                if (!estProgres(*d.controle)) continue;
                boite = true;
                supprimerControle(it, d.figure->numero, d.controle->identifiant);
            }
        } else if (a.estNumerique()) {
            for (double n : a.re) ajouter((int)n);
        }
    }
    if (tout) {
        for (const auto& f : it.figures) {
            if (!f.second) continue;
            Valeur visibilite;
            lireFigureInterface(*f.second, "HandleVisibility", visibilite);
            if (cachees || force || minuscules(visibilite.versTexte()) == "on") ajouter(f.first);
        }
    } else if (args.empty() || (numeros.empty() && !boite && (force || cachees))) {
        ajouter(it.figureCourante);
    }
    bool toutesFermees = true;
    for (int n : numeros) {
        auto f = it.figures.find(n);
        if (f == it.figures.end() || !f->second) continue;
        if (f->second->fermetureGeree && !force) {
            const int avant = it.figureCourante;
            it.figureCourante = n;
            demanderFermetureFigure(it, n);
            if ((avant == 0 || it.figures.count(avant)) && avant != n)
                it.figureCourante = avant;
            if (it.figures.count(n)) toutesFermees = false;
            continue;
        }
        supprimerFigure(it, n);
    }
    if (!it.figures.count(it.figureCourante))
        it.figureCourante = figureSuivante(it);
    if (nargout > 0) return {Valeur::scalaire(toutesFermees ? 1 : 0)};
    return {};
}

// --- uiwait, uiresume, waitfor ---------------------------------------------

void avertir(Interpreteur& it, const std::string& id, const std::string& message) {
    it.avertir(message, id);
}

// Le numéro de la figure que désigne un argument d'uiwait ou d'uiresume :
// son objet, son numéro, ou un objet qu'elle contient. 0 : aucune.
int figureDesignee(Interpreteur& it, const Valeur& v) {
    if (v.estNumerique() && v.estScalaire()) {
        const int n = (int)v.re[0];
        return it.figures.count(n) ? n : 0;
    }
    if (v.classe != Classe::Objet || v.nelem() != 1) return 0;
    const Valeur p = elementPoignee(v, 0);
    if (!p.aChamp("NumeroFigure")) return 0;
    const int n = (int)p.champ("NumeroFigure").scal();
    return it.figures.count(n) ? n : 0;
}

// Dort DELAI secondes par tranches, pour qu'un Ctrl-C l'interrompe, ou
// jusqu'à ce que FINI tienne.
void dormir(Interpreteur& it, double delai, const std::function<bool()>& fini) {
    const auto fin = apres(std::chrono::steady_clock::now(), delai);
    while (!fini()) {
        verifierInterruption();
        if (traiterRappels(it, fin) && fini()) break;
        if (!sommeiller(it, fin)) break;
    }
}

// La file des uiwait : chacun s'y inscrit le temps de son attente, et
// uiresume lève ceux de sa figure.
struct GardeAttente {
    Interpreteur& it;
    std::size_t rang;
    GardeAttente(Interpreteur& i, int figure) : it(i), rang(i.attentesInterface.size()) {
        Interpreteur::AttenteInterface a;
        a.figure = figure;
        it.attentesInterface.push_back(a);
    }
    ~GardeAttente() { it.attentesInterface.resize(rang); }
    bool levee() const { return it.attentesInterface[rang].levee; }
};

// matlibre_ui_attendre(F, DELAI) : uiwait. Au bureau, le fil de calcul
// attend en traitant les gestes, jusqu'à uiresume, la suppression de la
// figure ou le délai. Sans bureau, personne ne peut cliquer : une attente
// sans délai rendrait la main jamais ; elle avertit et rend la main.
FONCTION(fnUiAttendre) {
    (void)nargout;
    exigerArguments(args, 0, 2, "uiwait");
    int figure = 0;
    if (args.empty() || args[0].estVide()) figure = figureCourante(it)->numero;
    else figure = figureDesignee(it, args[0]);
    if (figure == 0) return {};
    double delai = -1;
    if (args.size() > 1 && !args[1].estVide()) {
        delai = args[1].scal();
        if (!(delai >= 0))
            erreur("MATLAB:uiwait:InvalidTimeout",
                   "The timeout must be a nonnegative number of seconds.");
    }
    GardeAttente garde(it, figure);
    auto fini = [&it, &garde, figure] { return garde.levee() || !it.figures.count(figure); };
    if (it.crochetAttenteInterface) {
        it.crochetAttenteInterface(it, fini, delai);
        return {};
    }
    if (delai >= 0) {
        dormir(it, delai, fini);
        return {};
    }
    const auto f = it.figures.find(figure);
    if (f != it.figures.end() && f->second && f->second->valeursInterface &&
        f->second->valeursInterface->autres.count("MatLibreBoiteStandard"))
        return {};
    avertir(it, "MatLibre:uiwait:NoDisplay",
            "UIWAIT returns at once without the desktop: there is no window in which to "
            "click.");
    return {};
}

FONCTION(fnUiReprendre) {
    (void)nargout;
    exigerArguments(args, 0, 1, "uiresume");
    int figure = 0;
    if (args.empty() || args[0].estVide()) {
        if (!it.figures.count(it.figureCourante)) return {};
        figure = it.figureCourante;
    } else {
        figure = figureDesignee(it, args[0]);
    }
    for (auto& a : it.attentesInterface)
        if (a.figure == figure) a.levee = true;
    return {};
}

// Un objet graphique encore là ?
bool objetExiste(Interpreteur& it, const Valeur& p) {
    if (estPoigneeFigure(p)) return it.figures.count((int)p.champ("NumeroFigure").scal()) > 0;
    if (estPoigneeControle(p)) {
        auto f = it.figures.find((int)p.champ("NumeroFigure").scal());
        return f != it.figures.end() && f->second &&
               trouverControle(*f->second, (int)p.champ("NumeroControle").scal());
    }
    try {
        it.lireProprieteObjet(p, "Type");
        return true;
    } catch (const ErreurMatlab&) {
        return false;
    }
}

// matlibre_attendre_objet(H[, PROP[, VALEUR]]) : waitfor.
FONCTION(fnAttendreObjet) {
    (void)nargout;
    exigerArguments(args, 1, 3, "waitfor");
    Valeur p = args[0];
    if (p.estNumerique() && p.estScalaire()) {
        if (!it.figures.count((int)p.re[0])) return {};
        p = poigneeFigure((int)p.re[0]);
    }
    if (p.classe != Classe::Objet || p.nelem() != 1) return {};
    p = elementPoignee(p, 0);
    // Un objet qui n'existe pas : waitfor rend la main aussitôt.
    if (!objetExiste(it, p)) return {};
    std::function<bool()> fini;
    if (args.size() == 1) {
        fini = [&it, p] { return !objetExiste(it, p); };
    } else {
        const std::string nom = args[1].versTexte();
        Valeur depart;
        try {
            depart = it.lireProprieteObjet(p, nom);
        } catch (const ErreurMatlab&) {
        }
        if (args.size() == 3) {
            const Valeur voulu = args[2];
            auto atteint = [&it, p, nom, voulu] {
                if (!objetExiste(it, p)) return true;
                try {
                    auto r = it.appeler("isequal", {it.lireProprieteObjet(p, nom), voulu}, 1);
                    return !r.empty() && r[0].vrai();
                } catch (const ErreurMatlab&) {
                    return false;
                }
            };
            if (atteint()) return {};
            fini = atteint;
        } else {
            fini = [&it, p, nom, depart] {
                if (!objetExiste(it, p)) return true;
                try {
                    auto r = it.appeler("isequal", {it.lireProprieteObjet(p, nom), depart}, 1);
                    return r.empty() || !r[0].vrai();
                } catch (const ErreurMatlab&) {
                    return false;
                }
            };
        }
    }
    if (it.crochetAttenteInterface) {
        it.crochetAttenteInterface(it, fini, -1);
        return {};
    }
    avertir(it, "MatLibre:waitfor:NoDisplay",
            "WAITFOR returns at once without the desktop: there is no window in which to "
            "click.");
    return {};
}

// --- boîtes standard : msgbox, errordlg, warndlg, helpdlg, waitbar ---------
//
// Comme dans MATLAB, ce sont des figures faites de contrôles : elles ont
// une poignée de figure, se ferment par close ou delete, s'attendent par
// uiwait(f). Dans le bureau, une fenêtre sans menu ni barre d'outils ;
// dans la console, rien ne s'affiche, et le message s'écrit sur la sortie
// pour ne pas se perdre.

// Les lignes d'un message, repliées vers soixante caractères : MATLAB
// replie le texte à la largeur de la boîte.
std::vector<std::string> lignesMessage(const Valeur& v) {
    std::vector<std::string> brutes = lignesDe(v, GenreControle::Texte);
    std::vector<std::string> lignes;
    for (const auto& b : brutes) {
        std::string reste = b;
        while (reste.size() > 60) {
            std::size_t coupe = reste.rfind(' ', 60);
            bool blanc = coupe != std::string::npos && coupe != 0;
            if (!blanc) {
                // Sans blanc, on coupe au début d'un caractère UTF-8, jamais
                // au milieu de ses octets.
                coupe = 60;
                while (coupe > 1 && ((unsigned char)reste[coupe] & 0xC0) == 0x80) --coupe;
            }
            lignes.push_back(reste.substr(0, coupe));
            reste = reste.substr(blanc ? coupe + 1 : coupe);
        }
        lignes.push_back(reste);
    }
    if (lignes.empty()) lignes.push_back("");
    return lignes;
}

std::shared_ptr<Figure> nouvelleFigureBoite(Interpreteur& it, const std::string& titre,
                                            int largeur, int hauteur, const char* marque) {
    // Une boîte n'a pas de numéro de figure ordinaire (IntegerHandle 'off'
    // dans MATLAB).
    const int numero = numeroCacheLibre(it);
    auto f = std::make_shared<Figure>();
    f->numero = numero;
    f->nom = titre;
    f->titreNumero = false;
    f->sansMenu = true;
    f->sansOutils = true;
    f->couleur = "#F0F0F0";
    f->largeur = largeur;
    f->hauteur = hauteur;
    it.figures[numero] = f;
    ValeursInterface& vals = valeursDe(*f);
    vals.autres["MatLibreBoiteStandard"] = Valeur::texte(marque);
    // Une boîte cache sa poignée hors de ses rappels, comme dans MATLAB :
    // « close all » et findobj la laissent (findall la trouve).
    vals.autres["HandleVisibility"] = Valeur::texte("callback");
    vals.autres["MenuBar"] = Valeur::texte("none");
    vals.autres["ToolBar"] = Valeur::texte("none");
    return f;
}

int ajouterControleBoite(Figure& f, GenreControle genre, double x, double y, double l,
                         double h, const std::vector<std::string>& chaine,
                         const Valeur& rappel, const std::string& etiquette) {
    Controle c;
    c.identifiant = f.prochainIdentifiant++;
    c.genre = genre;
    c.position[0] = x;
    c.position[1] = y;
    c.position[2] = l;
    c.position[3] = h;
    c.chaine = chaine;
    c.etiquette = etiquette;
    if (genre == GenreControle::Texte) c.alignement = "left";
    f.controles.push_back(c);
    ValeursControle& vals = valeursDe(f, c.identifiant);
    vals.rappel = rappel;
    return c.identifiant;
}

bool estBoite(const Figure& f, const char* marque) {
    if (!f.valeursInterface) return false;
    auto a = f.valeursInterface->autres.find("MatLibreBoiteStandard");
    return a != f.valeursInterface->autres.end() && a->second.versTexte() == marque;
}

// matlibre_boite(GENRE, TITRE, MESSAGE, ICONE, MODE) : la boîte de msgbox,
// errordlg, warndlg et helpdlg. MODE : 'non-modal', 'modal', 'replace'.
FONCTION(fnBoite) {
    (void)nargout;
    exigerArguments(args, 5, 5, "matlibre_boite");
    const std::string genre = args[0].versTexte();
    const std::string titre = args[1].versTexte();
    const std::vector<std::string> lignes = lignesMessage(args[2]);
    const std::string icone = args[3].versTexte();
    const std::string mode = minuscules(args[4].versTexte());
    // Sans bureau, le message s'écrit : errordlg dans un script lancé en
    // console ne doit pas se taire.
    if (!it.crochetDialogue) {
        if (!titre.empty()) it.sortie() << "--- " << titre << " ---\n";
        for (const auto& l : lignes) it.sortie() << l << "\n";
        it.sortie().flush();
    }
    // helpdlg reprend la boîte d'aide de même titre et y change le message ;
    // 'modal' et 'replace' modifient la plus récente boîte de même titre et
    // ferment les autres (page errordlg). La boîte reprise garde sa poignée.
    int reprise = 0;
    for (const auto& kv : it.figures) {
        if (!kv.second || kv.second->nom != titre || !estBoite(*kv.second, "boite")) continue;
        bool aide = false;
        for (const auto& c : kv.second->controles)
            if (c.etiquette == "IconAxes" && c.icone == "help") aide = true;
        if (genre == "help" ? aide : (mode == "modal" || mode == "replace")) reprise = kv.first;
    }
    if (reprise && genre != "help") {
        std::vector<int> autres;
        for (const auto& kv : it.figures)
            if (kv.first != reprise && kv.second && kv.second->nom == titre &&
                estBoite(*kv.second, "boite"))
                autres.push_back(kv.first);
        for (int n : autres) it.figures.erase(n);
        if (!it.figures.count(it.figureCourante))
            it.figureCourante = figureSuivante(it);
    }
    std::shared_ptr<Figure> f;
    if (reprise) {
        f = it.figures[reprise];
        f->controles.clear();
        if (f->valeursInterface) f->valeursInterface->controles.clear();
    }
    std::size_t longueur = 0;
    for (const auto& l : lignes) longueur = std::max(longueur, l.size());
    const bool avecIcone = !icone.empty() && icone != "none";
    const double gauche = avecIcone ? 56 : 14;
    const double largeurTexte = std::max(120.0, 6.5 * (double)longueur + 8);
    const double hauteurTexte = 16.0 * (double)lignes.size() + 4;
    const int largeur = (int)std::max(200.0, gauche + largeurTexte + 14);
    const int hauteur = (int)std::max(avecIcone ? 100.0 : 90.0, hauteurTexte + 64);
    if (f) {
        f->largeur = largeur;
        f->hauteur = hauteur;
    } else {
        f = nouvelleFigureBoite(it, titre, largeur, hauteur, "boite");
    }
    if (mode == "modal") valeursDe(*f).autres["WindowStyle"] = Valeur::texte("modal");
    ajouterControleBoite(*f, GenreControle::Texte, gauche, 50, largeurTexte, hauteurTexte,
                         lignes, Valeur::vide(), "MessageBox");
    if (avecIcone) {
        const int id = ajouterControleBoite(*f, GenreControle::Texte, 14, hauteur - 50, 32, 32,
                                            {}, Valeur::vide(), "IconAxes");
        trouverControle(*f, id)->icone = icone;
    }
    ajouterControleBoite(*f, GenreControle::Bouton, (largeur - 70) / 2.0, 12, 70, 26, {"OK"},
                         Valeur::texte("delete(gcbf)"), "OKButton");
    return {poigneeFigure(f->numero)};
}

// matlibre_jauge(X, MESSAGE, F, NOM, ANNULER) : waitbar. F vide crée la
// barre, sinon met à jour celle de F ; MESSAGE vide ([]) garde le texte ;
// ANNULER, un rappel, ajoute le bouton Cancel (et CloseRequestFcn).
FONCTION(fnJauge) {
    (void)nargout;
    exigerArguments(args, 5, 5, "matlibre_jauge");
    const double x = std::min(1.0, std::max(0.0, args[0].estVide() ? 0.0 : args[0].scal()));
    std::shared_ptr<Figure> f;
    if (!args[2].estVide()) {
        const int numero = figureDesignee(it, args[2]);
        if (!numero || !estBoite(*it.figures[numero], "jauge"))
            erreur("MATLAB:waitbar:InvalidSecondInput",
                   "The second input must be a handle to a wait bar.");
        f = it.figures[numero];
    } else {
        const bool annuler = !args[4].estVide();
        f = nouvelleFigureBoite(it, args[3].versTexte(), 360, annuler ? 110 : 80, "jauge");
        f->etiquette = "TMWWaitbar";
        ajouterControleBoite(*f, GenreControle::Texte, 14, annuler ? 76 : 46, 332, 20, {},
                             Valeur::vide(), "WaitbarMessage");
        const int id = ajouterControleBoite(*f, GenreControle::Texte, 14, annuler ? 48 : 18, 332,
                                            18, {}, Valeur::vide(), "WaitbarAxes");
        trouverControle(*f, id)->jauge = 0;
        if (annuler) {
            const Valeur rappel = rappelOuErreur(args[4], "CreateCancelBtn");
            ajouterControleBoite(*f, GenreControle::Bouton, 145, 10, 70, 26, {"Cancel"}, rappel,
                                 "TMWWaitbarCancelButton");
            ecrireFigureInterface(*f, "CloseRequestFcn", rappel);
        }
    }
    for (auto& c : f->controles) {
        if (c.etiquette == "WaitbarAxes" && c.jauge != x) {
            // La fraction se lit aussi par Value.
            c.jauge = x;
            c.valeur = {x};
            ++c.revision;
        }
        // [] garde le message ; '' l'efface.
        if (c.etiquette == "WaitbarMessage" && !(args[1].estNumerique() && args[1].estVide())) {
            c.chaine = lignesDe(args[1], GenreControle::Texte);
            ++c.revision;
        }
    }
    return {poigneeFigure(f->numero)};
}

// waitbar(x) sans poignée : la barre la plus récente.
FONCTION(fnJaugeCourante) {
    (void)args;
    (void)nargout;
    int numero = 0;
    for (const auto& f : it.figures)
        if (f.second && estBoite(*f.second, "jauge")) numero = f.first;
    return {numero ? poigneeFigure(numero) : Valeur::vide()};
}

// --- boîtes modales ------------------------------------------------------

FONCTION(fnDialogue) {
    (void)nargout;
    exigerArguments(args, 1, 1, "matlibre_dialogue");
    if (!it.crochetDialogue)
        erreur("MatLibre:dialog:NoDisplay",
               "This dialog box needs the MatLibre desktop: there is no window to show it in.");
    return {it.crochetDialogue(it, args[0])};
}

FONCTION(fnAvecBureau) {
    (void)args;
    (void)nargout;
    return {Valeur::booleen((bool)it.crochetDialogue)};
}

FONCTION(fnTerminal) {
    (void)it;
    (void)args;
    (void)nargout;
#ifdef _WIN32
    return {Valeur::booleen(_isatty(_fileno(stdin)) != 0)};
#else
    return {Valeur::booleen(isatty(fileno(stdin)) != 0)};
#endif
}

// --- vue d'une poignée ------------------------------------------------------

bool vueControle(Interpreteur& it, const Valeur& objet, Valeur& vue) {
    if (!estPoigneeControle(objet) &&
        !(objet.nomObjet == CLASSE_GRAPHIQUE && objet.aChamp(CHAMP_CLASSE)))
        return false;
    if (objet.nelem() != 1) {
        // Un tableau mêlé dit la sorte de chaque élément : l'affichage s'en charge.
        if (objet.nomObjet == CLASSE_GRAPHIQUE) return false;
        vue = Valeur::structureVide();
        vue.classe = Classe::Objet;
        // Des composants d'application se nomment par leur classe.
        const std::size_t point = objet.nomObjet.rfind('.');
        vue.nomObjet = objet.nomObjet == CLASSE_CONTROLE || point == std::string::npos
                           ? "UIControl" : objet.nomObjet.substr(point + 1);
        vue.dims = objet.dims;
        return true;
    }
    // L'élément d'un tableau mêlé : sous sa vraie classe. Une figure, un
    // axe, une courbe se montrent comme sans nous.
    const Valeur p = elementPoignee(objet, 0);
    if (!estPoigneeControle(p)) return precedentVue && precedentVue(it, p, vue);
    vue = Valeur::structureVide();
    vue.classe = Classe::Objet;
    Designe d = designe(it, p);
    std::vector<const char*> noms;
    std::string classe;
    if (estComposantApp(d.controle->genre)) {
        classe = nomCourtApp(*d.controle);
        noms = proprietesVueApp(*d.controle);
    } else if (d.controle->genre == GenreControle::Panneau) {
        classe = "Panel";
        noms = {"Title", "BackgroundColor", "Position", "Units"};
    } else if (d.controle->genre == GenreControle::GroupeBoutons) {
        classe = "ButtonGroup";
        noms = {"Title", "BackgroundColor", "SelectedObject", "SelectionChangedFcn",
                "Position", "Units"};
    } else {
        classe = "UIControl";
        noms = {"Style", "String", "BackgroundColor", "Callback", "Value", "Position",
                "Units"};
    }
    for (const char* nom : noms) {
        Valeur v;
        lireControle(it, *d.figure, *d.controle, nom, v);
        vue.poserChamp(nom, v);
    }
    std::string precision = estConteneur(d.controle->genre) ||
                                    d.controle->genre == GenreControle::AppAxes ||
                                    estProgres(*d.controle)
                                ? d.controle->titre
                            : d.controle->chaine.empty()    ? std::string()
                                                            : d.controle->chaine[0];
    vue.nomObjet = classe;
    if (!precision.empty() && precision.find('.') == std::string::npos)
        vue.nomObjet = classe + " (" + precision + ")";
    return true;
}

}  // namespace controles
using namespace controles;

void enregistrerControles(Interpreteur& it) {
    // Les natives et les crochets enveloppés sont communs au processus ;
    // on les prend une fois, après les poignées graphiques.
    static std::once_flag pose;
    std::call_once(pose, [&it] {
        auto prendre = [&it](const char* nom) {
            const EntreeNative* e = it.natif(nom);
            return e ? e->fonction : nullptr;
        };
        precedentSet = prendre("set");
        precedentGet = prendre("get");
        precedentFigure = prendre("figure");
        precedentClf = prendre("clf");
        precedentDrawnow = prendre("drawnow");
        precedentPause = prendre("pause");
        precedentLire = crochetLirePropriete;
        precedentEcrire = crochetEcrirePropriete;
        precedentSupprimer = crochetSupprimerGraphique;
        precedentVue = crochetVueGraphique;
        crochetLirePropriete = [](Interpreteur& m, const Valeur& objet, const std::string& nom,
                                  Valeur& sortie) {
            if (objet.classe == Classe::Objet && objet.nelem() == 1) {
                const Valeur p = elementPoignee(objet, 0);
                if (lireInterface(m, p, nom, sortie)) return true;
                if (p.nomObjet != objet.nomObjet)
                    return precedentLire && precedentLire(m, p, nom, sortie);
            }
            return precedentLire && precedentLire(m, objet, nom, sortie);
        };
        crochetEcrirePropriete = [](Interpreteur& m, const Valeur& objet,
                                    const std::string& nom, const Valeur& valeur) {
            if (objet.classe == Classe::Objet && objet.nelem() == 1) {
                const Valeur p = elementPoignee(objet, 0);
                if (ecrireInterface(m, p, nom, valeur)) return true;
                if (p.nomObjet != objet.nomObjet)
                    return precedentEcrire && precedentEcrire(m, p, nom, valeur);
            }
            return precedentEcrire && precedentEcrire(m, objet, nom, valeur);
        };
        crochetSupprimerGraphique = [](Interpreteur& m, const Valeur& objet) {
            // delete(f) : les DeleteFcn des contrôles de la figure passent.
            if (estPoigneeFigure(objet) || (objet.classe == Classe::Objet &&
                                             objet.nomObjet == CLASSE_FIGURE)) {
                for (std::size_t k = 0; k < objet.nelem(); ++k) {
                    const Valeur n = objet.champ("NumeroFigure", k);
                    if (n.estNumerique() && !n.estVide()) supprimerFigure(m, (int)n.scal());
                }
                return true;
            }
            // Un axe d'« uiaxes » part avec son composant.
            if (objet.classe == Classe::Objet && objet.nomObjet == CLASSE_UIAXES &&
                !objet.aChamp("NumeroSerie")) {
                for (std::size_t k = 0; k < objet.nelem(); ++k)
                    supprimerControle(m, (int)objet.champ("NumeroFigure", k).scal(),
                                      (int)objet.champ("NumeroAxe", k).scal());
                return true;
            }
            if (!demandeElements(objet))
                return precedentSupprimer && precedentSupprimer(m, objet);
            for (std::size_t k = 0; k < objet.nelem(); ++k) {
                const Valeur p = elementPoignee(objet, k);
                if (estPoigneeControle(p))
                    supprimerControle(m, (int)p.champ("NumeroFigure").scal(),
                                      (int)p.champ("NumeroControle").scal());
                else if (p.nomObjet == CLASSE_UIAXES && !p.aChamp("NumeroSerie"))
                    supprimerControle(m, (int)p.champ("NumeroFigure").scal(),
                                      (int)p.champ("NumeroAxe").scal());
                else if (estPoigneeFigure(p))
                    supprimerFigure(m, (int)p.champ("NumeroFigure").scal());
                else if (precedentSupprimer)
                    precedentSupprimer(m, p);
            }
            return true;
        };
        crochetVueGraphique = [](Interpreteur& m, const Valeur& objet, Valeur& vue) {
            if (vueControle(m, objet, vue)) return true;
            return precedentVue && precedentVue(m, objet, vue);
        };
    });
    auto aide = [&it](const char* nom) {
        const EntreeNative* e = it.natif(nom);
        return e ? e->aide : std::string();
    };
    it.enregistrer("set", fnSet, "graphique", aide("set"));
    it.enregistrer("get", fnGet, "graphique", aide("get"));
    it.enregistrer("figure", fnFigure, "graphique", aide("figure"));
    it.enregistrer("clf", fnClf, "graphique", aide("clf"));
    it.enregistrer("drawnow", fnDrawnow, "graphique", aide("drawnow"));
    it.enregistrer("pause", fnPause, "temps", aide("pause"));
    it.enregistrer("close", fnClose, "graphique", aide("close"));
    it.enregistrer("matlibre_uicontrol", fnUicontrol, "interface",
                   "matlibre_uicontrol  (interne) Cree un uicontrol ; voir UICONTROL.");
    it.enregistrer("matlibre_uiconteneur", fnUiconteneur, "interface",
                   "matlibre_uiconteneur  (interne) Cree un uipanel ou un uibuttongroup.");
    it.enregistrer("matlibre_rappel_courant", fnRappelCourant, "interface",
                   "matlibre_rappel_courant  (interne) L'objet et la figure du rappel.");
    it.enregistrer("matlibre_guidata", fnGuidata, "interface",
                   "matlibre_guidata  (interne) Les donnees d'une interface ; voir GUIDATA.");
    it.enregistrer("matlibre_descendants", fnDescendants, "interface",
                   "matlibre_descendants  (interne) Les objets graphiques et leurs "
                   "descendants.");
    it.enregistrer("matlibre_homogeneiser", fnHomogeneiser, "interface",
                   "matlibre_homogeneiser  (interne) Un tableau de poignees sous sa classe.");
    it.enregistrer("matlibre_ui_attendre", fnUiAttendre, "interface",
                   "matlibre_ui_attendre  (interne) L'attente de UIWAIT.");
    it.enregistrer("matlibre_ui_reprendre", fnUiReprendre, "interface",
                   "matlibre_ui_reprendre  (interne) La reprise de UIRESUME.");
    it.enregistrer("matlibre_attendre_objet", fnAttendreObjet, "interface",
                   "matlibre_attendre_objet  (interne) L'attente de WAITFOR.");
    it.enregistrer("matlibre_boite", fnBoite, "interface",
                   "matlibre_boite  (interne) La figure de MSGBOX, ERRORDLG, WARNDLG, HELPDLG.");
    it.enregistrer("matlibre_jauge", fnJauge, "interface",
                   "matlibre_jauge  (interne) La figure de WAITBAR.");
    it.enregistrer("matlibre_jauge_courante", fnJaugeCourante, "interface",
                   "matlibre_jauge_courante  (interne) La barre d'attente la plus recente.");
    it.enregistrer("matlibre_dialogue", fnDialogue, "interface",
                   "matlibre_dialogue  (interne) Une boite modale du bureau.");
    it.enregistrer("matlibre_avec_bureau", fnAvecBureau, "interface",
                   "matlibre_avec_bureau  (interne) Vrai dans le bureau.");
    it.enregistrer("matlibre_terminal", fnTerminal, "interface",
                   "matlibre_terminal  (interne) Vrai si l'entree est un terminal.");
    it.enregistrer("matlibre_propriete_egale", fnProprieteEgale, "interface",
                   "matlibre_propriete_egale  (interne) Comparaison de FINDOBJ.");
    it.enregistrer("matlibre_declencher_controle", fnDeclencherControle, "interface",
                   "matlibre_declencher_controle  (interne) Le geste d'un utilisateur sur "
                   "un controle, sans fenetre.");
}

}  // namespace matlibre
