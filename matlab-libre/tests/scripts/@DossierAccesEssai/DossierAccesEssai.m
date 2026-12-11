classdef DossierAccesEssai
%DOSSIERACCESESSAI Classe dont une methode est ecrite dans son propre fichier.
%   lireCache.m, dans le dossier @DossierAccesEssai, lit la propriete
%   privee Cache : c'est une methode de la classe a part entiere.
%
%   Exemple :
%      lireCache(DossierAccesEssai())    % 7
    properties (Access = private)
        Cache = 7
    end
end
