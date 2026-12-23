classdef IsEqualTo < matlab.unittest.internal.ContrainteSimple
%ISEQUALTO Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsEqualTo(E, options...)) :
%   La valeur vaut E : même classe, même taille, mêmes valeurs,
%   NaN égaux entre eux. Within= prend une AbsoluteTolerance ou une
%   RelativeTolerance ; IgnoringCase= et IgnoringWhitespace= valent pour
%   les textes, IgnoringFields= pour les champs des structures.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsEqualTo(5);
%      c.satisfiedBy(5)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Expected
        IgnoringCase = false
        IgnoringWhitespace = false
        IgnoringFields = {}
        Within = []
    end
    methods
        function c = IsEqualTo(valeur, varargin)
            c.Expected = valeur;
            options = matlab.unittest.internal.lireOptions(varargin, ...
                {'IgnoringCase', 'IgnoringWhitespace', 'IgnoringFields', 'Within'});
            for k = 1:2:numel(options)
                c.(options{k}) = options{k + 1};
            end
        end
    end
end
