// Retenues.cpp : ce qui tient encore la portée d'une fonction terminée.
//
// Une fonction qui a des imbriquées partage sa portée avec les poignées
// qu'elle en fait. Rendue à l'appelant, une poignée doit la garder ; rangée
// dans une variable de cette même portée, elle la tient et est tenue par
// elle : un cycle que rien ne libérait, et le destructeur d'un objet local
// n'était jamais appelé.
#include "matlibre/Interpreteur.h"

#include <deque>

namespace matlibre {

namespace {

// Ce qu'on atteint depuis une portée : chaque état partagé, combien de fois
// on l'a rencontré, et ce qu'il tient à son tour.
struct Parcours {
    struct Etape {
        long total = 0;       // toutes ses références
        long rencontres = 0;  // celles qui viennent d'ici
        std::vector<const void*> tient;
    };
    std::unordered_map<const void*, Etape> etapes;
    enum Nature : char { DePortee, DeChamps, DeFonction, DeCapture };
    std::deque<std::pair<const void*, Nature>> file;

    template <typename T>
    void rencontrer(Etape* depuis, const std::shared_ptr<T>& p, Nature nature) {
        if (!p) return;
        const void* cle = p.get();
        if (depuis) depuis->tient.push_back(cle);
        const auto pose = etapes.emplace(cle, Etape());
        Etape& e = pose.first->second;
        e.total = p.use_count();
        ++e.rencontres;
        if (pose.second) file.push_back({cle, nature});
    }
    void voir(Etape* depuis, const Valeur& v) {
        for (const Valeur& c : v.cellules) voir(depuis, c);
        rencontrer(depuis, v.st, DeChamps);
        rencontrer(depuis, v.fn, DeFonction);
    }
    template <typename Table>
    void voirTable(Etape* depuis, const Table& table) {
        for (const auto& kv : table) voir(depuis, kv.second);
    }
    void suivre() {
        while (!file.empty()) {
            const auto [cle, nature] = file.front();
            file.pop_front();
            // Les références aux éléments d'une unordered_map résistent aux
            // ajouts : ETAPE reste valable pendant qu'on en découvre.
            Etape* etape = &etapes[cle];
            switch (nature) {
                case DePortee: {
                    const auto& p = *static_cast<const Portee*>(cle);
                    voirTable(etape, p.variables);
                    rencontrer(etape, p.englobante, DePortee);
                    rencontrer(etape, p.capture, DeCapture);
                    break;
                }
                case DeChamps:
                    for (const auto& champ : static_cast<const ChampsStructure*>(cle)->champs)
                        for (const Valeur& v : champ.second) voir(etape, v);
                    break;
                case DeFonction: {
                    const auto& f = *static_cast<const Fonction*>(cle);
                    rencontrer(etape, f.porteeEnglobante, DePortee);
                    rencontrer(etape, f.capture, DeCapture);
                    break;
                }
                case DeCapture:
                    voirTable(etape,
                              *static_cast<const std::unordered_map<std::string, Valeur>*>(cle));
                    break;
            }
        }
    }
};

}  // namespace

// Vrai si autre chose que ses propres variables tient PORTEE, dont l'appelant
// n'a que cette référence-ci : quelqu'un d'autre la tient, elle ou un état
// d'où l'on revient à elle.
bool porteeRetenue(const std::shared_ptr<Portee>& portee) {
    if (portee.use_count() == 1) return false;
    Parcours p;
    p.rencontrer(static_cast<Parcours::Etape*>(nullptr), portee, Parcours::DePortee);
    p.suivre();
    std::vector<const void*> dehors;
    std::set<const void*> vus;
    for (const auto& e : p.etapes)
        if (e.second.total > e.second.rencontres && vus.insert(e.first).second)
            dehors.push_back(e.first);
    while (!dehors.empty()) {
        const void* cle = dehors.back();
        dehors.pop_back();
        if (cle == portee.get()) return true;
        for (const void* suivant : p.etapes[cle].tient)
            if (vus.insert(suivant).second) dehors.push_back(suivant);
    }
    return false;
}

}  // namespace matlibre
