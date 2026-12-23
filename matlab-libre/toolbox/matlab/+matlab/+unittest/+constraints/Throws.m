classdef Throws < matlab.unittest.internal.ContrainteSeule
%THROWS Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.Throws(E, options...)) :
%   La fonction lève l'erreur E, un identifiant ou une métaclasse
%   (?MException). WhenNargoutIs= dit combien de sorties demander.
%
%   Exemple :
%      c = matlab.unittest.constraints.Throws('a:b');
%      c.satisfiedBy(@() error('a:b', 'x'))    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        ExpectedException
        WhenNargoutIs = 0
    end
    methods
        function c = Throws(valeur, varargin)
            c.ExpectedException = valeur;
            options = matlab.unittest.internal.lireOptions(varargin, ...
                {'WhenNargoutIs'});
            for k = 1:2:numel(options)
                c.(options{k}) = options{k + 1};
            end
        end
    end
end
