classdef OperatingPoint < handle
%OPCOND.OPERATINGPOINT Un point de fonctionnement d'un modèle.
%   OPERPOINT et FINDOP le rendent ; LINEARIZE le prend. Ses propriétés :
%      Model    le nom du modèle
%      States   les états, des OPCOND.STATEPOINT
%      Inputs   les entrées, des OPCOND.INPUTPOINT
%      Time     l'instant où s'évalue ce qui dépend du temps
%      Version  la version de l'objet
%   C'est une poignée : B = OP désigne le même point, B = COPY(OP) en fait
%   un autre. UPDATE(OP) le remet d'accord avec un modèle qui a changé, en
%   gardant les valeurs des états qui y sont encore.
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x', 'InitialCondition', 3);
%      op = operpoint(m);
%      autre = copy(op);
%      autre.States(1).x = 4;
%      op.States(1).x                    % 3
%
%   Voir aussi OPERPOINT, FINDOP, LINEARIZE, GETXU, SETXU, OPCOND.OPERATINGSPEC.
    properties
        Model = ''
        States = []
        Inputs = []
        Time = 0
    end
    properties (SetAccess = protected)
        Version = 1
    end
    properties (Hidden)
        Modele = []     % le modèle lui-même, quand il a été donné par valeur
    end
    methods
        function o = OperatingPoint(modele, D, t)
            if nargin == 0
                return
            end
            o.Model = D.nom;
            o.Modele = modele;
            o.Time = t;
            o.States = opcond.matlibre_elements(@opcond.StatePoint, D.etats);
            o.Inputs = opcond.matlibre_elements(@opcond.InputPoint, D.entrees);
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
