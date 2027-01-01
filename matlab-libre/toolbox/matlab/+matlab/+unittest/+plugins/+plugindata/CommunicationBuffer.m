classdef (Sealed) CommunicationBuffer < handle
%COMMUNICATIONBUFFER Ce qu'un greffon fait passer d'un ouvrier à l'appelant.
%   La propriété CommunicationBuffer de ce que reçoivent runTestSuite et
%   reportFinalizedSuite. Un greffon y écrit par storeIn et y lit par
%   retrieveFrom, de matlab.unittest.plugins.Parallelizable ; chacun n'y
%   voit que ce qui est à lui.
%
%   Exemple :
%      t = matlab.unittest.plugins.plugindata.CommunicationBuffer;
%      isvalid(t)    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.PARALLELIZABLE.
    properties (Hidden)
        % Les greffons, et pour chacun une cellule : vide, ou ses données.
        CadreGreffons = {}
        CadreDonnees = {}
    end
    methods
        function t = CommunicationBuffer(greffons)
            if nargin > 0
                t.CadreGreffons = greffons;
                t.CadreDonnees = repmat({{}}, 1, numel(greffons));
            end
        end
    end
    methods (Hidden)
        function cadreRanger(t, greffon, donnees)
            t.CadreDonnees{rangDe(t, greffon)} = {donnees};
        end
        function [trouve, donnees] = cadreReprendre(t, greffon)
            case_ = t.CadreDonnees{rangDe(t, greffon)};
            trouve = ~isempty(case_);
            donnees = [];
            if trouve
                donnees = case_{1};
            end
        end
    end
    methods (Access = private)
        function k = rangDe(t, greffon)
            for k = 1:numel(t.CadreGreffons)
                if t.CadreGreffons{k} == greffon
                    return;
                end
            end
            error('MatLibre:unittest:tampon', ...
                  'The plugin does not belong to the test runner of this communication buffer.');
        end
    end
end
