// Classeurs.cpp — les fonctions internes sur lesquelles READMATRIX,
// WRITETABLE, XLSREAD et les autres s'appuient pour les classeurs .xlsx.
//
// Elles ne portent pas des noms de MATLAB : ce que chaque fonction publique
// fait d'une feuille (en-têtes, types, dates) se décide dans la toolbox.
// Ici, seulement la feuille : ses cases, leur genre, leur place.
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>

#include "matlibre/Bibliotheque.h"
#include "matlibre/ClasseurXlsx.h"
#include "matlibre/Erreur.h"
#include "matlibre/Interpreteur.h"
#include "matlibre/TexteNombres.h"

namespace matlibre {

#define FONCTION(nom) \
    std::vector<Valeur> nom(Interpreteur& it, Arguments args, int nargout)
#define INUTILISE (void)it; (void)args; (void)nargout;

namespace {

// Ce que le rectangle demandé peut contenir au plus : au-delà, deux cases
// aux coins opposés d'une feuille rempliraient la mémoire de vide.
constexpr double CASES_MAX = 1e8;

[[noreturn]] void plageInvalide(const std::string& texte) {
    erreur("MATLAB:spreadsheet:sheet:invalidRange",
           "'" + texte + "' is not a valid range or named range.");
}

// « Feuil1!$A$1:$C$4 », « 'Ma feuille'!A1 » : la feuille et la zone d'un nom.
bool separerReference(const std::string& reference, std::string& feuille, std::string& zone) {
    const std::size_t p = reference.rfind('!');
    if (p == std::string::npos) return false;
    feuille = reference.substr(0, p);
    zone = reference.substr(p + 1);
    if (feuille.size() >= 2 && feuille.front() == '\'' && feuille.back() == '\'') {
        std::string nette;
        for (std::size_t k = 1; k + 1 < feuille.size(); ++k) {
            nette.push_back(feuille[k]);
            if (feuille[k] == '\'') ++k;   // l'apostrophe y est doublée
        }
        feuille = nette;
    }
    return true;
}

std::size_t choisirFeuille(const ClasseurXlsx& c, const Valeur& v, const std::string& fichier) {
    if (v.estVide()) return 0;
    if (v.estNumerique()) {
        const double n = v.scal();
        if (n != std::floor(n) || n < 1 || n > (double)c.feuilles().size())
            erreur("MATLAB:spreadsheet:book:openSheetIndex",
                   formater("Unable to open sheet number %g of '%s': it has %d worksheets.", n,
                            fichier.c_str(), (int)c.feuilles().size()));
        return (std::size_t)n - 1;
    }
    const std::string nom = v.versTexte();
    if (nom.empty()) return 0;
    const int rang = c.rangFeuille(nom);
    if (rang < 0)
        erreur("MATLAB:spreadsheet:book:openSheetName",
               "Unable to find the worksheet '" + nom + "' in '" + fichier + "'.");
    return (std::size_t)rang;
}

// « Range » : un texte, [ligne colonne], [l1 c1 l2 c2] ou une ligne de départ.
PlageClasseur plageDe(const Valeur& v) {
    PlageClasseur p;
    if (v.estVide()) return p;
    if (v.estTexte() || v.estChaine()) {
        if (!analyserPlage(v.versTexte(), p)) plageInvalide(v.versTexte());
        return p;
    }
    std::vector<int> n;
    for (std::size_t k = 0; k < v.nelem() && v.estNumerique(); ++k) {
        const double x = v.re[k];
        const int borne = k % 2 ? COLONNES_CLASSEUR : LIGNES_CLASSEUR;
        if (!(x >= 1) || (x != std::floor(x))) plageInvalide("numeric range");
        n.push_back(x > borne ? borne : (int)x);
    }
    if (n.size() == 1) {
        p.genre = PlageClasseur::Genre::LigneDepart;
        p.r.ligne1 = n[0];
    } else if (n.size() == 2) {
        p.genre = PlageClasseur::Genre::Depart;
        p.r.ligne1 = n[0];
        p.r.colonne1 = n[1];
    } else if (n.size() == 4) {
        p.genre = PlageClasseur::Genre::Rectangle;
        p.r = {std::min(n[0], n[2]), std::min(n[1], n[3]), std::max(n[0], n[2]),
               std::max(n[1], n[3])};
    } else {
        plageInvalide("numeric range");
    }
    return p;
}

}  // namespace

// matlibre_classeur_noms(fichier) : les feuilles, dans l'ordre du classeur, et
// si ses dates comptent depuis 1904.
FONCTION(fnClasseurNoms) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_classeur_noms");
    const ClasseurXlsx c = ClasseurXlsx::ouvrir(args[0].versTexte());
    std::vector<Valeur> noms;
    for (const FeuilleClasseur& f : c.feuilles()) noms.push_back(Valeur::texte(f.nom));
    return {Valeur::celluleLigne(noms), Valeur::booleen(c.date1904())};
}

