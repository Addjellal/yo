function mustBeTextScalar(a)
%MUSTBETEXTSCALAR Exige un seul texte.
%   MUSTBETEXTSCALAR(A) accepte une ligne de caractères, même vide, ou une
%   string scalaire. Une cellule est refusée, même d'un seul texte.
%
%   Exemple :
%      mustBeTextScalar('abc');       % passe
%      mustBeTextScalar("abc");       % passe
%
%   Voir aussi MUSTBETEXT, MUSTBENONZEROLENGTHTEXT, ISSCALAR.
    seul = (ischar(a) && (isrow(a) || isequal(a, ''))) || (isstring(a) && isscalar(a));
    matlibre_valider(seul, 'MATLAB:validators:mustBeTextScalar', ...
                     'Value must be a character vector or string scalar.');
end
