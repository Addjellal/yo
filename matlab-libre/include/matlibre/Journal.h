// Ce qui s'affiche dans la fenêtre de commande, et ses copies : le journal
// de « diary », le texte que garde un rapport de tests.
#ifndef MATLIBRE_JOURNAL_H
#define MATLIBRE_JOURNAL_H

#include <map>
#include <memory>
#include <ostream>
#include <string>

namespace matlibre {

class Interpreteur;
class FluxDedouble;

class Affichage {
public:
    Affichage();
    ~Affichage();
    // Le flux où écrire pour que BASE et ses copies reçoivent le texte.
    std::ostream& avecCopies(std::ostream& base);
    // Copie dans VERS ce qui s'écrit dans BASE, jusqu'à retirerCopie.
    void copier(std::ostream& base, const std::shared_ptr<std::ostream>& vers);
    void retirerCopie(const std::shared_ptr<std::ostream>& vers);

    // « diary ». NOM se lit depuis le dossier courant à chaque ouverture, et
    // le texte s'ajoute à la fin du fichier.
    std::string nomJournal = "diary";
    bool journalOuvert() const { return journal_ != nullptr; }
    void ouvrirJournal(std::ostream& sortie, std::ostream& erreurs);
    void fermerJournal();
    // Ce que l'utilisateur tape : le journal le garde, sans l'invite.
    void noterSaisie(const std::string& texte);

private:
    std::map<std::ostream*, std::unique_ptr<FluxDedouble>> doubles_;
    std::shared_ptr<std::ostream> journal_;
};

// Détourne l'affichage, et les avertissements si ERREURS n'est pas nul, pour
// la durée d'un bloc : evalc, un diagnostic.
class DetournerAffichage {
public:
    DetournerAffichage(Interpreteur& it, std::ostream& sortie, std::ostream* erreurs);
    ~DetournerAffichage();
    DetournerAffichage(const DetournerAffichage&) = delete;
    DetournerAffichage& operator=(const DetournerAffichage&) = delete;

private:
    Interpreteur& it_;
    std::ostream* sortie_;
    std::ostream* erreurs_;
};

}  // namespace matlibre

#endif
