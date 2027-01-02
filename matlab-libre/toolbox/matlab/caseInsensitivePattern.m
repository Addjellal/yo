function p = caseInsensitivePattern(motif)
%CASEINSENSITIVEPATTERN Motif qui ne distingue pas les majuscules.
%   P = CASEINSENSITIVEPATTERN(MOTIF) cherche MOTIF sans tenir compte de la casse.
%
%   Exemple :
%      extract("abc ABC", caseInsensitivePattern("abc"))      % ["abc"; "ABC"]
%
%   Voir aussi PATTERN, CASESENSITIVEPATTERN, STRCMPI.
    motif = pattern(motif);
    p = pattern.faire(['(?i:' motif.Expression ')'], ...
                      ['caseInsensitivePattern(' motif.Ecriture ')'], motif);
end
