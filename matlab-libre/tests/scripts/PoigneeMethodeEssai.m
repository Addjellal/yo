classdef PoigneeMethodeEssai < handle
%POIGNEEMETHODEESSAI Une classe dont les méthodes se désignent par « @ ».
    properties
        Valeur = 5
        Journal = {}
        Compagnon
    end
    events
        Sonne
    end
    methods
        function o = PoigneeMethodeEssai(v)
            if nargin, o.Valeur = v; end
        end
        function [r, n] = ajouter(o, varargin)
            r = o.Valeur + sum([varargin{:}]);
            n = numel(varargin);
        end
        function r = cercle(o, x, y)
            r = x.^2 + y.^2 - o.Valeur;
        end
        function r = carre(~, x)
            r = x.^2;
        end
        function c = entrer(~, c)
            c.trace = [c.trace 'e'];
        end
        function c = sejourner(~, c, u)
            c.trace = [c.trace sprintf('%d', u)];
        end
        function r = avecSuite(~, x, varargin)
            r = x + numel(varargin);
        end
        function r = toutEnsemble(varargin)
            r = nargin;
        end
        function noter(o, ~, ~)
            o.Journal{end+1} = 'noter';
        end
        function r = ecouter(o)
            r = addlistener(o, 'Sonne', @o.noter);
        end
        function [f, g, h, k] = poignees(o)
            f = @secret;            % une méthode privée, par son nom
            g = @o.secret;          % la même, liée à l'objet
            h = @locale;            % une fonction du fichier
            k = @() feval(@o.ajouter, 1, 2);
        end
        function r = homonyme(~)
            r = 'methode';
        end
        function r = doublerEssai(~)
            r = 'methode de la classe';
        end
        function r = cos(~)
            r = 'cosinus de la classe';
        end
    end
    methods (Access = private)
        function r = secret(o, x)
            r = o.Valeur * 10;
            if nargin > 1, r = r + x; end
        end
    end
    methods (Static)
        function r = doublerStatiqueEssai(x)
            r = 2 * x;
        end
        function r = recusStatiqueEssai(varargin)
            r = varargin;
        end
        function r = nomStatiqueEssai(~)
            r = inputname(1);
        end
    end
end

function r = locale(x)
    r = x + 1000;
end
