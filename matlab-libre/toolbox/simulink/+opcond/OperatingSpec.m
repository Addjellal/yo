classdef OperatingSpec < handle
%OPCOND.OPERATINGSPEC Ce qu'on demande à un point de fonctionnement.
%   OPERSPEC le rend, FINDOP le prend. Ses propriétés :
%      Model            le nom du modèle
%      States           ce qu'on demande aux états, des OPCOND.STATESPEC
%      Inputs           aux entrées, des OPCOND.INPUTSPEC
%      Outputs          aux sorties, des OPCOND.OUTPUTSPEC
%      Time             l'instant où s'évalue ce qui dépend du temps
%      CustomConstrFcn  [CINEG,CEQ] = F(X,U,Y) : d'autres contraintes,
%                       CINEG <= 0 et CEQ = 0
%      CustomObjFcn     F(X,U,Y) : un coût à réduire
%      CustomMappingFcn [IX,IU,IY] = F(OPSPEC) : les états, les entrées et
%                       les sorties que ces deux fonctions reçoivent
%   Une fonction se donne par sa poignée ou son nom. C'est une poignée, que
%   COPY recopie et qu'UPDATE remet d'accord avec le modèle.
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x', 'InitialCondition', 3);
%      spec = operspec(m);
%      [spec.States.SteadyState]         % 1
%
%   Voir aussi OPERSPEC, FINDOP, ADDOUTPUTSPEC, INITOPSPEC.
    properties
        Model = ''
        States = []
        Inputs = []
        Outputs = []
        Time = 0
        CustomObjFcn = []
        CustomConstrFcn = []
        CustomMappingFcn = []
    end
    properties (Hidden)
        Modele = []     % le modèle lui-même, quand il a été donné par valeur
    end
    methods
        function o = OperatingSpec(modele, D, t)
            if nargin == 0
                return
            end
            o.Model = D.nom;
            o.Modele = modele;
            o.Time = t;
            o.States = opcond.matlibre_elements(@opcond.StateSpec, D.etats);
            o.Inputs = opcond.matlibre_elements(@opcond.InputSpec, D.entrees);
            o.Outputs = opcond.matlibre_elements(@(e) opcond.OutputSpec(e, true), D.sorties);
        end
        function set(o, varargin)
            opcond.matlibre_poser(o, varargin{:});
        end
        function n = copy(o)
            n = opcond.matlibre_copierPoint(o);
        end
        function update(o)
            opcond.matlibre_actualiser(o);
        end
        function disp(o)
            opcond.matlibre_montrer(o);
        end
    end
end
