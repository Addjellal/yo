classdef TrimOptions
%OPCOND.TRIMOPTIONS Les réglages de FINDOP, que rend FINDOPOPTIONS.
%   Les propriétés sont celles que décrit FINDOPOPTIONS.
%
%   Exemple :
%      o = findopOptions;
%      o.DisplayReport = 'off';
%      o.DisplayReport                   % 'off'
%
%   Voir aussi FINDOPOPTIONS, FINDOP.
    properties
        OptimizerType = 'graddescent-elim'
        OptimizationOptions = []
        DisplayReport = 'on'
        AreParamsTunable = true
        ConstraintType = struct('dx', 'hard', 'x', 'hard', 'y', 'hard')
    end
    methods
        function o = set.OptimizerType(o, v)
            choix = {'graddescent-elim', 'graddescent', 'graddescent-proj', 'lsqnonlin', ...
                     'lsqnonlin-proj', 'simplex'};
            v = strrep(lower(char(v)), '_', '-');
            if ~any(strcmp(choix, v))
                error('Simulink:Linearize:InvalidOption', ...
                      'OptimizerType must be one of: %s.', strjoin(choix, ', '));
            end
            o.OptimizerType = v;
        end
        function o = set.DisplayReport(o, v)
            if (islogical(v) || isnumeric(v)) && isscalar(v)
                noms = {'off', 'on'};
                v = noms{1 + (v ~= 0)};
            end
            v = lower(char(v));
            if ~any(strcmp(v, {'on', 'off', 'iter'}))
                error('Simulink:Linearize:InvalidOption', ...
                      'DisplayReport must be ''on'', ''off'', or ''iter''.');
            end
            o.DisplayReport = v;
        end
        function o = set.OptimizationOptions(o, v)
            if ~(isempty(v) || isstruct(v) || isobject(v))
                error('Simulink:Linearize:InvalidOption', ...
                      'OptimizationOptions must be a structure returned by OPTIMSET.');
            end
            o.OptimizationOptions = v;
        end
        function o = set.ConstraintType(o, v)
            if ~isstruct(v) || ~all(isfield(v, {'dx', 'x', 'y'}))
                error('Simulink:Linearize:InvalidOption', ...
                      'ConstraintType must be a structure with fields dx, x, and y.');
            end
            o.ConstraintType = v;
        end
    end
end
