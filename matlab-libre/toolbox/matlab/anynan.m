function tf = anynan(a)
%ANYNAN Vrai si un élément au moins est NaN.
%   TF = ANYNAN(A) rend un seul logique, quelle que soit la taille de A.
%
%   Exemple :
%      anynan([1 NaN 3])      % true
%
%   Voir aussi ISNAN, ALLFINITE, ANY.
    tf = any(isnan(a(:)));
end
