classdef Evenspacing
%EVENSPACING Des points de rupture régulièrement espacés.
%   E = SIMULINK.LOOKUPTABLE.EVENSPACING ; les points valent FirstPoint,
%   FirstPoint + Spacing, ..., autant que la table a d'éléments sur cette
%   dimension. Spacing est strictement positif ; les deux sont vides tant
%   qu'on ne les pose pas. Min et Max bornent les points, DataType est leur
%   type ; Unit, FirstPointName, SpacingName, TunableSizeName et
%   Description les décrivent.
%
%   Exemple :
%      e = Simulink.lookuptable.Evenspacing;
%      e.FirstPoint = -1;
%      e.Spacing = 0.5;
%
%   Voir aussi SIMULINK.LOOKUPTABLE, SIMULINK.LOOKUPTABLE.BREAKPOINT.
    properties
        FirstPoint = []
        Spacing = []
        DataType = 'auto'
        Min = []
        Max = []
        Unit = ''
        FirstPointName = 'BPFirstPoint1'
        SpacingName = 'auto'
        TunableSizeName = 'N'
        Description = ''
    end
    methods
        function e = set.Min(e, v)
            e.Min = matlibre_sl_parametre('borne', v, 'Min');
        end
        function e = set.Max(e, v)
            e.Max = matlibre_sl_parametre('borne', v, 'Max');
        end
        function e = set.FirstPoint(e, v)
            if ~isnumeric(v) || ~isscalar(v) || ~isreal(v) || ~isfinite(v)
                error('Simulink:Data:EvenSpacingInvalidValue', ...
                      'FirstPoint est un nombre reel fini.');
            end
            e.FirstPoint = v;
        end
        function e = set.Spacing(e, v)
            if ~isnumeric(v) || ~isscalar(v) || ~isreal(v) || ~isfinite(v) || v <= 0
                error('Simulink:Data:EvenSpacingInvalidValue', ...
                      'Spacing est un nombre reel fini, strictement positif.');
            end
            e.Spacing = v;
        end
    end
end
