classdef ConstructeurAmiEssai
%CONSTRUCTEURAMIESSAI Constructeur reserve a PetiteFilleAmieEssai.
%   FilleIntermediaireEssai, qui l'appelle par obj@, n'est pas dans la
%   liste : elle est refusee, meme quand c'est PetiteFilleAmieEssai qu'on
%   construit.
%
%   Exemple :
%      % FilleIntermediaireEssai() est refuse.
    methods (Access = {?PetiteFilleAmieEssai})
        function obj = ConstructeurAmiEssai()
        end
    end
end
