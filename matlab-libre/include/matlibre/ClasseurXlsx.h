// ClasseurXlsx.h — les classeurs Office Open XML (.xlsx, .xlsm, .xltx, .xltm).
//
// Le format est public : ECMA-376. Un classeur est une archive ZIP de
// fichiers XML ; les liens « .rels » disent quel morceau est quelle feuille,
// où sont les textes partagés et les styles.
//
// À l'écriture dans un classeur qui existe, seuls changent la feuille
// visée et ce qui la décrit : le reste — autres feuilles, images,
// graphiques, macros — est recopié octet pour octet.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "matlibre/ArchiveZip.h"

namespace matlibre {

constexpr int LIGNES_CLASSEUR = 1048576;
constexpr int COLONNES_CLASSEUR = 16384;

enum class GenreCase : unsigned char {
    Vide = 0, Nombre = 1, Texte = 2, Logique = 3, Erreur = 4, Date = 5, Duree = 6
};

struct CaseLue {
    std::int32_t ligne;
    std::int16_t colonne;
    GenreCase genre;
    double nombre;      // pour un texte ou une erreur : son rang dans les textes
};

struct Rectangle { int ligne1, colonne1, ligne2, colonne2; };

// Une zone demandée, telle que l'argument « Range » la dit.
struct PlageClasseur {
    enum class Genre { Tout, Depart, Rectangle, Lignes, Colonnes, LigneDepart };
    Genre genre = Genre::Tout;
    Rectangle r{1, 1, LIGNES_CLASSEUR, COLONNES_CLASSEUR};
};

// « B3:D9 », « B3 », « 5:500 », « A:K », « $A$1 ». Faux si ce n'en est pas une.
bool analyserPlage(const std::string& texte, PlageClasseur& plage);
std::string nomCase(int ligne, int colonne);

struct FeuilleClasseur {
    std::string nom;
    std::string lien;     // l'identifiant de sa relation
    std::string chemin;   // dans l'archive
};

struct NomDefini {
    std::string nom;
    std::string reference;
};

struct FeuilleLue {
    std::vector<CaseLue> cases;
    std::vector<std::string> textes;
    std::vector<Rectangle> fusions;
    // Des formules que personne n'a encore calculées : sans valeur.
    std::vector<std::pair<int, int>> sansValeur;
};

class ClasseurXlsx {
public:
    // Lève MATLAB:spreadsheet:book:fileOpen, avec la raison.
    static ClasseurXlsx ouvrir(const std::string& fichier);

    const std::vector<FeuilleClasseur>& feuilles() const { return feuilles_; }
    const std::vector<NomDefini>& noms() const { return noms_; }
    bool date1904() const { return date1904_; }
    // Le rang d'une feuille, -1 si elle manque.
    int rangFeuille(const std::string& nom) const;
    // Vrai si une feuille, de cases ou de graphique, porte déjà ce nom.
    bool nomPris(const std::string& nom) const;
    FeuilleLue lire(std::size_t rang) const;

    // Le contenu d'une case à écrire.
    struct CaseEcrite {
        GenreCase genre = GenreCase::Vide;
        double nombre = 0;
        std::string texte;
        int format = 0;    // 0 : aucun ; 1 : date ; 2 : date et heure ; 3 : durée
    };
    struct Ecriture {
        int ligne = 1, colonne = 1;
        int hauteur = 0, largeur = 0;
        std::vector<CaseEcrite> cases;    // par colonnes
        bool garderFormat = true;
        bool ajusterLargeur = true;
        bool effacer = false;             // vider la feuille d'abord
        bool ajouter = false;             // à la suite de ce qui est rempli
    };

    // Un classeur neuf, sans feuille. L'extension dit s'il porte des macros.
    static ClasseurXlsx neuf(const std::string& fichier);
    void ajouterFeuille(const std::string& nom);
    void ecrire(std::size_t rang, const Ecriture& e);
    void enregistrer(const std::string& fichier) const;

    // Des formules partagées qu'une écriture a remplacées par leur valeur.
    int formulesPerdues() const { return formulesPerdues_; }

private:
    const EntreeZip* trouver(const std::string& chemin) const;
    std::string morceau(const std::string& chemin) const;
    void poserMorceau(const std::string& chemin, const std::string& contenu);
    void retirerMorceau(const std::string& chemin);
    std::vector<std::string> atteints() const;
    void nettoyerCalculs();
    int styleDe(int format);
    std::vector<GenreCase> genresDesStyles() const;
    std::vector<std::string> textesPartages() const;

    std::string fichier_;
    std::vector<EntreeZip> entrees_;
    std::string chemin_;            // du classeur : xl/workbook.xml
    std::string cheminStyles_, cheminTextes_;
    std::vector<FeuilleClasseur> feuilles_;
    std::vector<std::string> autresNoms_;   // feuilles de graphiques : noms pris
    std::vector<NomDefini> noms_;
    bool date1904_ = false;
    int stylesPoses_[4] = {-1, -1, -1, -1};
    int formulesPerdues_ = 0;
};

// Le numéro de série d'Excel (calendrier 1900) d'un jour, et la correction
// de son 29 février 1900, qui n'a pas existé.
double serieExcel(int annee, int mois, int jour);

}  // namespace matlibre
