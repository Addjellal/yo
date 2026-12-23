function o = matlibre_options_dialogue(fonction, arguments, o)
%MATLIBRE_OPTIONS_DIALOGUE Lit les couples nom-valeur d'UIALERT et d'UICONFIRM.
%   O = MATLIBRE_OPTIONS_DIALOGUE(FONCTION,ARGUMENTS,O) écrit dans la
%   structure O, qui porte les valeurs par défaut, les couples de la cellule
%   ARGUMENTS. Un nom que O n'a pas est refusé.
%
%   Fonction interne : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      o = matlibre_options_dialogue('uialert', {'icon', 'info'}, ...
%                                    struct('Icon', 'error'));
%      o.Icon                          % 'info'
%
%   Voir aussi UIALERT, UICONFIRM.
    if mod(numel(arguments), 2) ~= 0
        error('MatLibre:dialog:Options', ...
              'The name-value arguments of %s must come in pairs.', fonction);
    end
    noms = fieldnames(o);
    for k = 1:2:numel(arguments)
        trouve = find(strcmpi(char(arguments{k}), noms), 1);
        if isempty(trouve)
            error('MatLibre:dialog:Options', ...
                  '''%s'' is not a name-value argument of %s.', ...
                  char(arguments{k}), fonction);
        end
        o.(noms{trouve}) = arguments{k + 1};
    end
end
