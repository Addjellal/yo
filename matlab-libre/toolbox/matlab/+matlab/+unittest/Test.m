classdef Test < matlab.unittest.TestSuite
%TEST Un test d'une suite de matlab.unittest.
%   Les éléments d'une suite (TestSuite.fromClass, testsuite) : Name, le
%   nom du test (« Classe/methode »), ProcedureName (la méthode),
%   TestClass (la classe, vide pour un script), BaseFolder (le dossier),
%   Parameterization (les matlab.unittest.parameters.Parameter du test,
%   vide s'il n'en a pas), SharedTestFixtures (les fixations partagées que
%   demande la classe, voir MATLAB.UNITTEST.FIXTURES.FIXTURE) et Tags (les
%   TestTags de la classe et de la méthode).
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
        Parameterization = matlab.unittest.parameters.Parameter.empty(1, 0)
        SharedTestFixtures = matlab.unittest.fixtures.Fixture.empty(1, 0)
        Tags = {}
    end
    properties (Hidden, SetAccess = immutable)
        Fichier = ''
        % Ce qui distingue, dans une classe, les groupes que TestClassSetup
        % encadre : « [generator=twister] », vide sans ClassSetupParameter.
        CleClasse = ''
        % La section d'un script : [partage debut fin fonctions], voir
        % matlibre_lancerScript. Vide : le script entier.
        Section = []
        % Les poignées d'un test écrit en fonctions : Test, et setupOnce,
        % setup, teardown, teardownOnce ([] s'il n'y en a pas).
        Fonctions = []
    end
    methods
        function t = Test(nom, procedure, classe, dossier, etiquettes, fichier, complement)
            if nargin == 0
                return;
            end
            t.Name = char(nom);
            t.ProcedureName = char(procedure);
            t.TestClass = char(classe);
            t.BaseFolder = char(dossier);
            t.Tags = etiquettes;
            t.Fichier = char(fichier);
            if nargin < 7
                return;
            end
            % Parameterization, SharedTestFixtures, CleClasse, Section ou
            % Fonctions.
            for champ = reshape(fieldnames(complement), 1, [])
                switch champ{1}
                    case 'Parameterization'
                        t.Parameterization = complement.Parameterization;
                    case 'SharedTestFixtures'
                        t.SharedTestFixtures = complement.SharedTestFixtures;
                    case 'CleClasse'
                        t.CleClasse = complement.CleClasse;
                    case 'Section'
                        t.Section = complement.Section;
                    case 'Fonctions'
                        t.Fonctions = complement.Fonctions;
                end
            end
        end
    end
end
