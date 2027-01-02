function y = asec(x)
%ASEC Arc sécante en radians, élément par élément.
%   Y = ASEC(X) est ACOS(1./X). X peut être réel ou complexe.
%   Entre -1 et 1, le résultat est complexe ; ailleurs il est entre 0 et pi.
%
%   Exemple :
%      asec(-2.8)      % 1.9360
%
%   Voir aussi SEC, ASECD, ACSC, ACOT, ACOS.
    y = acos(1 ./ x);
end
