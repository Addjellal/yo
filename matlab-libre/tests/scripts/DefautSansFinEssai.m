classdef DefautSansFinEssai
%DEFAUTSANSFINESSAI Valeur par defaut qui construit sa propre classe.
%   Pour test_classes : sans constructeur, DefautSansFinEssai() atteint la
%   limite de recursion par une erreur, non par un plantage.
%
%   Exemple :
%      % DefautSansFinEssai()   % MATLAB:recursionLimit
    properties
        X = DefautSansFinEssai()
    end
end
