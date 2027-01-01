// Indexation.cpp — lecture et écriture indexées.
//
// C'est la partie la plus subtile du langage : indices linéaires ou par
// dimension, deux-points magique, indexation logique, croissance
// automatique à l'écriture, suppression par « = [] », et listes séparées
// par des virgules produites par « c{...} » ou « s.champ ».
#include <algorithm>
#include <cmath>
#include <memory>

#include "matlibre/Bibliotheque.h"
#include "matlibre/Creux.h"
#include "matlibre/Entiers64.h"
#include "matlibre/Erreur.h"
#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/Operations.h"
#include "matlibre/TexteNombres.h"

namespace matlibre {

bool estColonMagique(const Valeur& v) {
    return v.classe == Classe::Caractere && v.nelem() == 1 && !v.re.empty() &&
           v.re[0] == (double)':';
}

// Convertit un indice MATLAB (1-based) en positions 0-based.
static std::vector<std::size_t> positions(const Valeur& idx, std::size_t taille,
                                          bool ecriture, std::size_t& borneMax) {
    // Un indice creux, « x(S > 0) », se lit comme le même indice plein.
    if (idx.estCreux() && idx.classe == Classe::Logique) {
        auto p = positionsNonNulles(idx);
        borneMax = p.empty() ? 0 : p.back() + 1;
        if (!ecriture && borneMax > taille)
            erreur("MATLAB:badsubscript",
                   formater("Index exceeds the number of array elements. Index "
                            "must not exceed %zu.", taille));
        return p;
    }
    if (idx.estCreux()) return positions(denseDepuisCreux(idx), taille, ecriture, borneMax);
    std::vector<std::size_t> p;
    borneMax = 0;
    if (estColonMagique(idx)) {
        p.resize(taille);
        for (std::size_t k = 0; k < taille; ++k) p[k] = k;
        borneMax = taille;
        return p;
    }
    if (idx.classe == Classe::Logique) {
        for (std::size_t k = 0; k < idx.re.size(); ++k) {
            if (idx.re[k] != 0.0) {
                if (!ecriture && k >= taille)
                    erreur("MATLAB:badsubscript",
                           formater("Index exceeds the number of array elements. Index "
                                    "must not exceed %zu.", taille));
                p.push_back(k);
                borneMax = std::max(borneMax, k + 1);
            }
        }
        return p;
    }
    if (idx.classe == Classe::Cellule)
        erreur("MATLAB:badsubscript",
               "Function 'subsindex' is not defined for values of class 'cell'.");
    for (std::size_t k = 0; k < idx.nelem(); ++k) {
        double x = idx.re.empty() ? 0.0 : idx.re[k];
        if (x != std::floor(x) || std::isnan(x))
            erreur("MATLAB:badsubscript",
                   "Array indices must be positive integers or logical values.");
        if (x < 1)
            erreur("MATLAB:badsubscript",
                   x == 0 ? "Index in position 1 is invalid. Array indices must be "
                            "positive integers or logical values."
                          : "Array indices must be positive integers or logical values.");
        std::size_t i = (std::size_t)x - 1;
        if (!ecriture && i >= taille)
            erreur("MATLAB:badsubscript",
                   formater("Index exceeds the number of array elements. Index must not "
                            "exceed %zu.", taille));
        p.push_back(i);
        borneMax = std::max(borneMax, i + 1);
    }
    return p;
}

static Valeur coquilleVide(const Valeur& modele, const Dims& d) {
    Valeur r;
    r.classe = modele.classe;
    r.nomObjet = modele.nomObjet;
    r.dims = d;
    std::size_t n = produitDims(d);
    switch (modele.classe) {
        case Classe::Cellule: r.cellules.assign(n, Valeur::vide()); break;
        // « The string array fills unallocated elements with missing
        // values » : un tableau de chaînes qu'on agrandit.
        case Classe::Chaine: r.chaines.assign(n, texteManquant); break;
        case Classe::Structure:
        case Classe::Objet:
            r.st = std::make_shared<ChampsStructure>();
            if (modele.classe == Classe::Objet && modele.poigneeObjet) {
                r.poigneeObjet = true;
                r.cellules.assign(n, Valeur::vide());
                // Vide, il garde les noms de ses propriétés.
                if (n == 0)
                    for (const auto& nom : modele.champs()) {
                        r.st->ordre.push_back(nom);
                        r.st->champs[nom] = {};
                    }
                break;
            }
            if (modele.st) {
                r.st->ordre = modele.st->ordre;
                for (const auto& nom : modele.st->ordre)
                    r.st->champs[nom] = std::vector<Valeur>(n, Valeur::vide());
            }
            break;
        case Classe::Fonction: r.fn = modele.fn; break;
        default:
            r.re.assign(n, 0.0);
            if (!modele.im.empty()) r.im.assign(n, 0.0);
            break;
    }
    return r;
}

static void copierCase(Valeur& dst, std::size_t di, const Valeur& src, std::size_t si) {
    switch (dst.classe) {
        case Classe::Cellule:
            dst.cellules[di] = si < src.cellules.size() ? src.cellules[si] : Valeur::vide();
            break;
        case Classe::Chaine:
            dst.chaines[di] = si < src.chaines.size() ? src.chaines[si] : std::string();
            break;
        case Classe::Structure:
        case Classe::Objet: {
            if (dst.tableauPoignees()) {
                if (src.classe != Classe::Objet)
                    erreur("MATLAB:UnableToConvert",
                           "Unable to perform assignment because value of type '" +
                               src.classeNom() + "' is not convertible to '" + dst.nomObjet +
                               "'.");
                dst.cellules[di] = si < src.nelem() ? src.poigneeA(si) : Valeur::vide();
                break;
            }
            // Écrire une structure dans un tableau de structures peut y
            // introduire des champs nouveaux : MATLAB les ajoute alors à
            // tout le tableau, vides ailleurs (« s(1).a = 1; s(1).b = 2 »).
            if (src.st) {
                bool manque = false;
                for (const auto& nom : src.st->ordre)
                    if (!dst.st || dst.st->champs.find(nom) == dst.st->champs.end())
                        manque = true;
                if (manque) {
                    dst.detacherStructure();
                    for (const auto& nom : src.st->ordre) {
                        if (dst.st->champs.find(nom) != dst.st->champs.end()) continue;
                        dst.st->ordre.push_back(nom);
                        dst.st->champs[nom] =
                            std::vector<Valeur>(dst.nelem(), Valeur::vide());
                    }
                }
            }
            for (auto& kv : dst.st->champs) {
                const auto it = src.st ? src.st->champs.find(kv.first)
                                       : decltype(src.st->champs.end())();
                if (src.st && it != src.st->champs.end() && si < it->second.size())
                    kv.second[di] = it->second[si];
            }
            break;
        }
        default:
            // Écrire un complexe dans un tableau réel rend le tableau
            // complexe : sans cette promotion, la partie imaginaire
            // disparaîtrait en silence — c'est ce qui arrivait en faisant
            // grandir un tableau, « p(end+1) = 1+2i » sur un p réel.
            if (!src.im.empty() && dst.im.empty()) dst.assurerImaginaire();
            dst.re[di] = si < src.re.size() ? src.re[si] : 0.0;
            if (!dst.im.empty()) dst.im[di] = si < src.im.size() ? src.im[si] : 0.0;
            break;
    }
}

std::vector<std::size_t> positionsIndice(const Valeur& idx, std::size_t taille, bool ecriture,
                                         std::size_t& borneMax) {
    return positions(idx, taille, ecriture, borneMax);
}

// La forme de « base(idx) », qui désigne NOMBRE éléments.
Dims formeLectureLineaire(const Valeur& base, const Valeur& idx, std::size_t nombre) {
    Dims formeResultat;
    // Forme du résultat : celle de l'indice, sauf pour un vecteur indexé
    // par un vecteur — l'orientation de la source l'emporte alors. Un
    // scalaire n'a pas d'orientation : « a(ones(3,1)) » est une colonne.
    const bool sourceVecteur = base.estVecteur() && !base.estScalaire();
    // Un vide 1 x 0 ou 0 x 1 a la forme d'un vecteur : « a(masque) »,
    // a et masque tous deux 1 x 0, rend un 1 x 0.
    auto videEnVecteur = [](const Valeur& v) {
        return v.nelem() == 0 && v.dims.size() == 2 && (v.dims[0] == 1 || v.dims[1] == 1);
    };
    if (estColonMagique(idx)) {
        formeResultat = {(int)nombre, 1};
    } else if (idx.classe == Classe::Logique && videEnVecteur(idx) &&
               (sourceVecteur || videEnVecteur(base))) {
        formeResultat = base.estLigne() ? Dims{1, 0} : Dims{0, 1};
    } else if (idx.classe == Classe::Logique) {
        // Un masque logique équivaut à find(masque) : un masque en
        // matrice donne une colonne, un masque en ligne une ligne, et
        // deux vecteurs laissent l'orientation à la source.
        if (!idx.estVecteur()) {
            formeResultat = Dims{(int)nombre, 1};
        } else if (sourceVecteur) {
            formeResultat =
                base.estLigne() ? Dims{1, (int)nombre} : Dims{(int)nombre, 1};
        } else {
            formeResultat =
                idx.estLigne() ? Dims{1, (int)nombre} : Dims{(int)nombre, 1};
        }
    } else if (sourceVecteur && idx.dims.size() == 2 && idx.nelem() == 0 &&
               (idx.dims[0] == 1 || idx.dims[1] == 1)) {
        // Un indice vide en ligne, « x(1:0) », garde lui aussi
        // l'orientation de la source : une colonne donne 0 x 1, comme
        // dans MATLAB, et « [a; x(1:0)] » se concatène.
        formeResultat = base.estLigne() ? Dims{1, 0} : Dims{0, 1};
    } else if (idx.dims.size() == 2 && !idx.estVecteur() && !idx.estScalaire()) {
        formeResultat = idx.dims;
    } else if (sourceVecteur && idx.estVecteur()) {
        formeResultat = base.estLigne() ? Dims{1, (int)nombre} : Dims{(int)nombre, 1};
    } else {
        formeResultat = idx.dims;
        if (produitDims(formeResultat) != nombre)
            formeResultat = Dims{(int)nombre, 1};
    }
    return formeResultat;
}

// ------------------------------------------------------------------ lecture

Valeur Interpreteur::indexerParDefaut(const Valeur& base, std::vector<Valeur>& idx,
                                      char genre) {
    return indexer(base, idx, genre);
}

std::vector<Valeur> Interpreteur::indexerListeParDefaut(const Valeur& base,
                                                        std::vector<Valeur>& idx,
                                                        char genre) {
    return indexerListe(base, idx, genre);
}

static void unirGraphiques(Valeur& r, std::size_t avant);

// Ce qu'on tire d'un tableau de poignées de sortes différentes : quand tous
// les éléments pris sont de la même sorte, ils en reprennent le nom.
static void demelerGraphiques(Valeur& r) {
    if (r.classe != Classe::Objet || !r.aChamp("ClasseElement")) return;
    if (r.nelem() == 1) r = extraireElement(r, 0);
    else unirGraphiques(r, r.nelem());
}

Valeur Interpreteur::indexer(const Valeur& base, std::vector<Valeur>& idx, char genre) {
    auto liste = indexerListe(base, idx, genre);
    if (liste.empty()) {
        if (genre == '{')
            erreur("MATLAB:badsubscript", "Index exceeds the number of array elements.");
        return Valeur::vide();
    }
    return liste[0];
}

std::vector<Valeur> Interpreteur::indexerListe(const Valeur& base, std::vector<Valeur>& idx,
                                               char genre) {
    if (base.estCreux()) {
        Valeur r;
        if (idx.empty()) return {base};
        if (genre == '(' && !base.estVide() && lireCreux(base, idx, r)) return {r};
        // « S{1} » est une erreur, quelle que soit la taille de S.
        if (genre == '{') return indexerListe(Valeur::scalaire(0), idx, genre);
        auto liste = indexerListe(denseDepuisCreux(base), idx, genre);
        for (Valeur& v : liste)
            if (v.dims.size() == 2) v = creuxDepuisDense(v);
        return liste;
    }
    // « curly braces are used to access and modify characters within a string
    // element » (page Create String Arrays) : « s{k} » rend un char.
    if (genre == '{' && base.classe == Classe::Chaine) {
        std::vector<Valeur> textes;
        for (const std::string& t : indexer(base, idx, '(').chaines) {
            if (chaineManquante(t))
                erreur("MATLAB:string:CannotConvertMissingElementToChar",
                       "Conversion from <missing> to character vector is not supported.");
            textes.push_back(Valeur::texte(t));
        }
        return textes;
    }
    if (genre == '{' && base.classe != Classe::Cellule)
        erreur("MATLAB:cellRefFromNonCell",
               formater("Brace indexing is not supported for variables of this type. "
                        "(class %s)", base.classeNom().c_str()));
    if (idx.empty()) return {base};
    // Les indices tels qu'on les a reçus, pour rejouer l'ombre (Entiers64.h).
    std::vector<Valeur> idxOrigine;
    if (aEntiers64(base)) idxOrigine = idx;

    Dims bd = base.dims;
    bd.resize(std::max<std::size_t>(bd.size(), 2), 1);
    std::size_t total = base.nelem();

    std::vector<std::vector<std::size_t>> pos;
    Dims formeResultat;
    if (idx.size() == 1) {
        std::size_t bmax;
        auto p = positions(idx[0], total, false, bmax);
        pos.push_back(p);
        formeResultat = formeLectureLineaire(base, idx[0], p.size());
    } else {
        // Les dimensions au-delà du nombre d'indices sont repliées sur la
        // dernière, comme le fait MATLAB.
        Dims effectives(idx.size(), 1);
        for (std::size_t k = 0; k < idx.size(); ++k) {
            if (k + 1 == idx.size()) {
                std::size_t reste = 1;
                for (std::size_t d = k; d < bd.size(); ++d) reste *= (std::size_t)bd[d];
                effectives[k] = (int)reste;
            } else {
                effectives[k] = k < bd.size() ? bd[k] : 1;
            }
        }
        for (std::size_t k = 0; k < idx.size(); ++k) {
            std::size_t bmax;
            auto p = positions(idx[k], (std::size_t)effectives[k], false, bmax);
            if (bmax > (std::size_t)effectives[k])
                erreur("MATLAB:badsubscript",
                       formater("Index in position %zu exceeds array bounds. Index must "
                                "not exceed %d.", k + 1, effectives[k]));
            pos.push_back(p);
            formeResultat.push_back((int)p.size());
        }
        bd = effectives;
    }

    std::size_t n = 1;
    for (auto& p : pos) n *= p.size();
    // « h(1) » d'un seul objet « handle » est cet objet, non une copie.
    if (n == 1 && genre == '(' && base.classe == Classe::Objet && base.poigneeObjet &&
        base.nelem() == 1)
        return {base};
    Valeur r = coquilleVide(base, formeResultat.empty() ? Dims{0, 0} : formeResultat);
    r.normaliserDims();

    if (idx.size() == 1) {
        for (std::size_t k = 0; k < pos[0].size(); ++k) copierCase(r, k, base, pos[0][k]);
    } else {
        std::vector<std::size_t> pas(pos.size(), 1);
        for (std::size_t d = 1; d < pos.size(); ++d)
            pas[d] = pas[d - 1] * (std::size_t)std::max(1, bd[d - 1]);
        std::vector<std::size_t> compteur(pos.size(), 0);
        for (std::size_t k = 0; k < n; ++k) {
            std::size_t src = 0;
            for (std::size_t d = 0; d < pos.size(); ++d) src += pos[d][compteur[d]] * pas[d];
            copierCase(r, k, base, src);
            for (std::size_t d = 0; d < pos.size(); ++d) {
                if (++compteur[d] < pos[d].size()) break;
                compteur[d] = 0;
            }
        }
    }

    if (genre == '{') {
        std::vector<Valeur> liste;
        for (std::size_t k = 0; k < r.cellules.size(); ++k) liste.push_back(r.cellules[k]);
        return liste;
    }
    r.simplifierPoignees();
    demelerGraphiques(r);
    // Un extrait d'un tableau complexe dont les parties imaginaires sont
    // toutes nulles est réel, comme dans MATLAB : z = [1+2i 3] ; z(2) vaut 3.
    r.compacter();
    // int64 et uint64 exacts : l'ombre dit d'où vient chaque élément.
    if (aEntiers64(base)) {
        auto codes = indexerListe(ombre(base, 1), idxOrigine, genre);
        if (!codes.empty()) reporterEntiers64(r, codes[0], {&base}, {1});
    }
    return {r};
}

// ----------------------------------------------------------------- écriture

// Un tableau de nombres, de logiques ou de caractères : ceux qui gardent
// leur classe quand on y écrit autre chose.
static bool classeSimple(Classe c) {
    return classeNumerique(c) || c == Classe::Logique || c == Classe::Caractere;
}

// « MATLAB converts the data type of the new values to match the data type
// of the existing array. […] If the data types are not compatible, the
// assignment results in an error » (page « Indexed Assignment »).
static Valeur convertirPourAffectation(const Valeur& cible, const Valeur& valeur) {
    const Valeur dense = valeur.estCreux() && classeSimple(cible.classe)
                             ? denseDepuisCreux(valeur)
                             : Valeur();
    const Valeur& v = valeur.estCreux() && classeSimple(cible.classe) ? dense : valeur;
    if (cible.classe == v.classe) return v;
    if (cible.classe == Classe::Cellule && v.classe != Classe::Cellule) {
        Valeur c = Valeur::celluleDims({1, 1});
        c.cellules[0] = v;
        return c;
    }
    if (cible.classe == Classe::Chaine && v.classe != Classe::Chaine) {
        return enChaines(v);
    }
    if (cible.classe == Classe::Caractere && v.classe == Classe::Chaine)
        return Valeur::texte(v.chaines.empty() ? "" : v.chaines[0]);
    if (classeSimple(cible.classe)) {
        // Un complexe entier garde sa partie imaginaire, que « int8(z) » perd.
        if (classeEntiere(cible.classe) && classeSimple(v.classe) && !v.im.empty()) {
            Valeur r = v;
            for (auto& x : r.re) x = saturer(x, cible.classe);
            for (auto& x : r.im) x = saturer(x, cible.classe);
            r.classe = cible.classe;
            return r;
        }
        return convertirValeurVers(v, cible.classe);
    }
    return v;
}

// Classe résultante quand on écrit « v » dans « base » : celle de « base »,
// sauf quand celle-ci est vide — « x = []; x(3) = int8(5) » fait un int8 —
// ou quand un conteneur y entre.
static Classe classeApresAffectation(const Valeur& base, const Valeur& v) {
    if (base.estVide() && base.classe == Classe::Double) return v.classe;
    if (base.classe == v.classe) return base.classe;
    if (classeSimple(base.classe) && (!base.estVide() || classeSimple(v.classe)))
        return base.classe;
    if (base.classe == Classe::Cellule || v.classe == Classe::Cellule) return Classe::Cellule;
    if (base.estStructure() || v.estStructure()) return base.classe;
    if (base.classe == Classe::Logique) return v.classe;
    if (classeEntiere(base.classe)) return base.classe;
    if (classeEntiere(v.classe)) return v.classe;
    if (base.classe == Classe::Chaine || v.classe == Classe::Chaine) return Classe::Chaine;
    return base.classe == Classe::Double ? v.classe : base.classe;
}

static Valeur redimensionnerConservant(const Valeur& base, const Dims& nouvelles) {
    Valeur r = coquilleVide(base, nouvelles);
    if (base.classe == Classe::Caractere)
        std::fill(r.re.begin(), r.re.end(), 0.0);
    Dims bd = base.dims;
    bd.resize(std::max(bd.size(), nouvelles.size()), 1);
    std::size_t n = base.nelem();
    std::vector<std::size_t> pas(nouvelles.size(), 1);
    for (std::size_t d = 1; d < nouvelles.size(); ++d)
        pas[d] = pas[d - 1] * (std::size_t)std::max(1, nouvelles[d - 1]);
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t reste = k, dst = 0;
        for (std::size_t d = 0; d < nouvelles.size(); ++d) {
            std::size_t taille = (std::size_t)std::max(1, bd[d]);
            std::size_t coord = reste % taille;
            reste /= taille;
            dst += coord * pas[d];
        }
        copierCase(r, dst, base, k);
    }
    return r;
}

