classdef listener < handle
%LISTENER Écouteur d'un événement.
%   EL = event.listener(SOURCE, 'Événement', RAPPEL) crée un écouteur que
%   notify(SOURCE, 'Événement') appelle : RAPPEL(source, données). Il vit
%   tant qu'on garde EL ; addlistener en crée un qui vit autant que sa
%   source. EL.Enabled = false le suspend ; delete(EL) le retire. Sans
%   Recursive, un rappel qui déclenche son propre événement n'est pas
%   rappelé. Source et EventName se lisent, ne s'écrivent pas ; Source
%   est vide quand la source n'existe plus.
%
%   Exemple :
%      class(event.listener.empty)    % 'event.listener'
%
%   Voir aussi ADDLISTENER, LISTENER, NOTIFY, EVENT.EVENTDATA.
    properties (Dependent, SetAccess = private)
        % La source, lue dans le registre : l'écouteur ne la retient pas.
        Source
    end
    properties (SetAccess = protected)
        EventName = ''
    end
    properties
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
            obj.EventName = char(nomEvenement);
            obj.Callback = rappel;
            matlibre_ecouteur('inscrire', obj, source);
        end
        function s = get.Source(obj)
            s = matlibre_ecouteur('source', obj);
        end
    end
    % Sealed : une méthode delete scellée n'est pas un destructeur (page
    % « Handle Class Destructor »). L'inscription d'un écouteur oublié tombe
    % d'elle-même.
    methods (Sealed)
        function delete(obj)
            matlibre_ecouteur('retirer', obj);
            obj.Retire = true;
        end
    end
end
