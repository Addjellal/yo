function mustBeSparse(a)
%MUSTBESPARSE Exige une matrice creuse.
%   MUSTBESPARSE(A) lève une erreur si A n'est pas creuse. Un tableau vide
%   passe.
%
%   Exemple :
%      mustBeSparse(speye(3));            % passe
%
%   Voir aussi MUSTBENONSPARSE, ISSPARSE, SPARSE.
    matlibre_valider(issparse(a) || isempty(a), 'MATLAB:validators:mustBeSparse', ...
                     'Value must be sparse.');
end
