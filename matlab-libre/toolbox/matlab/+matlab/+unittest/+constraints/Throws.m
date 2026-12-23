classdef Throws < matlab.unittest.internal.ContrainteSeule
%THROWS Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.Throws(E, options...)) :
%   La fonction lève l'erreur E, un identifiant ou une métaclasse
%   (?MException). WhenNargoutIs= dit combien de sorties demander ;
%   CausedBy=, les causes que l'erreur doit porter (addCause), par leurs
%   identifiants ou leurs métaclasses ; RespectingSet=true n'en admet pas
%   d'autre.
%
%   Exemple :
%      c = matlab.unittest.constraints.Throws('a:b');
%      c.satisfiedBy(@() error('a:b', 'x'))    % 1
%      e = addCause(MException('a:b', 'x'), MException('c:d', 'y'));
%      c = matlab.unittest.constraints.Throws('a:b', CausedBy="c:d");
%      c.satisfiedBy(@() throw(e))             % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        ExpectedException
        Nargout = 0
        RequiredCauses = {}
        RespectSet = false
    end
    methods
        function c = Throws(valeur, varargin)
            c.ExpectedException = valeur;
            options = matlab.unittest.internal.lireOptions(varargin, ...
                {'WhenNargoutIs', 'CausedBy', 'RespectingSet'});
            for k = 1:2:numel(options)
                switch options{k}
                    case 'WhenNargoutIs'
                        c.Nargout = options{k + 1};
                    case 'CausedBy'
                        c.RequiredCauses = options{k + 1};
                        if ~isstruct(c.RequiredCauses)
                            c.RequiredCauses = reshape(cellstr(c.RequiredCauses), 1, []);
                        end
                    case 'RespectingSet'
                        c.RespectSet = logical(options{k + 1});
                end
            end
        end
    end
end
