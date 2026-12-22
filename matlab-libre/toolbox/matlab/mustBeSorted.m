function mustBeSorted(a, varargin)
%MUSTBESORTED Exige un tableau trié.
%   MUSTBESORTED(A) lève une erreur si A n'est pas en ordre croissant.
%   MUSTBESORTED(A,DIM), MUSTBESORTED(...,SENS) et MUSTBESORTED(...,
%   Nom=valeur) prennent les arguments d'ISSORTED : "descend",
%   "strictascend", "monotonic"...
%
%   Exemple :
%      mustBeSorted([1 2 2 5]);              % passe
%      mustBeSorted([5 2 1], "descend");     % passe
%
%   Voir aussi ISSORTED, SORT, MUSTBEBETWEEN.
    matlibre_valider(all(issorted(a, varargin{:})), 'MATLAB:validators:mustBeSorted', ...
                     'Value must be sorted.');
end
