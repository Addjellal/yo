classdef Breakpoint
%BREAKPOINT Les points de rupture d'une dimension d'une table.
%   B = SIMULINK.LOOKUPTABLE.BREAKPOINT ; B.Value porte les points de
%   rupture, strictement croissants, autant que la table a d'éléments sur
%   cette dimension. Min et Max les bornent, DataType est leur type,
%   Dimensions, leur taille, se lit ; Unit, FieldName et Description les
%   décrivent ; TunableSizeName nomme leur nombre dans le code généré.
%
%   Exemple :
%      b = Simulink.lookuptable.Breakpoint;
%      b.Value = [0 1 2 3];
%      numel(b.Value)                     % 4
%
%   Voir aussi SIMULINK.LOOKUPTABLE, SIMULINK.BREAKPOINT,
%   SIMULINK.LOOKUPTABLE.EVENSPACING.
    properties
        Value = []
        Min = []
        Max = []
        DataType = 'auto'
        Unit = ''
        FieldName = 'BP'
        Description = ''
        TunableSizeName = 'N'
    end
    properties (Dependent)
        Dimensions
    end
    methods
        function d = get.Dimensions(b)
            d = size(b.Value);
        end
        function b = set.Min(b, v)
            b.Min = matlibre_sl_parametre('borne', v, 'Min');
        end
        function b = set.Max(b, v)
            b.Max = matlibre_sl_parametre('borne', v, 'Max');
        end
        function b = set.Value(b, v)
            if ~(isnumeric(v) || islogical(v)) || ~isreal(v) || (~isempty(v) && ~isvector(v))
                error('Simulink:Data:BreakpointInvalidValue', ...
                      'Les points de rupture forment un vecteur de nombres reels.');
            end
            b.Value = v;
        end
    end
end
