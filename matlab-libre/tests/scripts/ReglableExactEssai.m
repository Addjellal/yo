classdef ReglableExactEssai < matlab.mixin.SetGetExactNames
% La même, au nom exact, et son propre affichage, pour test_get_set_objets.
    properties
        Number = 1
    end
    methods (Hidden)
        function getdisp(o)
            fprintf('numero %d\n', o.Number);
        end
        function setdisp(~)
            fprintf('Number se regle\n');
        end
        function set(o, varargin)
            set@matlab.mixin.SetGet(o, varargin{:});
        end
    end
end
