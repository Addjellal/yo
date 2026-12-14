classdef Test < matlab.unittest.TestSuite
%TEST Un test d'une suite de matlab.unittest.
%   Les éléments d'une suite (TestSuite.fromClass, testsuite) : Name, le
%   nom du test (« Classe/methode »), ProcedureName (la méthode),
%   TestClass (la classe, vide pour un script), BaseFolder (le dossier),
%   Parameterization et SharedTestFixtures (vides : MatLibre n'a ni
%   paramètres ni fixations partagées) et Tags (les TestTags de la
%   classe et de la méthode).
%
%   Exemple :
%      t = matlab.unittest.Test('Essai/test', 'test', 'Essai', pwd, {}, '');
%      t.ProcedureName    % 'test'
%
%   Voir aussi MATLAB.UNITTEST.TESTSUITE, TESTSUITE, RUNTESTS.
    properties (SetAccess = immutable)
        Name = ''
        ProcedureName = ''
        TestClass = ''
        BaseFolder = ''
        Parameterization = []
        SharedTestFixtures = []
        Tags = {}
    end
    properties (Hidden, SetAccess = immutable)
        Fichier = ''
    end
    methods
        function t = Test(nom, procedure, classe, dossier, etiquettes, fichier)
            if nargin == 0
                return;
            end
            t.Name = char(nom);
            t.ProcedureName = char(procedure);
            t.TestClass = char(classe);
            t.BaseFolder = char(dossier);
            t.Tags = etiquettes;
            t.Fichier = char(fichier);
        end
    end
end
