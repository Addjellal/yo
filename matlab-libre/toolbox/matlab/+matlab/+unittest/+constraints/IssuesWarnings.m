classdef IssuesWarnings < matlab.unittest.internal.ContrainteSeule
%ISSUESWARNINGS Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IssuesWarnings(E, options...)) :
%   La fonction émet les avertissements dont E liste les
%   identifiants. RespectingSet= n'en admet pas d'autre, RespectingCount=
%   compte leurs répétitions, RespectingOrder= suit leur ordre, Exactly=
%   veut la liste même.
%
%   Exemple :
%      c = matlab.unittest.constraints.IssuesWarnings({'a:b'});
%      c.satisfiedBy(@() warning('a:b', 'x'))    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        ExpectedWarnings
        WhenNargoutIs = 0
        RespectingSet = false
        RespectingCount = false
        RespectingOrder = false
        Exactly = false
    end
    methods
        function c = IssuesWarnings(valeur, varargin)
            c.ExpectedWarnings = valeur;
            options = matlab.unittest.internal.lireOptions(varargin, ...
                {'WhenNargoutIs', 'RespectingSet', 'RespectingCount', 'RespectingOrder', ...
                 'Exactly'});
            for k = 1:2:numel(options)
                c.(options{k}) = options{k + 1};
            end
        end
    end
end