// matlibre_classeur_plage(texte) : [ligne1 colonne1 ligne2 colonne2], NaN où
// la plage ne dit rien.
FONCTION(fnClasseurPlage) {
    INUTILISE
    exigerArguments(args, 1, 1, "matlibre_classeur_plage");
    PlageClasseur p;
    if (!analyserPlage(args[0].versTexte(), p)) plageInvalide(args[0].versTexte());
    const double n = std::numeric_limits<double>::quiet_NaN();
    std::vector<double> r{(double)p.r.ligne1, (double)p.r.colonne1, (double)p.r.ligne2,
                          (double)p.r.colonne2};
    switch (p.genre) {
        case PlageClasseur::Genre::Tout: r = {n, n, n, n}; break;
        case PlageClasseur::Genre::Depart: r[2] = r[3] = n; break;
        case PlageClasseur::Genre::LigneDepart: r[1] = r[2] = r[3] = n; break;
        case PlageClasseur::Genre::Lignes: r[1] = r[3] = n; break;
        case PlageClasseur::Genre::Colonnes: r[0] = r[2] = n; break;
        case PlageClasseur::Genre::Rectangle: break;
    }
    return {Valeur::ligne(r)};
}

// matlibre_classeur_lire(fichier, feuille, plage) : une structure qui porte
// Genre et Nombre, deux matrices de la taille de la zone ; Textes, que Nombre
// désigne par leur rang ; Ligne et Colonne, la place du coin ; Fusions.
FONCTION(fnClasseurLire) {
    INUTILISE
    exigerArguments(args, 3, 3, "matlibre_classeur_lire");
    const std::string fichier = args[0].versTexte();
    const ClasseurXlsx c = ClasseurXlsx::ouvrir(fichier);
    PlageClasseur plage;
    std::size_t rang = 0;
    const Valeur& demande = args[2];
    const bool texte = (demande.estTexte() || demande.estChaine()) && !demande.estVide();
    if (texte && !analyserPlage(demande.versTexte(), plage)) {
        // Un nom défini dans le classeur, peut-être sur une autre feuille.
        bool trouve = false;
        for (const NomDefini& n : c.noms()) {
            std::string feuille, zone;
            if (n.nom != demande.versTexte()) continue;
            if (!separerReference(n.reference, feuille, zone) || !analyserPlage(zone, plage))
                continue;
            const int f = c.rangFeuille(feuille);
            if (f < 0) continue;
            if (plage.genre == PlageClasseur::Genre::Depart) {   // un nom d'une seule case
                plage.genre = PlageClasseur::Genre::Rectangle;
                plage.r.ligne2 = plage.r.ligne1;
                plage.r.colonne2 = plage.r.colonne1;
            }
            rang = (std::size_t)f;
            trouve = true;
            break;
        }
        if (!trouve) plageInvalide(demande.versTexte());
        if (!args[1].estVide() && choisirFeuille(c, args[1], fichier) != rang)
            plageInvalide(demande.versTexte());
    } else {
        rang = choisirFeuille(c, args[1], fichier);
        if (!texte) plage = plageDe(demande);
    }
    const FeuilleLue lue = c.lire(rang);

    // La zone remplie, dans la part demandée.
    Rectangle z = plage.r;
    if (plage.genre != PlageClasseur::Genre::Rectangle) {
        Rectangle u{std::numeric_limits<int>::max(), std::numeric_limits<int>::max(), 0, 0};
        for (const CaseLue& k : lue.cases) {
            if (k.ligne < z.ligne1 || k.ligne > z.ligne2 || k.colonne < z.colonne1 ||
                k.colonne > z.colonne2)
                continue;
            u.ligne1 = std::min(u.ligne1, (int)k.ligne);
            u.ligne2 = std::max(u.ligne2, (int)k.ligne);
            u.colonne1 = std::min(u.colonne1, (int)k.colonne);
            u.colonne2 = std::max(u.colonne2, (int)k.colonne);
        }
        switch (plage.genre) {
            case PlageClasseur::Genre::Depart:
                // Le coin est imposé, la fin est celle des données.
                z.ligne2 = u.ligne2;
                z.colonne2 = u.colonne2;
                break;
            case PlageClasseur::Genre::LigneDepart:
                z.ligne2 = u.ligne2;
                z.colonne1 = u.colonne1;
                z.colonne2 = u.colonne2;
                break;
            case PlageClasseur::Genre::Lignes:
                z.ligne2 = std::min(z.ligne2, u.ligne2);
                z.colonne1 = u.colonne1;
                z.colonne2 = u.colonne2;
                break;
            case PlageClasseur::Genre::Colonnes:
                z.ligne1 = u.ligne1;
                z.ligne2 = u.ligne2;
                break;
            default: z = u;
        }
        if (!u.ligne2) z = {1, 1, 0, 0};
    }
    const int n = std::max(0, z.ligne2 - z.ligne1 + 1);
    const int m = n ? std::max(0, z.colonne2 - z.colonne1 + 1) : 0;
    if ((double)n * m > CASES_MAX)
        erreur("MATLAB:spreadsheet:sheet:tooLarge",
               formater("The data spans %d rows and %d columns, too many to read at once. "
                        "Use 'Range' to read a part of the worksheet.", n, m));
    Valeur genres = Valeur::matrice(n, m), nombres = Valeur::matrice(n, m);
    for (const CaseLue& k : lue.cases) {
        if (k.ligne < z.ligne1 || k.ligne > z.ligne2 || k.colonne < z.colonne1 ||
            k.colonne > z.colonne2)
            continue;
        const std::size_t p = (std::size_t)(k.colonne - z.colonne1) * (std::size_t)n +
                              (std::size_t)(k.ligne - z.ligne1);
        const bool texteCase = k.genre == GenreCase::Texte || k.genre == GenreCase::Erreur;
        genres.re[p] = (double)k.genre;
        nombres.re[p] = k.nombre + (texteCase ? 1 : 0);
    }
    std::vector<Valeur> textes;
    textes.reserve(lue.textes.size());
    for (const std::string& t : lue.textes) textes.push_back(Valeur::texte(t));
    Valeur fusions = Valeur::matrice((int)lue.fusions.size(), 4);
    for (std::size_t k = 0; k < lue.fusions.size(); ++k) {
        const Rectangle& r = lue.fusions[k];
        const int v[] = {r.ligne1, r.colonne1, r.ligne2, r.colonne2};
        for (std::size_t j = 0; j < 4; ++j) fusions.re[j * lue.fusions.size() + k] = v[j];
    }
    int oubliees = 0;
    for (const auto& [l, k] : lue.sansValeur)
        oubliees += l >= plage.r.ligne1 && l <= plage.r.ligne2 && k >= plage.r.colonne1 &&
                    k <= plage.r.colonne2;
    if (oubliees)
        it.avertir(formater("%d cells hold a formula without a computed value, and are read as "
                            "missing. Open and save the workbook in a spreadsheet application "
                            "to compute them.", oubliees),
                   "MATLAB:spreadsheet:sheet:uncomputedFormulas");
    Valeur s = Valeur::structureVide();
    s.poserChamp("Genre", genres);
    s.poserChamp("Nombre", nombres);
    s.poserChamp("Textes", Valeur::celluleLigne(textes));
    s.poserChamp("Ligne", Valeur::scalaire(z.ligne1));
    s.poserChamp("Colonne", Valeur::scalaire(z.colonne1));
    s.poserChamp("Fusions", fusions);
    s.poserChamp("Feuille", Valeur::texte(c.feuilles()[rang].nom));
    s.poserChamp("Date1904", Valeur::booleen(c.date1904()));
    return {s};
}

