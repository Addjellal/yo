function mustBeNonmissing(a)
%MUSTBENONMISSING Refuse les valeurs manquantes.
%   MUSTBENONMISSING(A) lève une erreur si A contient un NaN, un NaT, un
%   texte <missing> ou une catégorie <undefined>.
%
%   Exemple :
%      mustBeNonmissing([1 2 3]);         % passe
%      mustBeNonmissing("abc");           % passe
%
%   Voir aussi MUSTBENONNAN, MUSTBENONEMPTY, ISMISSING.
    matlibre_valider(~any(ismissing(a), 'all'), 'MATLAB:validators:mustBeNonmissing', ...
                     'Value must not have missing data.');
end
