function y = asecd(x)
%ASECD Arc sécante en degrés, élément par élément.
%   Y = ASECD(X) est ACOS(1./X), converti en degrés. X peut être réel ou complexe.
%   Entre -1 et 1, le résultat est complexe ; ailleurs il est entre 0 et 180.
%
%   Exemple :
%      asecd(2)      % 60
%
%   Voir aussi SECD, ASEC, ACSCD, ACOTD.
    y = acos(1 ./ x) * (180 / pi);
end