// Suppression : « A(idx) = [] ».
static Valeur supprimerBrut(const Valeur& base, std::vector<Valeur>& idx);

// « x(i) = [] », et les entiers exacts qui restent (Entiers64.h).
static Valeur supprimer(const Valeur& base, std::vector<Valeur>& idx) {
    if (base.classe == Classe::Objet && base.poigneeObjet) {
        Valeur r = base;
        r.versTableauPoignees();
        r = supprimerBrut(r, idx);
        r.simplifierPoignees();
        return r;
    }
    if (!aEntiers64(base)) return supprimerBrut(base, idx);
    std::vector<Valeur> idxOmbre = idx;
    Valeur r = supprimerBrut(base, idx);
    reporterEntiers64(r, supprimerBrut(ombre(base, 1), idxOmbre), {&base}, {1});
    return r;
}

static Valeur supprimerBrut(const Valeur& base, std::vector<Valeur>& idx) {
    Dims bd = base.dims;
    bd.resize(std::max<std::size_t>(bd.size(), 2), 1);
    if (base.estCreux() && idx.size() != 2 && !base.estVecteur())
        return creuxDepuisDense(supprimerBrut(denseDepuisCreux(base), idx));
    if (idx.size() == 1) {
        std::size_t bmax;
        auto p = positions(idx[0], base.nelem(), false, bmax);
        std::vector<bool> retire(base.nelem(), false);
        for (auto k : p) retire[k] = true;
        std::vector<std::size_t> gardes;
        for (std::size_t k = 0; k < base.nelem(); ++k)
            if (!retire[k]) gardes.push_back(k);
        Dims nd = base.estColonne() && !base.estScalaire() ? Dims{(int)gardes.size(), 1}
                                                           : Dims{1, (int)gardes.size()};
        if (gardes.empty()) nd = base.estColonne() ? Dims{0, 1} : Dims{1, 0};
        if (gardes.empty() && base.estScalaire()) nd = Dims{0, 0};
        if (base.estCreux() && gardes.empty()) {
            Valeur r = creuxVide(nd[0], nd[1]);
            r.classe = base.classe;
            return r;
        }
        if (base.estCreux())
            return base.estLigne() ? extraireCreux(base, nullptr, &gardes)
                                   : extraireCreux(base, &gardes, nullptr);
        Valeur r = coquilleVide(base, nd);
        for (std::size_t k = 0; k < gardes.size(); ++k) copierCase(r, k, base, gardes[k]);
        return r;
    }
    // Une seule dimension peut être « réduite » ; les autres doivent être « : ».
    int dimension = -1;
    for (std::size_t k = 0; k < idx.size(); ++k) {
        if (estColonMagique(idx[k])) continue;
        std::size_t bmax;
        auto p = positions(idx[k], (std::size_t)(k < bd.size() ? bd[k] : 1), false, bmax);
        bool tout = p.size() == (std::size_t)(k < bd.size() ? bd[k] : 1);
        if (tout) continue;
        if (dimension >= 0)
            erreur("MATLAB:indexedAssignmentDimensionMismatch",
                   "A null assignment can have only one non-colon index.");
        dimension = (int)k;
    }
    if (dimension < 0) dimension = 0;
    std::size_t bmax;
    auto p = positions(idx[(std::size_t)dimension],
                       (std::size_t)bd[(std::size_t)dimension], false, bmax);
    std::vector<bool> retire((std::size_t)bd[(std::size_t)dimension], false);
    for (auto k : p) retire[k] = true;
    std::vector<std::size_t> gardes;
    for (std::size_t k = 0; k < retire.size(); ++k)
        if (!retire[k]) gardes.push_back(k);
    if (base.estCreux())
        return dimension == 0 ? extraireCreux(base, &gardes, nullptr)
                              : extraireCreux(base, nullptr, &gardes);
    Dims nd = bd;
    nd[(std::size_t)dimension] = (int)gardes.size();
    Valeur r = coquilleVide(base, nd);
    std::size_t n = produitDims(nd);
    std::vector<std::size_t> pasSrc(bd.size(), 1), pasDst(nd.size(), 1);
    for (std::size_t d = 1; d < bd.size(); ++d)
        pasSrc[d] = pasSrc[d - 1] * (std::size_t)std::max(1, bd[d - 1]);
    for (std::size_t d = 1; d < nd.size(); ++d)
        pasDst[d] = pasDst[d - 1] * (std::size_t)std::max(1, nd[d - 1]);
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t reste = k, src = 0;
        for (std::size_t d = 0; d < nd.size(); ++d) {
            std::size_t coord = reste % (std::size_t)std::max(1, nd[d]);
            reste /= (std::size_t)std::max(1, nd[d]);
            if ((int)d == dimension) coord = gardes[coord];
            src += coord * pasSrc[d];
        }
        copierCase(r, k, base, src);
    }
    return r;
}

