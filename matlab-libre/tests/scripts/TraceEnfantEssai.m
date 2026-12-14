classdef TraceEnfantEssai < TraceParentEssai
%TRACEENFANTESSAI Constructeur qui n'appelle pas celui de son parent.
%   MATLAB appelle alors le constructeur du parent sans argument.
%
%   Exemple :
%      TraceEnfantEssai(3).Trace    % {'parent'}
    properties
        Y = 0
    end
    methods
        function obj = TraceEnfantEssai(y)
            obj.Y = y;
        end
    end
end
