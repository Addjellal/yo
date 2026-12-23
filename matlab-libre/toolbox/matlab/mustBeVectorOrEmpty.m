function mustBeVectorOrEmpty(a)
%MUSTBEVECTOROREMPTY Exige un vecteur, ou un tableau vide.
%   MUSTBEVECTOROREMPTY(A) refuse une matrice, et accepte un tableau vide
%   de n'importe quelle taille.
%
%   Exemple :
%      mustBeVectorOrEmpty([1 2 3]);      % passe
%      mustBeVectorOrEmpty(zeros(0, 3));  % passe
%
%   Voir aussi MUSTBEVECTOR, MUSTBESCALAROREMPTY, ISVECTOR.
    matlibre_valider(isvector(a) || isempty(a), 'MATLAB:validators:mustBeVectorOrEmpty', ...
                     'Value must be a 1-by-n vector, an n-by-1 vector, or empty.');
end
