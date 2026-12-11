classdef BasculeEssai < handle
%BASCULEESSAI Une classe poignee a evenement et a propriete observable,
%   pour test_classes (E4).
    events
        Change
    end
    properties (SetObservable)
        Etat = false
    end
    properties (GetObservable)
        Lue = 0
    end
    properties
        Libre = 0
    end
    methods
        function basculer(obj)
            obj.Etat = ~obj.Etat;
            notify(obj, 'Change');
        end
    end
end
