function tf = isStringScalar(a)
%ISSTRINGSCALAR Vrai pour un texte de classe string, et un seul.
%   TF = ISSTRINGSCALAR(A) est faux pour un texte entre apostrophes, qui est
%   un tableau de caractères, et pour une liste de plusieurs string.
%
%   Exemple :
%      isStringScalar("Mercure")      % true
%
%   Voir aussi ISSTRING, ISCHAR, ISSCALAR, CONVERTCHARSTOSTRINGS.
    tf = isstring(a) && isscalar(a);
end
