classdef ParentArgumentEssai < handle
%PARENTARGUMENTESSAI Parent dont le constructeur prend un argument facultatif.
%
%   Exemple :
%      ParentArgumentEssai(7).V    % 7
    properties
        V
    end
    methods
        function o = ParentArgumentEssai(v)
            if nargin > 0
                o.V = v;
            end
        end
    end
end
