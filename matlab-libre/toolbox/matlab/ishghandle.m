function t = ishghandle(h)
%ISHGHANDLE Dit si une valeur est une poignée graphique valide.
%   T = ISHGHANDLE(H) rend vrai pour chaque élément de H qui désigne un
%   objet graphique existant — une figure, ses axes, ses courbes — ou un
%   numéro de figure ouverte. C'est ISHANDLE réduit aux objets graphiques,
%   ce que sont toutes les poignées de MatLibre.
%
%   Exemple :
%      f = figure;
%      ishghandle(f)                   % true
%      close(f);
%      ishghandle(f)                   % false
%
%   Voir aussi ISHANDLE, ISGRAPHICS, GROOT.
    if nargin < 1
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    t = ishandle(h);
end
