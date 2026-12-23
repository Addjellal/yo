classdef (Abstract) Tolerance
%TOLERANCE Base des tolérances d'IsEqualTo.
%   AbsoluteTolerance et RelativeTolerance en dérivent ; & et | en
%   combinent deux.
%
%   Exemple :
%      t = matlab.unittest.constraints.AbsoluteTolerance(1);
%      isa(t, 'matlab.unittest.internal.Tolerance')    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.ABSOLUTETOLERANCE.
    methods (Sealed)
        function t = and(t1, t2)
            t = matlab.unittest.internal.ToleranceComposee('and', t1, t2);
        end
        function t = or(t1, t2)
            t = matlab.unittest.internal.ToleranceComposee('or', t1, t2);
        end
    end
end
