function lignes = marge(lignes, n)
%MARGE Décale des lignes de N espaces (interne).
%   LIGNES = matlab.unittest.internal.marge(LIGNES, N).
%
%   Exemple :
%      matlab.unittest.internal.marge({'a'}, 2)    % {'  a'}
%
%   Voir aussi BLANKS.
    for k = 1:numel(lignes)
        lignes{k} = [blanks(n) lignes{k}];
    end
end
