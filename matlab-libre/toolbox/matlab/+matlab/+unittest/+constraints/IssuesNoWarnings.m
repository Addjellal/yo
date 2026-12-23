classdef IssuesNoWarnings < matlab.unittest.internal.ContrainteSeule
%ISSUESNOWARNINGS Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IssuesNoWarnings(options...)) :
%   La fonction n'émet aucun avertissement.
%
%   Exemple :
%      c = matlab.unittest.constraints.IssuesNoWarnings;
%      c.satisfiedBy(@true)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        WhenNargoutIs = 0
    end
    methods
        function c = IssuesNoWarnings(varargin)
            options = matlab.unittest.internal.lireOptions(varargin, ...
                {'WhenNargoutIs'});
            for k = 1:2:numel(options)
                c.(options{k}) = options{k + 1};
            end
        end
    end
end
