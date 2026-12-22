function mustBeFloat(a)
%MUSTBEFLOAT Exige un tableau à virgule flottante.
%   MUSTBEFLOAT(A) refuse ce qui n'est ni double ni single.
%
%   Exemple :
%      mustBeFloat(3);                    % passe
%      mustBeFloat(single([1 2]));        % passe
%
%   Voir aussi MUSTBENUMERIC, MUSTBEREAL, ISFLOAT.
    matlibre_valider(isfloat(a), 'MATLAB:validators:mustBeFloat', ...
                     'Value must be a floating-point array.');
end
