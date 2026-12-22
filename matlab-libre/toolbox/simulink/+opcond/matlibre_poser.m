function matlibre_poser(o, varargin)
%OPCOND.MATLIBRE_POSER Règle des propriétés par couples nom-valeur.
%   OPCOND.MATLIBRE_POSER(O,NOM,VALEUR,...) est ce que fait SET sur un point
%   de fonctionnement ou un de ses éléments.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      op = operpoint(add_block(new_system('m'), 'integrator', 'x'));
%      set(op.States(1), 'x', 4);
%      op.States(1).x                    % 4
%
%   Voir aussi OPERPOINT, OPERSPEC.
    if mod(numel(varargin), 2) ~= 0
        error('Simulink:Linearize:NameValue', 'SET requires name-value pairs.');
    end
    noms = properties(o);
    for k = 1:2:numel(varargin)
        j = find(strcmpi(noms, char(varargin{k})), 1);
        if isempty(j)
            error('Simulink:Linearize:UnknownProperty', ...
                  'Unknown property ''%s'' of class %s.', char(varargin{k}), class(o));
        end
        o.(noms{j}) = varargin{k + 1};
    end
end
