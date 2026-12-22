function mustBeRow(a)
%MUSTBEROW Exige un vecteur ligne.
%   MUSTBEROW(A) refuse ce qui n'est pas de taille 1×N.
%
%   Exemple :
%      mustBeRow([1 2 3]);                % passe
%
%   Voir aussi MUSTBECOLUMN, MUSTBEVECTOR, ISROW.
    matlibre_valider(isrow(a), 'MATLAB:validators:mustBeRow', ...
                     'Value must be a row vector.');
end
