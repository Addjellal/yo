classdef OutputSpec < handle
%OPCOND.OUTPUTSPEC Ce qu'on demande à une sortie, ou à un signal du modèle.
%   OPSPEC.OUTPUTS en porte un par bloc Outport du modèle, et un par signal
%   ajouté avec ADDOUTPUTSPEC :
%      Block              le chemin du bloc
%      PortNumber         le rang du port de sortie
%      y                  la valeur voulue, un vecteur de Ny éléments
%      Ny                 la largeur du signal, en lecture seule
%      Known              1 : la sortie doit valoir y ; 0 (défaut) : libre
%      Min, Max           ses bornes, -Inf et Inf
%      Period             -1 ; la recherche d'un régime périodique n'est
%                         pas faite
%      PeriodicTolerance  1e-4
%      Description        un texte libre
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x');
%      spec = addoutputspec(operspec(m), 'm/x', 1);
%      spec.Outputs(1).Ny                % 1
%
%   Voir aussi OPERSPEC, ADDOUTPUTSPEC, FINDOP.
    properties (SetAccess = protected)
        Ny = 0
    end
    properties (Hidden)
        Racine = false      % un Outport du modèle, non un signal ajouté
    end
    properties
        Block = ''
        PortNumber = 1
        y = []
        Known = false
        Min = -Inf
        Max = Inf
        Period = -1
        PeriodicTolerance = 1e-4
        Description = ''
    end
    methods
        function o = OutputSpec(e, racine)
            if nargin == 0
                return
            end
            o.Ny = numel(e.rangs);
            o.Racine = racine;
            o.Block = e.Block;
            o.PortNumber = e.PortNumber;
            o.y = zeros(o.Ny, 1);
            o.Known = false;
            o.Min = -Inf;
            o.Max = Inf;
        end
        function set.y(o, v)
            o.y = opcond.matlibre_valeurs(v, o.Ny, 'y');
        end
        function set.Known(o, v)
            o.Known = opcond.matlibre_valeurs(v, o.Ny, 'Known');
        end
        function set.Min(o, v)
            o.Min = opcond.matlibre_valeurs(v, o.Ny, 'Min');
        end
        function set.Max(o, v)
            o.Max = opcond.matlibre_valeurs(v, o.Ny, 'Max');
        end
        function set.Period(o, v)
            if ~isequal(double(v), -1)
                error('Simulink:Linearize:PeriodicUnsupported', ...
                      ['MatLibre does not search for periodic operating points: ' ...
                       'Period must be -1.']);
            end
            o.Period = v;
        end
        function set(o, varargin)
            opcond.matlibre_poser(o, varargin{:});
        end
        function n = copy(o)
            n = opcond.matlibre_copier(o);
        end
    end
end
