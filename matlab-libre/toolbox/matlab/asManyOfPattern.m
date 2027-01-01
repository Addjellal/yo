function p = asManyOfPattern(motif, mini, maxi)
%ASMANYOFPATTERN Motif répété, le plus possible.
%   P = ASMANYOFPATTERN(MOTIF) répète MOTIF, même aucune fois.
%   P = ASMANYOFPATTERN(MOTIF,MINI) le répète au moins MINI fois, et
%   (MOTIF,MINI,MAXI) pas plus de MAXI fois ; MAXI peut être Inf.
%
%   Exemple :
%      replace("bb babab", "b" + asManyOfPattern("a" | "b") + "b", "*")      % "* *"
%
%   Voir aussi PATTERN, ASFEWOFPATTERN, OPTIONALPATTERN.
    motif = pattern(motif);
    if nargin < 2
        [quantite, ecrit] = pattern.repetition('*', false, {});
    else
        if nargin < 3, maxi = Inf; end
        [quantite, ecrit] = pattern.repetition('*', false, {mini, maxi});
        if nargin < 3, ecrit = sprintf('(%d)', mini); end
        ecrit = [',' ecrit(2:end-1)];
    end
    p = pattern.faire(['(?:' motif.Expression ')' quantite], ...
                      ['asManyOfPattern(' motif.Ecriture ecrit ')'], motif);
end
