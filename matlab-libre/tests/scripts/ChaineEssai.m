classdef ChaineEssai < handle
    % Un accesseur qui lit la même propriété d'un autre objet : c'est
    % l'accesseur de cet autre qui répond, non la valeur qu'il range.
    properties
        Suivant = []
        Total = 1
    end
    methods
        function v = get.Total(obj)
            v = obj.Total;
            if ~isempty(obj.Suivant)
                v = v + obj.Suivant.Total;
            end
        end
        function varargout = nomsRecus(obj, varargin) %#ok<INUSL>
            % les noms des arguments, et le nombre de sorties demandées
            liste = cell(1, nargin);
            for k = 1:nargin
                liste{k} = inputname(k);
            end
            varargout = {liste, nargout};
        end
    end
    methods (Static)
        function n = nomDe(~, varargin)
            n = inputname(nargin);
        end
    end
end
