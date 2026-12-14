classdef ConcreteHorsListeEssai < AbstraiteListeEssai
%CONCRETEHORSLISTEESSAI Implemente m sans etre dans la liste : reste abstraite.
%
%   Exemple :
%      % ConcreteHorsListeEssai() est refuse.
    methods (Access = {?AmiListeEssai})
        function r = m(~)
            r = 1;
        end
    end
end
