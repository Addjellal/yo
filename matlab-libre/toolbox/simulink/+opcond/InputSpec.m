classdef InputSpec < opcond.InputPoint
%OPCOND.INPUTSPEC Ce qu'on demande à une entrée du modèle.
%   OPSPEC.INPUTS porte, pour chaque bloc Inport, les champs
%   d'OPCOND.INPUTPOINT et :
%      Known     1 : l'entrée garde la valeur u ; 0 (défaut) : FINDOP la
%                cherche, u n'étant que le point de départ
%      Min, Max  ses bornes, -Inf et Inf
%
%   Exemple :
%      m = add_block(new_system('m'), 'inport', 'u');
%      spec = operspec(m);
%      spec.Inputs(1).Min = 0;
%      spec.Inputs(1).Min                % 0
%
%   Voir aussi OPERSPEC, FINDOP, OPCOND.INPUTPOINT.
    properties
        Known = false
        Min = -Inf
        Max = Inf
    end
    methods
        function o = InputSpec(e)
            if nargin == 0
                e = opcond.InputPoint();
            end
            o@opcond.InputPoint(e);
            o.Known = false;
            o.Min = -Inf;
            o.Max = Inf;
        end
        function set.Known(o, v)
            o.Known = opcond.matlibre_valeurs(v, o.Nu, 'Known');
        end
        function set.Min(o, v)
            o.Min = opcond.matlibre_valeurs(v, o.Nu, 'Min');
        end
        function set.Max(o, v)
            o.Max = opcond.matlibre_valeurs(v, o.Nu, 'Max');
        end
    end
end
