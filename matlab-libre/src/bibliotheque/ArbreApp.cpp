// ArbreApp.cpp — « uitree » et « uitreenode » : l'arbre d'une fenêtre
// d'application, ses nœuds, leur ordre, leur dépliage, leur sélection et
// leurs cases à cocher.
//
// Un nœud est un contrôle comme les autres (Controle, Graphique.h) dont le
// parent est un arbre ou un nœud, mais il n'a ni place ni widget à lui : le
// bureau montre l'arbre entier d'un seul widget. Toucher à un nœud change
// donc la révision de son arbre.
//
// Les propriétés et les événements suivent les pages Tree, CheckBoxTree,
// TreeNode, uitreenode, expand, collapse et move de MathWorks.
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "ControlesInternes.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

using namespace controles;

namespace {

using Fratries = std::map<int, std::vector<int>>;

const int COCHE = 2, PARTIELLE = 1;

// Les nœuds de chaque parent, dans l'ordre où l'arbre les montre.
Fratries fratries(const Figure& f) {
    std::map<int, std::vector<const Controle*>> rangs;
    for (const auto& c : f.controles)
        if (c.genre == GenreControle::AppNoeud) rangs[c.parent].push_back(&c);
    Fratries sortie;
    for (auto& r : rangs) {
        std::stable_sort(r.second.begin(), r.second.end(),
                         [](const Controle* a, const Controle* b) {
                             return a->app.rang < b->app.rang;
                         });
        for (const Controle* c : r.second) sortie[r.first].push_back(c->identifiant);
    }
    return sortie;
}

// Les descendants de RACINE, niveau après niveau : « first lists all checked
// nodes in the first level of the tree in the order in which they appear
// [...]. Then [...] the second level » (page CheckBoxTree).
std::vector<int> parNiveaux(const Fratries& tous, int racine, int profondeur) {
    std::vector<int> sortie, niveau = {racine};
    for (int k = 0; k < profondeur && !niveau.empty(); ++k) {
        std::vector<int> suivant;
        for (int id : niveau) {
            const auto e = tous.find(id);
            if (e != tous.end()) suivant.insert(suivant.end(), e->second.begin(),
                                                e->second.end());
        }
        sortie.insert(sortie.end(), suivant.begin(), suivant.end());
        niveau = suivant;
    }
    return sortie;
}

bool aCases(const Controle& arbre) { return arbre.app.variante == "checkbox"; }

int arbreDe(const Figure& f, int identifiant) {
    const Controle* c = trouverControle(f, identifiant);
    while (c && c->genre == GenreControle::AppNoeud) c = trouverControle(f, c->parent);
    return c && c->genre == GenreControle::AppArbre ? c->identifiant : 0;
}

Valeur poignees(const Figure& f, const std::vector<int>& identifiants) {
    std::vector<Valeur> v;
    for (int id : identifiants)
        if (const Controle* c = trouverControle(f, id)) v.push_back(poigneeControle(f.numero, *c));
    return tableauPoignees(v);
}

// Une case de parent dit celles de ses enfants : cochée s'ils le sont tous
// (« If CheckedNodes contains all the children of a parent node, the parent
// node is automatically added »), partielle s'ils ne le sont qu'en partie.
// Un nœud qu'on est en train de supprimer ne compte plus sur les siens.
int recalculerCoche(Figure& f, const Fratries& tous, int identifiant) {
    Controle* c = trouverControle(f, identifiant);
    if (!c) return 0;
    const auto enfants = tous.find(identifiant);
    if (enfants == tous.end()) {
        if (c->app.coche == PARTIELLE) c->app.coche = 0;
        return c->app.coche;
    }
    bool toutes = true, aucune = true;
    for (int e : enfants->second) {
        const int coche = recalculerCoche(f, tous, e);
        toutes = toutes && coche == COCHE;
        aucune = aucune && coche == 0;
    }
    if (!c->app.suppression) c->app.coche = toutes ? COCHE : aucune ? 0 : PARTIELLE;
    return c->app.coche;
}

void recalculerCoches(Figure& f, const Fratries& tous, int arbre) {
    const auto premiers = tous.find(arbre);
    if (premiers == tous.end()) return;
    for (int id : premiers->second) recalculerCoche(f, tous, id);
}

// Coche ou décoche un nœud et tout ce qu'il porte.
void cocher(Figure& f, const Fratries& tous, int identifiant, bool coche) {
    std::vector<int> touches = parNiveaux(tous, identifiant, 1000000);
    touches.push_back(identifiant);
    for (int id : touches)
        if (Controle* c = trouverControle(f, id)) c->app.coche = coche ? COCHE : 0;
}

// Après un départ ou un déplacement : un nœud qui n'est plus là n'est plus
// choisi, et les cases des parents se recalculent.
void assainir(Figure& f, int arbre) {
    Controle* a = trouverControle(f, arbre);
    if (!a) return;
    const Fratries tous = fratries(f);
    const std::vector<int> siens = parNiveaux(tous, arbre, 1000000);
    const std::set<int> presents(siens.begin(), siens.end());
    a->valeur.erase(std::remove_if(a->valeur.begin(), a->valeur.end(),
                                   [&](double id) { return !presents.count((int)id); }),
                    a->valeur.end());
    if (aCases(*a)) recalculerCoches(f, tous, arbre);
    ++a->revision;
}

// Les nœuds de l'arbre ARBRE que V désigne ; NOM est la propriété écrite.
std::vector<int> noeudsDesignes(const Figure& f, int arbre, const Valeur& v,
                                const std::string& nom) {
    std::vector<int> sortie;
    if (v.estVide()) return sortie;
    for (std::size_t k = 0; v.classe == Classe::Objet && k < v.nelem(); ++k) {
        const Valeur p = elementPoignee(v, k);
        if (!estPoigneeControle(p) || (int)p.champ("NumeroFigure").scal() != f.numero) break;
        const int id = (int)p.champ("NumeroControle").scal();
        if (arbreDe(f, id) != arbre || id == arbre) break;
        if (std::find(sortie.begin(), sortie.end(), id) == sortie.end()) sortie.push_back(id);
        if (k + 1 == v.nelem()) return sortie;
    }
    erreur("MATLAB:hg:InvalidProperty", "Invalid value for '" + nom +
           "' property: specify TreeNode objects that belong to the tree.");
}

std::vector<int> choisis(const Controle& arbre) {
    std::vector<int> ids;
    for (double v : arbre.valeur) ids.push_back((int)v);
    return ids;
}

// Ce que valent les cases, rangé comme l'événement le donne.
struct EtatCases {
    std::vector<int> cochees, partielles, feuilles, parents;
};
EtatCases etatCases(const Figure& f, int arbre) {
    EtatCases etat;
    const Fratries tous = fratries(f);
    for (int id : parNiveaux(tous, arbre, 1000000)) {
        const int coche = trouverControle(f, id)->app.coche;
        if (coche == PARTIELLE) etat.partielles.push_back(id);
        if (coche != COCHE) continue;
        etat.cochees.push_back(id);
        (tous.count(id) ? etat.parents : etat.feuilles).push_back(id);
    }
    return etat;
}

// Place le nœud IDENTIFIANT juste après FRERE, ou juste avant.
void ranger(Figure& f, int identifiant, int frere, bool avant) {
    const Controle* c = trouverControle(f, identifiant);
    if (!c || identifiant == frere) return;
    std::vector<int> fratrie = fratries(f)[c->parent];
    fratrie.erase(std::remove(fratrie.begin(), fratrie.end(), identifiant), fratrie.end());
    auto place = std::find(fratrie.begin(), fratrie.end(), frere);
    if (place != fratrie.end() && !avant) ++place;
    fratrie.insert(place, identifiant);
    for (std::size_t k = 0; k < fratrie.size(); ++k)
        trouverControle(f, fratrie[k])->app.rang = (int)k + 1;
    signalerArbre(f, identifiant);
}

}  // namespace

