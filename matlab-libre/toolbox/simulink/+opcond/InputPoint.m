classdef InputPoint < handle
%OPCOND.INPUTPOINT La valeur d'une entrée, dans un point de fonctionnement.
%   OP.INPUTS porte un OPCOND.INPUTPOINT par bloc Inport du modèle :
%      Block           le chemin du bloc
%      u               sa valeur, un vecteur de Nu éléments
%      Nu              la largeur du port, en lecture seule
%      PortDimensions  les dimensions de son signal
%      Description     un texte libre
%
%   Exemple :
%      m = add_block(new_system('m'), 'inport', 'u');
%      op = operpoint(m);
%      op.Inputs(1).u = 2;
%      [~, u] = getxu(op)                % 2
%
%   Voir aussi OPERPOINT, FINDOP, OPCOND.INPUTSPEC.
    properties (SetAccess = protected)
        Nu = 0
    end
    properties
        Block = ''
        PortDimensions = 1
        u = []
        Description = ''
    end
    methods
        function o = InputPoint(e)
            if nargin == 0
                return
            end
            if isstruct(e)
                o.Nu = numel(e.rangs);
                o.u = zeros(o.Nu, 1);
            else
                o.Nu = e.Nu;
                o.u = e.u;
                o.Description = e.Description;
            end
            o.Block = e.Block;
            o.PortDimensions = e.PortDimensions;
        end
        function set.u(o, v)
            o.u = opcond.matlibre_valeurs(v, o.Nu, 'u');
        end
        function set(o, varargin)
            opcond.matlibre_poser(o, varargin{:});
        end
        function n = copy(o)
            n = opcond.matlibre_copier(o);
        end
    end
end
