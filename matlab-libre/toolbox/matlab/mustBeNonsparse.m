function mustBeNonsparse(a)
%MUSTBENONSPARSE Refuse une matrice creuse.
%   MUSTBENONSPARSE(A) lève une erreur si A est creuse. Un tableau vide
%   passe.
%
%   Exemple :
%      mustBeNonsparse([1 2 3]);          % passe
%
%   Voir aussi MUSTBESPARSE, ISSPARSE, FULL.
    matlibre_valider(~issparse(a) || isempty(a), 'MATLAB:validators:mustBeNonsparse', ...
                     'Value must not be sparse.');
end
