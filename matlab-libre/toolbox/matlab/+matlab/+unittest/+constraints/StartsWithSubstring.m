classdef StartsWithSubstring < matlab.unittest.internal.ContrainteSimple
%STARTSWITHSUBSTRING Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.StartsWithSubstring(T, options...)) :
%   Le texte commence par T.
%
%   Exemple :
%      c = matlab.unittest.constraints.StartsWithSubstring('bon');
%      c.satisfiedBy('bonjour')    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Prefix
        IgnoringCase = false
        IgnoringWhitespace = false
    end
    methods
        function c = StartsWithSubstring(valeur, varargin)
            c.Prefix = valeur;
            options = matlab.unittest.internal.lireOptions(varargin, ...
                {'IgnoringCase', 'IgnoringWhitespace'});
            for k = 1:2:numel(options)
                c.(options{k}) = options{k + 1};
            end
        end
    end
end
