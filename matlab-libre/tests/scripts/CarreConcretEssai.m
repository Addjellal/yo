classdef CarreConcretEssai < FormeAbstraiteEssai
%CARRECONCRETESSAI Une forme concrete : elle implemente tout ce que
%   FormeAbstraiteEssai declare abstrait, pour test_classes.
    properties
        Nom = 'carre'
        Cote = 2
    end
    methods
        function obj = CarreConcretEssai(cote)
            if nargin > 0
                obj.Cote = cote;
            end
        end
        function a = aire(obj)
            a = obj.Cote^2;
        end
        function [p, n] = mesures(obj, echelle)
            p = 4 * obj.Cote * echelle;
            n = 4;
        end
        function dessinerEssai(~)
        end
    end
end
