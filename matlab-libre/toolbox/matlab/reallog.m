function y = reallog(x)
%REALLOG Logarithme naturel, qui refuse un résultat complexe.
%   Y = REALLOG(X) est LOG(X) ; X doit être réel, positif ou nul. Une
%   valeur négative est une erreur, là où LOG passerait aux complexes.
%
%   Exemple :
%      reallog([1 exp(2)])      % [0 2]
%
%   Voir aussi LOG, REALSQRT, REALPOW.
    if ~isreal(x) || any(x(:) < 0)
        error('MATLAB:reallog:complexResult', 'Reallog produced complex result.');
    end
    y = log(x);
end
