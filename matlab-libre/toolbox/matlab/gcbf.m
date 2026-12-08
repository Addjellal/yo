function f = gcbf()
%GCBF Figure de l'objet dont le rappel s'exécute.
%   F = GCBF rend la figure qui contient l'objet dont le rappel est en
%   cours (cet objet peut être la figure elle-même). Hors d'un rappel, F
%   est vide. C'est la seconde sortie de GCBO.
%
%   Exemple :
%      isempty(gcbf())                 % true
%
%   Voir aussi GCBO, GCF, UICONTROL.
    [~, f] = matlibre_rappel_courant();
end
