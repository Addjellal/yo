classdef Parameter
%PARAMETER Paramètre d'un test de matlab.unittest.
%   La propriété Parameterization d'un matlab.unittest.Test est un tableau
%   de Parameter, un par paramètre du test : Property (la propriété
%   TestParameter, MethodSetupParameter ou ClassSetupParameter), Name (le
%   nom de la valeur, celui qu'on lit dans le nom du test) et Value (la
%   valeur, que la méthode reçoit).
%
%   Exemple :
%      p = matlab.unittest.parameters.Parameter('niveau', 'bas', 1);
%      p.Value    % 1
%
%   Voir aussi MATLAB.UNITTEST.TEST, MATLAB.UNITTEST.TESTSUITE.
    properties (SetAccess = private)
        Property = ''
        Name = ''
        Value = []
    end
    methods
        function p = Parameter(propriete, nom, valeur)
            if nargin == 0
                return;
            end
            p.Property = char(propriete);
            p.Name = char(nom);
            p.Value = valeur;
        end
    end
end
