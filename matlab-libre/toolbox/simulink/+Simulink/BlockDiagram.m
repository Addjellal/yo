classdef BlockDiagram < matlibre_sl_vue
%SIMULINK.BLOCKDIAGRAM Un modèle de la session, comme objet.
%   O = GET_PARAM(MODELE,'Object') le rend. O.Param lit un réglage du
%   modèle, comme GET_PARAM ; O.Param = V le pose, comme SET_PARAM.
%   O.getFullName() rend son nom, O.getChildren() les objets de ses blocs,
%   en colonne ; O.getParent() est vide. Voir SIMULINK.BLOCK.
%
%   Les fonctions SIMULINK.BLOCKDIAGRAM.* — createSubsystem,
%   deleteContents... — portent le même nom mais sont à part.
%
%   Exemple :
%      new_system('modeleObjet');
%      add_block('built-in/Gain', 'modeleObjet/g');
%      o = get_param('modeleObjet', 'Object');
%      o.StopTime = '3';
%      get_param('modeleObjet', 'StopTime')   % '3'
%      fils = o.getChildren();
%      fils(1).Name                           % 'g'
%      close_system('modeleObjet', 0);
%
%   Voir aussi GET_PARAM, SET_PARAM, SIMULINK.BLOCK, FIND_SYSTEM.
    methods
        function o = BlockDiagram(varargin)
            o@matlibre_sl_vue(varargin{:});
        end
    end
end