// matlibre_classeur_ecrire(fichier, feuille, contenu, formats, options) :
// contenu, une matrice ou des cellules ; formats, vide ou 0, 1, 2, 3 par case
// (rien, date, date et heure, durée) ; options, une structure Mode, Plage,
// Completer, GarderFormat, AjusterLargeur. Rend vrai si une feuille a été
// ajoutée à un classeur, et le nombre de formules perdues.
FONCTION(fnClasseurEcrire) {
    INUTILISE
    exigerArguments(args, 5, 5, "matlibre_classeur_ecrire");
    const std::string fichier = args[0].versTexte();
    const Valeur& feuille = args[1];
    const Valeur& contenu = args[2];
    const Valeur& formats = args[3];
    const Valeur& options = args[4];
    const std::string mode = options.champ("Mode").versTexte();
    exigerSansObjet(contenu, "matlibre_classeur_ecrire");

    ClasseurXlsx::Ecriture e;
    e.garderFormat = options.champ("GarderFormat").vrai();
    e.ajusterLargeur = options.champ("AjusterLargeur").vrai();
    e.ajouter = mode == "append";
    e.effacer = mode == "overwritesheet";
    PlageClasseur plage = plageDe(options.champ("Plage"));
    e.ligne = plage.r.ligne1;
    e.colonne = plage.r.colonne1;
    const int n = contenu.nlignes(), m = contenu.nelem() ? contenu.ncolonnes() : 0;
    const double hauteur = plage.r.ligne2 - plage.r.ligne1 + 1;
    const double largeur = plage.r.colonne2 - plage.r.colonne1 + 1;
    // Une zone plus petite que les données n'en reçoit que le début ; plus
    // grande, XLSWRITE la complète par #N/A.
    const bool completer = options.champ("Completer").vrai() &&
                           plage.genre == PlageClasseur::Genre::Rectangle;
    const bool borne = plage.genre == PlageClasseur::Genre::Rectangle ||
                       plage.genre == PlageClasseur::Genre::Lignes ||
                       plage.genre == PlageClasseur::Genre::Colonnes;
    if (n > LIGNES_CLASSEUR || m > COLONNES_CLASSEUR)
        if (!borne)
            erreur("MATLAB:spreadsheet:sheet:outOfBounds",
                   "The data exceeds the sheet boundaries: a worksheet has 1048576 rows and "
                   "16384 columns.");
    e.hauteur = completer ? (int)hauteur : borne ? (int)std::min<double>(n, hauteur) : n;
    e.largeur = completer ? (int)largeur : borne ? (int)std::min<double>(m, largeur) : m;
    if ((double)e.hauteur * e.largeur > CASES_MAX)
        erreur("MATLAB:spreadsheet:sheet:tooLarge", "The range to fill is too large.");
    e.cases.resize((std::size_t)e.hauteur * (std::size_t)e.largeur);
    for (int j = 0; j < e.largeur; ++j) {
        for (int i = 0; i < e.hauteur; ++i) {
            ClasseurXlsx::CaseEcrite& c =
                e.cases[(std::size_t)j * (std::size_t)e.hauteur + (std::size_t)i];
            if (i >= n || j >= m) {
                c.genre = GenreCase::Erreur;
                c.texte = "#N/A";
                continue;
            }
            const std::size_t p = (std::size_t)j * (std::size_t)n + (std::size_t)i;
            const Valeur* v = &contenu;
            std::size_t q = p;
            if (contenu.estCellule()) {
                v = &contenu.cellules[p];
                q = 0;
                if (v->nelem() == 0) continue;
            }
            if (p < formats.re.size()) c.format = (int)formats.re[p];
            if (v->estChaine()) {
                if (chaineManquante(v->chaines[q]) || v->chaines[q].empty()) continue;
                c.genre = GenreCase::Texte;
                c.texte = v->chaines[q];
            } else if (v->estTexte()) {
                c.genre = GenreCase::Texte;
                c.texte = v->versTexte();
            } else if (v->classe == Classe::Logique) {
                c.genre = GenreCase::Logique;
                c.nombre = v->re[q] != 0;
            } else if (v->estNumerique() && q < v->re.size()) {
                const double x = v->re[q];
                if (std::isnan(x)) continue;
                c.genre = GenreCase::Nombre;
                // « Excel converts Inf values to 65535 » (page de WRITEMATRIX).
                c.nombre = std::isinf(x) ? (x > 0 ? 65535.0 : -65535.0) : x;
            }
        }
    }

    std::error_code ec;
    const bool existe = std::filesystem::exists(std::filesystem::path(fichier), ec);
    bool ajoutee = false;
    const bool remplacer = mode == "replacefile";
    ClasseurXlsx c;
    if (!existe || remplacer) {
        // D'un classeur remplacé ne restent que les noms des feuilles.
        std::vector<std::string> noms;
        if (existe) {
            const ClasseurXlsx ancien = ClasseurXlsx::ouvrir(fichier);
            for (const FeuilleClasseur& f : ancien.feuilles()) noms.push_back(f.nom);
        }
        c = ClasseurXlsx::neuf(fichier);
        if (feuille.estNumerique() && !feuille.estVide()) {
            const double k = feuille.scal();
            if (k >= 1 && k <= (double)noms.size() && k == std::floor(k))
                c.ajouterFeuille(noms[(std::size_t)k - 1]);
        } else if (!feuille.estVide() && !feuille.versTexte().empty()) {
            c.ajouterFeuille(feuille.versTexte());
        } else {
            c.ajouterFeuille(noms.empty() ? "Sheet1" : noms[0]);
        }
    } else {
        c = ClasseurXlsx::ouvrir(fichier);
    }
    std::size_t rang = 0;
    if (!c.feuilles().empty() && (!existe || remplacer)) {
        rang = 0;
    } else if (feuille.estNumerique() && !feuille.estVide()) {
        const double k = feuille.scal();
        if (!(k >= 1) || k != std::floor(k) || k > 1000)
            erreur("MATLAB:spreadsheet:book:openSheetIndex",
                   formater("%g is not a valid worksheet index.", k));
        int libre = 1;
        while ((double)c.feuilles().size() < k) {
            // « Sheet4 » pour la quatrième, ou le premier nom libre ensuite.
            libre = std::max(libre, (int)c.feuilles().size() + 1);
            while (c.nomPris("Sheet" + std::to_string(libre))) ++libre;
            c.ajouterFeuille("Sheet" + std::to_string(libre));
            ajoutee = true;
        }
        rang = (std::size_t)k - 1;
    } else if (!feuille.estVide() && !feuille.versTexte().empty()) {
        const int trouve = c.rangFeuille(feuille.versTexte());
        if (trouve < 0) {
            if (c.nomPris(feuille.versTexte()))
                erreur("MATLAB:spreadsheet:book:openSheetName",
                       "'" + feuille.versTexte() + "' is not a worksheet.");
            c.ajouterFeuille(feuille.versTexte());
            rang = c.feuilles().size() - 1;
            ajoutee = true;
        } else {
            rang = (std::size_t)trouve;
        }
    }
    c.ecrire(rang, e);
    c.enregistrer(fichier);
    Interpreteur::signalerFichiersChanges();
    return {Valeur::booleen(ajoutee), Valeur::scalaire(c.formulesPerdues())};
}

void enregistrerClasseurs(Interpreteur& it) {
    it.enregistrer("matlibre_classeur_noms", fnClasseurNoms, "es",
                   "matlibre_classeur_noms  Les feuilles d'un classeur .xlsx (interne).");
    it.enregistrer("matlibre_classeur_plage", fnClasseurPlage, "es",
                   "matlibre_classeur_plage  Les bornes d'une plage de tableur (interne).");
    it.enregistrer("matlibre_classeur_lire", fnClasseurLire, "es",
                   "matlibre_classeur_lire  Les cases d'une feuille d'un classeur (interne).");
    it.enregistrer("matlibre_classeur_ecrire", fnClasseurEcrire, "es",
                   "matlibre_classeur_ecrire  Ecrit des cases dans un classeur (interne).");
}

}  // namespace matlibre
