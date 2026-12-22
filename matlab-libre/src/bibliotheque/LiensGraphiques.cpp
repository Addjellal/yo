// LiensGraphiques.cpp — linkaxes et linkprop : des propriétés tenues égales
// d'un objet graphique à l'autre.
//
// Un lien garde, pour chaque propriété et chaque objet, la dernière valeur
// vue. Après toute commande graphique, toute écriture au point et tout geste
// de la souris, « synchroniserLiens » relit les propriétés liées : la
// première qui a changé donne sa valeur aux autres. Sans lien, il n'en coûte
// que la lecture d'un pointeur.
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

struct LienGraphique {
    // Un lien de linkprop vit tant que vit l'objet que linkprop a rendu ;
    // celui de linkaxes, tant que ses axes.
    bool objetLien = false;
    std::weak_ptr<ChampsStructure> objet;
    std::vector<Valeur> cibles;
    std::vector<std::string> proprietes;
    // Par propriété, puis par cible.
    std::vector<std::vector<Valeur>> vues;
};

struct LiensGraphiques {
    std::vector<LienGraphique> liens;
    bool enCours = false;
};

namespace {

bool lire(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& v) {
    try {
        return crochetLirePropriete && crochetLirePropriete(it, p, nom, v);
    } catch (const ErreurMatlab&) {
        return false;   // un objet effacé
    }
}

bool existe(Interpreteur& it, const Valeur& p) {
    Valeur v;
    return lire(it, p, "Parent", v) || lire(it, p, "Type", v);
}

bool egales(Interpreteur& it, const Valeur& a, const Valeur& b) {
    if (a.classe != b.classe || a.dims != b.dims) return false;
    if (a.classe == Classe::Double) {
        for (std::size_t k = 0; k < a.nelem(); ++k)
            if (a.re[k] != b.re[k] && !(std::isnan(a.re[k]) && std::isnan(b.re[k]))) return false;
        return true;
    }
    return it.appeler("isequaln", {a, b}, 1).at(0).vrai();
}

// Relit toutes les valeurs d'un lien.
void relever(Interpreteur& it, LienGraphique& l) {
    l.vues.assign(l.proprietes.size(), std::vector<Valeur>(l.cibles.size()));
    for (std::size_t p = 0; p < l.proprietes.size(); ++p)
        for (std::size_t c = 0; c < l.cibles.size(); ++c)
            lire(it, l.cibles[c], l.proprietes[p], l.vues[p][c]);
}

// Écrit la valeur de la cible SOURCE sur les autres.
bool copier(Interpreteur& it, LienGraphique& l, std::size_t p, std::size_t source) {
    bool change = false;
    Valeur v;
    if (!lire(it, l.cibles[source], l.proprietes[p], v)) return false;
    for (std::size_t c = 0; c < l.cibles.size(); ++c) {
        Valeur w;
        if (c == source || !lire(it, l.cibles[c], l.proprietes[p], w) || egales(it, v, w)) continue;
        crochetEcrirePropriete(it, l.cibles[c], l.proprietes[p], v);
        change = true;
    }
    return change;
}

// Ôte les cibles effacées et les liens qui n'ont plus rien à tenir.
void nettoyer(Interpreteur& it, LiensGraphiques& liens) {
    for (auto& l : liens.liens)
        for (std::size_t c = l.cibles.size(); c-- > 0;)
            if (!existe(it, l.cibles[c])) {
                l.cibles.erase(l.cibles.begin() + (long)c);
                for (auto& v : l.vues) v.erase(v.begin() + (long)c);
            }
    liens.liens.erase(std::remove_if(liens.liens.begin(), liens.liens.end(),
                                     [](const LienGraphique& l) {
                                         return l.objetLien ? l.objet.expired()
                                                            : l.cibles.size() < 2;
                                     }),
                      liens.liens.end());
}

struct EnCours {
    bool& drapeau;
    explicit EnCours(bool& d) : drapeau(d) { drapeau = true; }
    ~EnCours() { drapeau = false; }
};

// Les éléments d'un tableau de poignées, mêlé ou non.
std::vector<Valeur> elements(const Valeur& v) {
    std::vector<Valeur> r;
    if (v.classe == Classe::Cellule) {
        for (const auto& c : v.cellules)
            for (auto& e : elements(c)) r.push_back(e);
        return r;
    }
    if (!estPoigneeGraphique(v))
        erreur("MATLAB:hg:InvalidHandle", "Input must be a vector of graphics objects.");
    for (std::size_t k = 0; k < v.nelem(); ++k) {
        Valeur e = Valeur::structureVide();
        for (const auto& nom : v.champs()) {
            const Valeur champ = v.champ(nom, k);
            if (nom != "ClasseElement" && !champ.estVide()) e.poserChamp(nom, champ);
        }
        e.classe = Classe::Objet;
        e.nomObjet = classeElementGraphique(v, k);
        r.push_back(e);
    }
    return r;
}

bool contient(const std::vector<Valeur>& liste, const Valeur& p) {
    return std::any_of(liste.begin(), liste.end(), [&](const Valeur& q) {
        return memePoigneeGraphique(p, 0, q, 0);
    });
}

bool memesCibles(const LienGraphique& a, const LienGraphique& b) {
    return a.cibles.size() == b.cibles.size() &&
           std::all_of(a.cibles.begin(), a.cibles.end(),
                       [&](const Valeur& c) { return contient(b.cibles, c); });
}

LiensGraphiques& registre(Interpreteur& it) {
    if (!it.liensGraphiques) it.liensGraphiques = std::make_shared<LiensGraphiques>();
    return *it.liensGraphiques;
}

std::vector<Valeur> fnLinkaxes(Interpreteur& it, Arguments args, int) {
    exigerArguments(args, 1, 2, "linkaxes");
    const std::vector<Valeur> axes = elements(args[0]);
    for (const auto& a : axes) {
        if (a.nomObjet != "matlab.graphics.axis.Axes")
            erreur("MATLAB:linkaxes:InvalidAxes", "First input must be a vector of axes.");
        if (!existe(it, a)) erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
    }
    std::string dimension = "xyz";
    if (args.size() == 2) dimension = args[1].versTexte();
    for (auto& c : dimension) c = (char)std::tolower((unsigned char)c);
    LiensGraphiques& r = registre(it);
    if (dimension == "off") {
        // « cancels all links that involve ax1 or ax2 ».
        for (auto& l : r.liens) {
            if (l.objetLien) continue;
            for (std::size_t c = l.cibles.size(); c-- > 0;)
                if (contient(axes, l.cibles[c])) {
                    l.cibles.erase(l.cibles.begin() + (long)c);
                    for (auto& v : l.vues) v.erase(v.begin() + (long)c);
                }
        }
        nettoyer(it, r);
        return {};
    }
    LienGraphique l;
    l.cibles = axes;
    for (const char* permise : {"x", "y", "z", "xy", "xz", "yz", "xyz"})
        if (dimension == permise)
            for (char c : dimension)
                l.proprietes.push_back(std::string(1, (char)std::toupper((unsigned char)c)) +
                                       "Lim");
    if (l.proprietes.empty())
        erreur("MATLAB:linkaxes:InvalidDimension",
               "Dimension must be 'x', 'y', 'z', 'xy', 'xz', 'yz', 'xyz', or 'off'.");
    if (axes.size() < 2) return {};
    // Les premières bornes communes contiennent celles de tous les axes.
    EnCours garde(r.enCours);
    for (const auto& nom : l.proprietes) {
        double bas = INFINITY, haut = -INFINITY;
        for (const auto& a : axes) {
            Valeur v;
            if (!lire(it, a, nom, v) || v.nelem() != 2) continue;
            bas = std::min(bas, v.re[0]);
            haut = std::max(haut, v.re[1]);
        }
        if (!(haut > bas)) continue;
        for (const auto& a : axes) crochetEcrirePropriete(it, a, nom, Valeur::ligne({bas, haut}));
    }
    // Les liens s'ajoutent (depuis R2026a) : « xy » puis « x » laisse y lié.
    // Un seul lien par ensemble d'axes, qui les réunit.
    r.liens.erase(std::remove_if(r.liens.begin(), r.liens.end(),
                                 [&](const LienGraphique& autre) {
                                     if (autre.objetLien || !memesCibles(autre, l)) return false;
                                     for (const auto& nom : autre.proprietes)
                                         if (std::find(l.proprietes.begin(), l.proprietes.end(),
                                                       nom) == l.proprietes.end())
                                             l.proprietes.push_back(nom);
                                     return true;
                                 }),
                  r.liens.end());
    relever(it, l);
    r.liens.push_back(std::move(l));
    return {};
}

// matlibre_lien(objet) : fait entrer au registre le lien que LINKPROP a
// construit, ou y reporte ses nouveaux objets et ses nouvelles propriétés.
std::vector<Valeur> fnLien(Interpreteur& it, Arguments args, int) {
    exigerArguments(args, 1, 1, "matlibre_lien");
    const Valeur& objet = args[0];
    LienGraphique l;
    l.objetLien = true;
    l.objet = objet.st;
    l.cibles = elements(objet.champ("Targets"));
    for (const auto& nom : objet.champ("PropertyNames").cellules)
        l.proprietes.push_back(nom.versTexte());
    for (const auto& c : l.cibles)
        for (const auto& nom : l.proprietes) {
            Valeur v;
            if (!existe(it, c)) erreur("MATLAB:class:InvalidHandle", "Invalid or deleted object.");
            if (!lire(it, c, nom, v))
                erreur("MATLAB:linkprop:InvalidProperty",
                       "All objects must have the '" + nom + "' property.");
        }
    LiensGraphiques& r = registre(it);
    // Un seul lien par ensemble d'objets : le nouveau remplace l'ancien.
    r.liens.erase(std::remove_if(r.liens.begin(), r.liens.end(),
                                 [&](const LienGraphique& autre) {
                                     if (!autre.objetLien) return false;
                                     if (autre.objet.lock() == objet.st) return true;
                                     return memesCibles(autre, l);
                                 }),
                  r.liens.end());
    EnCours garde(r.enCours);
    if (!l.cibles.empty())
        for (std::size_t p = 0; p < l.proprietes.size(); ++p) copier(it, l, p, 0);
    relever(it, l);
    r.liens.push_back(std::move(l));
    return {};
}

}  // namespace

