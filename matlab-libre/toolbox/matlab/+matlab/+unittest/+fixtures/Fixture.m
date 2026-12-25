classdef (Abstract) Fixture < matlab.unittest.qualifications.Assertable & ...
        matlab.unittest.qualifications.Assumable & ...
        matlab.unittest.qualifications.FatalAssertable & ...
        matlab.mixin.Heterogeneous
%FIXTURE Classe de base des fixations de test.
%   Une fixation met en place ce dont des tests ont besoin et le remet
%   ensuite dans l'état où il était. On s'en sert dans un test par
%   applyFixture(TC, FIXATION), ou pour des classes entières par l'attribut
%   « classdef (SharedTestFixtures = {FIXATION}) ». Celles de MatLibre sont
%   dans matlab.unittest.fixtures : TemporaryFolderFixture,
%   WorkingFolderFixture, CurrentFolderFixture, PathFixture,
%   SuppressedWarningsFixture, EnvironmentVariableFixture.
%
%   La sienne dérive de cette classe et définit SETUP(F), qui met en place.
%   Le retour se fait par TEARDOWN(F), ou en appelant dans SETUP
%   addTeardown(F, FONCTION, ARGS...) : TEARDOWN passe d'abord, puis ces
%   rangements, du dernier au premier. SetupDescription et
%   TeardownDescription, posées par SETUP, disent à l'écran ce qui a été
%   fait. Une fixation qui a des réglages, et qu'on partage, définit la
%   méthode protégée TF = isCompatible(F1, F2), qui dit si F1, installée,
%   convient à qui demande F2 ; needsReset(F), si elle doit être refaite
%   d'une classe à la suivante.
%
%   Dans une fixation : les qualifications assumeX, assertX et
%   fatalAssertX, applyFixture(F, AUTRE), LOG(F, ...) et onFailure(F, ...).
%   applyAndRun(F, FONCTION) installe F, lance FONCTION et démonte F.
%
%   Exemple :
%      f = matlab.unittest.fixtures.EnvironmentVariableFixture('ESSAI_FIX', 'oui');
%      applyAndRun(f, @() disp(getenv('ESSAI_FIX')))    % oui
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE, MATLAB.UNITTEST.FIXTURES.TEMPORARYFOLDERFIXTURE.
    properties (SetAccess = protected)
        SetupDescription = ''
        TeardownDescription = ''
    end
    methods (Abstract)
        setup(fixture)
    end
    methods
        function teardown(fixture) %#ok<MANU>
            % Rien par défaut : une fixation peut ne se servir que
            % d'addTeardown.
        end
        function set.SetupDescription(fixture, texte)
            fixture.SetupDescription = enTexte(texte);
        end
        function set.TeardownDescription(fixture, texte)
            fixture.TeardownDescription = enTexte(texte);
        end
    end
    methods (Sealed)
        function varargout = applyAndRun(fixtures, fonction)
            % Installe les fixations dans l'ordre, lance FONCTION, et les
            % démonte dans l'ordre inverse, même après une erreur.
            retirer = cell(1, numel(fixtures)); %#ok<NASGU>
            for k = 1:numel(fixtures)
                f = fixtures(k);
                cadreEntrer(f, [], '', 'TestMethod');
                retirer{k} = onCleanup(@() cadreRetirer(f));
                cadreInstaller(f);
            end
            [varargout{1:nargout}] = fonction();
            for k = numel(fixtures):-1:1
                retirer{k} = [];
            end
        end
    end
    methods (Sealed, Hidden)
        function oui = cadreConvient(fixture, autre)
            oui = logical(isCompatible(fixture, autre));
        end
        function oui = cadreARefaire(fixture)
            oui = logical(needsReset(fixture));
        end
    end
    methods (Access = protected)
        function oui = isCompatible(fixture, autre) %#ok<INUSD>
            oui = true;
        end
        function oui = needsReset(fixture) %#ok<MANU>
            oui = false;
        end
    end
    methods (Sealed, Access = protected)
        function autre = applyFixture(fixture, autre)
            cadreAppliquer(fixture, autre);
        end
        function log(fixture, varargin)
            cadreJournal(fixture, varargin);
        end
        function onFailure(fixture, diagnostic, varargin)
            cadreAjouter(fixture, diagnostic, varargin);
        end
    end
end

function texte = enTexte(texte)
    if isstring(texte)
        texte = char(join(reshape(texte, 1, []), newline));
    end
    if ~ischar(texte)
        error('MatLibre:unittest:description', 'The description of a fixture must be text.');
    end
end
