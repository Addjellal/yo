classdef AccesEssai < handle
%ACCESESSAI Les attributs d'acces des proprietes, pour test_classes :
%   lecture seule, privee, protegee, immutable, constantes.
    properties
        Publique = 1
    end
    properties (SetAccess = private)
        Lecture = 2
    end
    properties (Access = private)
        Secret = 3
    end
    properties (Access = protected)
        Protegee = 4
    end
    properties (SetAccess = immutable)
        Fixe = 5
    end
    properties (Constant)
        LIMITE = 10
    end
    properties (Constant, Access = private)
        CLE = 42
    end
    properties
        Defaut = AccesEssai.CLE
    end
    properties (GetAccess = {?AccesAmiEssai})
        PourAmi = 6
    end
    properties (Hidden)
        Cachee = 11
    end
    methods
        function obj = AccesEssai(fixe)
            if nargin > 0
                obj.Fixe = fixe;
            end
        end
        function v = lireSecret(obj)
            v = obj.Secret;
        end
        function ecrireLecture(obj, v)
            obj.Lecture = v;
        end
        function f = poigneeSecret(obj)
            f = @() obj.Secret;
        end
        function r = appliquer(obj, f)
            r = f(obj);
        end
        function v = lireNomme(obj, nom)
            v = obj.(nom);
        end
        function changerFixe(obj)
            obj.Fixe = 99;
        end
        function v = parLocale(obj)
            v = lireParLocale(obj);
        end
        function v = cleConstante(~)
            v = AccesEssai.CLE;
        end
        function v = appelerPrive(obj)
            v = prive(obj);
        end
        function v = appelerStatique(~)
            v = AccesEssai.statiquePrivee();
        end
    end
    methods (Hidden)
        function v = cachee(~)
            v = 'cachee';
        end
    end
    methods (Access = private)
        function v = prive(~)
            v = 'prive';
        end
    end
    methods (Access = protected)
        function v = protegee(~)
            v = 'protegee';
        end
    end
    methods (Access = {?AccesAmiEssai})
        function v = pourAmi(~)
            v = 'ami';
        end
    end
    methods (Static, Access = private)
        function v = statiquePrivee()
            v = 'statique';
        end
    end
end

function v = lireParLocale(obj)
    v = obj.Secret;
end
