classdef FilleDefautUniqueEssai < DefautUniqueEssai
%FILLEDEFAUTUNIQUEESSAI Sous-classe de DefautUniqueEssai.
%   Les valeurs par defaut heritees sont celles du parent, evaluees une
%   fois dans la classe qui les declare.
%
%   Exemple :
%      FilleDefautUniqueEssai().R == DefautUniqueEssai().R    % true
    properties
        Q = rand
    end
end
