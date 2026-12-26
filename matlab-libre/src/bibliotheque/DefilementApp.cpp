// DefilementApp.cpp — ce que « scroll » et « isInScrollView » (scroll.m,
// isInScrollView.m) lisent et changent dans le modèle d'une uifigure.
//
// La place de tout vient de disposerControles (ComposantsApp.cpp), qui dit
// aussi ce que montre chaque conteneur : la réponse est donc la même avec et
// sans bureau.
//
// Pages lues : scroll, isInScrollView.
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include "ControlesInternes.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"

namespace matlibre {

using namespace controles;

namespace {

[[noreturn]] void refuserConteneur() {
    erreur("MatLibre:scroll:InvalidContainer",
           "The container must be a figure created with the uifigure function, or a grid layout, "
           "panel, button group, or tab in such a figure.");
}

// Un conteneur : son numéro (0 pour la fenêtre) et son défilement.
struct Conteneur {
    std::shared_ptr<Figure> figure;
    int identifiant = 0;
    EtatDefilement* etat = nullptr;
};

Conteneur conteneurDe(Interpreteur& it, const Valeur& v) {
    if (v.classe != Classe::Objet || v.nelem() != 1) refuserConteneur();
    const Valeur p = elementPoignee(v, 0);
    Conteneur c;
    if (estPoigneeFigure(p)) {
        c.figure = figureDuNumero(it, (int)p.champ("NumeroFigure").scal());
        c.etat = &c.figure->defilement;
    } else if (estPoigneeControle(p)) {
        const Designe d = designe(it, p);
        if (!estConteneur(d.controle->genre) || d.controle->genre == GenreControle::AppOnglets)
            refuserConteneur();
        c.figure = d.figure;
        c.identifiant = d.controle->identifiant;
        c.etat = &d.controle->app.defilement;
    }
    if (!c.figure || !c.figure->application) refuserConteneur();
    return c;
}

// [VUE,RECTANGLES] = matlibre_vue_defilement(C,COMPOSANTS) : ce que montre C,
// [x y largeur hauteur], et la place de chaque composant dans C.
std::vector<Valeur> fnVue(Interpreteur& it, Arguments args, int) {
    exigerArguments(args, 1, 2, "matlibre_vue_defilement");
    const Conteneur c = conteneurDe(it, args[0]);
    std::map<int, VueDefilement> vues;
    const Figure& f = *c.figure;
    const auto places =
        disposerControles(f.controles, f.largeur, f.hauteur, &f.defilement, &vues);
    const VueDefilement v = vues[c.identifiant];
    std::vector<Valeur> sortie = {Valeur::ligne({v.x, v.y, v.largeur, v.hauteur})};
    if (args.size() < 2) return sortie;
    const std::size_t n = args[1].classe == Classe::Objet ? args[1].nelem() : 0;
    Valeur r = Valeur::matrice((int)n, 4);
    for (std::size_t k = 0; k < n; ++k) {
        const Valeur p = elementPoignee(args[1], k);
        const char* champ = p.aChamp("NumeroControle") ? "NumeroControle" : "NumeroAxe";
        const Controle* e = nullptr;
        if (p.aChamp(champ) && (int)p.champ("NumeroFigure").scal() == f.numero)
            e = trouverControle(f, (int)p.champ(champ).scal());
        double x = 0, y = 0, largeur = 0, hauteur = 0;
        bool premier = true, dedans = false;
        while (e) {
            const auto place = places.find(e->identifiant);
            if (place == places.end()) break;
            x += place->second.x;
            y += place->second.y;
            if (premier) {
                largeur = place->second.largeur;
                hauteur = place->second.hauteur;
                premier = false;
            }
            dedans = e->parent == c.identifiant;
            if (dedans || !e->parent) break;
            e = trouverControle(f, e->parent);
            const auto porteur = places.find(e ? e->identifiant : 0);
            if (!e || porteur == places.end()) break;
            // Ce que ce parent montre de lui, posé dans le sien.
            const RectangleApp z =
                zoneConteneur(*e, porteur->second.largeur, porteur->second.hauteur);
            const VueDefilement& s = vues[e->identifiant];
            x += z.x - s.x;
            y += z.y - s.y + s.bas;
        }
        if (!dedans)
            erreur("MatLibre:scroll:InvalidComponent",
                   "The component must be a UI component in the specified container.");
        const double valeurs[4] = {x, y, largeur, hauteur};
        for (std::size_t j = 0; j < 4; ++j) r.re[k + j * n] = valeurs[j];
    }
    sortie.push_back(r);
    return sortie;
}

// matlibre_defiler(C,X,Y) : le coin inférieur gauche de ce que montre un
// conteneur ; NaN laisse, Inf et -Inf vont au bord.
// matlibre_defiler(H,LIEU) : une liste, un arbre, un tableau ou un texte, à
// 'top', 'bottom', 'left', 'right', ou à [ligne colonne].
std::vector<Valeur> fnDefiler(Interpreteur& it, Arguments args, int) {
    exigerArguments(args, 2, 3, "matlibre_defiler");
    if (args.size() == 3) {
        const Conteneur c = conteneurDe(it, args[0]);
        const Figure& f = *c.figure;
        std::map<int, VueDefilement> vues;
        disposerControles(f.controles, f.largeur, f.hauteur, &f.defilement, &vues);
        const VueDefilement v = vues[c.identifiant];
        const double x = args[1].scal(), y = args[2].scal();
        // « the container scrolls as far as it can in the specified
        // direction ». Tout en haut, on y reste si le contenu grandit.
        if (!std::isnan(x)) c.etat->x = std::min(std::max(x, 0.0), v.xMax);
        if (!std::isnan(y)) c.etat->y = y >= v.yMax ? INFINITY : std::max(y, v.yMin);
        ++c.etat->commande;
        return {};
    }
    if (!estPoigneeControle(args[0]) || args[0].nelem() != 1) refuserConteneur();
    const Designe qui = designe(it, args[0]);
    if (!qui.figure->application)
        erreur("MatLibre:scroll:InvalidParent",
               "The component must be in a figure created with the uifigure function.");
    EtatDefilement& d = qui.controle->app.defilement;
    EtatDefilement::Ordre ordre;
    if (args[1].estTexte()) {
        ordre.bord = args[1].versTexte()[0];
    } else {
        ordre.ligne = (int)args[1].re[0];
        ordre.colonne = args[1].nelem() > 1 ? (int)args[1].re[1] : 0;
    }
    // Un en hauteur et un en largeur peuvent attendre le bureau ensemble ;
    // les plus anciens n'y changeraient rien.
    if (d.ordres.size() >= 8) d.ordres.erase(d.ordres.begin());
    d.ordres.push_back(ordre);
    ++d.commande;
    return {};
}

// Le numéro d'un nœud, tel que le bureau le connaît ; 0 s'il est ailleurs.
std::vector<Valeur> fnNumeroNoeud(Interpreteur& it, Arguments args, int) {
    exigerArguments(args, 2, 2, "matlibre_numero_noeud");
    const Designe arbre = designe(it, args[0]), noeud = designe(it, args[1]);
    const Controle* p = noeud.controle;
    while (p && p != arbre.controle) p = trouverControle(*noeud.figure, p->parent);
    const bool dedans = p && noeud.figure == arbre.figure;
    return {Valeur::scalaire(dedans ? noeud.controle->identifiant : 0)};
}

}  // namespace

void enregistrerDefilementApp(Interpreteur& it) {
    it.enregistrer("matlibre_vue_defilement", fnVue, "interface",
                   "matlibre_vue_defilement  (interne) Ce que montre un conteneur qui defile.");
    it.enregistrer("matlibre_defiler", fnDefiler, "interface",
                   "matlibre_defiler  (interne) Fait defiler un conteneur ou un composant.");
    it.enregistrer("matlibre_numero_noeud", fnNumeroNoeud, "interface",
                   "matlibre_numero_noeud  (interne) Le numero d'un noeud dans son arbre.");
}

}  // namespace matlibre
