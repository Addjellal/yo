classdef PriveeBaseEssai < handle
%PRIVEEBASEESSAI Une propriete privee que la sous-classe redeclare.
%
%   Exemple :
%      PriveeFilleEssai().lireBase()    % sans erreur
    properties (Access = private)
        Cache = 'base'
    end
    methods
        function r = lireBase(obj)
            r = obj.Cache;
        end
    end
end
