classdef HeriteeEssai < BaseAideEssai
%HERITEEESSAI Classe de test : methode d'aide heritee, et une methode
%   publique nommee « qualifier », qui ne doit rien changer.
%
%   Exemple :
%      % r = runtests('HeriteeEssai');
    methods (Test)
        function negatif(testCase)
            testCase.verifierPositif(-1);
        end
    end
    methods
        function qualifier(~, varargin)
            error('essai:qualifier', 'Cette methode ne doit pas etre appelee.');
        end
    end
end
