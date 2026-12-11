classdef listener < handle
%LISTENER Écouteur d'un événement.
%   EL = event.listener(SOURCE, 'Événement', RAPPEL) crée un écouteur que
%   notify(SOURCE, 'Événement') appelle : RAPPEL(source, données). Il vit
%   tant qu'on garde EL ; addlistener en crée un qui vit autant que sa
%   source. EL.Enabled = false le suspend ; delete(EL) le retire. Sans
%   Recursive, un rappel qui déclenche son propre événement n'est pas
%   rappele.
%
%   Exemple :
%      class(event.listener.empty)    % 'event.listener'
%
%   Voir aussi ADDLISTENER, LISTENER, NOTIFY, EVENT.EVENTDATA.
    properties
        Source
        EventName = ''
        Callback
        Enabled = true
        Recursive = false
    end
    properties (Hidden, SetAccess = private)
        Retire = false
    end
    methods
        function obj = listener(source, nomEvenement, rappel)
            if nargin == 0
                return
            end
            obj.Source = {source};
            obj.EventName = char(nomEvenement);
            obj.Callback = rappel;
            matlibre_ecouteur('inscrire', obj);
        end
        function delete(obj)
            matlibre_ecouteur('retirer', obj);
            obj.Retire = true;
        end
        function v = isvalid(obj)
            v = ~obj.Retire;
        end
    end
end
