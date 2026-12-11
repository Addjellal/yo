classdef PointEssai
%POINTESSAI Classe de paquet, pour les tests de methods.
%
%   Exemple :
%      methods('essaipk.PointEssai')    % {'PointEssai'; 'norme'}
    properties
        X = 1
    end
    methods
        function obj = PointEssai(x)
            if nargin
                obj.X = x;
            end
        end
        function r = norme(obj)
            r = abs(obj.X);
        end
    end
end
