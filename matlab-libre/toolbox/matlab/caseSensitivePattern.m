function p = caseSensitivePattern(motif)
%CASESENSITIVEPATTERN Motif qui distingue les majuscules.
%   P = CASESENSITIVEPATTERN(MOTIF) cherche MOTIF à la casse près, même dans
%   un motif ou un appel qui l'ignorerait.
%
%   Exemple :
%      contains("ABC", caseSensitivePattern("abc"), 'IgnoreCase', true)      % false
%
%   Voir aussi PATTERN, CASEINSENSITIVEPATTERN.
    motif = pattern(motif);
    p = pattern.faire(['(?-i:' motif.Expression ')'], ...
                      ['caseSensitivePattern(' motif.Ecriture ')'], motif);
end
