classdef EndsWithSubstring < matlab.unittest.internal.ContrainteSimple
%ENDSWITHSUBSTRING Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.EndsWithSubstring(T, options...)) :
%   Le texte finit par T.
%
%   Exemple :
%      c = matlab.unittest.constraints.EndsWithSubstring('jour');
%      c.satisfiedBy('bonjour')    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Suffix
        IgnoringCase = false
        IgnoringWhitespace = false
    end
    methods
        function c = EndsWithSubstring(valeur, varargin)
            c.Suffix = valeur;
            options = matlab.unittest.internal.lireOptions(varargin, ...
                {'IgnoringCase', 'IgnoringWhitespace'});
            for k = 1:2:numel(options)
                c.(options{k}) = options{k + 1};
            end
        end
    end
end
