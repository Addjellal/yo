function p = asFewOfPattern(motif, mini, maxi)
%ASFEWOFPATTERN Motif répété, le moins possible.
%   P = ASFEWOFPATTERN(MOTIF) répète MOTIF, même aucune fois.
%   P = ASFEWOFPATTERN(MOTIF,MINI) le répète au moins MINI fois, et
%   (MOTIF,MINI,MAXI) pas plus de MAXI fois ; MAXI peut être Inf.
%
%   Exemple :
%      replace("bb babab", "b" + asFewOfPattern("a" | "b") + "b", "*")      % "* *ab"
%
%   Voir aussi PATTERN, ASMANYOFPATTERN, WILDCARDPATTERN.
    motif = pattern(motif);
    if nargin < 2
        [quantite, ecrit] = pattern.repetition('*', true, {});
    else
        if nargin < 3, maxi = Inf; end
        [quantite, ecrit] = pattern.repetition('*', true, {mini, maxi});
        if nargin < 3, ecrit = sprintf('(%d)', mini); end
        ecrit = [',' ecrit(2:end-1)];
    end
    p = pattern.faire(['(?:' motif.Expression ')' quantite], ...
                      ['asFewOfPattern(' motif.Ecriture ecrit ')'], motif);
end
