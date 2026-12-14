classdef MethodeTableEssai
%METHODETABLEESSAI Classe dont une methode porte le nom d'une classe.
%   Pour test_classes : table(obj) appelle la methode table de l'objet,
%   non le constructeur de la classe table (« Function Precedence Order » :
%   les fonctions de l'objet passent avant).
%
%   Exemple :
%      table(MethodeTableEssai())    % 'methode'
    methods
        function r = table(~)
            r = 'methode';
        end
    end
end
