function mustBeScalar(a)
%MUSTBESCALAR Exige un scalaire.
%   MUSTBESCALAR(A) refuse ce qui n'est pas de taille 1×1, un vide
%   compris.
%
%   Exemple :
%      mustBeScalar(5);                   % passe
%
%   Voir aussi MUSTBESCALAROREMPTY, MUSTBEVECTOR, ISSCALAR.
    matlibre_valider(isscalar(a), 'MATLAB:validators:mustBeScalar', ...
                     'Value must be a scalar.');
end
