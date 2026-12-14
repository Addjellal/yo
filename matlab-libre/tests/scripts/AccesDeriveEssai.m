classdef AccesDeriveEssai < AccesEssai
%ACCESDERIVEESSAI Une sous-classe d'AccesEssai, pour test_classes : elle
%   lit le protege de son parent, pas son prive.
    properties (Access = protected)
        PropreDerivee = 7
    end
    methods
        function obj = AccesDeriveEssai(ecrireFixe)
            obj@AccesEssai(8);
            if nargin > 0 && ecrireFixe
                obj.Fixe = 9;
            end
        end
        function v = lireProtegee(obj)
            v = obj.Protegee;
        end
        function v = lireSecretParent(obj)
            v = obj.Secret;
        end
        function v = appelerProtegee(obj)
            v = protegee(obj);
        end
        function v = appelerPriveParent(obj)
            v = obj.prive();
        end
    end
end