static Valeur ecrireBrut(Valeur base, std::vector<Valeur>& idx, const Valeur& valeur,
                         char genre);

// L'écriture à des indices, et les entiers exacts qu'elle déplace : la même
// écriture, rejouée sur des ombres, dit d'où vient chaque élément.
static Valeur ecrire(Valeur base, std::vector<Valeur>& idx, const Valeur& valeur, char genre) {
    if (genre == '(' && base.classe == Classe::Objet && base.poigneeObjet)
        base.versTableauPoignees();
    if (genre != '(' || !sourceEntiers64({&base, &valeur})) {
        Valeur r = ecrireBrut(std::move(base), idx, valeur, genre);
        r.simplifierPoignees();
        return r;
    }
    const Valeur avant = base;
    std::vector<Valeur> idxOmbre = idx;
    Valeur r = ecrireBrut(std::move(base), idx, valeur, genre);
    const double premierValeur = 1.0 + (double)avant.nelem();
    Valeur codes = ecrireBrut(ombre(avant, 1), idxOmbre, ombre(valeur, premierValeur), genre);
    reporterEntiers64(r, codes, {&avant, &valeur}, {1.0, premierValeur});
    return r;
}

static Valeur ecrireBrut(Valeur base, std::vector<Valeur>& idx, const Valeur& valeur,
                         char genre) {
    if (base.estCreux()) {
        // Une autre classe se convertit d'abord dans celle du creux.
        const bool simple = genre == '(' && classeSimple(valeur.classe);
        const bool autre = simple && valeur.classe != base.classe && !base.estVide();
        if (simple && ecrireCreux(base, idx, autre ? convertirPourAffectation(base, valeur)
                                                   : valeur))
            return base;
        Valeur r = ecrireBrut(denseDepuisCreux(base), idx, valeur, genre);
        const bool nombres = r.classe == Classe::Double || r.classe == Classe::Logique;
        return nombres && r.dims.size() == 2 ? creuxDepuisDense(r) : r;
    }
    Valeur v = valeur;
    if (genre == '{' && base.classe == Classe::Chaine && !base.estVide() &&
        (v.estTexte() || v.estChaine())) {
        v = Valeur::chaine(v.versTexte());
    } else if (genre == '{') {
        if (base.classe != Classe::Cellule && base.estVide()) base = Valeur::celluleDims({0, 0});
        if (base.classe != Classe::Cellule)
            erreur("MATLAB:cellAssToNonCell",
                   "Brace indexing is not supported for variables of this type.");
        Valeur c = Valeur::celluleDims({1, 1});
        c.cellules[0] = v;
        v = c;
    }
    Classe cible = classeApresAffectation(base, v);
    // « p = C.empty; p(3) = objet » : le tableau vide devient l'un des siens.
    if (cible == Classe::Objet && base.classe == Classe::Objet && base.estVide() &&
        v.poigneeObjet && !base.poigneeObjet)
        base = coquilleVide(v, base.dims);
    if (base.classe != cible) {
        Valeur nb = base;
        if (base.estVide() && base.classe != cible) {
            nb = coquilleVide(v, base.dims);
            nb.classe = cible;
            if ((cible == Classe::Structure || cible == Classe::Objet) && !nb.poigneeObjet) {
                nb.st = std::make_shared<ChampsStructure>();
                if (v.st) nb.st->ordre = v.st->ordre;
                for (const auto& nom : nb.st->ordre) nb.st->champs[nom] = {};
            }
        } else {
            nb.classe = cible;
            if (cible == Classe::Cellule && base.classe != Classe::Cellule) {
                nb = coquilleVide(v, base.dims);
                for (std::size_t k = 0; k < base.nelem(); ++k)
                    nb.cellules[k] = extraireElement(base, k);
            } else if (cible == Classe::Chaine && base.classe != Classe::Chaine) {
                nb = coquilleVide(v, base.dims);
                for (std::size_t k = 0; k < base.nelem(); ++k)
                    nb.chaines[k] = enChaines(extraireElement(base, k)).chaines[0];
            }
        }
        base = nb;
    }
    v = convertirPourAffectation(base, v);
    if (!v.im.empty() && base.im.empty() && !base.re.empty()) base.assurerImaginaire();
    if (base.im.empty() && !v.im.empty()) base.assurerImaginaire();

    // Les champs d'une structure sont partages entre ses copies tant que
    // personne n'y ecrit ; c'est ici qu'on ecrit, donc c'est ici qu'il faut
    // detacher. Sans cela, « c = repmat({s}, 1, 3) » puis une ecriture dans
    // c{2} changeait aussi c{1} et c{3} : les trois cases pointaient les
    // memes champs. Une classe « handle » n'est pas detachee, c'est
    // « detacherStructure » qui le sait.
    if (base.classe == Classe::Structure || base.classe == Classe::Objet)
        base.detacherStructure();

    Dims bd = base.dims;
    bd.resize(std::max<std::size_t>(bd.size(), 2), 1);

    if (idx.size() == 1) {
        std::size_t bmax;
        auto p = positions(idx[0], base.nelem(), true, bmax);
        // « x(:) = v » remplit x sans changer sa forme : 0 x 3 reste 0 x 3.
        // Une matrice nulle, 0 x 0, est aussi celle d'une variable qui
        // n'existe pas encore : elle prend, elle, la taille de v.
        const bool nulle = std::all_of(base.dims.begin(), base.dims.end(),
                                       [](int d) { return d == 0; });
        if (estColonMagique(idx[0]) && base.estVide() && nulle && v.nelem() > 0) {
            p.resize(v.nelem());
            for (std::size_t k = 0; k < p.size(); ++k) p[k] = k;
            bmax = v.nelem();
        }
        if (bmax > base.nelem()) {
            if (base.estVide()) {
                base = redimensionnerConservant(base, Dims{1, (int)bmax});
            } else if (base.estVecteur() || base.estScalaire()) {
                Dims nd = base.estColonne() && base.dims[1] == 1 && base.dims[0] > 1
                              ? Dims{(int)bmax, 1}
                              : Dims{1, (int)bmax};
                if (base.estColonne() && !base.estLigne()) nd = Dims{(int)bmax, 1};
                base = redimensionnerConservant(base, nd);
            } else {
                erreur("MATLAB:resizeMatrix",
                       "Unable to perform assignment because the indices on the left side "
                       "are not compatible with the size of the right side.");
            }
        }
        if (v.nelem() != 1 && v.nelem() != p.size())
            erreur("MATLAB:subsassignnumelmismatch",
                   "Unable to perform assignment because the left and right sides have a "
                   "different number of elements.");
        for (std::size_t k = 0; k < p.size(); ++k)
            copierCase(base, p[k], v, v.nelem() == 1 ? 0 : k);
        return base;
    }

    // Indices multiples : croissance dimension par dimension.
    std::vector<std::vector<std::size_t>> pos;
    Dims nd = bd;
    nd.resize(std::max(nd.size(), idx.size()), 1);
    for (std::size_t k = 0; k < idx.size(); ++k) {
        std::size_t taille = k < bd.size() ? (std::size_t)bd[k] : 1;
        // Le dernier indice parcourt les dimensions qui restent, comme à la
        // lecture : « N(2,3) = 7 » écrit dans la deuxième page d'un 2 x 2 x 2.
        const bool replie = k + 1 == idx.size() && idx.size() < bd.size();
        if (replie) {
            taille = 1;
            for (std::size_t d = k; d < bd.size(); ++d) taille *= (std::size_t)bd[d];
        }
        std::size_t bmax;
        std::vector<std::size_t> p;
        if (estColonMagique(idx[k]) && taille == 0) {
            // Un deux-points sur une dimension vide prend la taille de la
            // source. Un scalaire n'en donne pas — « x = zeros(0,4);
            // x(:,8) = 0 » reste sans ligne, 0 x 8 — sauf sur la matrice
            // nulle 0 x 0, où « x(:,1) = 5 » fait 5, comme dans MATLAB.
            std::size_t vt = k < v.dims.size() ? (std::size_t)v.dims[k] : 1;
            if (v.nelem() == 1) {
                bool nulle = true;
                for (int d : base.dims)
                    if (d != 0) nulle = false;
                vt = nulle ? 1 : 0;
            }
            p.resize(vt);
            for (std::size_t x = 0; x < vt; ++x) p[x] = x;
            bmax = vt;
        } else {
            p = positions(idx[k], taille, true, bmax);
        }
        pos.push_back(p);
        if (replie) {
            // Au-delà, rien ne dit laquelle de ces dimensions grandit.
            if (bmax > taille)
                erreur("MATLAB:resizeMatrix",
                       "Unable to perform assignment because the indices on the left side "
                       "are not compatible with the size of the right side.");
        } else if (bmax > (std::size_t)nd[k]) {
            nd[k] = (int)bmax;
        }
    }
    if (!memeDims(nd, base.dims)) base = redimensionnerConservant(base, nd);
    std::size_t n = 1;
    for (auto& p : pos) n *= p.size();
    if (v.nelem() != 1 && v.nelem() != n)
        erreur("MATLAB:subsassigndimmismatch",
               "Unable to perform assignment because the size of the left side is not "
               "compatible with the size of the right side.");
    std::vector<std::size_t> pas(pos.size(), 1);
    for (std::size_t d = 1; d < pos.size(); ++d)
        pas[d] = pas[d - 1] * (std::size_t)std::max(1, nd[d - 1]);
    std::vector<std::size_t> compteur(pos.size(), 0);
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t dst = 0;
        for (std::size_t d = 0; d < pos.size(); ++d) dst += pos[d][compteur[d]] * pas[d];
        copierCase(base, dst, v, v.nelem() == 1 ? 0 : k);
        for (std::size_t d = 0; d < pos.size(); ++d) {
            if (++compteur[d] < pos[d].size()) break;
            compteur[d] = 0;
        }
    }
    return base;
}

