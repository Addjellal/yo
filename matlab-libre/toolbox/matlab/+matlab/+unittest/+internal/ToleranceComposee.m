classdef ToleranceComposee < matlab.unittest.internal.Tolerance
%TOLERANCECOMPOSEE Ce que rendent T1 & T2 et T1 | T2.
%   Genre vaut 'and' ou 'or', Parties les deux tolérances.
%
%   Exemple :
%      a = matlab.unittest.constraints.AbsoluteTolerance(1);
%      t = a | matlab.unittest.constraints.RelativeTolerance(0.1);
%      t.Genre    % 'or'
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.ABSOLUTETOLERANCE.
    properties (SetAccess = immutable)
        Genre
        Parties
    end
    methods
        function t = ToleranceComposee(genre, t1, t2)
            t.Genre = genre;
            t.Parties = {t1, t2};
        end
    end
end
