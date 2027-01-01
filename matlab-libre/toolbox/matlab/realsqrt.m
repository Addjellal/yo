function y = realsqrt(x)
%REALSQRT Racine carrée, qui refuse un résultat complexe.
%   Y = REALSQRT(X) est SQRT(X) ; X doit être réel, positif ou nul. Une
%   valeur négative est une erreur, là où SQRT passerait aux complexes.
%
%   Exemple :
%      realsqrt([4 9])      % [2 3]
%
%   Voir aussi SQRT, REALLOG, REALPOW.
    if ~isreal(x) || any(x(:) < 0)
        error('MATLAB:realsqrt:complexResult', 'Realsqrt produced complex result.');
    end
    y = sqrt(x);
end
