function y = acscd(x)
%ACSCD Arc cosécante en degrés, élément par élément.
%   Y = ACSCD(X) est ASIN(1./X), converti en degrés. X peut être réel ou complexe.
%   Entre -1 et 1, le résultat est complexe ; ailleurs entre -90 et 90.
%
%   Exemple :
%      acscd(2)      % 30
%
%   Voir aussi CSCD, ACSC, ASECD, ACOTD.
    y = asin(1 ./ x) * (180 / pi);
end
