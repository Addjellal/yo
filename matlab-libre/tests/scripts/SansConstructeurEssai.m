classdef SansConstructeurEssai < handle
%SANSCONSTRUCTEURESSAI Classe poignee sans constructeur.
%   Son constructeur par defaut passe ses arguments a handle, qui n'en
%   prend aucun : SansConstructeurEssai(1, 2) est refuse.
%
%   Exemple :
%      SansConstructeurEssai().A    % 1
    properties
        A = 1
    end
end
