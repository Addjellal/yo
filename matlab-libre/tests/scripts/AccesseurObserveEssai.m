classdef AccesseurObserveEssai < BasculeEssai
%ACCESSEUROBSERVEESSAI Proprietes observables qui ont un accesseur.
%   Pour test_classes (E4) : set.Niveau ecrit obj.Niveau, get.Mesure lit
%   obj.Mesure ; les evenements de propriete ne partent qu'une fois.
%
%   Exemple :
%      a = AccesseurObserveEssai();
%      a.Niveau = 3;
%      a.Niveau    % 3
    properties (SetObservable)
        Niveau = 0
    end
    properties (GetObservable)
        Mesure = 1
    end
    methods
        function set.Niveau(obj, v)
            obj.Niveau = v;
        end
        function v = get.Mesure(obj)
            v = obj.Mesure;
        end
    end
end
