classdef DefautStatiqueEssai < handle
%DEFAUTSTATIQUEESSAI Valeurs par defaut tirees d'une methode statique privee.
%   « evaluated in the context of the class file » : la valeur par defaut
%   et la constante appellent une methode privee de leur classe.
%
%   Exemple :
%      DefautStatiqueEssai.K    % 7
    properties (Constant)
        K = DefautStatiqueEssai.configurer()
    end
    properties (SetAccess = private)
        Donnees = DefautStatiqueEssai.configurer()
    end
    methods (Static, Access = private)
        function v = configurer()
            v = 7;
        end
    end
end
