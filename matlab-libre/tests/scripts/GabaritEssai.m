classdef GabaritEssai < handle
%GABARITESSAI Methode gabarit : la superclasse appelle des etapes protegees.
%   Pour les tests : executer appelle etape, que la sous-classe redefinit,
%   et calculer appelle calcul, abstraite et protegee.
%
%   Exemple :
%      GabaritFilleEssai().executer()    % 'fille'
    methods
        function r = executer(obj)
            r = obj.etape();
        end
        function r = calculer(obj)
            r = obj.calcul(2);
        end
    end
    methods (Access = protected)
        function r = etape(~)
            r = 'base';
        end
    end
    methods (Abstract, Access = protected)
        r = calcul(obj, x)
    end
end
