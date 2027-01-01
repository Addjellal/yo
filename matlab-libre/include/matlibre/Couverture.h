// Couverture.h — combien de fois chaque instruction d'un fichier a tourné.
//
// Les unités comptées sont celles de la page « Types of Code Coverage for
// MATLAB Source Code » : une instruction finie par une virgule, un
// point-virgule ou un retour à la ligne ; un mot clé et son expression (if,
// elseif, for, while, switch, case) ; break, catch, continue, return et try.
// « else », « end », « otherwise » et les en-têtes de fonctions et de classes
// n'en sont pas. Une fonction compte à part, à chacun de ses appels.
//
// L'analyseur donne à chaque unité une clé, sa place dans le fichier :
// l'arbre de ce qui tourne et le relevé fait à part, avant les tests, la
// partagent, même quand une section de script s'exécute seule.
#pragma once

#include <atomic>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace matlibre {

struct UniteCouverte {
    unsigned cle = 0;
    // L'analyseur compte les colonnes en octets, et place la fin juste après
    // le dernier caractère ; Couverture::relever les rend en unités UTF-16, la
    // fin sur le dernier caractère.
    int ligne = 0, colonne = 0;
    int ligneFin = 0, colonneFin = 0;
    std::string fonction;               // son nom, pour une fonction
    int ligneCorps = 0;                 // et la dernière ligne de son corps

    static unsigned cleDe(int ligne, int colonne) {
        return (unsigned)ligne * 4096u + (unsigned)(colonne < 4095 ? colonne : 4095);
    }
};

// Les fichiers mesurés. L'ensemble ne change pas une fois construit, et les
// compteurs sont atomiques : les travailleurs d'un parfor le partagent.
class Couverture {
public:
    struct Fichier {
        std::string chemin;
        std::vector<UniteCouverte> unites;   // dans l'ordre du texte
        std::unique_ptr<std::atomic<long long>[]> comptes;   // un par unité
        void compter(unsigned cle, bool fonction) {
            const auto& table = fonction ? fonctions_ : instructions_;
            const auto p = table.find(cle);
            if (p != table.end()) comptes[p->second].fetch_add(1, std::memory_order_relaxed);
        }

    private:
        friend class Couverture;
        std::unordered_map<unsigned, std::size_t> instructions_, fonctions_;
    };

    // Relève les unités de CHEMIN ; une erreur de syntaxe se lève.
    static std::shared_ptr<Fichier> relever(const std::string& chemin);
    // Absolu, liens suivis : le nom sous lequel on reconnaît un fichier.
    static std::string cheminEntier(const std::string& chemin);

    explicit Couverture(std::vector<std::shared_ptr<Fichier>> fichiers);
    Fichier* fichier(const std::string& cheminEntier) const;
    const std::vector<std::shared_ptr<Fichier>>& fichiers() const { return fichiers_; }

private:
    std::vector<std::shared_ptr<Fichier>> fichiers_;
    std::map<std::string, Fichier*> parChemin_;
};

}  // namespace matlibre
