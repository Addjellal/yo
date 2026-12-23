classdef Matches < matlab.unittest.internal.ContrainteSimple
%MATCHES Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.Matches(E)) :
%   Le texte répond à l'expression rationnelle E.
%
%   Exemple :
%      c = matlab.unittest.constraints.Matches('^b');
%      c.satisfiedBy('bonjour')    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Expression
    end
    methods
        function c = Matches(valeur)
            c.Expression = valeur;
        end
    end
end
