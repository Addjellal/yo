function mustBeMatrix(a)
%MUSTBEMATRIX Exige une matrice.
%   MUSTBEMATRIX(A) refuse un tableau de plus de deux dimensions. Une
%   matrice vide passe.
%
%   Exemple :
%      mustBeMatrix(magic(3));            % passe
%      mustBeMatrix([]);                  % passe
%
%   Voir aussi MUSTBEVECTOR, MUSTBEROW, ISMATRIX.
    matlibre_valider(ismatrix(a), 'MATLAB:validators:mustBeMatrix', ...
                     'Value must be a matrix.');
end
