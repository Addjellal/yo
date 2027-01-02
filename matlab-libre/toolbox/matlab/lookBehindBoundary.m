function p = lookBehindBoundary(motif)
%LOOKBEHINDBOUNDARY Motif : l'endroit qui suit MOTIF.
%   P = LOOKBEHINDBOUNDARY(MOTIF) ne prend aucun caractère : ce que MOTIF décrit
%   n'est pas dans le résultat. ~P désigne tous les autres endroits.
%
%   Exemple :
%      % rend "ab|c 12|3"
%      replace("abc 123", lookBehindBoundary("b" | "2"), "|")
%
%   Voir aussi LOOKAHEADBOUNDARY, PATTERN, DIGITBOUNDARY.
    motif = pattern(motif);
    p = pattern.borne(['(?<=' motif.Expression ')'], ...
                      ['lookBehindBoundary(' motif.Ecriture ')'], motif);
end
