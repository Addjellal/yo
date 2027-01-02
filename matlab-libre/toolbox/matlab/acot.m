function y = acot(x)
%ACOT Arc cotangente en radians, élément par élément.
%   Y = ACOT(X) est ATAN(1./X). X peut être réel ou complexe.
%   Le résultat d'un réel est entre -pi/2 et pi/2 ; il saute donc en zéro.
%
%   Exemple :
%      acot(2.6)      % 0.3672
%
%   Voir aussi COT, ACOTD, ASEC, ACSC, ATAN.
    y = atan(1 ./ x);
end
