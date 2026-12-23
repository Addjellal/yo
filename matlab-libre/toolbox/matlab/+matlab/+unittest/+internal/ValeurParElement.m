classdef (Abstract) ValeurParElement
%VALEURPARELEMENT Une valeur dont une contrainte examine chaque élément.
%   AnyCellOf, EveryCellOf, AnyElementOf et EveryElementOf en dérivent :
%   verifyThat(TC, EveryElementOf(V), C) applique C à V(1), V(2)...
%   ActualValue est la valeur, elements ses éléments en cellule, et Toutes
%   dit s'il les faut tous.
%
%   Exemple :
%      v = matlab.unittest.constraints.EveryElementOf([1 2 3]);
%      numel(v.elements())    % 3
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.EVERYELEMENTOF.
    properties (SetAccess = protected)
        ActualValue
    end
    properties (Abstract, Constant, Hidden)
        Toutes
        Cellules
    end
    methods
        function v = ValeurParElement(valeur)
            if nargin > 0
                v.ActualValue = valeur;
            end
        end
        function e = elements(v)
            if v.Cellules
                if ~iscell(v.ActualValue)
                    error('MatLibre:unittest:cellule', 'The actual value must be a cell array.');
                end
                e = reshape(v.ActualValue, 1, []);
                return;
            end
            e = cell(1, numel(v.ActualValue));
            for k = 1:numel(e)
                e{k} = v.ActualValue(k);
            end
        end
    end
end
