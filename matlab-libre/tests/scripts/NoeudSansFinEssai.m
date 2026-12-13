classdef NoeudSansFinEssai < handle
%NOEUDSANSFINESSAI Constructeur qui se rappelle sans fin.
%   Pour test_classes : NoeudSansFinEssai(0) atteint la limite de
%   recursion par une erreur, non par un plantage.
%
%   Exemple :
%      % NoeudSansFinEssai(0)   % MATLAB:recursionLimit
    properties
        Suivant
    end
    methods
        function o = NoeudSansFinEssai(n)
            o.Suivant = NoeudSansFinEssai(n + 1);
        end
    end
end
