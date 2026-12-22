function mustBeColumn(a)
%MUSTBECOLUMN Exige un vecteur colonne.
%   MUSTBECOLUMN(A) refuse ce qui n'est pas de taille N×1.
%
%   Exemple :
%      mustBeColumn([1; 2; 3]);           % passe
%
%   Voir aussi MUSTBEROW, MUSTBEVECTOR, ISCOLUMN.
    matlibre_valider(iscolumn(a), 'MATLAB:validators:mustBeColumn', ...
                     'Value must be a column vector.');
end
