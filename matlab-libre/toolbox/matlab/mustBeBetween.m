function mustBeBetween(a, bas, haut, intervalle)
%MUSTBEBETWEEN Exige une valeur dans un intervalle.
%   MUSTBEBETWEEN(A,BAS,HAUT) refuse tout élément hors de [BAS,HAUT],
%   bornes comprises.
%   MUSTBEBETWEEN(A,BAS,HAUT,INTERVALLE) choisit les bornes admises :
%   "closed" les deux (par défaut), "open" aucune, "openleft" ou
%   "closedright" la haute seule, "openright" ou "closedleft" la basse.
%
%   Exemple :
%      mustBeBetween([1 2 5], 0, 5);              % passe : borne comprise
%      mustBeBetween([1 2], 0, 5, "open");        % passe
%
%   Voir aussi MUSTBEINRANGE, MUSTBEGREATERTHAN, MUSTBELESSTHAN.
    if nargin < 4, intervalle = 'closed'; end
    v = a(:);
    switch lower(char(intervalle))
        case 'closed',                    dedans = v >= bas & v <= haut;
        case 'open',                      dedans = v > bas & v < haut;
        case {'openleft', 'closedright'}, dedans = v > bas & v <= haut;
        case {'openright', 'closedleft'}, dedans = v >= bas & v < haut;
        otherwise
            error('MATLAB:validators:mustBeBetween', 'Unknown interval type ''%s''.', ...
                  char(intervalle));
    end
    matlibre_valider(all(dedans), 'MATLAB:validators:mustBeBetween', ...
                     'Value must be within the range specified by %s and %s.', ...
                     matlibre_texte_borne(bas), matlibre_texte_borne(haut));
end
