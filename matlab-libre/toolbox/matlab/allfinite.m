function tf = allfinite(a)
%ALLFINITE Vrai si aucun élément n'est infini ni NaN.
%   TF = ALLFINITE(A) rend un seul logique, quelle que soit la taille de A.
%   Un complexe compte comme fini si ses deux parties le sont.
%
%   Exemple :
%      allfinite([1 2 Inf])      % false
%
%   Voir aussi ISFINITE, ANYNAN, ALL.
    tf = all(isfinite(a(:)));
end
