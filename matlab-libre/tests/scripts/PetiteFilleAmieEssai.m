classdef PetiteFilleAmieEssai < FilleIntermediaireEssai
%PETITEFILLEAMIEESSAI Nommee par la liste, mais ce n'est pas elle qui appelle.
%
%   Exemple :
%      % PetiteFilleAmieEssai() est refuse.
    methods
        function obj = PetiteFilleAmieEssai()
            obj@FilleIntermediaireEssai();
        end
    end
end
