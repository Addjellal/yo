function [h, f] = gcbo()
%GCBO Objet dont le rappel s'exécute.
%   H = GCBO rend l'objet graphique dont le rappel est en cours : le
%   bouton qu'on vient de cliquer, par exemple. [H,F] = GCBO rend aussi
%   la figure qui le contient. Hors d'un rappel, les deux sont vides,
%   comme dans MATLAB.
%
%   Exemple :
%      isempty(gcbo())                 % true
%
%   Voir aussi GCBF, GCO, GCF, UICONTROL.
    [h, f] = matlibre_rappel_courant();
end
