classdef IsSubstringOf < matlab.unittest.internal.ContrainteSimple
%ISSUBSTRINGOF Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsSubstringOf(T, options...)) :
%   Le texte est une partie de T.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsSubstringOf('bonjour');
%      c.satisfiedBy('jour')    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Superstring
        IgnoringCase = false
        IgnoringWhitespace = false
    end
    methods
        function c = IsSubstringOf(valeur, varargin)
            c.Superstring = valeur;
            options = matlab.unittest.internal.lireOptions(varargin, ...
                {'IgnoringCase', 'IgnoringWhitespace'});
            for k = 1:2:numel(options)
                c.(options{k}) = options{k + 1};
            end
        end
    end
end
