function y = acsch(x)
%ACSCH Arc cosécante hyperbolique, élément par élément.
%   Y = ACSCH(X) est ASINH(1./X). X peut être réel ou complexe.
%   En zéro, le résultat est Inf.
%
%   Exemple :
%      acsch(2)      % 0.4812
%
%   Voir aussi CSCH, ASECH, ACOTH, ASINH.
    y = asinh(1 ./ x);
end
