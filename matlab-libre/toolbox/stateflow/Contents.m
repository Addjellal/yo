% Stateflow — machines à états finis.
%
% Construction
%   sfchart      - Crée une machine ; le premier état est l'initial
%   sfstate      - Ajoute un état et ses actions d'entrée, de séjour et
%                  de sortie
%   sftransition - Ajoute une transition gardée, avec sa priorité
%   sfdecomposition - Rend les sous-états d'un état parallèles
%   sfhistory    - Donne un historique à un état
%   sfjunction   - Ajoute une jonction de connexion
%   sffunction   - Ajoute une fonction, appelee par les textes
%   sftruthtable - Ajoute une table de verite
%   sfdefault    - Choisit le sous-état où l'on entre par défaut
%   sfevent      - Déclare un événement d'entrée — il arrive par le port
%                  de déclenchement d'un bloc Chart — ou de sortie, émis
%                  par send(nom)
%
% Diagrammes des blocs Chart, par l'API de Stateflow
%   sfnew        - Un modèle neuf qui contient un diagramme vide
%   sfroot       - La racine : FIND y cherche un diagramme ou un état
%   sfsave       - Enregistre un modèle dans le dossier courant
%   Stateflow.Chart      - Un diagramme
%   Stateflow.State      - Un état
%   Stateflow.Transition - Une transition
%   Stateflow.Junction   - Une jonction
%   Stateflow.Data       - Une donnée
%   Stateflow.Event      - Un événement
%
% Logique temporelle, dans les gardes et les actions
%   sfafter      - Après N réveils, ou N secondes, dans l'état
%   sfbefore     - Avant N réveils, ou N secondes
%   sfat         - Au N-ième réveil
%   sfevery      - Tous les N réveils
%
% Exécution
%   sfrun        - Exécute sur une suite d'entrées ; rend l'historique
%                  des états et le contexte final
%   sfstep       - Fait un pas, avec la règle de Stateflow : une
%                  transition valide, sinon l'action de séjour
