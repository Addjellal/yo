function y = asech(x)
%ASECH Arc sécante hyperbolique, élément par élément.
%   Y = ASECH(X) est ACOSH(1./X). X peut être réel ou complexe.
%   Hors de 0 à 1, le résultat est complexe.
%
%   Exemple :
%      asech(0.5)      % 1.3170
%
%   Voir aussi SECH, ACSCH, ACOTH, ACOSH.
    y = acosh(1 ./ x);
end
