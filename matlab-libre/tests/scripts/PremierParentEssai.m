classdef PremierParentEssai < handle & ParentArgumentEssai
%PREMIERPARENTESSAI Sans constructeur, handle declare en premier.
%   Les arguments vont au premier parent declare, handle, et non a
%   ParentArgumentEssai : PremierParentEssai(7) est refuse.
%
%   Exemple :
%      isempty(PremierParentEssai().V)    % 1
end
