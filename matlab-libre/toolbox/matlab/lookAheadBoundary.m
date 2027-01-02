function p = lookAheadBoundary(motif)
%LOOKAHEADBOUNDARY Motif : l'endroit qui précède MOTIF.
%   P = LOOKAHEADBOUNDARY(MOTIF) ne prend aucun caractère : ce que MOTIF décrit
%   n'est pas dans le résultat. ~P désigne tous les autres endroits.
%
%   Exemple :
%      % rend "a|bc 1|23"
%      replace("abc 123", lookAheadBoundary("b" | "2"), "|")
%
%   Voir aussi LOOKBEHINDBOUNDARY, PATTERN, DIGITBOUNDARY.
    motif = pattern(motif);
    p = pattern.borne(['(?=' motif.Expression ')'], ...
                      ['lookAheadBoundary(' motif.Ecriture ')'], motif);
end
