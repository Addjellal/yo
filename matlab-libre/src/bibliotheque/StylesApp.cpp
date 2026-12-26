// StylesApp.cpp — les styles d'« uistyle » posés sur un tableau, un arbre ou
// une liste (addStyle.m, removeStyle.m, StyleConfigurations).
//
// Un style est un objet de la classe matlab.ui.style.Style (Style.m), qui
// vérifie ses propriétés. La liste des styles posés se garde telle qu'on l'a
// donnée, une cellule de lignes {cible, indice, style} ; le bureau en reçoit
// la copie simple, DonneesApp::styles.
//
// Pages lues : uistyle, Style Properties, addStyle, removeStyle.
#include <algorithm>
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

const char* const POSES = "StyleConfigurations";

std::string texteChamp(const Valeur& s, const char* nom) {
    if (!s.aChamp(nom)) return {};
    const Valeur v = s.champ(nom);
    return v.estTexte() ? v.versTexte() : std::string();
}

std::string couleurChamp(const Valeur& s, const char* nom) {
    if (!s.aChamp(nom)) return {};
    const Valeur v = s.champ(nom);
    return v.estVide() ? std::string() : couleurDepuisValeur(v);
}

StyleApp styleDe(const Valeur& s) {
    StyleApp a;
    a.fond = couleurChamp(s, "BackgroundColor");
    a.texte = couleurChamp(s, "FontColor");
    a.police = texteChamp(s, "FontName");
    a.graisse = texteChamp(s, "FontWeight");
    a.angle = texteChamp(s, "FontAngle");
    a.alignement = texteChamp(s, "HorizontalAlignment");
    a.coupe = texteChamp(s, "HorizontalClipping");
    a.interprete = texteChamp(s, "Interpreter");
    a.icone = texteChamp(s, "Icon");
    a.placeIcone = texteChamp(s, "IconAlignment");
    return a;
}

std::vector<int> indicesDe(const Valeur& v, const std::string& cible,
                           const std::vector<std::string>& colonnes) {
    std::vector<int> sortie;
    if (cible == "node" || cible == "subtree") {
        for (std::size_t k = 0; k < v.nelem(); ++k) {
            const Valeur n = elementPoignee(v, k);
            if (n.aChamp("NumeroControle"))
                sortie.push_back((int)n.champ("NumeroControle").scal());
        }
    } else if (cible == "cell") {
        const std::size_t n = v.re.size() / 2;
        for (std::size_t k = 0; k < n; ++k) {
            sortie.push_back((int)v.re[k]);
            sortie.push_back((int)v.re[k + n]);
        }
    } else if (cible == "column" && (v.estTexte() || v.estCellule())) {
        for (const auto& nom : lignesDe(v, GenreControle::Saisie)) {
            const auto ou = std::find(colonnes.begin(), colonnes.end(), nom);
            if (ou != colonnes.end()) sortie.push_back((int)(ou - colonnes.begin()) + 1);
        }
    } else if (!v.estTexte()) {
        for (double x : v.re) sortie.push_back((int)x);
    }
    return sortie;
}

const char* genreStyles(GenreControle g) {
    switch (g) {
        case GenreControle::AppTableau: return "table";
        case GenreControle::AppArbre: return "tree";
        case GenreControle::AppListe: return "listbox";
        case GenreControle::AppDeroulante: return "dropdown";
        default: return "";
    }
}

// [GENRE,POSES] = matlibre_styles(H) lit les styles ; matlibre_styles(H,POSES)
// les remplace.
std::vector<Valeur> fnStyles(Interpreteur& it, Arguments args, int nargout) {
    exigerArguments(args, 1, 2, "matlibre_styles");
    if (!estPoigneeControle(args[0]) || args[0].nelem() != 1)
        erreur("MatLibre:style:InvalidComponent",
               "The first argument must be a table, tree, list box, or drop-down UI component.");
    const Designe d = designe(it, args[0]);
    if (!d.controle || !porteStyles(d.controle->genre))
        erreur("MatLibre:style:InvalidComponent",
               "The first argument must be a table, tree, list box, or drop-down UI component.");
    if (!d.figure->application)
        erreur("MatLibre:style:InvalidParent",
               "The component must be parented to a figure created with the uifigure function.");
    auto& autres = valeursDe(*d.figure, d.controle->identifiant).autres;
    if (args.size() == 2) {
        autres[POSES] = args[1];
        refaireStyles(*d.figure, d.controle->identifiant);
        ++d.controle->revision;
        return {};
    }
    std::vector<Valeur> sortie = {Valeur::texte(genreStyles(d.controle->genre))};
    if (nargout > 1) {
        const auto p = autres.find(POSES);
        sortie.push_back(p == autres.end() ? Valeur::celluleDims({0, 3}) : p->second);
    }
    return sortie;
}

std::vector<Valeur> fnCouleur(Interpreteur&, Arguments args, int) {
    exigerArguments(args, 2, 2, "matlibre_couleur");
    static const double noir[3] = {0, 0, 0};
    return {tripletDe(couleurOuErreur(args[0], args[1].versTexte()), noir)};
}

}  // namespace

namespace controles {

bool porteStyles(GenreControle g) { return *genreStyles(g) != '\0'; }

Valeur lireStyles(Interpreteur& it, const Figure& f, const Controle& c) {
    const Valeur* p = autreValeur(f, c.identifiant, POSES);
    auto r = it.appeler("matlibre_table_styles", {p ? *p : Valeur::celluleDims({0, 3})}, 1);
    return r.empty() ? Valeur::vide() : r[0];
}

void refaireStyles(Figure& f, int identifiant) {
    Controle* c = trouverControle(f, identifiant);
    if (!c) return;
    c->app.styles.clear();
    const Valeur* poses = autreValeur(f, identifiant, POSES);
    if (!poses || !poses->estCellule()) return;
    std::vector<std::string> colonnes;
    const Valeur* donnees = autreValeur(f, identifiant, "Data");
    if (donnees && donnees->classe == Classe::Objet && donnees->aChamp("NomsVariables"))
        colonnes = lignesDe(donnees->champ("NomsVariables"), GenreControle::Saisie);
    const std::size_t n = poses->cellules.size() / 3;
    for (std::size_t k = 0; k < n; ++k) {
        StylePose p;
        p.cible = poses->cellules[k].versTexte();
        p.indices = indicesDe(poses->cellules[k + n], p.cible, colonnes);
        const Valeur& s = poses->cellules[k + 2 * n];
        p.style = styleDe(s);
        c->app.styles.push_back(p);
    }
}

}  // namespace controles

void enregistrerStylesApp(Interpreteur& it) {
    it.enregistrer("matlibre_styles", fnStyles, "interface",
                   "matlibre_styles  (interne) Les styles poses sur un composant.");
    it.enregistrer("matlibre_couleur", fnCouleur, "interface",
                   "matlibre_couleur  (interne) Le triplet RVB d'une couleur.");
}

}  // namespace matlibre
