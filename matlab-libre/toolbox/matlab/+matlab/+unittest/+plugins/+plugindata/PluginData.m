classdef PluginData < handle
%PLUGINDATA Ce que le lanceur passe aux méthodes d'un greffon.
%   Chaque méthode d'un matlab.unittest.plugins.TestRunnerPlugin reçoit un
%   objet de cette classe ou d'une sous-classe, qu'elle rend tel quel à la
%   méthode de même nom de sa superclasse. Name est le nom de ce qui
%   tourne : un test, une classe, une fixation partagée ; vide pour la
%   suite entière.
%
%   Exemple :
%      d = matlab.unittest.plugins.plugindata.PluginData;
%      isempty(d.Name)    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.TESTRUNNERPLUGIN.
    properties (SetAccess = immutable)
        Name = ''
    end
    properties (Hidden, SetAccess = immutable)
        CadreSession = []
        CadreIndices = []
    end
    properties (Access = private)
        % Les greffons qui prolongent l'étape, le rang de celui qui tourne,
        % et ce que fait le lanceur quand tous sont passés.
        CadreChaine = {}
        CadreRang = 1
        CadreCoeur = []
    end
    methods
        function d = PluginData(etat)
            if nargin == 0
                return;
            end
            d.Name = etat.Contenu;
            d.CadreSession = etat.Session;
            d.CadreIndices = etat.Indices;
            d.CadreChaine = etat.Chaine;
            d.CadreCoeur = etat.Coeur;
        end
    end
    methods (Sealed, Hidden)
        function varargout = cadreSuivant(d, etape)
            % La méthode ETAPE du greffon suivant, ou le lanceur.
            rang = d.CadreRang + 1;
            d.CadreRang = rang;
            if rang > numel(d.CadreChaine)
                [varargout{1:nargout}] = d.CadreCoeur();
            else
                [varargout{1:nargout}] = cadreEtape(d.CadreChaine{rang}, etape, d);
            end
            d.CadreRang = rang - 1;
        end
    end
end
