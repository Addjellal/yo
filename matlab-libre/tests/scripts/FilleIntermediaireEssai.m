classdef FilleIntermediaireEssai < ConstructeurAmiEssai
%FILLEINTERMEDIAIREESSAI Appelle le constructeur reserve de son parent.
%
%   Exemple :
%      % FilleIntermediaireEssai() est refuse.
    methods
        function obj = FilleIntermediaireEssai()
            obj@ConstructeurAmiEssai();
        end
    end
end
