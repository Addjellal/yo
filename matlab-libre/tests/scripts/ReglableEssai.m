classdef ReglableEssai < matlab.mixin.SetGet
% Une classe réglable par SET et GET, pour test_get_set_objets.
    properties
        Verbosity = 1
        Marker = 'o'
        Base = 2
    end
    properties (PartialMatchPriority = 2)
        Version = 3
        BaseLine = 4
    end
    properties (SetAccess = protected)
        Units = 'points'
    end
    properties (Hidden)
        Secret = 5
    end
    properties (Dependent)
        Double
    end
    methods
        function o = ReglableEssai(v)
            if nargin
                o.Verbosity = v;
            end
        end
        function v = get.Double(o)
            v = 2 * o.Verbosity;
        end
        function set.Marker(o, v)
            if ~ismember(v, {'o', 'x', '*'})
                error('essai:marque', 'Invalid marker');
            end
            o.Marker = v;
        end
    end
end