// Les rangs que visent des indices, dans l'ordre de l'écriture. Faux si l'un
// d'eux sort des bornes, ou si un deux-points parcourt une dimension vide :
// c'est alors au chemin général de redimensionner.
static bool casesVisees(const Valeur& base, const std::vector<Valeur>& idx,
                        std::vector<std::size_t>& places) {
    const Dims& bd = base.dims;
    if (idx.empty() || idx.size() > bd.size()) return false;
    std::vector<std::vector<std::size_t>> pos;
    std::vector<std::size_t> pas(idx.size(), 1);
    std::size_t n = 1;
    for (std::size_t k = 0; k < idx.size(); ++k) {
        // Le dernier indice parcourt les dimensions qui restent.
        std::size_t taille = (std::size_t)bd[k];
        if (k + 1 == idx.size())
            for (std::size_t d = k + 1; d < bd.size(); ++d) taille *= (std::size_t)bd[d];
        if (taille == 0) return false;
        std::size_t bmax;
        pos.push_back(positions(idx[k], taille, true, bmax));
        if (bmax > taille) return false;
        if (k > 0) pas[k] = pas[k - 1] * (std::size_t)bd[k - 1];
        n *= pos.back().size();
    }
    places.resize(n);
    std::vector<std::size_t> compteur(pos.size(), 0);
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t rang = 0;
        for (std::size_t d = 0; d < pos.size(); ++d) rang += pos[d][compteur[d]] * pas[d];
        places[k] = rang;
        for (std::size_t d = 0; d < pos.size(); ++d) {
            if (++compteur[d] < pos[d].size()) break;
            compteur[d] = 0;
        }
    }
    return true;
}

