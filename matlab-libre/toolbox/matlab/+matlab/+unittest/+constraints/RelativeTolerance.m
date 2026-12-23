classdef RelativeTolerance < matlab.unittest.internal.Tolerance
%RELATIVETOLERANCE Tolérance relative d'IsEqualTo.
%   IsEqualTo(E, Within=RelativeTolerance(T)) accepte un écart, élément par
%   élément : « abs(expected-actual) <= relTol.*abs(expected) ».
%   RelativeTolerance(T1, T2, ...) donne une tolérance par classe : chacune ne
%   vaut que pour les valeurs de la sienne. T1 & T2 et T1 | T2 combinent
%   deux tolérances.
%
%   Exemple :
%      t = matlab.unittest.constraints.RelativeTolerance(0.1);
%      c = matlab.unittest.constraints.IsEqualTo(1, 'Within', t);
%      c.satisfiedBy(1.05)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.ISEQUALTO.
    properties (SetAccess = immutable)
        Values
    end
    methods
        function t = RelativeTolerance(varargin)
            if isempty(varargin) || ~all(cellfun(@isnumeric, varargin))
                error('MatLibre:unittest:tolerance', 'The tolerances must be numeric.');
            end
            t.Values = varargin;
        end
    end
end