namespace controles {

bool peutPorter(GenreControle g) {
    return estConteneur(g) || estDansArbre(g) || estMenu(g) || g == GenreControle::AppBarre;
}

int niveauNoeud(const Figure& f, const Controle* noeud) {
    int niveau = 0;
    for (const Controle* p = noeud; p && p->genre == GenreControle::AppNoeud;
         p = trouverControle(f, p->parent))
        ++niveau;
    return niveau;
}

bool estDansArbre(GenreControle g) {
    return g == GenreControle::AppArbre || g == GenreControle::AppNoeud;
}

std::vector<int> descendantsArbre(const Figure& f, int identifiant, int profondeur) {
    return parNiveaux(fratries(f), identifiant, profondeur);
}

void signalerArbre(Figure& f, int identifiant) {
    if (Controle* a = trouverControle(f, arbreDe(f, identifiant))) ++a->revision;
}

void accueillirNoeud(Figure& f, int identifiant) {
    Controle* c = trouverControle(f, identifiant);
    if (!c) return;
    int dernier = 0;
    for (const auto& e : f.controles)
        if (e.parent == c->parent && e.genre == GenreControle::AppNoeud &&
            e.identifiant != identifiant)
            dernier = std::max(dernier, e.app.rang);
    c->app.rang = dernier + 1;
    // « If CheckedNodes contains a parent node, all the children of the
    // parent node are automatically added to CheckedNodes » : à la lettre,
    // l'enfant qui arrive aussi.
    const Controle* parent = trouverControle(f, c->parent);
    if (parent && parent->genre == GenreControle::AppNoeud && parent->app.coche == COCHE)
        cocher(f, fratries(f), identifiant, true);
    // Il arrive coché, d'un autre arbre peut-être : ses nouveaux parents
    // comptent sa case.
    const int arbre = arbreDe(f, identifiant);
    if (c->app.coche != 0 && arbre && aCases(*trouverControle(f, arbre)))
        recalculerCoches(f, fratries(f), arbre);
    signalerArbre(f, identifiant);
}

void departNoeud(Figure& f, int ancienParent) {
    const Controle* p = trouverControle(f, ancienParent);
    if (!p || p->app.suppression) return;   // il s'en va avec les siens
    if (const int arbre = arbreDe(f, ancienParent)) assainir(f, arbre);
}

bool lireArbre(const Figure& f, const Controle& c, const std::string& nom, Valeur& sortie) {
    if (nom == "Children") sortie = poignees(f, descendantsArbre(f, c.identifiant, 1));
    else if (nom == "SelectedNodes") sortie = poignees(f, choisis(c));
    else if (nom == "CheckedNodes") sortie = poignees(f, etatCases(f, c.identifiant).cochees);
    else return false;
    return true;
}

bool ecrireArbre(Figure& f, int identifiant, const std::string& nom, const Valeur& v) {
    if (nom != "SelectedNodes" && nom != "CheckedNodes") return false;
    const std::vector<int> noeuds = noeudsDesignes(f, identifiant, v, nom);
    Controle* c = trouverControle(f, identifiant);
    if (nom == "SelectedNodes") {
        if (noeuds.size() > 1 && !c->app.multiple)
            erreur("MATLAB:hg:InvalidProperty",
                   aCases(*c) ? "Invalid value for 'SelectedNodes' property: a check box tree "
                                "selects one node at most."
                              : "Invalid value for 'SelectedNodes' property: set 'Multiselect' "
                                "to 'on' to select several nodes.");
        c->valeur.assign(noeuds.begin(), noeuds.end());
        return true;
    }
    const Fratries tous = fratries(f);
    for (int id : parNiveaux(tous, identifiant, 1000000)) trouverControle(f, id)->app.coche = 0;
    for (int id : noeuds) cocher(f, tous, id, true);
    recalculerCoches(f, tous, identifiant);
    return true;
}

// --- les gestes --------------------------------------------------------------

namespace {

// Un clic, simple ou double : InteractionInformation dit où.
void lancerClic(Interpreteur& it, const Figure& f, const Controle& arbre,
                const Controle* noeud, const EvenementControle& e) {
    const bool deux = e.action == "doubleclick";
    const Valeur source = poigneeControle(f.numero, arbre);
    std::vector<double> lieu = e.valeur;
    lieu.resize(4, 0.0);
    Valeur ou = Valeur::structureVide();
    ou.poserChamp("Node", noeud ? poigneeControle(f.numero, *noeud) : Valeur::vide());
    ou.poserChamp("Level", noeud ? Valeur::scalaire(niveauNoeud(f, noeud)) : Valeur::vide());
    ou.poserChamp("ScreenLocation", Valeur::ligne({lieu[2], lieu[3]}));
    ou.poserChamp("Location", Valeur::ligne({lieu[0], lieu[1]}));
    ou.classe = Classe::Objet;
    ou.nomObjet = "matlab.ui.eventdata.TreeInteraction";
    Valeur donnees = donneesEvenement(deux ? "matlab.ui.eventdata.DoubleClickedData"
                                           : "matlab.ui.eventdata.ClickedData",
                                      source, deux ? "DoubleClicked" : "Clicked");
    donnees.poserChamp("InteractionInformation", ou);
    lancerRappelApp(it, f.numero, arbre.identifiant, deux ? "DoubleClickedFcn" : "ClickedFcn",
                    source, donnees);
}

}  // namespace

void executerEvenementArbre(Interpreteur& it, const std::shared_ptr<Figure>& f,
                            const EvenementControle& e) {
    Controle* c = trouverControle(*f, e.controle);
    if (!c || c->genre != GenreControle::AppArbre) return;
    const int arbre = c->identifiant;
    const Valeur source = poigneeControle(f->numero, *c);
    Controle* noeud = e.cible && arbreDe(*f, e.cible) == arbre && e.cible != arbre
                          ? trouverControle(*f, e.cible) : nullptr;
    if (e.action == "click" || e.action == "doubleclick") {
        lancerClic(it, *f, *c, noeud, e);
        return;
    }
    if (e.action == "select") {
        std::vector<double> neufs;
        for (double id : e.valeur)
            if (arbreDe(*f, (int)id) == arbre && (int)id != arbre) neufs.push_back(id);
        if (!c->app.multiple && neufs.size() > 1) neufs.resize(1);
        ++c->revision;
        const std::vector<int> avant = choisis(*c);
        c->valeur = neufs;
        const std::vector<int> apres = choisis(*c);
        if (std::set<int>(avant.begin(), avant.end()) ==
            std::set<int>(apres.begin(), apres.end()))
            return;
        Valeur donnees = donneesEvenement("matlab.ui.eventdata.SelectedNodesChangedData",
                                          source, "SelectionChanged");
        donnees.poserChamp("SelectedNodes", poignees(*f, apres));
        donnees.poserChamp("PreviousSelectedNodes", poignees(*f, avant));
        lancerRappelApp(it, f->numero, arbre, "SelectionChangedFcn", source, donnees);
        return;
    }
    if (!noeud) return;
    const Valeur poignee = poigneeControle(f->numero, *noeud);
    if (e.action == "expand" || e.action == "collapse") {
        const bool deplier = e.action == "expand";
        if (noeud->app.deplie == deplier ||
            descendantsArbre(*f, noeud->identifiant, 1).empty())
            return;
        noeud->app.deplie = deplier;
        ++c->revision;
        Valeur donnees = donneesEvenement(
            deplier ? "matlab.ui.eventdata.NodeExpandedData"
                    : "matlab.ui.eventdata.NodeCollapsedData",
            source, deplier ? "NodeExpanded" : "NodeCollapsed");
        donnees.poserChamp("Node", poignee);
        lancerRappelApp(it, f->numero, arbre, deplier ? "NodeExpandedFcn" : "NodeCollapsedFcn",
                        source, donnees);
        return;
    }
    if (e.action == "text") {
        const std::string neuf = e.texte.empty() ? std::string() : e.texte[0];
        const std::string avant = noeud->chaine.empty() ? std::string() : noeud->chaine[0];
        ++c->revision;
        if (!c->app.editable || neuf == avant) return;
        noeud->chaine = {neuf};
        valeursDe(*f, noeud->identifiant).chaine = Valeur::texte(neuf);
        Valeur donnees = donneesEvenement("matlab.ui.eventdata.NodeTextChangedData", source,
                                          "NodeTextChanged");
        donnees.poserChamp("Node", poignee);
        donnees.poserChamp("Text", Valeur::texte(neuf));
        donnees.poserChamp("PreviousText", Valeur::texte(avant));
        lancerRappelApp(it, f->numero, arbre, "NodeTextChangedFcn", source, donnees);
        return;
    }
    if ((e.action == "check" || e.action == "uncheck") && aCases(*c)) {
        const EtatCases avant = etatCases(*f, arbre);
        const Fratries tous = fratries(*f);
        cocher(*f, tous, noeud->identifiant, e.action == "check");
        recalculerCoches(*f, tous, arbre);
        ++c->revision;
        const EtatCases apres = etatCases(*f, arbre);
        if (apres.cochees == avant.cochees) return;
        Valeur donnees = donneesEvenement("matlab.ui.eventdata.CheckedNodesChangedData", source,
                                          "CheckedNodesChanged");
        donnees.poserChamp("CheckedNodes", poignees(*f, apres.cochees));
        donnees.poserChamp("PreviousCheckedNodes", poignees(*f, avant.cochees));
        donnees.poserChamp("IndeterminateCheckedNodes", poignees(*f, apres.partielles));
        donnees.poserChamp("PreviousIndeterminateCheckedNodes", poignees(*f, avant.partielles));
        donnees.poserChamp("LeafCheckedNodes", poignees(*f, apres.feuilles));
        donnees.poserChamp("PreviousLeafCheckedNodes", poignees(*f, avant.feuilles));
        donnees.poserChamp("ParentCheckedNodes", poignees(*f, apres.parents));
        donnees.poserChamp("PreviousParentCheckedNodes", poignees(*f, avant.parents));
        lancerRappelApp(it, f->numero, arbre, "CheckedNodesChangedFcn", source, donnees);
    }
}

// Sur un arbre : les nœuds que l'utilisateur choisit, ou celui qu'il clique
// ('click', 'doubleclick'). Sur un nœud : 'expand', 'collapse', 'check',
// 'uncheck', 'click', 'doubleclick', ou 'text' et le texte tapé.
EvenementControle gesteArbre(const Figure& f, const Controle& c,
                             const std::vector<Valeur>& args) {
    EvenementControle e;
    e.figure = f.numero;
    e.controle = arbreDe(f, c.identifiant);
    if (c.genre == GenreControle::AppNoeud) {
        e.cible = c.identifiant;
        e.action = args.empty() ? "click" : args[0].versTexte();
        if (args.size() > 1) e.texte = {args[1].versTexte()};
        return e;
    }
    const auto noeuds = args.empty() ? std::vector<int>()
                                     : noeudsDesignes(f, c.identifiant, args[0], "SelectedNodes");
    if (args.size() > 1) {
        e.action = args[1].versTexte();
        e.cible = noeuds.empty() ? 0 : noeuds[0];
    } else {
        e.action = "select";
        e.valeur.assign(noeuds.begin(), noeuds.end());
    }
    return e;
}

int noeudFrere(const Figure& f, int parent, const Valeur& v) {
    const Controle* c = estPoigneeControle(v) &&
                                (int)v.champ("NumeroFigure").scal() == f.numero
                            ? trouverControle(f, (int)v.champ("NumeroControle").scal())
                            : nullptr;
    if (!c || c->genre != GenreControle::AppNoeud || c->parent != parent)
        erreur("MATLAB:hg:InvalidProperty",
               "The sibling must be a TreeNode object with the same parent.");
    return c->identifiant;
}

void rangerNoeud(Figure& f, int identifiant, int frere, bool avant) {
    ranger(f, identifiant, frere, avant);
}

bool placeAvant(const Valeur& v) {
    const std::string place =
        v.estTexte() || v.estChaine() ? minuscules(v.versTexte()) : std::string();
    if (place != "after" && place != "before")
        erreur("MATLAB:hg:InvalidProperty", "The location must be 'after' or 'before'.");
    return place == "before";
}

}  // namespace controles

