function y = acoth(x)
%ACOTH Arc cotangente hyperbolique, élément par élément.
%   Y = ACOTH(X) est ATANH(1./X). X peut être réel ou complexe.
%   Entre -1 et 1, le résultat est complexe.
%
%   Exemple :
%      acoth(2)      % 0.5493
%
%   Voir aussi COTH, ASECH, ACSCH, ATANH.
    y = atanh(1 ./ x);
end