// Le rang de la seule case que visent des indices.
static bool uneCase(const Valeur& base, const std::vector<Valeur>& idx, std::size_t& place) {
    std::vector<std::size_t> places;
    if (!casesVisees(base, idx, places) || places.size() != 1) return false;
    place = places[0];
    return true;
}

// Écriture sur place au bout d'une suite d'accès : « s(i).a = v »,
// « c{i}.b = v », « s.t(i).x(j) = v ». Le chemin général lit l'élément, le
// modifie et réécrit ce qui le contient, à chaque étage : une boucle sur un
// tableau de n structures coûtait n copies de n éléments. On descend ici
// jusqu'à l'élément, en détachant les champs partagés au passage. Faux, sans
// avoir rien changé de visible, dès qu'un étage n'est pas de ceux-là : un
// objet, un champ à créer, une case à ajouter, une erreur à signaler.
bool Interpreteur::affecterAuFond(Valeur& racine, const std::vector<ElementAcces>& acces,
                                  const Valeur& v) {
    Valeur* lieu = &racine;
    try {
        for (std::size_t k = 0; k < acces.size(); ++k) {
            if (lieu->classe == Classe::Objet || lieu->classe == Classe::Fonction ||
                lieu->poigneeObjet || lieu->estCreux())
                return false;
            const ElementAcces& e = acces[k];
            const bool dernier = k + 1 == acces.size();
            std::vector<Valeur> idx;
            if (e.genre != '.') idx = evaluerIndices(e.args, lieu, 0, (int)e.args.size());
            if (dernier && e.genre != '.') return ecrireIndexEnPlace(*lieu, idx, v, e.genre);
            std::size_t place = 0;
            if (e.genre == '{') {
                if (lieu->classe != Classe::Cellule || !uneCase(*lieu, idx, place)) return false;
                lieu = &lieu->cellules[place];
                continue;
            }
            if (lieu->classe != Classe::Structure || !lieu->st) return false;
            const std::size_t n = lieu->nelem();
            if (e.genre == '(') {
                if (!uneCase(*lieu, idx, place) || acces[++k].genre != '.') return false;
            } else if (n != 1) {
                return false;
            }
            const auto champ = lieu->st->champs.find(acces[k].nom);
            if (champ == lieu->st->champs.end() || champ->second.size() != n) return false;
            lieu->detacherStructure();
            lieu = &lieu->st->champs[acces[k].nom][place];
        }
    } catch (const ErreurMatlab&) {
        return false;   // le chemin général la lèvera, avec son contexte
    }
    *lieu = v;
    return true;
}

