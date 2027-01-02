function y = acotd(x)
%ACOTD Arc cotangente en degrés, élément par élément.
%   Y = ACOTD(X) est ATAN(1./X), converti en degrés. X peut être réel ou complexe.
%   Le résultat d'un réel est entre -90 et 90.
%
%   Exemple :
%      acotd([0 20 Inf])      % [90 2.8624 0]
%
%   Voir aussi COTD, ACOT, ASECD, ACSCD.
    y = atan(1 ./ x) * (180 / pi);
end
