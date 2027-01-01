function y = acsc(x)
%ACSC Arc cosécante en radians, élément par élément.
%   Y = ACSC(X) est ASIN(1./X). X peut être réel ou complexe.
%   Entre -1 et 1, le résultat est complexe ; ailleurs entre -pi/2 et pi/2.
%
%   Exemple :
%      acsc(2)      % 0.5236
%
%   Voir aussi CSC, ACSCD, ASEC, ACOT, ASIN.
    y = asin(1 ./ x);
end
