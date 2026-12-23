classdef IsSameHandleAs < matlab.unittest.internal.ContrainteSimple
%ISSAMEHANDLEAS Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsSameHandleAs(E)) :
%   La valeur est le même objet poignée que E, terme à terme.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsSameHandleAs(containers.Map());
%      c.satisfiedBy(containers.Map())    % 0
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        ExpectedHandle
    end
    methods
        function c = IsSameHandleAs(valeur)
            c.ExpectedHandle = valeur;
        end
    end
end
