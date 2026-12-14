classdef (Sealed) PropertyEvent < event.EventData
%PROPERTYEVENT Données d'un événement de propriété (PreSet, PostSet,
%   PreGet, PostGet), recues par les écouteurs d'une propriété
%   SetObservable ou GetObservable. AffectedObject est l'objet dont la
%   propriété change, Source la propriété (une structure qui en porte le
%   nom, Name, et la classe, DefiningClass ; MATLAB y met un
%   matlab.metadata.Property), EventName l'événement.
%
%   Exemple :
%      d = event.PropertyEvent;
%      isempty(d.AffectedObject)      % true : l'événement la remplit
%
%   Voir aussi ADDLISTENER, EVENT.EVENTDATA, EVENT.PROPLISTENER.
    properties (SetAccess = private)
        AffectedObject
    end
end
