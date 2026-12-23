// La validation des arguments (blocs « arguments ») et des propriétés :
// taille, classe, validateurs et valeurs par défaut.
//
// Les règles viennent des pages « Function Argument Validation »,
// « arguments », « Validate Required and Optional Positional Arguments »,
// « Validate Repeating Arguments », « Validate Name-Value Arguments » et
// « Property Class and Size Validation » de MathWorks.

#include <algorithm>
#include <cctype>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/TexteNombres.h"

namespace matlibre {

namespace {

using Genre = ValidationFonction::Genre;

std::string minuscules(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// Un texte qui peut être un nom d'option : une ligne de caractères ou une
// chaîne seule.
bool texteScalaire(const Valeur& v) {
    if (v.estTexte()) return v.dims.size() == 2 && v.dims[0] == 1 && v.dims[1] > 0;
    return v.estChaine() && v.nelem() == 1 && !chaineManquante(v.chaines[0]);
}

// Le rang du nom que désigne TEXTE : le nom même, ou un début de nom qui
// n'en désigne qu'un — « LineW » pour LineWidth. -1 s'il n'en désigne
// aucun, -2 s'il en désigne plusieurs. La page ne dit rien de la casse :
// comme pour les options des fonctions de MATLAB, elle ne compte pas.
int rangOption(const std::vector<std::string>& noms, const std::string& texte) {
    if (texte.empty()) return -1;
    for (std::size_t k = 0; k < noms.size(); ++k)
        if (noms[k] == texte) return (int)k;
    const std::string cherche = minuscules(texte);
    int debut = -1, nombre = 0;
    for (std::size_t k = 0; k < noms.size(); ++k) {
        const std::string nom = minuscules(noms[k]);
        if (nom == cherche) return (int)k;
        if (nom.compare(0, cherche.size(), cherche) == 0) {
            debut = (int)k;
            ++nombre;
        }
    }
    return nombre > 1 ? -2 : debut;
}

std::string texteTaille(const std::vector<int>& taille) {
    static const char* const lettres[] = {"M", "N", "P", "Q", "R", "S"};
    if (std::all_of(taille.begin(), taille.end(), [](int n) { return n == 1; })) return "scalar";
    std::string s;
    for (std::size_t k = 0; k < taille.size(); ++k) {
        if (k) s += "-by-";
        s += taille[k] >= 0 ? std::to_string(taille[k]) : lettres[std::min<std::size_t>(k, 5)];
    }
    return s;
}

// La même erreur, précédée de ce qui la situe. Ce qui se passe dans le
// validateur ne regarde pas l'appelant : sa pile ne se montre pas.
[[noreturn]] void situer(const ErreurMatlab& e, const std::string& prefixe) {
    ErreurMatlab situee(e.identifiant, prefixe + e.message);
    situee.nomInconnu = e.nomInconnu;
    throw situee;
}

const char* const idClasse = "MATLAB:validation:UnableToConvert";
const char* const idTaille = "MATLAB:validation:IncompatibleSize";

}  // namespace

bool Interpreteur::estDeClasse(const Valeur& v, const std::string& classe) {
    if (v.classeNom() == classe) return true;
    auto r = appeler("isa", {v, Valeur::texte(classe)}, 1);
    return !r.empty() && r[0].scal() != 0;
}

Valeur Interpreteur::convertirEnClasse(const Valeur& v, const std::string& classe) {
    if (estDeClasse(v, classe)) return v;
    const std::string refus =
        "Value must be " + classe + " or be convertible to " + classe + ".";
    bool fondamentale = false;
    const Classe c = classeDepuisNom(classe, &fondamentale);
    // Rien ne se convertit tout seul en cellule, en structure ou en
    // pointeur de fonction.
    if (fondamentale && (c == Classe::Cellule || c == Classe::Structure || c == Classe::Fonction))
        erreur(idClasse, refus);
    Valeur r;
    try {
        auto def = fondamentale ? nullptr : classeDefinie(classe);
        if (def && def->estEnumeration()) {
            // « on » désigne le membre « On » : la casse ne compte pas.
            Valeur texte = v;
            if (v.estTexte() || v.estChaine()) {
                std::vector<std::string> noms =
                    v.estChaine() ? v.chaines : std::vector<std::string>{v.versTexte()};
                for (auto& nom : noms)
                    for (const auto& membre : def->enumerations)
                        if (minuscules(membre) == minuscules(nom)) nom = membre;
                if (v.estChaine()) texte.chaines = noms;
                else texte = Valeur::texte(noms[0]);
            }
            r = convertirEnEnumeration(def, texte);
        } else if (fondamentale && v.classe != Classe::Objet) {
            r = convertirValeurVers(v, c);
        } else {
            auto sorties = appeler(classe, {v}, 1);
            if (sorties.empty()) erreur(idClasse, refus);
            r = sorties[0];
        }
    } catch (const ErreurMatlab&) {
        erreur(idClasse, refus);
    }
    if (!estDeClasse(r, classe)) erreur(idClasse, refus);
    return r;
}

// « MATLAB applies size validation by the rules of indexed assignment » :
// un scalaire remplit la taille demandée, et une colonne se met en ligne
// quand c'est une ligne qu'on demande.
Valeur Interpreteur::ajusterTaille(Valeur v, const std::vector<int>& taille) {
    Dims d = v.dims;
    auto def = v.classe == Classe::Objet ? classeDe(v) : nullptr;
    const bool tailleCalculee = def && def->aMethode("size");
    if (tailleCalculee) {
        auto r = appelerMethode(v, "size", {}, 1);
        if (!r.empty()) {
            d.clear();
            for (double x : r[0].re) d.push_back((int)x);
        }
    }
    const std::size_t n = std::max(d.size(), taille.size());
    bool pareille = true, scalaire = true, vide = d.size() == 2 && d[0] == 0 && d[1] == 0;
    for (std::size_t k = 0; k < n; ++k) {
        const int voulue = k < taille.size() ? taille[k] : 1;
        const int reelle = k < d.size() ? d[k] : 1;
        if (voulue >= 0 && voulue != reelle) pareille = false;
        if (reelle != 1) scalaire = false;
    }
    if (pareille) return v;
    Dims cible(taille.size(), 1);
    bool possible = true;
    if (scalaire) {
        for (std::size_t k = 0; k < taille.size(); ++k) cible[k] = taille[k] < 0 ? 1 : taille[k];
        if (tailleCalculee) possible = false;
        else {
            Valeur dims = Valeur::matrice(1, (int)cible.size());
            for (std::size_t k = 0; k < cible.size(); ++k) dims.re[k] = cible[k];
            return appeler("repmat", {v, dims}, 1).at(0);
        }
    } else if (vide) {
        // [] se range partout où une dimension est libre ou nulle.
        possible = false;
        for (std::size_t k = 0; k < taille.size(); ++k) {
            cible[k] = std::max(taille[k], 0);
            if (cible[k] == 0) possible = true;
        }
    } else {
        // Les dimensions autres que 1, dans l'ordre, doivent se retrouver.
        std::vector<int> reste;
        for (int x : d)
            if (x != 1) reste.push_back(x);
        std::size_t pris = 0;
        for (std::size_t k = 0; k < taille.size(); ++k) {
            if (taille[k] == 1) continue;
            if (taille[k] < 0) {
                // Une dimension libre prend la suivante, à moins que les
                // dimensions fixées qui restent n'en aient besoin.
                std::size_t fixes = 0;
                for (std::size_t q = k + 1; q < taille.size(); ++q) fixes += taille[q] > 1;
                if (reste.size() - pris > fixes) cible[k] = reste[pris++];
            } else if (pris < reste.size() && reste[pris] == taille[k]) {
                cible[k] = reste[pris++];
            } else {
                possible = false;
                break;
            }
        }
        if (pris != reste.size()) possible = false;
    }
    if (!possible) erreur(idTaille, "Size of value must be " + texteTaille(taille) + ".");
    if (tailleCalculee || v.estCreux()) {
        Valeur dims = Valeur::matrice(1, (int)cible.size());
        for (std::size_t k = 0; k < cible.size(); ++k) dims.re[k] = cible[k];
        return appeler("reshape", {v, dims}, 1).at(0);
    }
    while (cible.size() > 2 && cible.back() == 1) cible.pop_back();
    v.dims = cible;
    return v;
}

Valeur Interpreteur::conformer(const Declaration& d, Valeur v) {
    if (!d.classe.empty()) v = convertirEnClasse(v, d.classe);
    if (d.aTaille) v = ajusterTaille(std::move(v), d.taille);
    return v;
}

// ----------------------------------------------------------- arguments

void Interpreteur::validerArgument(const Declaration& d, Valeur v, const std::string& prefixe) {
    // « Any packages, classes, or functions added to the scope of the function
    // using the import command are added to the scope of the arguments block »
    // (page « Function Argument Validation »).
    if (!d.classe.empty()) {
        const std::string complet = nomImporte(d.classe);
        if (!complet.empty()) {
            Declaration importee = d;
            importee.classe = complet;
            return validerArgument(importee, std::move(v), prefixe);
        }
    }
    auto poser = [&](const Valeur& x) {
        auto& variables = piles_.back()->variables;
        if (d.structure.empty()) variables[d.nom] = x;
        else variables[d.structure].poserChamp(d.nom, x);
    };
    try {
        poser(conformer(d, std::move(v)));
        for (const auto& appel : d.validateurs) evaluerMulti(appel, 0);
    } catch (const ErreurMatlab& e) {
        situer(e, prefixe);
    }
}

void Interpreteur::lierArguments(const FonctionUtilisateur& f, const std::vector<Valeur>& args) {
    const ValidationFonction& regles = *f.validation;
    Portee& portee = *piles_.back();
    const std::size_t n = f.entrees.size();
    std::size_t fixes = 0, requis = 0;
    std::vector<std::size_t> repetes;
    for (std::size_t k = 0; k < n; ++k) {
        const Genre g = regles.entrees[k].genre;
        const bool reste = g == Genre::Libre && k + 1 == n && f.entrees[k] == "varargin";
        if (g == Genre::Repete || reste) repetes.push_back(k);
        else if (g != Genre::Structure) {
            ++fixes;
            if (g == Genre::Requis) requis = fixes;
        }
    }
    // Les noms d'options : ceux qui sont déclarés, puis les propriétés
    // publiques de « opts.?Classe » qu'aucune déclaration ne remplace.
    std::vector<std::string> noms;
    std::shared_ptr<DefinitionClasse> source;
    bool nomsLibres = false;   // une classe que MatLibre ne décrit pas
    if (regles.optionsNommees()) {
        for (const auto& o : regles.options) noms.push_back(o.nom);
        if (!regles.classeOptions.empty()) {
            source = classeDefinie(regles.classeOptions);
            nomsLibres = !source;
            if (source)
                for (const auto& p : source->ordreDeclaration) {
                    const AttributsPropriete* a = source->attributsDe(p);
                    if (a && (a->constante || !a->ecriture.publique())) continue;
                    if (std::find(noms.begin(), noms.end(), p) == noms.end()) noms.push_back(p);
                }
        }
    }
    // Où commencent les options : le premier texte, passé les arguments
    // requis, qui en nomme une ; ou ce qui suit le dernier argument de
    // position possible.
    std::size_t debut = args.size();
    if (regles.optionsNommees()) {
        for (std::size_t k = requis; k < args.size(); ++k) {
            const bool texte = texteScalaire(args[k]);
            const int rang = texte ? rangOption(noms, args[k].versTexte()) : -1;
            if (rang != -1 || (k >= fixes && repetes.empty() && texte)) {
                debut = k;
                break;
            }
        }
    }
    portee.nargin = (int)debut;
    if (debut < requis) erreur("MATLAB:minrhs", "Not enough input arguments.");
    const std::size_t suite = debut > fixes ? debut - fixes : 0;
    if (suite && repetes.empty()) erreur("MATLAB:TooManyInputs", "Too many input arguments.");
    if (suite && suite % repetes.size() != 0)
        erreur("MATLAB:minrhs", "Not enough input arguments. Repeating arguments must be "
                                "provided in complete groups.");

    std::size_t rang = 0;
    for (std::size_t k = 0; k < n; ++k) {
        const auto& a = regles.entrees[k];
        const std::string& nom = f.entrees[k];
        if (a.genre == Genre::Structure) {
            portee.variables[nom] = Valeur::structureVide();
            continue;
        }
        auto place = std::find(repetes.begin(), repetes.end(), k);
        if (place != repetes.end()) {
            if (place != repetes.begin()) continue;   // liés avec le premier
            // Groupe par groupe : un validateur qui cite un autre argument
            // répété lit la valeur du même groupe, non la cellule entière.
            const std::size_t groupes = suite / repetes.size();
            std::vector<Valeur> cellules(repetes.size(),
                                         Valeur::celluleDims({1, (int)groupes}));
            for (std::size_t q = 0; q < suite; ++q) {
                const std::size_t r = repetes[q % repetes.size()];
                Valeur& liee = portee.variables[f.entrees[r]];
                if (regles.entrees[r].genre == Genre::Libre) liee = args[fixes + q];
                else
                    validerArgument(regles.entrees[r].declaration, args[fixes + q],
                                    "Invalid argument at position " +
                                        std::to_string(fixes + q + 1) + ". ");
                cellules[q % repetes.size()].cellules[q / repetes.size()] = liee;
            }
            for (std::size_t r = 0; r < repetes.size(); ++r)
                portee.variables[f.entrees[repetes[r]]] = std::move(cellules[r]);
            continue;
        }
        const std::size_t position = rang++;
        const bool fourni = position < debut;
        if (nom == "~") continue;
        if (a.genre == Genre::Libre) {
            if (fourni) portee.variables[nom] = args[position];
        } else if (fourni) {
            validerArgument(a.declaration, args[position],
                            "Invalid argument at position " + std::to_string(position + 1) + ". ");
        } else {
            validerArgument(a.declaration, evaluer(a.declaration.defaut),
                            "Invalid default value for argument '" + nom + "'. ");
        }
    }
    if (!regles.optionsNommees()) return;

    // Les couples nom, valeur : le dernier d'un même nom l'emporte.
    std::vector<const Valeur*> donnees(noms.size(), nullptr);
    std::vector<std::pair<std::string, const Valeur*>> autres;
    for (std::size_t k = debut; k < args.size(); k += 2) {
        if (!texteScalaire(args[k]))
            erreur("MATLAB:TooManyInputs", "Too many input arguments.");
        const std::string nom = args[k].versTexte();
        const int r = rangOption(noms, nom);
        if (r == -2)
            erreur("MATLAB:functionValidation:AmbiguousNameValue",
                   "Invalid argument name '" + nom + "'. It matches several name-value arguments.");
        if (r == -1 && !nomsLibres)
            erreur("MATLAB:TooManyInputs", "Invalid argument name '" + nom + "'.");
        if (k + 1 >= args.size())
            erreur("MATLAB:minrhs", "Name-value argument '" + nom + "' must have a value.");
        if (r >= 0) {
            donnees[(std::size_t)r] = &args[k + 1];
            continue;
        }
        auto deja = std::find_if(autres.begin(), autres.end(),
                                 [&](const auto& c) { return c.first == nom; });
        if (deja != autres.end()) deja->second = &args[k + 1];
        else autres.emplace_back(nom, &args[k + 1]);
    }
    for (const auto& c : autres) portee.variables[regles.structureClasse].poserChamp(c.first, *c.second);
    for (std::size_t k = regles.options.size(); k < noms.size(); ++k) {
        if (!donnees[k]) continue;
        // La validation de la propriété, dans sa classe.
        Valeur v = validerPropriete(*source, noms[k], *donnees[k],
                                    "Invalid name-value argument '" + noms[k] + "'. ",
                                    "Invalid name-value argument '" + noms[k] + "'. ");
        portee.variables[regles.structureClasse].poserChamp(noms[k], v);
    }
    // Les options ne se lisent pas l'une l'autre : une valeur par défaut
    // absente se verrait sinon selon l'ordre.
    for (std::size_t k = 0; k < regles.options.size(); ++k) {
        const Declaration& o = regles.options[k];
        if (donnees[k])
            validerArgument(o, *donnees[k], "Invalid name-value argument '" + o.nom + "'. ");
        else if (o.defaut)
            validerArgument(o, evaluer(o.defaut),
                            "Invalid default value for argument '" + o.nom + "'. ");
    }
}

void Interpreteur::validerSorties(const FonctionUtilisateur& f, int nargout) {
    const auto& regles = f.validation->sorties;
    const std::size_t demandees = (std::size_t)std::max(nargout, 1);
    for (std::size_t k = 0; k < f.sorties.size() && k < demandees; ++k) {
        const std::string& nom = f.sorties[k];
        auto it = regles.find(nom);
        if (it == regles.end()) continue;
        const Valeur* v = trouverVariable(nom);
        if (!v) continue;   // l'erreur d'une sortie non affectée viendra après
        const std::string prefixe = "Invalid output '" + nom + "'. ";
        if (nom != "varargout" || v->classe != Classe::Cellule) {
            validerArgument(it->second, *v, prefixe);
            continue;
        }
        Valeur cellule = *v;
        for (std::size_t q = 0; q < cellule.cellules.size() && k + q < demandees; ++q) {
            validerArgument(it->second, cellule.cellules[q], prefixe);
            cellule.cellules[q] = piles_.back()->variables[nom];
        }
        piles_.back()->variables[nom] = std::move(cellule);
    }
}

// ---------------------------------------------------------- propriétés

Valeur Interpreteur::validerPropriete(DefinitionClasse& def, const std::string& nom,
                                      const Valeur& v, const std::string& situationForme,
                                      const std::string& situationValidateur) {
    auto it = def.validations.find(nom);
    if (it == def.validations.end()) return v;
    const std::shared_ptr<Declaration> d = it->second;
    Valeur conforme;
    try {
        conforme = conformer(*d, v);
    } catch (const ErreurMatlab& e) {
        situer(e, situationForme);
    }
    if (d->validateurs.empty()) return conforme;
    auto origine = def.origineDefauts.find(nom);
    auto declarante = origine != def.origineDefauts.end() ? classeDefinie(origine->second)
                                                          : nullptr;
    auto portee = std::make_shared<Portee>();
    portee->nomFonction = def.nom;
    portee->fonction = contexteDeClasse(declarante ? *declarante : def);
    portee->variables[nom] = conforme;
    GardePortee garde(*this, portee);
    try {
        for (const auto& appel : d->validateurs) evaluerMulti(appel, 0);
    } catch (const ErreurMatlab& e) {
        situer(e, situationValidateur);
    }
    return conforme;
}

// Ce que vaut une propriété qui n'a pas de valeur par défaut : des zéros,
// des blancs, le premier membre d'une énumération... à la taille demandée ;
// une dimension libre vaut zéro. Sans taille, un tableau vide de la classe.
Valeur Interpreteur::defautImplicite(const Declaration& d) {
    if (!d.aTaille && d.classe.empty()) return Valeur::vide();
    Dims dims = {0, 0};
    if (d.aTaille) {
        dims.clear();
        for (int x : d.taille) dims.push_back(std::max(x, 0));
        while (dims.size() > 2 && dims.back() == 1) dims.pop_back();
    }
    const bool vide = produitDims(dims) == 0;
    const std::string classe = d.classe.empty() ? "double" : d.classe;
    bool fondamentale = false;
    const Classe c = classeDepuisNom(classe, &fondamentale);
    if (fondamentale) {
        if (c == Classe::Fonction) {
            if (vide) return Valeur::vide();
            erreur("MATLAB:class:NoDefault",
                   "Property of class 'function_handle' must have a default value.");
        }
        Valeur v = valeurVideDeClasse(classe, dims);
        if (c == Classe::Caractere) std::fill(v.re.begin(), v.re.end(), 32.0);
        if (c == Classe::Chaine) v.chaines.assign(produitDims(dims), "");
        return v;
    }
    auto def = classeDefinie(classe);
    if (!def) return Valeur::vide();
    if (vide) return valeurVideDeClasse(classe, dims);
    Valeur un = def->estEnumeration() ? membreEnumeration(def, def->enumerations[0])
                                      : appeler(classe, {}, 1).at(0);
    if (produitDims(dims) == 1) return un;
    Valeur taille = Valeur::matrice(1, (int)dims.size());
    for (std::size_t k = 0; k < dims.size(); ++k) taille.re[k] = dims[k];
    return appeler("repmat", {un, taille}, 1).at(0);
}

Valeur Interpreteur::valeurInitiale(DefinitionClasse& def, const std::string& nom) {
    auto it = def.defauts.find(nom);
    const bool ecrite = it != def.defauts.end() && it->second;
    if (!ecrite && !def.validations.count(nom)) return Valeur::vide();
    return evaluerDefaut(def, nom, ecrite ? it->second : nullptr);
}

}  // namespace matlibre
