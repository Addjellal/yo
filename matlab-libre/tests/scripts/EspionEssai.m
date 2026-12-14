classdef EspionEssai < handle
%ESPIONESSAI Declare une privee du meme nom que celle de CoffreEssai, sans
%   en deriver : il n'a pas acces a celle du coffre.
%
%   Exemple :
%      % EspionEssai().lire(CoffreEssai()) est refuse.
    properties (Access = private)
        Secret = 'espion'
    end
    methods
        function r = lire(~, coffre)
            r = coffre.Secret;
        end
    end
end
