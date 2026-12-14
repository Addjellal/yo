classdef (Abstract) AbstraiteListeEssai
%ABSTRAITELISTEESSAI Methode abstraite que seule une amie peut implementer.
%
%   Exemple :
%      % ConcreteHorsListeEssai() est refuse : elle reste abstraite.
    methods (Abstract, Access = {?AmiListeEssai})
        r = m(obj)
    end
end
