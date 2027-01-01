classdef Line < matlibre_sl_vue
%SIMULINK.LINE Une ligne d'un modèle de la session, comme objet.
%   O = GET_PARAM(H,'Object') le rend, H étant la poignée d'une ligne :
%   celle que rend ADD_LINE, ou l'une des LineHandles d'un bloc. O.Param lit
%   un réglage de la ligne, O.Param = V le pose. O.getParent() est l'objet
%   du système où elle passe. Voir SIMULINK.BLOCK.
%
%   Exemple :
%      new_system('ligneObjet');
%      add_block('built-in/Constant', 'ligneObjet/c');
%      add_block('built-in/Gain', 'ligneObjet/g');
%      o = get_param(add_line('ligneObjet', 'c/1', 'g/1'), 'Object');
%      o.Name = 'vitesse';
%      getfullname(o.SrcBlockHandle)          % 'ligneObjet/c'
%      close_system('ligneObjet', 0);
%
%   Voir aussi GET_PARAM, ADD_LINE, SIMULINK.BLOCK, SIMULINK.PORT.
    methods
        function o = Line(varargin)
            o@matlibre_sl_vue(varargin{:});
        end
    end
end
