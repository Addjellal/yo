classdef EnfantListeEssai < ParentListeEssai & AmiListeEssai
%ENFANTLISTEESSAI Redefinit m : AmiListeEssai est l'une de ses superclasses.
%
%   Exemple :
%      EnfantListeEssai().appel()    % 2
    methods (Access = {?AmiListeEssai})
        function r = m(~)
            r = 2;
        end
    end
    methods
        function r = appel(obj)
            r = obj.m();
        end
    end
end
