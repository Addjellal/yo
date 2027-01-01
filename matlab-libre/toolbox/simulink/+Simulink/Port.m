classdef Port < matlibre_sl_vue
%SIMULINK.PORT Un port d'un bloc de la session, comme objet.
%   O = GET_PARAM(H,'Object') le rend, H étant l'une des PortHandles d'un
%   bloc. O.Param lit un réglage du port — PortType, PortNumber, Line,
%   DataLogging... —, O.Param = V le pose. O.getParent() est l'objet de son
%   bloc. Voir SIMULINK.BLOCK.
%
%   Exemple :
%      new_system('portObjet');
%      add_block('built-in/Gain', 'portObjet/g');
%      ph = get_param('portObjet/g', 'PortHandles');
%      o = get_param(ph.Outport, 'Object');
%      o.PortType                             % 'outport'
%      o.getParent().Name                     % 'g'
%      close_system('portObjet', 0);
%
%   Voir aussi GET_PARAM, SIMULINK.BLOCK, SIMULINK.LINE.
    methods
        function o = Port(varargin)
            o@matlibre_sl_vue(varargin{:});
        end
    end
end
