classdef DefautUniqueEssai
%DEFAUTUNIQUEESSAI Valeurs par defaut evaluees une fois par classe.
%   « MATLAB evaluates a default expression when the property value is
%   first needed », « The same default value is then used for all
%   instances of a class » : R tire au hasard une fois, M et H sont des
%   poignees partagees par tous les objets ; S, C et Z sont des valeurs,
%   que chaque objet modifie pour lui seul. P recoit une poignee neuve
%   dans le constructeur, a chaque objet.
%
%   Exemple :
%      DefautUniqueEssai().R == DefautUniqueEssai().R    % true
    properties
        R = rand
        M = containers.Map()
        H = CompteurDefautEssai
        S = struct('a', 1)
        C = {1, 2}
        Z = zeros(1, 3)
        P
    end
    methods
        function obj = DefautUniqueEssai()
            obj.P = CompteurDefautEssai;
        end
    end
end
