function T = matlibre_table_styles(poses)
%MATLIBRE_TABLE_STYLES La table que rend StyleConfigurations.
%   T = MATLIBRE_TABLE_STYLES(POSES) fait des styles POSES, une cellule de
%   lignes {cible, indice, style}, une table de variables Target,
%   TargetIndex et Style.
%
%   Fonction interne : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      T = matlibre_table_styles({'row', 3, uistyle('FontColor', 'r')});
%      T.TargetIndex{1}                % 3
%
%   Voir aussi ADDSTYLE, REMOVESTYLE.
    if isempty(poses)
        cibles = categorical(cell(0, 1));
        styles = matlab.ui.style.Style.empty(0, 1);
        T = table(cibles, cell(0, 1), styles, ...
                  'VariableNames', {'Target', 'TargetIndex', 'Style'});
        return
    end
    T = table(categorical(poses(:, 1)), poses(:, 2), vertcat(poses{:, 3}), ...
              'VariableNames', {'Target', 'TargetIndex', 'Style'});
end
