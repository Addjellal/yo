classdef TapisEssai < matlab.unittest.TestCase
%TAPISESSAI Tests a parametres, pour test_unittest.
%   Les noms de valeurs, les combinaisons sequential et pairwise, et une
%   methode sans valeur.
%
%   Exemple :
%      % runtests('TapisEssai')
%
%   Voir aussi RUNTESTS.
    properties (TestParameter)
        type = {'single', 'double', 'uint16'}
        niveau = struct('bas', 2, 'moyen', 4)
        cote = struct('petit', 9, 'grand', 81)
        divers = {0, int16(1), single(zeros(1, 4)), magic(3), @false, @() 1, true, 'a', 'a'}
        rien = {}
    end
    methods (Test)
        function classe(tc, type, niveau)
            tc.verifyClass(zeros(niveau, type), type);
        end
        function noms(tc, divers)
            tc.verifyNotEmpty(divers);
        end
        function vide(tc, rien) %#ok<INUSD>
            tc.verifyFail('ne tourne jamais');
        end
    end
    methods (Test, ParameterCombination = 'sequential')
        function carre(tc, niveau, cote)
            tc.verifyEqual(3^niveau, cote);
        end
    end
    methods (Test, ParameterCombination = 'pairwise')
        function paires(tc, type, niveau, cote)
            tc.log(1, sprintf('%s %d %d', type, niveau, cote));
        end
    end
end
