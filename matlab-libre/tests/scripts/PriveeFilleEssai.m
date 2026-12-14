classdef PriveeFilleEssai < PriveeBaseEssai
%PRIVEEFILLEESSAI Redeclare la propriete privee Cache de PriveeBaseEssai.
%
%   Exemple :
%      PriveeFilleEssai().lireFille()    % 'fille'
    properties (Access = private)
        Cache = 'fille'
    end
    methods
        function r = lireFille(obj)
            r = obj.Cache;
        end
    end
end
