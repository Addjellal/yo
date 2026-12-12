classdef PointEssai
%POINTESSAI Classe de paquet, pour les tests de methods.
%
%   Exemple :
%      methods('essaipk.PointEssai')    % {'PointEssai'; 'lecteur'; 'norme'}
    properties
        X = 1
    end
    properties (Access = private)
        Secret = 0
    end
    methods
        function obj = PointEssai(x)
            if nargin
                obj.X = x;
                obj.Secret = x;
            end
        end
        function f = lecteur(obj)
            f = @() obj.Secret;
        end
        function r = norme(obj)
            r = abs(obj.X);
        end
    end
end
