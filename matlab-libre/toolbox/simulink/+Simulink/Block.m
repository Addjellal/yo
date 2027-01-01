classdef Block < matlibre_sl_vue
%SIMULINK.BLOCK Un bloc d'un modèle de la session, comme objet.
%   O = GET_PARAM(BLOC,'Object') le rend. O.Param lit un paramètre du bloc
%   ou l'un de ses réglages, comme GET_PARAM ; O.Param = V le pose, comme
%   SET_PARAM ; GET(O,'Param') et SET(O,'Param',V) font de même. O.Handle
%   est sa poignée. L'objet suit son bloc qu'on renomme, et deux objets du
%   même bloc sont égaux.
%
%   O.getFullName() rend son chemin complet, O.getParent() l'objet du
%   système qui le contient, O.getChildren() les objets des blocs d'un
%   sous-système, en colonne, et [] pour un autre bloc.
%
%   MathWorks ne documente pas cette classe : elle nomme le paramètre
%   Object, et l'objet se manie ici comme celui d'une annotation.
%
%   Exemple :
%      new_system('blocObjet');
%      add_block('built-in/Gain', 'blocObjet/g', 'Gain', '2');
%      o = get_param('blocObjet/g', 'Object');
%      o.Gain                             % '2'
%      o.Gain = '5';
%      get_param('blocObjet/g', 'Gain')   % '5'
%      o.getFullName()                    % 'blocObjet/g'
%      close_system('blocObjet', 0);
%
%   Voir aussi GET_PARAM, SET_PARAM, SIMULINK.BLOCKDIAGRAM, SIMULINK.PORT, SIMULINK.LINE.
    methods
        function o = Block(varargin)
            o@matlibre_sl_vue(varargin{:});
        end
    end
end
