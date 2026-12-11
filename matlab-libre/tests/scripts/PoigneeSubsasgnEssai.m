classdef PoigneeSubsasgnEssai < handle
%POIGNEESUBSASGNESSAI Objet poignee qui definit subsasgn, pour les tests.
%   Range dans une propriete en lecture seule, il se modifie du dehors.
%
%   Exemple :
%      p = PoigneeSubsasgnEssai();
%      p(3) = 7;
%      p.Valeurs    % [0 0 7]
    properties
        Valeurs = []
    end
    methods
        function obj = subsasgn(obj, s, v)
            if strcmp(s(1).type, '()')
                obj.Valeurs(s(1).subs{:}) = v;
            else
                obj = builtin('subsasgn', obj, s, v);
            end
        end
    end
end
