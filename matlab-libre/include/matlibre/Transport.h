// Transport.h — des valeurs d'un interpréteur à un autre, sans rien partager.
//
// Une Valeur se copie, mais un objet « handle » garde son état entre ses
// copies : deux fils qui en tiennent une écriraient au même endroit. MATLAB
// enregistre ce qu'il envoie à un ouvrier et le relit chez lui, « Parallel
// Computing Toolbox serializes data on the worker side and deserializes it
// on the client side » (page storeIn) : l'ouvrier reçoit des objets à lui.
// Un colis fait de même en mémoire : chaque objet y est copié une fois, et
// deux variables qui désignaient le même en désignent encore un seul.
#pragma once

#include <atomic>
#include <memory>
#include <vector>

#include "matlibre/Valeur.h"

namespace matlibre {

class Interpreteur;

struct Colis {
    std::vector<Valeur> valeurs;
};

// Une copie de VALEURS qui ne partage plus rien de modifiable. Dans le fil
// de l'expéditeur, ou pendant que celui-ci attend : plusieurs ouvriers d'un
// parfor emballent en même temps, chacun pour soi, ce qu'il leur diffuse.
// Un onCleanup n'agit que chez l'expéditeur.
Colis emballer(const std::vector<Valeur>& valeurs);

// Dans le fil du destinataire : les valeurs, comme si elles y étaient nées.
// Ce qu'un ouvrier reçoit n'est que la copie d'un objet de l'appelant, dont
// les ressources — un fichier, une minuterie — ne sont pas à lui : il passe
// MUETS, et tant que ce drapeau est vrai, ces copies meurent sans leur delete.
std::vector<Valeur> deballer(Interpreteur& destinataire, Colis colis,
                             std::shared_ptr<const std::atomic<bool>> muets = nullptr);

// Vrai si une copie de V peut changer ce que V désigne : V est un objet
// « handle », ou en contient un, dans une cellule, un champ ou une fonction.
bool designeUnObjet(const Valeur& v);

}  // namespace matlibre