// Écriture sur place. « ecrire » reçoit la valeur par copie et la rend :
// c'est juste, mais chaque « x(i) = v » recopiait alors x en entier, et
// une boucle qui remplit un tableau coûtait le carré de sa longueur. Ici
// on écrit dans la valeur même, pour les cas où le résultat se sait
// d'avance : classe inchangée, pas de partie imaginaire à créer, indices
// dans les bornes — ou un vecteur qui grandit par le bout, ce que
// std::vector fait sans tout déplacer à chaque fois. Tout autre cas rend
// faux sans avoir rien touché, et le chemin général s'en charge : les
// erreurs et les conversions restent les siennes.
bool Interpreteur::ecrireIndexEnPlace(Valeur& base, std::vector<Valeur>& idx, const Valeur& v,
                                      char genre) {
    if (base.estCreux() || base.poigneeObjet || idx.empty()) return false;
    auto croissanceVecteur = [&](std::size_t bmax, Dims& nd) {
        if (base.dims.size() != 2 || base.estVide()) return false;
        if (!base.estVecteur() && !base.estScalaire()) return false;
        nd = base.estColonne() && base.dims[1] == 1 && base.dims[0] > 1
                 ? Dims{(int)bmax, 1}
                 : Dims{1, (int)bmax};
        if (base.estColonne() && !base.estLigne()) nd = Dims{(int)bmax, 1};
        return true;
    };
    if (genre == '{') {
        if (base.classe != Classe::Cellule) return false;
        if (idx.size() > 1) {
            std::size_t place;
            if (!uneCase(base, idx, place)) return false;
            base.cellules[place] = v;
            return true;
        }
        std::size_t bmax;
        auto p = positions(idx[0], base.nelem(), true, bmax);
        if (p.size() != 1) return false;
        if (bmax > base.nelem()) {
            Dims nd;
            if (!croissanceVecteur(bmax, nd)) return false;
            base.cellules.resize(bmax, Valeur::vide());
            base.dims = nd;
        }
        base.cellules[p[0]] = v;
        return true;
    }
    if (genre != '(') return false;
    // Des cases de cellule ou des chaînes, sans croissance ni conversion.
    if (base.classe == v.classe &&
        (base.classe == Classe::Cellule || base.classe == Classe::Chaine)) {
        std::vector<std::size_t> places;
        const std::size_t nv = v.nelem();
        if (nv == 0 || !casesVisees(base, idx, places)) return false;
        if (nv != 1 && nv != places.size()) return false;
        for (std::size_t k = 0; k < places.size(); ++k)
            copierCase(base, places[k], v, nv == 1 ? 0 : k);
        return true;
    }
    // Des entiers exacts à déplacer : au chemin général, qui sait les suivre.
    if (sourceEntiers64({&base, &v})) return false;
    if (!classeSimple(base.classe) || !classeSimple(v.classe) || v.estCreux() || base.estVide())
        return false;
    if (!v.im.empty() && base.im.empty()) return false;
    const std::size_t nv = v.nelem();
    if (nv == 0 || v.re.size() < nv) return false;
    // La valeur prend la classe du tableau : un arrondi pour un entier ou un
    // simple, vrai ou faux pour un logique. Ce qui demande davantage — un
    // NaN vers un logique, un grand int64 — va au chemin général.
    const bool convertir = v.classe != base.classe;
    const bool logique = convertir && base.classe == Classe::Logique;
    const bool caractere = convertir && base.classe == Classe::Caractere;
    const bool arrondir =
        convertir && (classeEntiere(base.classe) || base.classe == Classe::Simple);
    if (logique || (convertir && classe64(base.classe))) {
        if (!v.im.empty()) return false;
        for (std::size_t k = 0; k < nv; ++k)
            if (!(std::fabs(v.re[k]) < 9007199254740992.0)) return false;   // 2^53
    }
    const Classe classe = base.classe;
    auto poser = [&](std::size_t dst, std::size_t k) {
        std::size_t src = nv == 1 ? 0 : k;
        double x = v.re[src];
        double y = src < v.im.size() ? v.im[src] : 0.0;
        if (arrondir) {
            x = saturer(x, classe);
            y = saturer(y, classe);
        } else if (logique) {
            x = x != 0.0 ? 1.0 : 0.0;
        } else if (caractere) {
            x = codeCaractere(x);
        }
        base.re[dst] = x;
        if (!base.im.empty()) base.im[dst] = y;
    };

    if (idx.size() == 1) {
        std::size_t bmax;
        auto p = positions(idx[0], base.nelem(), true, bmax);
        if (nv != 1 && nv != p.size()) return false;
        if (bmax > base.nelem()) {
            Dims nd;
            if (!croissanceVecteur(bmax, nd)) return false;
            base.re.resize(bmax, 0.0);
            if (!base.im.empty()) base.im.resize(bmax, 0.0);
            base.dims = nd;
        }
        for (std::size_t k = 0; k < p.size(); ++k) poser(p[k], k);
        return true;
    }

    // Plusieurs indices : aucune croissance ici, c'est au chemin général de
    // redimensionner une matrice.
    std::vector<std::size_t> places;
    if (!casesVisees(base, idx, places)) return false;
    if (nv != 1 && nv != places.size()) return false;
    for (std::size_t k = 0; k < places.size(); ++k) poser(places[k], k);
    return true;
}

// Un objet graphique, ou la place que lui garde gobjects.
static bool graphique(const Valeur& v) {
    return v.classe == Classe::Objet && !v.poigneeObjet &&
           (v.nomObjet.compare(0, 10, "matlab.ui.") == 0 ||
            v.nomObjet.compare(0, 16, "matlab.graphics.") == 0);
}

