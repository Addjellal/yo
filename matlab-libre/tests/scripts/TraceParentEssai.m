classdef TraceParentEssai < handle
%TRACEPARENTESSAI Constructeur sans argument qui laisse une trace.
%
%   Exemple :
%      TraceEnfantEssai(3).Trace    % {'parent'}
    properties
        Trace = {}
    end
    methods
        function obj = TraceParentEssai()
            obj.Trace{end + 1} = 'parent';
        end
    end
end
