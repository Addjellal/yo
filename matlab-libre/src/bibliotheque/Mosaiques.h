// Mosaiques.h — l'objet que rend TILEDLAYOUT, ses tuiles, et le titre commun
// de SGTITLE.
#pragma once

#include <memory>
#include <string>

#include "matlibre/Graphique.h"
#include "matlibre/Interpreteur.h"

namespace matlibre {

bool estPoigneeMosaique(const Valeur& v);
bool estPoigneeTitreCommun(const Valeur& v);
Valeur poigneeMosaique(int figure, int identifiant);
Valeur poigneeTitreCommun(int figure, int identifiant);
// La mosaïque d'une poignée ; lève l'erreur de MATLAB si elle n'existe plus.
std::shared_ptr<Mosaique> mosaiqueDesignee(Interpreteur& it, const Valeur& p);
// Ses enfants (« t.Children »), celui du dessus en tête, chacun par son numéro.
std::vector<int> enfantsMosaique(const Figure& f, const Mosaique& m);

// Les propriétés que n'a pas un axe ; faux pour les autres.
bool lireMosaique(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie);
bool ecrireMosaique(Interpreteur& it, const Valeur& p, const std::string& nom, const Valeur& v);
// Celles qu'elle partage avec un axe : sa place, ses textes, Tag...
bool proprieteDeCadre(const std::string& nom);
bool lireTitreCommun(Interpreteur& it, const Valeur& p, const std::string& nom, Valeur& sortie);
bool ecrireTitreCommun(Interpreteur& it, const Valeur& p, const std::string& nom,
                       const Valeur& v);

// « Layout » de ce qui est rangé dans la mosaïque MOSAIQUE — un axe, sa barre
// de couleurs, sa légende ou une autre mosaïque ; vide hors d'une mosaïque.
Valeur lireTuile(int mosaique, const Tuile& tuile, bool emprise);
void ecrireTuile(const Figure& f, int mosaique, Tuile& tuile, const Valeur& v, bool emprise);

// Retire la mosaïque et ce qu'elle porte ; ou le titre commun.
void supprimerCadre(Interpreteur& it, int figure, int identifiant);
// Copie dans la figure F et le conteneur donnés ; rend le numéro de la copie.
int copierMosaique(const Figure& de, const Mosaique& m, Figure& f, int conteneur, int mosaique,
                   bool rappels);
// Lance GridSizeChangedFcn des mosaïques dont la grille a changé.
void annoncerGrilles(Interpreteur& it, int figure);

}  // namespace matlibre