static const char* const classePlace = "matlab.graphics.GraphicsPlaceholder";
static const char* const classeMelee = "matlab.graphics.Graphics";

// Avant d'écrire une poignée parmi d'autres d'une autre sorte : chaque
// élément reçoit sa classe en champ caché, comme dans une concaténation.
static void melerGraphiques(Valeur& base, Valeur& v) {
    if (base.estVide()) {
        base.nomObjet = v.nomObjet;
        return;
    }
    if (base.nomObjet != v.nomObjet || base.aChamp("ClasseElement") ||
        v.aChamp("ClasseElement")) {
        for (Valeur* t : {&base, &v}) {
            if (!t->aChamp("ClasseElement"))
                for (std::size_t k = 0; k < t->nelem(); ++k)
                    t->poserChamp("ClasseElement", Valeur::texte(t->nomObjet), k);
            t->nomObjet = classeMelee;
        }
    }
    // Ce que la nouvelle poignée ne porte pas s'efface de la case écrite.
    for (const auto& nom : base.champs())
        if (!v.aChamp(nom))
            for (std::size_t k = 0; k < v.nelem(); ++k) v.poserChamp(nom, Valeur::vide(), k);
}

// Après : les cases sautées sont des places libres, et un tableau dont tous
// les éléments sont de la même sorte en prend le nom.
static void unirGraphiques(Valeur& r, std::size_t avant) {
    if (r.nelem() == 0) return;
    if (r.nelem() > avant && r.nomObjet != classePlace) {
        auto libre = [&](std::size_t k) {
            for (const auto& nom : r.champs())
                if (!r.champ(nom, k).estVide()) return false;
            return true;
        };
        std::vector<std::size_t> trous;
        for (std::size_t k = 0; k < r.nelem(); ++k)
            if (libre(k)) trous.push_back(k);
        if (!trous.empty()) {
            if (!r.aChamp("ClasseElement"))
                for (std::size_t k = 0; k < r.nelem(); ++k)
                    r.poserChamp("ClasseElement", Valeur::texte(r.nomObjet), k);
            for (std::size_t k : trous)
                r.poserChamp("ClasseElement", Valeur::texte(classePlace), k);
            r.nomObjet = classeMelee;
        }
    }
    if (!r.aChamp("ClasseElement")) return;
    const std::string premiere = r.champ("ClasseElement", 0).versTexte();
    for (std::size_t k = 1; k < r.nelem(); ++k)
        if (r.champ("ClasseElement", k).versTexte() != premiere) return;
    r.nomObjet = premiere;
    r.retirerChamp("ClasseElement");
}

// Un tableau d'objets agrandi au-delà de sa fin : « MATLAB calls the
// no-argument constructor once and copies that value to all the remaining
// elements in the array » ; pour une classe « handle », MATLAB « Creates
// unique handles for each element of the array ».
Valeur Interpreteur::ecrireElements(Valeur base, std::vector<Valeur>& idx, const Valeur& valeur,
                                    char genre) {
    // Un objet qu'on écrit parmi des nombres passe par la conversion de sa
    // classe, « double(objet) » : un sym constant, une figure, un fi.
    if (genre == '(' && valeur.classe == Classe::Objet && !base.estVide() && !base.estCreux() &&
        classeSimple(base.classe)) {
        auto convertie = appeler(base.classeNom(), {valeur}, 1);
        if (convertie.empty() || !classeSimple(convertie[0].classe))
            erreur("MATLAB:UnableToConvert",
                   "Unable to perform assignment because value of type '" + valeur.classeNom() +
                       "' is not convertible to '" + base.classeNom() + "'.");
        return ecrire(std::move(base), idx, convertie[0], genre);
    }
    if (genre == '(' && graphique(base) && graphique(valeur) && valeur.nelem() > 0) {
        const std::size_t avant = base.nelem();
        Valeur v = valeur;
        melerGraphiques(base, v);
        Valeur r = ecrire(std::move(base), idx, v, genre);
        unirGraphiques(r, avant);
        return r;
    }
    const Dims avant = base.dims;
    const std::size_t nAvant = base.nelem();
    Valeur r = ecrire(std::move(base), idx, valeur, genre);
    if (genre != '(' || r.classe != Classe::Objet) return r;
    if (estEnumeration(r)) {
        completerEnumeration(r);
        return r;
    }
    if (r.nelem() <= nAvant) return r;
    // « a(end+1) = x », le cas courant, ne laisse aucune case vide.
    if (idx.size() == 1 && idx[0].nelem() == 1 && r.nelem() == nAvant + 1) return r;
    auto def = classeDefinie(r.nomObjet);
    if (!def || estCarte(r)) return r;
    // Les cases que l'écriture n'a pas touchées : la même écriture, sur un
    // tableau de nombres, y laisse des zéros.
    const Valeur ecrites = ecrire(Valeur::matriceDims(avant, 1.0), idx, Valeur::scalaire(1), '(');
    std::vector<std::size_t> trous;
    for (std::size_t k = 0; k < r.nelem() && k < ecrites.re.size(); ++k)
        if (ecrites.re[k] == 0) trous.push_back(k);
    if (trous.empty()) return r;
    std::vector<Valeur> aucun;
    const Valeur modele = construireObjet(*this, def, aucun);
    if (!modele.st) return r;
    bool premier = true;   // le modèle lui-même prend la première case
    for (std::size_t k : trous) {
        if (r.tableauPoignees()) {
            r.cellules[k] = modele;
            if (!premier) {
                r.cellules[k].st = std::make_shared<ChampsStructure>(*modele.st);
                veillerDestruction(r.cellules[k]);
            }
            premier = false;
        } else {
            for (const auto& nom : modele.champs()) r.poserChamp(nom, modele.champ(nom, 0), k);
        }
    }
    return r;
}

// Écriture par indices déjà évalués : c'est « ecrire » rendu accessible aux
// autres unités, notamment à l'exécution parallèle de parfor.
Valeur Interpreteur::ecrireIndex(Valeur base, std::vector<Valeur>& idx, const Valeur& v,
                                 char genre) {
    return ecrireElements(std::move(base), idx, v, genre);
}

