// ExpressionReguliere.h — les expressions régulières de MATLAB.
//
// Un moteur écrit pour elles : la bibliothèque standard du C++ suit
// ECMAScript, qui ne connaît ni l'assertion arrière « (?<=...) », ni les
// quantificateurs possessifs, ni les conditions, ni les expressions
// dynamiques des pages regexp, regexprep et « Regular Expressions » ; et ses
// deux mises en œuvre ne s'accordaient pas sur « ^ ».
#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "matlibre/Unites.h"

namespace matlibre {

// Les réglages d'une recherche ; ceux d'office sont ceux de MATLAB.
struct OptionsMotif {
    bool ignorerCasse = false;    // 'ignorecase', (?i)
    bool pointToutPrend = true;   // 'dotall', (?s)
    bool ancresDeLigne = false;   // 'lineanchors', (?m)
    bool espacesLibres = false;   // 'freespacing', (?x)
};

struct Correspondance {
    long debut = -1, fin = -1;                    // [debut, fin[ dans le texte
    std::vector<std::pair<long, long>> groupes;   // (-1, -1) : le groupe n'a rien pris
    // Les groupes qui comptent pour des jetons, dans l'ordre. Un groupe d'une
    // branche « | » que la recherche n'a pas prise n'en est pas un : dans
    // « and(y|rew)|(t)e(d) », le premier jeton de « ted » est « t » (page
    // « Tokens in Regular Expressions »). Un groupe facultatif absent en est
    // un, vide.
    std::vector<int> jetons;
    std::vector<long> attendus;   // où la recherche attendait chaque groupe facultatif
};

// Ce que le moteur demande à l'interpréteur.
struct RappelsMotif {
    // Une commande MATLAB d'une expression dynamique, ses « $1 » compris ;
    // USAGE dit ce qu'on en attend : rien, un texte, ou, pour une condition,
    // un texte vide si elle est fausse.
    enum class Usage { Executer, Texte, Condition };
    std::function<std::string(const std::string& commande, const Correspondance& jusquIci,
                              Usage usage)>
        commande;
    std::function<void()> interruption;
};

class ExpressionReguliere {
public:
    ~ExpressionReguliere();
    // Le motif compilé, gardé pour les appels suivants. Un motif fautif lève
    // MATLAB:regexp:badPattern.
    static std::shared_ptr<const ExpressionReguliere> compiler(const std::string& motif,
                                                               const OptionsMotif& options = {});
    // La première correspondance qui commence en DEPART ou après.
    // Le texte et les positions sont en unités UTF-16 (Unites.h).
    bool chercher(const std::u16string& texte, std::size_t depart, Correspondance& trouvee,
                  const RappelsMotif* rappels = nullptr) const;
    bool chercher(const std::string& texte) const {
        Correspondance c;
        return chercher(versUnites(texte), 0, c);
    }
    int nombreJetons() const;
    // Les groupes nommés ; un même nom peut en désigner plusieurs, dans des
    // branches différentes.
    const std::vector<std::pair<std::string, int>>& noms() const;

private:
    ExpressionReguliere();
    struct Programme;
    std::unique_ptr<Programme> programme;
    friend struct AnalyseurMotif;
    friend struct Execution;
};

// Le caractère que désigne ce qui suit une barre « \ », en K, qui passe après
// lui ; faux, sans avancer, si ce n'est pas la représentation d'un caractère
// (page regexp, « Character Representation » : \a \b \f \n \r \t \v \oN \xN).
bool lireCaractereEchappe(const std::string& m, std::size_t& k, std::string& rendu);

// Le texte MODELE où « $1 », « $0 », « $& », « $` », « $' » et « $<nom> »
// désignent des parts de la recherche : RENDRE écrit chacune.
std::string remplacerJetons(const std::string& modele, const std::u16string& texte,
                            const Correspondance& c, const ExpressionReguliere& re,
                            const std::function<std::string(const std::string&)>& rendre);

}  // namespace matlibre