void synchroniserLiens(Interpreteur& it) {
    if (!it.liensGraphiques || it.liensGraphiques->enCours) return;
    LiensGraphiques& r = *it.liensGraphiques;
    if (r.liens.empty()) return;
    EnCours garde(r.enCours);
    nettoyer(it, r);
    // Des liens qui se suivent (a-b, b-c) demandent un tour de plus chacun.
    bool change = true;
    for (std::size_t tour = 0; change && tour <= r.liens.size(); ++tour) {
        change = false;
        for (auto& l : r.liens) {
            bool touche = false;
            for (std::size_t p = 0; p < l.proprietes.size(); ++p)
                for (std::size_t c = 0; c < l.cibles.size(); ++c) {
                    Valeur v;
                    if (!lire(it, l.cibles[c], l.proprietes[p], v) ||
                        egales(it, v, l.vues[p][c]))
                        continue;
                    touche = true;
                    change = copier(it, l, p, c) || change;
                    break;
                }
            if (touche) relever(it, l);
        }
    }
}

void enregistrerLiensGraphiques(Interpreteur& it) {
    it.enregistrer("linkaxes", fnLinkaxes, "graphique",
                   "linkaxes  Tient egales les bornes de plusieurs axes.");
    it.enregistrer("matlibre_lien", fnLien, "graphique",
                   "matlibre_lien  Enregistre un lien de linkprop.");
}

}  // namespace matlibre