namespace {

// La figure et le nœud, ou l'arbre, que désigne l'élément K de V.
Controle* designeArbre(Interpreteur& it, const Valeur& v, std::size_t k, const char* fonction,
                       bool noeudSeul, std::shared_ptr<Figure>& f) {
    if (v.classe == Classe::Objet && k < v.nelem()) {
        const Valeur p = elementPoignee(v, k);
        if (estPoigneeControle(p)) {
            auto trouve = it.figures.find((int)p.champ("NumeroFigure").scal());
            f = trouve != it.figures.end() ? trouve->second : nullptr;
            Controle* c =
                f ? trouverControle(*f, (int)p.champ("NumeroControle").scal()) : nullptr;
            if (!c) erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
            if (c->genre == GenreControle::AppNoeud ||
                (!noeudSeul && c->genre == GenreControle::AppArbre))
                return c;
        }
    }
    erreur("MATLAB:ui:components:InvalidInput",
           std::string("Invalid input to ") + fonction + ": specify a " +
               (noeudSeul ? "TreeNode object." : "Tree or TreeNode object."));
}

// matlibre_arbre('expand' ou 'collapse', H) ou (..., 'all') ;
// matlibre_arbre('move', NOEUD, FRERE, PLACE).
std::vector<Valeur> fnArbre(Interpreteur& it, Arguments args, int nargout) {
    (void)nargout;
    exigerArguments(args, 2, 4, "matlibre_arbre");
    const std::string action = args[0].versTexte();
    std::shared_ptr<Figure> f;
    if (action == "move") {
        exigerArguments(args, 4, 4, "matlibre_arbre");
        const bool avant = placeAvant(args[3]);
        std::shared_ptr<Figure> sienne;
        const Controle* frere = designeArbre(it, args[2], 0, "move", true, sienne);
        const int idFrere = frere->identifiant, parent = frere->parent;
        Controle* c = designeArbre(it, args[1], 0, "move", true, f);
        if (f != sienne)
            erreur("MATLAB:hg:InvalidParent", "The two nodes must be in the same figure.");
        const int identifiant = c->identifiant;
        // Le frère d'un autre parent donne le sien au nœud.
        if (c->parent != parent)
            changerParent(*f, *c, poigneeControle(f->numero, *trouverControle(*f, parent)));
        ranger(*f, identifiant, idFrere, avant);
        return {};
    }
    const bool deplier = action == "expand";
    const bool tout = args.size() > 2;
    if (tout && (!(args[2].estTexte() || args[2].estChaine()) ||
                 minuscules(args[2].versTexte()) != "all"))
        erreur("MATLAB:ui:components:InvalidInput",
               "The second input of " + action + " must be 'all'.");
    for (std::size_t k = 0; k < std::max<std::size_t>(1, args[1].nelem()); ++k) {
        const Controle* c = designeArbre(it, args[1], k, action.c_str(), false, f);
        std::vector<int> touches;
        if (c->genre == GenreControle::AppNoeud) touches.push_back(c->identifiant);
        if (tout || c->genre == GenreControle::AppArbre)
            for (int id : descendantsArbre(*f, c->identifiant, tout ? 1000000 : 1))
                touches.push_back(id);
        const Fratries tous = fratries(*f);
        for (int id : touches)
            if (tous.count(id)) trouverControle(*f, id)->app.deplie = deplier;
        signalerArbre(*f, c->identifiant);
    }
    return {};
}

}  // namespace

void enregistrerArbreApp(Interpreteur& it) {
    it.enregistrer("matlibre_arbre", fnArbre, "interface",
                   "matlibre_arbre  (interne) Le travail de EXPAND, COLLAPSE et MOVE.");
}

}  // namespace matlibre
