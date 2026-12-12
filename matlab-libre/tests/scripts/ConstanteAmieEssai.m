classdef ConstanteAmieEssai
%CONSTANTEAMIEESSAI Constante lisible de la seule classe DeriveAmieEssai.
%
%   Exemple :
%      DeriveAmieEssai().x    % 5
    properties (Constant, GetAccess = {?DeriveAmieEssai})
        K = 5
    end
end
