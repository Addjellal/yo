function p = possessivePattern(motif)
%POSSESSIVEPATTERN Motif qui ne rend rien de ce qu'il a pris.
%   P = POSSESSIVEPATTERN(MOTIF) prend MOTIF sans jamais en rendre
%   une partie au reste. La recherche est plus rapide, mais peut échouer là
%   où le motif ordinaire aurait réussi.
%
%   Exemple :
%      contains("abc123", possessivePattern(alphanumericsPattern) + digitsPattern)      % false
%
%   Voir aussi PATTERN, ASMANYOFPATTERN, OPTIONALPATTERN.
    motif = pattern(motif);
    p = pattern.faire(['(?>' motif.Expression ')'], ...
                      ['possessivePattern(' motif.Ecriture ')'], motif);
end
