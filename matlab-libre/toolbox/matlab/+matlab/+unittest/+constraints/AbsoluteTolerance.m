classdef AbsoluteTolerance < matlab.unittest.internal.Tolerance
%ABSOLUTETOLERANCE Tolérance absolue d'IsEqualTo.
%   IsEqualTo(E, Within=AbsoluteTolerance(T)) accepte un écart, élément par
%   élément : « abs(expected-actual) <= absTol ».
%   AbsoluteTolerance(T1, T2, ...) donne une tolérance par classe : chacune ne
%   vaut que pour les valeurs de la sienne. T1 & T2 et T1 | T2 combinent
%   deux tolérances.
%
%   Exemple :
%      t = matlab.unittest.constraints.AbsoluteTolerance(0.1);
%      c = matlab.unittest.constraints.IsEqualTo(1, 'Within', t);
%      c.satisfiedBy(1.05)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.ISEQUALTO.
    properties (SetAccess = immutable)
        Values
    end
    methods
        function t = AbsoluteTolerance(varargin)
            if isempty(varargin) || ~all(cellfun(@isnumeric, varargin))
                error('MatLibre:unittest:tolerance', 'The tolerances must be numeric.');
            end
            t.Values = varargin;
        end
    end
end
