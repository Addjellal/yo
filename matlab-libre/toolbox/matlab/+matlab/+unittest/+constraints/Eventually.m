classdef Eventually < matlab.unittest.internal.ContrainteSimple
%EVENTUALLY Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.Eventually(C, options...)) :
%   La fonction finit par rendre une valeur qui satisfait C ; elle
%   est rappelée jusqu'à WithTimeoutOf secondes (20 par défaut).
%
%   Exemple :
%      c = matlab.unittest.constraints.Eventually(matlab.unittest.constraints.IsTrue);
%      c.satisfiedBy(@true)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Constraint
        WithTimeoutOf = 20
    end
    methods
        function c = Eventually(valeur, varargin)
            c.Constraint = valeur;
            options = matlab.unittest.internal.lireOptions(varargin, ...
                {'WithTimeoutOf'});
            for k = 1:2:numel(options)
                c.(options{k}) = options{k + 1};
            end
        end
    end
end
