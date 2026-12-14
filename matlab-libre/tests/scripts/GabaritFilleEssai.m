classdef GabaritFilleEssai < GabaritEssai
%GABARITFILLEESSAI Redefinit les etapes protegees de GabaritEssai.
%
%   Exemple :
%      GabaritFilleEssai().calculer()    % 20
    methods (Access = protected)
        function r = etape(~)
            r = 'fille';
        end
        function r = calcul(~, x)
            r = 10 * x;
        end
    end
end
