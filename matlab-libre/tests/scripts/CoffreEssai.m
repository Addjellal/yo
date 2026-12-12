classdef CoffreEssai < handle
%COFFREESSAI Une propriete privee, pour les tests d'acces.
%
%   Exemple :
%      % EspionEssai().lire(CoffreEssai()) est refuse.
    properties (Access = private)
        Secret = 'code'
    end
end
