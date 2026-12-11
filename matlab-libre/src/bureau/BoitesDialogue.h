// BoitesDialogue.h — les boîtes modales de MATLAB en vraies boîtes Qt.
//
// questdlg, inputdlg, listdlg, uigetfile, uiputfile et uigetdir : le fil de
// calcul décrit la boîte (DemandeDialogue, Moteur.h) et attend ; le fil
// graphique l'ouvre ici, modale, et rend la réponse à sa fermeture par
// RENDRE. La boîte ne tient pas de boucle d'événements imbriquée : la
// fenêtre continue de vivre normalement derrière elle.
#pragma once

#include <functional>

#include "Moteur.h"

class QWidget;

void ouvrirDialogue(QWidget* parent, const DemandeDialogue& demande,
                    std::function<void(const ReponseDialogue&)> rendre);
