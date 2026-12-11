classdef EventData < handle
%EVENTDATA Données d'un événement, recues par les écouteurs.
%   notify(obj, 'Ev') passe a chaque écouteur un event.EventData dont
%   Source est l'objet qui déclenche l'événement et EventName son nom.
%   Une sous-classe porte des données de plus :
%
%      classdef (ConstructOnLoad) BasculeEventData < event.EventData
%          properties
%              Etat
%          end
%          methods
%              function d = BasculeEventData(etat)
%                  d.Etat = etat;
%              end
%          end
%      end
%
%   et se passe a notify(obj, 'Bascule', BasculeEventData(true)).
%
%   Exemple :
%      d = event.EventData;
%      isempty(d.Source)              % true : notify la remplit
%
%   Voir aussi NOTIFY, ADDLISTENER, EVENT.LISTENER, EVENT.PROPERTYEVENT.
    properties (SetAccess = private)
        Source
        EventName = ''
    end
end
