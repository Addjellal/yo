classdef StatePoint < handle
%OPCOND.STATEPOINT L'état d'un bloc, dans un point de fonctionnement.
%   OP.STATES porte un OPCOND.STATEPOINT par état nommé du modèle :
%      Block              le chemin du bloc
%      StateName          le nom de l'état, vide si le bloc n'en donne pas
%      x                  sa valeur, un vecteur de Nx éléments
%      Nx                 le nombre d'états, en lecture seule
%      Ts                 [période décalage] ; [0 0] pour un état continu
%      SampleType         'CSTATE' (continu) ou 'DSTATE' (discret)
%      inReferencedModel  1 dans un modèle référencé, 0 sinon
%      Description        un texte libre
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x', 'InitialCondition', 3);
%      op = operpoint(m);
%      op.States(1).x = 5;
%      getxu(op)                         % 5
%
%   Voir aussi OPERPOINT, FINDOP, OPCOND.STATESPEC.
    properties (SetAccess = protected)
        Nx = 0
    end
    properties
        Block = ''
        StateName = ''
        x = []
        Ts = [0 0]
        SampleType = 'CSTATE'
        inReferencedModel = 0
        Description = ''
    end
    methods
        function o = StatePoint(e)
            if nargin == 0
                return
            end
            % E : un élément de MATLIBRE_SL_FONCTIONNEMENT('decrire'), ou un
            % état dont celui-ci reprend les valeurs
            if isstruct(e)
                o.Nx = numel(e.rangs);
                o.x = e.valeur;
            else
                o.Nx = e.Nx;
                o.x = e.x;
                o.inReferencedModel = e.inReferencedModel;
                o.Description = e.Description;
            end
            o.Block = e.Block;
            o.StateName = e.StateName;
            o.Ts = e.Ts;
            o.SampleType = e.SampleType;
        end
        function set.x(o, v)
            o.x = opcond.matlibre_valeurs(v, o.Nx, 'x');
        end
        function set(o, varargin)
            opcond.matlibre_poser(o, varargin{:});
        end
        function n = copy(o)
            n = opcond.matlibre_copier(o);
        end
    end
end
