classdef ParentListeEssai
%PARENTLISTEESSAI Une methode reservee a AmiListeEssai et a ses sous-classes.
%
%   Exemple :
%      EnfantListeEssai().appel()    % 2
    methods (Access = {?AmiListeEssai})
        function r = m(~)
            r = 1;
        end
    end
end
