classdef PetitEnfantAppelEssai < EnfantAppelEssai
%PETITENFANTAPPELESSAI Deux niveaux au-dessus.
%
%   Exemple :
%      PetitEnfantAppelEssai().aire(2)    % 50
    methods
        function r = aire(obj, x)
            r = 10 * aire@EnfantAppelEssai(obj, x);
        end
        function r = plusieurs(obj)
            r = plusieurs@ChampsEssaiAbsent(obj);
        end
    end
end