Valeur Interpreteur::affecterIndex(Valeur base, const std::vector<ElementAcces>& chaine,
                                   std::size_t k, const Valeur& v, bool suppression) {
    affectationParPoignee_ = false;
    if (k >= chaine.size()) return v;
    if (chaine[k].nomValeur)
        erreur("MATLAB:index:nameValueSyntax",
               "Name=value syntax is only valid in function calls; here the "
               "parentheses index an assignment target.");

    // « x(2) = missing » : la valeur manquante du type de x.
    if (ecritManquant(base, chaine, k, v)) {
        const Valeur m = manquantComme(v, base);
        return affecterIndex(std::move(base), chaine, k, m, suppression);
    }

    // Une classe qui definit « subsasgn » decide elle-meme de ce que veut
    // dire une affectation indexee. La regle vaut aussi quand l'objet est
    // niche dans une cellule ou une structure : « c{1}.Var = x » sur une
    // table doit passer par sa methode, comme « t.Var = x ». Sans ce
    // detour, l'affectation cherchait une propriete du meme nom et
    // n'ecrivait rien.
    if (base.classe == Classe::Objet && !estCarte(base) &&
        !dansMethodeDe(base.nomObjet)) {
        auto def = classeDe(base);
        if (def && def->aMethode("subsasgn")) {
            Valeur s = substruct(chaine, k, &base);
            auto r = appelerMethode(base, "subsasgn", {s, v}, 1);
            // Un objet poignée modifié par son subsasgn n'a pas à être réécrit
            // dans ce qui le contient.
            affectationParPoignee_ = base.poigneeObjet;
            if (!r.empty()) {
                Valeur o = r[0];
                o.classe = Classe::Objet;
                o.nomObjet = base.nomObjet;
                o.poigneeObjet = base.poigneeObjet;
                return o;
            }
            return base;
        }
    }
    const ElementAcces& e = chaine[k];

    // « If the left side is an object array, MATLAB converts the right side to
    // the class of the left side » : « a(2) = 3 » construit l'objet.
    if (base.classe == Classe::Objet && e.genre == '(' && k + 1 == chaine.size() &&
        !suppression && !(v.classe == Classe::Double && v.estVide())) {
        const Valeur convertie = convertirVersObjet(v, base);
        if (convertie.nomObjet != v.nomObjet)
            return affecterIndex(std::move(base), chaine, k, convertie, suppression);
    }

    if (e.genre == '.' || e.genre == '?') {
        std::string nom = e.nom;
        if (e.genre == '?') {
            auto args = evaluerListe(e.args);
            if (args.empty()) erreur("MATLAB:badsubscript", "Invalid dynamic field name.");
            nom = args[0].versTexte();
        }
        // Un objet reçoit ses propriétés par ses accesseurs : c'est là que
        // « set.Propriete » d'une classe prend effet, et ce qui fait qu'un
        // objet « handle » se modifie à travers toutes ses copies.
        // Quand l'écriture a fini dans un objet poignée, la propriété qui le
        // contient n'a pas changé : on ne la réécrit pas. C'est ce qui permet,
        // comme dans MATLAB, de modifier un objet poignée rangé dans une
        // propriété en lecture seule (« a.PropHandle.Hprop = 7 »).
        if (base.classe == Classe::Objet && !estCarte(base)) {
            if (base.nelem() > 1)
                erreur("MATLAB:index:expected_one_output_from_expression",
                       "Expected one output from a curly brace or dot indexing expression, "
                       "but there were " + std::to_string(base.nelem()) + " results.");
            if (k + 1 == chaine.size()) {
                const bool poignee = base.poigneeObjet || estPoigneeGraphique(base);
                Valeur r = ecrireProprieteObjet(std::move(base), nom, v);
                affectationParPoignee_ = poignee;
                return r;
            }
            Valeur ancienne = lireProprieteObjet(base, nom);
            Valeur nouvelle = affecterIndex(std::move(ancienne), chaine, k + 1, v, suppression);
            if (affectationParPoignee_) return base;
            const bool poignee = base.poigneeObjet || estPoigneeGraphique(base);
            Valeur r = ecrireProprieteObjet(std::move(base), nom, nouvelle);
            affectationParPoignee_ = poignee;
            return r;
        }
        if (!base.estStructure()) {
            if (!base.estVide())
                erreur("MATLAB:invalidAssignment",
                       "Unable to perform assignment because dot indexing is not "
                       "supported for variables of this type.");
            base = Valeur::structureVide();
        }
        if (produitDims(base.dims) == 0) {
            base.dims = {1, 1};
            base.detacherStructure();
            for (auto& kv : base.st->champs) kv.second.resize(1, Valeur::vide());
        }
        if (base.nelem() != 1)
            erreur("MATLAB:index:expected_one_output_from_expression",
                   "Expected one output from a curly brace or dot indexing expression, "
                   "but there were multiple results.");
        Valeur ancienne = base.aChamp(nom) ? base.champ(nom, 0) : Valeur::vide();
        Valeur nouvelle = affecterIndex(std::move(ancienne), chaine, k + 1, v, suppression);
        base.poserChamp(nom, std::move(nouvelle), 0);
        return base;
    }

    // Une containers.Map rangée dans une structure ou une cellule reste une
    // poignée : « s.carte(cle) = v » écrit dans la carte partagée, comme
    // « carte(cle) = v ». Sans ce détour, l'écriture passait par celle d'un
    // tableau et se perdait sans rien dire.
    if (estCarte(base) && e.genre == '(') {
        auto args = evaluerListe(e.args);
        if (args.size() != 1)
            erreur("MATLAB:Map:invalidKeyType", "Specify a single key when writing to a Map.");
        if (k + 1 != chaine.size())
            erreur("MATLAB:Containers:Map:OnlyOneLevel",
                   "Only one level of indexing is supported by a containers.Map.");
        ecrireCarte(base, args[0], v);
        // Une containers.Map est une poignée : ce qui la contient n'a pas
        // changé.
        affectationParPoignee_ = true;
        return base;
    }
    auto idx = evaluerIndices(e.args, &base, 0, (int)e.args.size());
    if (k + 1 == chaine.size()) {
        // Les indices ont pu appeler du code qui a posé le drapeau.
        affectationParPoignee_ = false;
        if (suppression && e.genre == '(') return supprimer(base, idx);
        Valeur r = ecrireElements(std::move(base), idx, v, e.genre);
        affectationParPoignee_ = false;
        return r;
    }
    // Accès intermédiaire : lire, modifier, réécrire.
    Valeur sous;
    bool existe = true;
    try {
        if (e.genre == '{') {
            auto liste = indexerListe(base, idx, '{');
            sous = liste.empty() ? Valeur::vide() : liste[0];
        } else {
            sous = indexer(base, idx, '(');
        }
    } catch (const ErreurMatlab&) {
        existe = false;
        sous = Valeur::vide();
        // « s(2:3).a = 5 » au-delà de la fin : une valeur pour deux éléments,
        // que l'on refuse comme en deçà.
        const char suite = chaine[k + 1].genre;
        if (e.genre == '(' && (suite == '.' || suite == '?')) {
            std::size_t vises = 1;
            for (std::size_t d = 0; d < idx.size(); ++d) {
                const Valeur& i = idx[d];
                std::size_t n = i.nelem();
                if (i.classe == Classe::Logique) {
                    n = (std::size_t)std::count_if(i.re.begin(), i.re.end(),
                                                   [](double x) { return x != 0; });
                } else if (i.estTexte() && i.versTexte() == ":") {
                    // Toute la dimension ; le dernier indice, celles qui restent.
                    n = 1;
                    for (std::size_t q = d; q < base.dims.size(); ++q) {
                        n *= (std::size_t)base.dims[q];
                        if (d + 1 < idx.size()) break;
                    }
                }
                vises *= n;
            }
            if (vises > 1)
                erreur("MATLAB:index:expected_one_output_from_expression",
                       "Expected one output from a curly brace or dot indexing expression, "
                       "but there were multiple results.");
        }
    }
    // « a(4).Prop = v » au-delà de la fin d'un tableau d'objets : la case
    // naît d'un objet bâti sans argument.
    if (!existe && e.genre == '(' && base.classe == Classe::Objet && chaine[k + 1].genre != '(') {
        auto def = classeDefinie(base.nomObjet);
        if (def && !def->estEnumeration()) {
            std::vector<Valeur> aucun;
            sous = construireObjet(*this, def, aucun);
        }
    }
    Valeur nouvelle = affecterIndex(std::move(sous), chaine, k + 1, v, suppression);
    const bool parPoignee = affectationParPoignee_ && existe;
    Valeur r = ecrireElements(std::move(base), idx, nouvelle, e.genre);
    affectationParPoignee_ = parPoignee;
    return r;
}

}  // namespace matlibre
