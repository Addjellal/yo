// TableauApp.cpp — « uitable » : ses données et ce que ses cases montrent,
// les formats des colonnes, la correction d'une case et la sélection.
//
// Data reste la valeur que le programme a donnée ; le bureau ne reçoit que
// des textes (Controle::chaine, colonne après colonne) et l'aspect de chaque
// case (DonneesApp::sortesCases). Une correction revient en texte, et
// matlibre_tableau_editer.m l'écrit dans Data.
//
// Les propriétés et les événements suivent la page « Table Properties » et
// « Format Tabular Data in Apps » de MathWorks.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

#include "ControlesInternes.h"
#include "matlibre/Affichage.h"
#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"

namespace matlibre {

using namespace controles;

namespace {

[[noreturn]] void refuserTableau(const std::string& nom, const std::string& attendu) {
    erreur("MATLAB:hg:InvalidProperty",
           "Invalid value for '" + nom + "' property: " + attendu);
}

bool estTable(const Valeur& v) { return v.classe == Classe::Objet && v.nomObjet == "table"; }

std::string classeDe(const Valeur& v) {
    return v.classe == Classe::Objet ? v.nomObjet : std::string(nomClasse(v.classe));
}

// Un objet qu'une cellule de Data montre par son texte.
bool estDateOuCategorie(const Valeur& v) {
    return v.classe == Classe::Objet &&
           (v.nomObjet == "datetime" || v.nomObjet == "duration" ||
            v.nomObjet == "calendarDuration" || v.nomObjet == "categorical");
}

bool estNombre(const Valeur& v) { return v.estNumerique() && v.estScalaire(); }

// Un nombre comme la fenêtre de commande l'écrit seul.
std::string texteNombre(Interpreteur& it, const Valeur& v, Format format) {
    if (v.estComplexe()) {
        auto r = it.appeler("num2str", {v}, 1);
        return r.empty() ? std::string() : r[0].versTexte();
    }
    const double x = v.scal();
    char tampon[40];
    if (format == Format::Court && std::isfinite(x)) {
        if (x == std::floor(x) && std::fabs(x) < 1e9)
            std::snprintf(tampon, sizeof tampon, "%.0f", x == 0 ? 0.0 : x);
        else if (std::fabs(x) >= 1e5 || std::fabs(x) < 1e-3)
            std::snprintf(tampon, sizeof tampon, "%.4e", x);
        else std::snprintf(tampon, sizeof tampon, "%.4f", x);
        return tampon;
    }
    return rendreScalaire(x, (int)format, v.classe == Classe::Simple);
}

struct CaseVue {
    std::string texte;
    char sorte = 't';
};

// Une case selon le format de sa colonne (page Table, ColumnFormat).
CaseVue vueCase(Interpreteur& it, const Valeur& v, const std::string& format) {
    const bool logique = v.classe == Classe::Logique && v.estScalaire();
    const bool nombre = !logique && estNombre(v);
    const bool texte = v.estTexte() || (v.estChaine() && v.nelem() == 1);
    std::string t;
    if (texte) t = v.versTexte();
    else if (logique) t = v.vrai() ? "true" : "false";
    else if (nombre) t = texteNombre(it, v, Format::Court);
    if (format.empty()) {
        if (logique) return {t, v.vrai() ? 'x' : 'o'};
        return {t, nombre ? 'n' : 't'};
    }
    if (format == "char" || format == "popup") return {t, 't'};
    if (format == "logical")
        return {t, (logique || nombre) && v.scal() != 0 && !std::isnan(v.scal()) ? 'x' : 'o'};
    // « If an element in the Data property array is logical, then 1 or 0
    // appears ». Un texte : la page dit « NaN » plus haut, et « displays the
    // value right-justified, as if it is a number » dans sa table.
    if (logique) return {v.vrai() ? "1" : "0", 'n'};
    if (texte) return {t, 'n'};
    if (!nombre) return {"NaN", 'n'};
    Format f = Format::Court;
    if (format != "numeric") formatNomme(format, f);
    return {texteNombre(it, v, f), 'n'};
}

const Valeur* donneesDe(const Figure& f, const Controle& c) {
    return autreValeur(f, c.identifiant, "Data");
}

bool numerotees(const Valeur* v) {
    return !v || (v->estTexte() && minuscules(v->versTexte()) == "numbered");
}

// Un nom de colonne vide, [] dans une cellule, compte pour un nom.
std::vector<std::string> nomsDe(Interpreteur& it, const Valeur* v, const std::string& nom) {
    return v && !v->estVide() ? textesDe(it, *v, nom) : std::vector<std::string>{};
}

// ColumnEditable et ColumnWidth, colonne par colonne.
void reglerColonnes(const Figure& f, Controle& c) {
    auto& colonnes = c.app.colonnesTableur;
    const Valeur* modifiable = autreValeur(f, c.identifiant, "ColumnEditable");
    const Valeur* largeur = autreValeur(f, c.identifiant, "ColumnWidth");
    for (std::size_t j = 0; j < colonnes.size(); ++j) {
        ColonneTableau& col = colonnes[j];
        col.modifiable = modifiable && !modifiable->estVide() &&
                         (modifiable->nelem() == 1 ? modifiable->re[0] != 0
                          : j < modifiable->re.size() ? modifiable->re[j] != 0 : false);
        col.largeur = 'a';
        col.taille = 0;
        if (!largeur) continue;
        const Valeur* l = largeur->estCellule()
                              ? (j < largeur->cellules.size() ? &largeur->cellules[j] : nullptr)
                              : largeur;
        if (!l) continue;
        if (estNombre(*l)) {
            col.largeur = 'p';
            col.taille = l->scal();
            continue;
        }
        const std::string t = minuscules(l->versTexte());
        if (t == "fit") col.largeur = 'f';
        else if (t != "auto") {
            col.largeur = 'x';
            col.taille = std::strtod(t.c_str(), nullptr);
        }
    }
}

// Refait ce que le bureau montre à partir de Data et des formats.
void refaireCases(Interpreteur& it, Figure& f, int identifiant) {
    Controle* c = trouverControle(f, identifiant);
    if (!c) return;
    const Valeur* donnees = donneesDe(f, *c);
    Valeur v = donnees ? *donnees : Valeur::vide();
    const bool table = estTable(v);
    std::string genres;
    std::vector<std::string> nomsTable, lignesTable;
    std::vector<std::vector<std::string>> categories;
    int lignes = 0, colonnes = 0;
    if (table) {
        auto r = it.appeler("matlibre_tableau_cases", {v}, 5);
        c = trouverControle(f, identifiant);
        if (!c || r.size() < 5) return;
        v = r[0];
        for (double lettre : r[1].re) genres += (char)lettre;
        nomsTable = lignesDe(r[2], GenreControle::Saisie);
        lignesTable = lignesDe(r[3], GenreControle::Saisie);
        for (const auto& e : r[4].cellules)
            categories.push_back(lignesDe(e, GenreControle::Saisie));
        lignes = v.nlignes();
        colonnes = v.ncolonnes();
    } else if (!v.estVide()) {
        lignes = v.nlignes();
        colonnes = v.ncolonnes();
    }
    const Valeur* noms = autreValeur(f, identifiant, "ColumnName");
    const Valeur* rangees = autreValeur(f, identifiant, "RowName");
    // Sans ColumnName donné, une table prête ses noms ; ses lignes sans nom
    // n'ont pas d'en-tête.
    c->app.nomsColonnes = noms ? (numerotees(noms) ? std::vector<std::string>{}
                                                   : nomsDe(it, noms, "ColumnName"))
                               : nomsTable;
    c->app.nomsLignes = rangees ? (numerotees(rangees) ? std::vector<std::string>{}
                                                       : nomsDe(it, rangees, "RowName"))
                                : lignesTable;
    c->app.sansNomsColonnes = noms && noms->estVide();
    c->app.sansNomsLignes = rangees ? rangees->estVide() : table && lignesTable.empty();
    // « the number of columns in the resulting table is the larger of the two
    // values » (ColumnName).
    const int larges = std::max(colonnes, (int)c->app.nomsColonnes.size());
    c->app.lignesTableau = lignes;
    c->app.colonnesTableau = larges;
    c->chaine.assign((std::size_t)lignes * (std::size_t)larges, std::string());
    c->app.sortesCases.assign(c->chaine.size(), 'f');
    c->app.colonnesTableur.assign((std::size_t)larges, {});
    const Valeur* formats = table ? nullptr : autreValeur(f, identifiant, "ColumnFormat");
    for (int j = 0; j < larges; ++j) {
        ColonneTableau& col = c->app.colonnesTableur[(std::size_t)j];
        if (formats && formats->estCellule() && j < (int)formats->cellules.size()) {
            const Valeur& e = formats->cellules[(std::size_t)j];
            if (e.estCellule()) {
                col.format = "popup";
                col.choix = lignesDe(e, GenreControle::Saisie);
            } else if (!e.estVide()) {
                col.format = minuscules(e.versTexte());
            }
        }
        if (j < (int)categories.size() && !categories[(std::size_t)j].empty()) {
            col.format = "popup";
            col.choix = categories[(std::size_t)j];
        }
        if (j >= colonnes) continue;
        for (int i = 0; i < lignes; ++i) {
            const std::size_t k = (std::size_t)j * (std::size_t)lignes + (std::size_t)i;
            CaseVue vue;
            if (v.estCellule()) {
                const Valeur& e = v.cellules[k];
                vue = vueCase(it, e, col.format);
                const bool simple = e.estVide() || e.estTexte() || e.nelem() == 1;
                const bool connue = e.estTexte() || e.estChaine() || e.estNumerique() ||
                                    e.classe == Classe::Logique || e.estVide();
                if (table && k < genres.size() && genres[k] == 'f') vue.sorte = 'f';
                else if (e.nelem() == 1 && estDateOuCategorie(e))
                    vue = {it.appeler("char", {e}, 1).at(0).versTexte(), 'f'};
                else if (!simple || !connue) {
                    // Une matrice, une structure... : sa taille et sa classe.
                    std::string t;
                    for (int d : e.dims) t += (t.empty() ? "" : "\xC3\x97") + std::to_string(d);
                    vue = {t + " " + classeDe(e), 'f'};
                }
            } else {
                vue = vueCase(it, extraireElement(v, k), col.format);
            }
            c->chaine[k] = vue.texte;
            c->app.sortesCases[k] = vue.sorte;
        }
    }
    reglerColonnes(f, *c);
    refaireStyles(f, identifiant);
    reglerTri(it, f, identifiant);
    if ((c = trouverControle(f, identifiant))) ++c->revision;
}

// --- la sélection -------------------------------------------------------------

Valeur valeurSelection(const std::vector<double>& s, const std::string& type) {
    if (s.empty()) return Valeur::vide();
    if (type != "cell") return Valeur::ligne(s);
    const std::size_t n = s.size() / 2;
    Valeur v = Valeur::matrice((int)n, 2);
    for (std::size_t k = 0; k < n; ++k) {
        v.re[k] = s[2 * k];
        v.re[k + n] = s[2 * k + 1];
    }
    return v;
}

// Les cases de ce choix, pour CellSelectionCallback : « an n-by-2 array
// containing the row and column indices of the cell the user selected ».
std::vector<double> casesChoisies(const Controle& c) {
    if (c.app.typeSelection == "cell") return c.valeur;
    std::vector<double> s;
    if (c.app.typeSelection == "row") {
        for (double i : c.valeur)
            for (int j = 1; j <= c.app.colonnesTableau; ++j) s.insert(s.end(), {i, (double)j});
    } else {
        for (double j : c.valeur)
            for (int i = 1; i <= c.app.lignesTableau; ++i) s.insert(s.end(), {(double)i, j});
    }
    return s;
}

void ecrireSelection(Controle& c, const Valeur& v) {
    if (v.estVide()) {
        c.valeur.clear();
        return;
    }
    const std::vector<double> x = vecteur(v, "Selection");
    for (double e : x)
        if (!(e >= 1) || e != std::floor(e))
            refuserTableau("Selection", "specify positive integers.");
    if (c.app.typeSelection == "cell") {
        if (v.ncolonnes() != 2 || (!c.app.multiple && v.nlignes() != 1))
            refuserTableau("Selection", c.app.multiple
                                            ? "specify an n-by-2 array of positive integers."
                                            : "specify a 1-by-2 array of positive integers.");
        const std::size_t n = x.size() / 2;
        c.valeur.clear();
        for (std::size_t k = 0; k < n; ++k) c.valeur.insert(c.valeur.end(), {x[k], x[k + n]});
        return;
    }
    if (std::min(v.nlignes(), v.ncolonnes()) != 1 || (!c.app.multiple && x.size() != 1))
        refuserTableau("Selection", c.app.multiple ? "specify a vector of positive integers."
                                                   : "specify a positive integer.");
    c.valeur = x;
}

// Le choix que rend le bureau, sans doublon : les cases ligne après ligne.
std::vector<double> selectionTriee(const Controle& c, const std::vector<double>& s) {
    std::vector<double> sortie;
    const int m = c.app.lignesTableau, n = c.app.colonnesTableau;
    if (c.app.typeSelection == "cell") {
        std::set<std::pair<double, double>> cases;
        for (std::size_t k = 0; k + 1 < s.size(); k += 2)
            if (s[k] >= 1 && s[k] <= m && s[k + 1] >= 1 && s[k + 1] <= n)
                cases.insert({s[k], s[k + 1]});
        for (const auto& p : cases) sortie.insert(sortie.end(), {p.first, p.second});
        if (!c.app.multiple && sortie.size() > 2) sortie.resize(2);
        return sortie;
    }
    const int limite = c.app.typeSelection == "row" ? m : n;
    std::set<double> rangs;
    for (double x : s)
        if (x >= 1 && x <= limite) rangs.insert(x);
    sortie.assign(rangs.begin(), rangs.end());
    if (!c.app.multiple && sortie.size() > 1) sortie.resize(1);
    return sortie;
}

// --- les réglages ---------------------------------------------------------------

void verifierFormats(const Valeur& v) {
    static const char* attendu =
        "specify a cell array whose elements are 'char', 'logical', 'numeric', a format name, "
        "a cell array of character vectors, or [].";
    if (v.estVide()) return;
    if (!v.estCellule()) refuserTableau("ColumnFormat", attendu);
    for (const auto& e : v.cellules) {
        if (e.estVide()) continue;
        if (e.estCellule()) {
            for (const auto& choix : e.cellules)
                if (!choix.estTexte() && !(choix.estChaine() && choix.nelem() == 1))
                    refuserTableau("ColumnFormat", attendu);
            continue;
        }
        if (!e.estTexte() && !(e.estChaine() && e.nelem() == 1))
            refuserTableau("ColumnFormat", attendu);
        const std::string t = minuscules(e.versTexte());
        Format f;
        if (t != "char" && t != "logical" && t != "numeric" && !formatNomme(t, f))
            refuserTableau("ColumnFormat", attendu);
    }
}

void verifierLargeurs(const Valeur& v) {
    auto permise = [](const Valeur& e, bool nombre) {
        if (estNombre(e)) return nombre && e.scal() >= 0 && std::isfinite(e.scal());
        if (!e.estTexte() && !(e.estChaine() && e.nelem() == 1)) return false;
        const std::string t = minuscules(e.versTexte());
        if (t == "auto" || t == "fit") return true;
        char* fin = nullptr;
        const double x = std::strtod(t.c_str(), &fin);
        return fin != t.c_str() && std::string(fin) == "x" && x > 0 && std::isfinite(x);
    };
    bool bon = v.estCellule() || permise(v, false);
    if (v.estCellule())
        for (const auto& e : v.cellules) bon = bon && permise(e, true);
    if (!bon)
        refuserTableau("ColumnWidth", "specify 'auto', 'fit', '1x', or a cell array of these "
                                      "values and of widths in pixels.");
}

Valeur enColonne(const Valeur& v) {
    if (v.estVide() || v.estTexte() || v.ncolonnes() == 1) return v;
    Valeur sortie = v;
    sortie.dims = {(int)v.nelem(), 1};
    return sortie;
}

}  // namespace

namespace controles {

void preparerTableau(Controle& c) {
    c.valeur.clear();
    c.app.multiple = true;
}

bool lireTableau(Interpreteur& it, const Figure& f, const Controle& c, const std::string& nom,
                 Valeur& sortie) {
    if (nom == "Data" || nom == "DisplayData") {
        const Valeur* d = donneesDe(f, c);
        sortie = d ? *d : Valeur::vide();
        if (nom == "DisplayData") sortie = donneesVues(it, c, sortie);
    } else if (nom == "Selection") {
        sortie = valeurSelection(c.valeur, c.app.typeSelection);
    } else if (nom == "DisplaySelection") {
        sortie = valeurSelection(selectionVue(c, c.valeur, c.app.typeSelection),
                                 c.app.typeSelection);
    } else if (nom == "SelectionType") {
        sortie = Valeur::texte(c.app.typeSelection);
    } else if (nom == "RowStriping") {
        sortie = marche(c.app.rayures);
    } else if (nom == "ColumnName" || nom == "RowName") {
        const Valeur* v = autreValeur(f, c.identifiant, nom.c_str());
        const auto& noms = nom == "RowName" ? c.app.nomsLignes : c.app.nomsColonnes;
        const Valeur* d = donneesDe(f, c);
        if (v) sortie = *v;
        else if (d && estTable(*d)) {
            sortie = Valeur::celluleDims({(int)noms.size(), noms.empty() ? 0 : 1});
            for (std::size_t k = 0; k < noms.size(); ++k)
                sortie.cellules[k] = Valeur::texte(noms[k]);
        } else sortie = Valeur::texte("numbered");
    } else if (nom == "ColumnFormat") {
        const Valeur* v = autreValeur(f, c.identifiant, "ColumnFormat");
        sortie = v ? *v : Valeur::celluleDims({0, 0});
    } else if (nom == "BackgroundColor") {
        static const double blanc[3] = {1, 1, 1};
        std::vector<std::string> fonds = c.app.fondsLignes;
        if (fonds.empty()) {
            sortie = Valeur::matrice(2, 3);
            sortie.re = {1, 0.94, 1, 0.94, 1, 0.94};
            return true;
        }
        const std::size_t n = fonds.size();
        sortie = Valeur::matrice((int)n, 3);
        for (std::size_t k = 0; k < n; ++k) {
            const Valeur t = tripletDe(fonds[k], blanc);
            for (std::size_t j = 0; j < 3; ++j) sortie.re[k + j * n] = t.re[j];
        }
    } else {
        return false;
    }
    return true;
}

bool ecrireTableau(Interpreteur& it, Figure& f, int identifiant, const std::string& nom,
                   const Valeur& v) {
    Controle* c = trouverControle(f, identifiant);
    auto& autres = valeursDe(f, identifiant).autres;
    const Valeur* donnees = donneesDe(f, *c);
    if (nom == "Data") {
        const bool connue = estTable(v) || v.estCellule() || v.estNumerique() ||
                            v.estChaine() || v.classe == Classe::Logique || v.estVide();
        if (!connue || (v.dims.size() > 2 && !v.estVide()))
            refuserTableau("Data", "specify a table array, or a numeric, logical, cell, or "
                                   "string array.");
        if (estTable(v) && !f.application)
            refuserTableau("Data", "table arrays are supported only in figures created with "
                                   "the uifigure function.");
        autres[nom] = v;
        // Ce que le programme écrit se montre dans son ordre.
        oublierTri(*c);
        refaireCases(it, f, identifiant);
    } else if (nom == "ColumnName" || nom == "RowName") {
        if (!v.estVide()) textesDe(it, v, nom);
        autres[nom] = enColonne(v);
        refaireCases(it, f, identifiant);
    } else if (nom == "ColumnFormat") {
        if (donnees && estTable(*donnees)) {
            it.avertir("The ColumnFormat property has no effect when the Data property "
                       "contains a table array.",
                       "MATLAB:ui:Table:columnFormatNotSupported");
            return true;
        }
        verifierFormats(v);
        autres[nom] = v;
        refaireCases(it, f, identifiant);
    } else if (nom == "ColumnEditable" || nom == "ColumnSortable" ||
               nom == "ColumnRearrangeable") {
        const bool logique = v.classe == Classe::Logique || v.estNumerique();
        if (nom == "ColumnRearrangeable") {
            c->app.deplacable = lireMarche(v, nom);
            autres[nom] = marche(c->app.deplacable);
            return true;
        }
        if (!v.estVide() && (!logique || std::min(v.nlignes(), v.ncolonnes()) != 1))
            refuserTableau(nom, "specify a logical scalar or a logical vector.");
        Valeur l = v;
        if (!v.estVide()) {
            l.classe = Classe::Logique;
            for (double& x : l.re) x = x != 0;
        }
        autres[nom] = l;
        reglerColonnes(f, *c);
        if (nom == "ColumnSortable") reglerTri(it, f, identifiant);
    } else if (nom == "ColumnWidth") {
        verifierLargeurs(v);
        autres[nom] = v;
        reglerColonnes(f, *c);
    } else if (nom == "RowStriping") {
        c->app.rayures = lireMarche(v, nom);
    } else if (nom == "BackgroundColor") {
        std::vector<std::string> fonds;
        if (v.estNumerique() && v.ncolonnes() == 3 && v.nlignes() > 1) {
            const std::size_t n = (std::size_t)v.nlignes();
            for (std::size_t k = 0; k < n; ++k)
                fonds.push_back(couleurOuErreur(
                    Valeur::ligne({v.re[k], v.re[k + n], v.re[k + 2 * n]}), nom));
        } else if ((v.estChaine() || v.estCellule()) && v.nelem() > 1) {
            for (const auto& t : lignesDe(v, GenreControle::Saisie))
                fonds.push_back(couleurOuErreur(Valeur::texte(t), nom));
        } else {
            fonds = {couleurOuErreur(v, nom)};
        }
        c->app.fondsLignes = fonds;
        c->couleurFond = fonds[0];
    } else if (nom == "SelectionType") {
        const std::string t = minuscules(texteOuErreur(v, nom));
        if (t != "cell" && t != "row" && t != "column")
            refuserTableau(nom, "specify 'cell', 'row', or 'column'.");
        if (t != c->app.typeSelection) c->valeur.clear();
        c->app.typeSelection = t;
    } else if (nom == "Multiselect") {
        c->app.multiple = lireMarche(v, nom);
        const std::size_t un = c->app.typeSelection == "cell" ? 2 : 1;
        if (!c->app.multiple && c->valeur.size() > un) c->valeur.clear();
    } else if (nom == "Selection") {
        ecrireSelection(*c, v);
    } else if (nom == "DisplayData" || nom == "DisplaySelection") {
        erreur("MATLAB:hg:propswch:PropertyReadOnly",
               "Unable to set the '" + nom + "' property: it is read-only.");
    } else {
        return false;
    }
    return true;
}

// --- les gestes --------------------------------------------------------------

namespace {

Valeur indices(double i, double j) { return Valeur::ligne({i, j}); }

void corriger(Interpreteur& it, const std::shared_ptr<Figure>& f, int identifiant,
              const EvenementControle& e) {
    Controle* c = trouverControle(*f, identifiant);
    // La révision change même si la saisie est refusée : le bureau réécrit
    // alors ce que la case montrait.
    ++c->revision;
    if (e.valeur.size() < 2) return;
    const double i = e.valeur[0], j = e.valeur[1];
    if (!(i >= 1) || !(j >= 1) || i > c->app.lignesTableau || j > c->app.colonnesTableau) return;
    const std::size_t k = ((std::size_t)j - 1) * (std::size_t)c->app.lignesTableau +
                          (std::size_t)i - 1;
    const ColonneTableau col = c->app.colonnesTableur[(std::size_t)j - 1];
    const char sorte = c->app.sortesCases[k];
    const bool aCocher = sorte == 'o' || sorte == 'x';
    if (!col.modifiable || sorte == 'f' || aCocher != (e.valeur.size() > 2)) return;
    const Valeur* donnees = donneesDe(*f, *c);
    if (!donnees) return;
    const Valeur saisie = aCocher ? Valeur::booleen(e.valeur[2] != 0)
                                  : Valeur::texte(e.texte.empty() ? "" : e.texte[0]);
    auto r = it.appeler("matlibre_tableau_editer",
                        {*donnees, Valeur::scalaire(i), Valeur::scalaire(j), saisie,
                         Valeur::texte(col.format)}, 4);
    c = trouverControle(*f, identifiant);
    if (!c || r.size() < 4) return;
    const bool refusee = !r[3].estVide();
    if (!refusee) {
        auto pareil = it.appeler("isequaln", {r[1], r[2]}, 1);
        if (!pareil.empty() && pareil[0].vrai() && classeDe(r[1]) == classeDe(r[2])) return;
        valeursDe(*f, identifiant).autres["Data"] = r[0];
        refaireCases(it, *f, identifiant);
    }
    const Valeur source = poigneeControle(f->numero, *trouverControle(*f, identifiant));
    Valeur donneesCase = donneesEvenement("matlab.ui.eventdata.CellEditData", source, "CellEdit");
    donneesCase.poserChamp("Indices", indices(i, j));
    c = trouverControle(*f, identifiant);
    donneesCase.poserChamp("DisplayIndices", indices(ligneVue(*c, i), colonneVue(*c, j)));
    donneesCase.poserChamp("PreviousData", r[2]);
    donneesCase.poserChamp("EditData", saisie);
    donneesCase.poserChamp("NewData", refusee ? Valeur::vide() : r[1]);
    donneesCase.poserChamp("Error", refusee ? r[3] : Valeur::vide());
    lancerRappelApp(it, f->numero, identifiant, "CellEditCallback", source, donneesCase);
    c = trouverControle(*f, identifiant);
    if (refusee || !c) return;
    Valeur choix;
    lireTableau(it, *f, *c, "DisplaySelection", choix);
    direVueChangee(it, f, identifiant, "edit", j, choix);
}

void choisir(Interpreteur& it, const std::shared_ptr<Figure>& f, int identifiant,
             const EvenementControle& e) {
    Controle* c = trouverControle(*f, identifiant);
    const std::vector<double> neuve = selectionTriee(*c, e.valeur);
    ++c->revision;
    if (neuve == c->valeur) return;
    const std::string type = c->app.typeSelection;
    const std::vector<double> ancienne = c->valeur;
    c->valeur = neuve;
    auto vue = [&](const std::vector<double>& s) {
        return valeurSelection(selectionVue(*c, s, type), type);
    };
    const std::vector<double> cases = casesChoisies(*c);
    const Valeur casesVues = valeurSelection(selectionVue(*c, cases, "cell"), "cell");
    const Valeur source = poigneeControle(f->numero, *c);
    Valeur donnees = donneesEvenement("matlab.ui.eventdata.TableSelectionChangedData", source,
                                      "SelectionChanged");
    donnees.poserChamp("Selection", valeurSelection(neuve, type));
    donnees.poserChamp("PreviousSelection", valeurSelection(ancienne, type));
    donnees.poserChamp("SelectionType", Valeur::texte(type));
    donnees.poserChamp("DisplaySelection", vue(neuve));
    donnees.poserChamp("PreviousDisplaySelection", vue(ancienne));
    lancerRappelApp(it, f->numero, identifiant, "SelectionChangedFcn", source, donnees);
    donnees = donneesEvenement("matlab.ui.eventdata.CellSelectionChangeData", source,
                               "CellSelection");
    donnees.poserChamp("Indices", valeurSelection(cases, "cell"));
    donnees.poserChamp("DisplayIndices", casesVues);
    lancerRappelApp(it, f->numero, identifiant, "CellSelectionCallback", source, donnees);
}

}  // namespace

void executerEvenementTableau(Interpreteur& it, const std::shared_ptr<Figure>& f,
                              const EvenementControle& e) {
    if (e.action == "edit") corriger(it, f, e.controle, e);
    else if (e.action == "cells") choisir(it, f, e.controle, e);
    else if (e.action == "sort") trierTableau(it, f, e.controle, e);
    else if (e.action == "rearrange") deplacerColonne(it, f, e.controle, e);
}

// (H,'edit',[I J],SAISIE), (H,'cells',SELECTION), (H,'sort',J) ou
// (H,'rearrange',[DE VERS]).
EvenementControle gesteTableau(const Figure& f, const Controle& c,
                               const std::vector<Valeur>& args) {
    static const char* attendu = "Specify 'edit', 'cells', 'sort' or 'rearrange'.";
    EvenementControle e;
    e.figure = f.numero;
    e.controle = c.identifiant;
    if (args.empty() || !args[0].estTexte())
        erreur("MatLibre:interface:Geste", attendu);
    e.action = args[0].versTexte();
    if (e.action == "edit" && args.size() == 3) {
        e.valeur = vecteur(args[1], "Indices");
        if (args[2].classe == Classe::Logique) e.valeur.push_back(args[2].vrai() ? 1 : 0);
        else e.texte = {args[2].versTexte()};
    } else if (e.action == "cells" && args.size() == 2) {
        const Valeur& v = args[1];
        if (c.app.typeSelection == "cell") {
            const std::size_t n = v.re.size() / 2;
            for (std::size_t k = 0; k < n; ++k)
                e.valeur.insert(e.valeur.end(), {v.re[k], v.re[k + n]});
        } else e.valeur = v.re;
    } else if ((e.action == "sort" || e.action == "rearrange") && args.size() == 2) {
        e.valeur = vecteur(args[1], "Column");
    } else {
        erreur("MatLibre:interface:Geste", attendu);
    }
    return e;
}

}  // namespace controles

}  // namespace matlibre
