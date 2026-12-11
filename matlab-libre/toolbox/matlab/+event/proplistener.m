classdef proplistener < event.listener
%PROPLISTENER Écouteur d'un événement de propriété.
%   EL = event.proplistener(SOURCE, PROPRIETES, 'PostSet', RAPPEL) ecoute
%   PreSet, PostSet (propriétés SetObservable), PreGet ou PostGet
%   (GetObservable) ; PROPRIETES est un nom, ou une cellule de noms.
%   RAPPEL(propriété, données) recoit la propriété (son nom dans Name) et
%   un event.PropertyEvent. Il vit tant qu'on garde EL ; addlistener en
%   crée un qui vit autant que sa source.
%
%   Exemple :
%      class(event.proplistener.empty)   % 'event.proplistener'
%
%   Voir aussi ADDLISTENER, EVENT.LISTENER, EVENT.PROPERTYEVENT.
    properties (SetAccess = private)
        Object
    end
    properties (Hidden, SetAccess = private)
        PropertyNames
    end
    methods
        function obj = proplistener(source, proprietes, nomEvenement, rappel)
            if nargin == 0
                return
            end
            obj.Source = {source};
            obj.Object = {source};
            obj.PropertyNames = proprietes;
            obj.EventName = char(nomEvenement);
            obj.Callback = rappel;
            matlibre_ecouteur('inscrire', obj);
        end
    end
end
