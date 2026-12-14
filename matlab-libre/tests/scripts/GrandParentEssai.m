classdef GrandParentEssai < handle
%GRANDPARENTESSAI Constructeur a un argument facultatif.
%
%   Exemple :
%      EnfantRelaisEssai(5).X    % 5
    properties
        X = 0
    end
    methods
        function obj = GrandParentEssai(x)
            if nargin > 0
                obj.X = x;
            end
        end
    end
end
