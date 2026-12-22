classdef StateSpec < opcond.StatePoint
%OPCOND.STATESPEC Ce qu'on demande à l'état d'un bloc.
%   OPSPEC.STATES porte, pour chaque état, les champs d'OPCOND.STATEPOINT et :
%      Known         1 : l'état garde la valeur x ; 0 (défaut) : FINDOP la
%                    cherche, x n'étant que le point de départ
%      SteadyState   1 (défaut) : à l'équilibre, sa dérivée est nulle — ou
%                    x(k+1) = x(k) pour un état discret
%      Min, Max      ses bornes, -Inf et Inf ; un intégrateur borné donne
%                    les siennes
%      dxMin, dxMax  les bornes de sa dérivée, quand SteadyState vaut 0
%   Chacun compte un élément par état ; un seul vaut pour tous.
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x');
%      spec = operspec(m);
%      spec.States(1).Known = 1;
%      spec.States(1).Known              % 1
%
%   Voir aussi OPERSPEC, FINDOP, OPCOND.STATEPOINT.
    properties
        Known = false
        SteadyState = true
        Min = -Inf
        Max = Inf
        dxMin = -Inf
        dxMax = Inf
    end
    methods
        function o = StateSpec(e)
            if nargin == 0
                e = opcond.StatePoint();
            end
            o@opcond.StatePoint(e);
            o.Known = false;
            o.SteadyState = true;
            o.dxMin = -Inf;
            o.dxMax = Inf;
            if isstruct(e)
                o.Min = e.min;
                o.Max = e.max;
            end
        end
        function set.Known(o, v)
            o.Known = opcond.matlibre_valeurs(v, o.Nx, 'Known');
        end
        function set.SteadyState(o, v)
            o.SteadyState = opcond.matlibre_valeurs(v, o.Nx, 'SteadyState');
        end
        function set.Min(o, v)
            o.Min = opcond.matlibre_valeurs(v, o.Nx, 'Min');
        end
        function set.Max(o, v)
            o.Max = opcond.matlibre_valeurs(v, o.Nx, 'Max');
        end
        function set.dxMin(o, v)
            o.dxMin = opcond.matlibre_valeurs(v, o.Nx, 'dxMin');
        end
        function set.dxMax(o, v)
            o.dxMax = opcond.matlibre_valeurs(v, o.Nx, 'dxMax');
        end
    end
end
