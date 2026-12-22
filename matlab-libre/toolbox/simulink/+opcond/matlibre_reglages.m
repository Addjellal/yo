function o = matlibre_reglages(o, varargin)
%OPCOND.MATLIBRE_REGLAGES Règle un jeu d'options par couples nom-valeur.
%   O = OPCOND.MATLIBRE_REGLAGES(O,NOM,VALEUR,...) rend O réglé ; un nom se
%   donne sans égard à la casse.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      o = opcond.matlibre_reglages(opcond.TrimOptions(), 'displayreport', 'off');
%      o.DisplayReport                   % 'off'
%
%   Voir aussi FINDOPOPTIONS, LINEARIZEOPTIONS.
    if mod(numel(varargin), 2) ~= 0
        error('Simulink:Linearize:NameValue', 'Options are given as name-value pairs.');
    end
    noms = properties(o);
    for k = 1:2:numel(varargin)
        j = find(strcmpi(noms, char(varargin{k})), 1);
        if isempty(j)
            error('Simulink:Linearize:InvalidOption', 'Unknown option ''%s''. Options are: %s.', ...
                  char(varargin{k}), strjoin(reshape(noms, 1, []), ', '));
        end
        o.(noms{j}) = varargin{k + 1};
    end
end
