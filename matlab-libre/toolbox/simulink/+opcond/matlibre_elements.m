function v = matlibre_elements(creer, descriptions)
%OPCOND.MATLIBRE_ELEMENTS Un élément de point par description.
%   V = OPCOND.MATLIBRE_ELEMENTS(CREER,E) rend la colonne des objets que
%   CREER fait de chaque élément de E, une structure ou un tableau d'objets.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      e = struct('Block', {'m/u'}, 'PortDimensions', 1, 'rangs', 1);
%      numel(opcond.matlibre_elements(@opcond.InputPoint, e))     % 1
%
%   Voir aussi OPERPOINT, OPERSPEC.
    v = [];
    for k = 1:numel(descriptions)
        v = [v; creer(descriptions(k))]; %#ok<AGROW>
    end
end
