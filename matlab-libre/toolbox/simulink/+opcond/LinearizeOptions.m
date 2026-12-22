classdef LinearizeOptions
%OPCOND.LINEARIZEOPTIONS Les réglages de LINEARIZE, que rend LINEARIZEOPTIONS.
%   Les propriétés sont celles que décrit LINEARIZEOPTIONS.
%
%   Exemple :
%      o = linearizeOptions;
%      o.StoreOffsets = 'struct';
%      o.StoreOffsets                    % 'struct'
%
%   Voir aussi LINEARIZEOPTIONS, LINEARIZE.
    properties
        LinearizationAlgorithm = 'blockbyblock'
        SampleTime = -1
        UseFullBlockNameLabels = 'off'
        UseBusSignalLabels = 'off'
        StoreOffsets = 'none'
        BlockReduction = 'on'
        BatchConsistency = 'off'
        IgnoreDiscreteStates = 'off'
        UseExactDelayModel = 'off'
        AreParamsTunable = 'on'
        StoreAdvisor = 'off'
        NumericalPertRel = 1e-5
        NumericalXPert = []
        NumericalUPert = []
        RateConversionOptions = struct('Method', 'zoh', 'DelayModeling', 'state', ...
                                       'PrewarpFrequency', 0, 'ThiranOrder', 0)
    end
    methods
        function o = set.LinearizationAlgorithm(o, v)
            o.LinearizationAlgorithm = parmi(v, 'LinearizationAlgorithm', ...
                {'blockbyblock', 'numericalpert', 'numericalpert2'}, {});
        end
        function o = set.SampleTime(o, v)
            if ~(isnumeric(v) && isscalar(v) && isreal(v) && isfinite(v) && (v >= 0 || v == -1))
                error('Simulink:Linearize:InvalidOption', ...
                      'SampleTime must be -1, 0, or a positive number.');
            end
            o.SampleTime = double(v);
        end
        function o = set.UseFullBlockNameLabels(o, v)
            o.UseFullBlockNameLabels = bascule(v, 'UseFullBlockNameLabels', '');
        end
        function o = set.UseBusSignalLabels(o, v)
            o.UseBusSignalLabels = bascule(v, 'UseBusSignalLabels', 'on');
        end
        function o = set.StoreOffsets(o, v)
            % 'off' et 'on' sont les valeurs d'avant R2025a
            if (islogical(v) || isnumeric(v)) && isscalar(v)
                v = bascule(v, 'StoreOffsets', '');
            end
            v = lower(char(v));
            if any(strcmp(v, {'off', 'on'}))
                v = strrep(strrep(v, 'on', 'struct'), 'off', 'none');
            end
            o.StoreOffsets = parmi(v, 'StoreOffsets', {'none', 'struct', 'system'}, {'system'});
        end
        function o = set.BlockReduction(o, v)
            o.BlockReduction = bascule(v, 'BlockReduction', '');
        end
        function o = set.BatchConsistency(o, v)
            o.BatchConsistency = bascule(v, 'BatchConsistency', 'on');
        end
        function o = set.IgnoreDiscreteStates(o, v)
            o.IgnoreDiscreteStates = bascule(v, 'IgnoreDiscreteStates', '');
        end
        function o = set.UseExactDelayModel(o, v)
            o.UseExactDelayModel = bascule(v, 'UseExactDelayModel', 'on');
        end
        function o = set.AreParamsTunable(o, v)
            o.AreParamsTunable = bascule(v, 'AreParamsTunable', '');
        end
        function o = set.StoreAdvisor(o, v)
            o.StoreAdvisor = bascule(v, 'StoreAdvisor', 'on');
        end
        function o = set.NumericalPertRel(o, v)
            if ~(isnumeric(v) && isscalar(v) && isreal(v) && v > 0 && isfinite(v))
                error('Simulink:Linearize:InvalidOption', ...
                      'NumericalPertRel must be a positive number.');
            end
            o.NumericalPertRel = double(v);
        end
        function o = set.NumericalXPert(o, v)
            o.NumericalXPert = vide(v, 'NumericalXPert');
        end
        function o = set.NumericalUPert(o, v)
            o.NumericalUPert = vide(v, 'NumericalUPert');
        end
        function o = set.RateConversionOptions(o, v)
            if ~isstruct(v) || ~all(isfield(v, {'Method', 'PrewarpFrequency'}))
                error('Simulink:Linearize:InvalidOption', ...
                      ['RateConversionOptions must be a structure with fields Method and ' ...
                       'PrewarpFrequency.']);
            end
            v.Method = parmi(v.Method, 'RateConversionOptions.Method', ...
                {'zoh', 'tustin', 'prewarp', 'upsampling_zoh', 'upsampling_tustin', ...
                 'upsampling_prewarp'}, ...
                {'upsampling_zoh', 'upsampling_tustin', 'upsampling_prewarp'});
            o.RateConversionOptions = v;
        end
    end
end

function v = parmi(v, nom, choix, absents)
    v = lower(char(v));
    if any(strcmp(v, absents))
        error('Simulink:Linearize:UnsupportedOption', ...
              'MatLibre does not support %s = ''%s''.', nom, v);
    end
    if ~any(strcmp(v, choix))
        error('Simulink:Linearize:InvalidOption', '%s must be one of: %s.', nom, ...
              strjoin(setdiff(choix, absents, 'stable'), ', '));
    end
end

function v = bascule(v, nom, absent)
    if (islogical(v) || isnumeric(v)) && isscalar(v)
        noms = {'off', 'on'};
        v = noms{1 + (v ~= 0)};
    end
    v = parmi(v, nom, {'on', 'off'}, {absent});
end

function v = vide(v, nom)
    if ~isempty(v)
        error('Simulink:Linearize:UnsupportedOption', ...
              'MatLibre does not support %s: NumericalPertRel applies to all.', nom);
    end
end
