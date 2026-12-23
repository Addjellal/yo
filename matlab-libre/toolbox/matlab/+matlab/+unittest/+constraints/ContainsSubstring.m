classdef ContainsSubstring < matlab.unittest.internal.ContrainteSimple
%CONTAINSSUBSTRING Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.ContainsSubstring(T, options...)) :
%   Le texte contient T ; WithCount=N veut N occurrences, sans
%   chevauchement.
%
%   Exemple :
%      c = matlab.unittest.constraints.ContainsSubstring('bon');
%      c.satisfiedBy('bonjour')    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Substring
        IgnoringCase = false
        IgnoringWhitespace = false
        WithCount = []
    end
    methods
        function c = ContainsSubstring(valeur, varargin)
            c.Substring = valeur;
            options = matlab.unittest.internal.lireOptions(varargin, ...
                {'IgnoringCase', 'IgnoringWhitespace', 'WithCount'});
            for k = 1:2:numel(options)
                c.(options{k}) = options{k + 1};
            end
        end
    end
end
