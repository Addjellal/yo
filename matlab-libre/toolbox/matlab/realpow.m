function z = realpow(x, y)
%REALPOW Puissance élément par élément, qui refuse un résultat complexe.
%   Z = REALPOW(X,Y) est X.^Y. X et Y sont réels et de tailles
%   compatibles ; un résultat complexe, comme (-1)^0.5, est une erreur.
%
%   Exemple :
%      realpow(-2, [1 2 3])      % [-2 4 -8]
%
%   Voir aussi POWER, REALLOG, REALSQRT.
    if ~isreal(x) || ~isreal(y)
        error('MATLAB:realpow:complexInput', 'X and Y must be real.');
    end
    z = x .^ y;
    if ~isreal(z)
        error('MATLAB:realpow:complexResult', 'Realpow produced complex result.');
    end
end
