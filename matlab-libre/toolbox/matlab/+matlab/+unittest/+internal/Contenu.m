classdef (Abstract) Contenu < handle
%CONTENU Ce que partagent un cas de test et une fixation (interne).
%   matlab.unittest.TestCase et matlab.unittest.fixtures.Fixture dérivent,
%   par les classes de matlab.unittest.qualifications, de cette classe :
%   elle porte l'état que tient le lanceur (échec, test incomplet, raisons,
%   rangements, diagnostics d'onFailure) et évalue les qualifications. Hors
%   du lanceur, un objet est interactif : il écrit « Verification passed. »
%   ou le diagnostic de l'échec, et fait ses rangements quand il disparaît.
%
%   Exemple :
%      tc = matlab.unittest.TestCase.forInteractiveUse;
%      isa(tc, 'matlab.unittest.internal.Contenu')    % 1
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE, MATLAB.UNITTEST.FIXTURES.FIXTURE.
    properties (Hidden, Access = {?matlab.unittest.internal.Contenu, ?matlab.unittest.TestRunner})
        CadreInteractif = true
        CadreSession = []
        % Le test, ou la fixation, qui a installé cette fixation : un échec
        % de l'une est un échec de l'autre.
        CadreParent = []
        CadreNomTest = ''
        CadrePortee = 'TestMethod'
        CadreEchoue = false
        CadreIncomplet = false
        CadreRaisons = {}
        % Un des tests qui se servent de cet objet a échoué.
        CadreTestsEchoues = false
        CadreDemontages = {}
        CadreAjouts = {}
        CadrePartagees = {}
        CadrePret = false
        % La classe de la fixation dont l'installation vient d'échouer.
        CadreFautive = {}
    end
    events (NotifyAccess = private)
        ExceptionThrown
        DiagnosticLogged
    end
    methods (Sealed)
        function addTeardown(objet, fonction, varargin)
            objet.CadreDemontages{end + 1} = {fonction, varargin, true};
        end
    end
    methods (Hidden)
        function delete(objet)
            % Un cas de test interactif fait ses rangements en partant.
            if objet.CadreInteractif && ~isempty(objet.CadreDemontages)
                cadreDemonter(objet);
            end
        end
    end
    methods (Sealed, Hidden)
        function varargout = cadreQualifier(objet, nom, args, n)
            % Évalue la qualification NOM et en tire la suite : passage écrit
            % en interactif ; échec écrit (interactif) ou signalé au
            % lanceur ; arrêt du test (assert), filtre (assume), abandon
            % (fatalAssert).
            [reussi, cadre, test, sorties] = matlab.unittest.internal.verifier(nom, args, n);
            varargout = sorties;
            [mot, evenement] = genreDe(nom);
            if reussi
                evenement = [evenement 'Passed'];
                session = objet.CadreSession;
                voulu = ~isempty(session) && session.VeutReussites;
                ecoute = matlibre_ecouteur('ecoute', objet, evenement);
                if voulu || ecoute
                    if ~isempty(test)
                        test = matlab.unittest.internal.verifier('texteDiagnostic', test, 0);
                    end
                    constat(objet, nom, evenement, {}, test, args, ecoute);
                end
                if objet.CadreInteractif && isa(objet, 'matlab.unittest.TestCase')
                    fprintf('%s passed.\n', mot);
                end
                return;
            end
            cadreEchouer(objet, nom, cadre, test, args);
            switch mot
                case 'Assertion'
                    throw(MException('MatLibre:unittest:assertion', 'Assertion failed.'));
                case 'Assumption'
                    throw(MException('MatLibre:unittest:hypothese', 'Assumption failed.'));
                case 'Fatal assertion'
                    throw(MException('MatLibre:unittest:fatale', 'Fatal assertion failed.'));
            end
        end
        function cadreEchouer(objet, nom, cadre, test, args)
            % L'échec de la qualification NOM : noté, puis signalé. CADRE est
            % le diagnostic du cadre, TEST ceux que donne l'appelant.
            [mot, evenement] = genreDe(nom);
            switch mot
                case 'Verification'
                    cadreNoter(objet, true, false, 'Failed by verification.');
                case 'Assertion'
                    cadreNoter(objet, true, true, 'Failed by assertion.');
                case 'Assumption'
                    cadreNoter(objet, false, true, 'Filtered by assumption.');
                otherwise
                    cadreNoter(objet, true, true, 'Failed by fatal assertion.');
            end
            evenement = [evenement 'Failed'];
            constat(objet, nom, evenement, cadre, test, args, ...
                    matlibre_ecouteur('ecoute', objet, evenement));
        end
        function cadreErreur(objet, err)
            % Une erreur que le test n'a pas attrapée.
            cadreNoter(objet, true, true, 'Errored.');
            if matlibre_ecouteur('ecoute', objet, 'ExceptionThrown')
                notify(objet, 'ExceptionThrown', ...
                       matlab.unittest.qualifications.ExceptionEventData(err));
            end
            constatErreur = matlab.unittest.plugins.diagnosticrecord.ExceptionDiagnosticRecord( ...
                struct('Evenement', 'ExceptionThrown', 'Portee', objet.CadrePortee, ...
                       'Lieu', objet.CadreNomTest, 'Exception', {{err}}, ...
                       'Classes', {[objet.CadreFautive, classes(objet)]}, ...
                       'Ajouts', {ajouts(objet, false)}));
            objet.CadreFautive = {};
            if isempty(objet.CadreSession)
                lignes = cadreLignes(constatErreur, 3);
                fprintf('%s\n', lignes{:});
            else
                enregistrer(objet.CadreSession, constatErreur);
            end
        end
        function cadreNoter(objet, echoue, incomplet, raison)
            objet.CadreEchoue = objet.CadreEchoue || echoue;
            objet.CadreIncomplet = objet.CadreIncomplet || incomplet;
            if ~any(strcmp(objet.CadreRaisons, raison))
                objet.CadreRaisons{end + 1} = raison;
            end
            if ~isempty(objet.CadreParent)
                cadreNoter(objet.CadreParent, echoue, incomplet, raison);
            end
        end
        function oui = cadreAEchoue(objet)
            % Ce test, ou l'un de ceux que cette fixation a servis, a échoué.
            oui = objet.CadreEchoue || objet.CadreTestsEchoues || ...
                  (~isempty(objet.CadreParent) && cadreAEchoue(objet.CadreParent));
        end
        function cadreDemonter(objet)
            % Les rangements d'addTeardown, du dernier au premier. Ceux qui
            % suivent une erreur passent quand même.
            fatale = [];
            while ~isempty(objet.CadreDemontages)
                tache = objet.CadreDemontages{end};
                objet.CadreDemontages(end) = [];
                if tache{3} && ~isempty(objet.CadreSession)
                    evaluer(objet.CadreSession, 'addTeardown function', func2str(tache{1}));
                end
                try
                    tache{1}(tache{2}{:});
                catch err
                    if strcmp(err.identifier, 'MatLibre:unittest:fatale')
                        if isempty(fatale)
                            fatale = err;
                        end
                    elseif ~any(strcmp(err.identifier, {'MatLibre:unittest:assertion', ...
                                                         'MatLibre:unittest:hypothese'}))
                        cadreErreur(objet, err);
                    end
                end
            end
            if ~isempty(fatale)
                rethrow(fatale);
            end
        end
        function cadreJournal(objet, args)
            % « log(testCase,diagnostic) » vaut le niveau 2 (Concise) ; le
            % lanceur n'affiche, par défaut, que le niveau 1 (Terse).
            if isempty(args)
                error('MATLAB:minrhs', 'Not enough input arguments.');
            end
            niveau = 2;
            if numel(args) > 1
                niveau = matlab.unittest.internal.niveau(args{1}, 1);
            end
            session = objet.CadreSession;
            if isempty(session)
                voulu = niveau == 1;
            else
                voulu = niveau <= session.NiveauJournal;
            end
            ecoute = matlibre_ecouteur('ecoute', objet, 'DiagnosticLogged');
            if ~voulu && ~ecoute
                return;
            end
            texte = matlab.unittest.internal.verifier('texteDiagnostic', args(end), 0);
            texte = [texte{:}];
            [pile, lignes] = matlab.unittest.internal.pileDeTest(dbstack('-completenames'), ...
                                                                 'log', classes(objet));
            entree = matlab.unittest.plugins.diagnosticrecord.LoggedDiagnosticRecord( ...
                struct('Evenement', 'DiagnosticLogged', 'Portee', objet.CadrePortee, ...
                       'Lieu', objet.CadreNomTest, 'Niveau', niveau, 'Texte', {texte}, ...
                       'Date', datetime('now'), 'Pile', {{pile, lignes}}));
            if ecoute
                notify(objet, 'DiagnosticLogged', ...
                       matlab.unittest.diagnostics.LoggedDiagnosticEventData(entree, args{end}));
            end
            if ~voulu
                return;
            end
            if isempty(session)
                fprintf('\n%s\n', cadreLigneJournal(entree));
            else
                enregistrer(session, entree);
            end
        end
        function cadreAjouter(objet, diagnostic, options)
            % onFailure : un diagnostic à évaluer quand un test échoue. Celui
            % d'une fixation vaut pour ce qui se sert d'elle.
            hypotheses = false;
            if mod(numel(options), 2) ~= 0
                error('MATLAB:InputParser:ParamMissingValue', ...
                      'Name-value arguments must come in pairs.');
            end
            for k = 1:2:numel(options)
                if ~strcmpi(char(options{k}), 'IncludingAssumptionFailures')
                    error('MATLAB:InputParser:UnmatchedParameter', ...
                          '''%s'' is not a recognized parameter.', char(options{k}));
                end
                hypotheses = logical(options{k + 1});
            end
            if isstring(diagnostic)
                diagnostics = cellstr(reshape(diagnostic, 1, []));
            elseif isa(diagnostic, 'matlab.automation.diagnostics.Diagnostic')
                diagnostics = cell(1, numel(diagnostic));
                for k = 1:numel(diagnostic)
                    diagnostics{k} = diagnostic(k);
                end
            elseif ischar(diagnostic) || isa(diagnostic, 'function_handle')
                diagnostics = {diagnostic};
            else
                error('MatLibre:unittest:diagnostic', ...
                      ['MatLibre takes a diagnostic as text, as a function handle or as a ' ...
                       'Diagnostic object.']);
            end
            tache = {diagnostics, hypotheses};
            cible = objet;
            while ~isempty(cible)
                cible.CadreAjouts{end + 1} = tache;
                cible = cible.CadreParent;
            end
        end
        function cadreAppliquer(objet, fixation)
            % Installe FIXATION, et range son démontage parmi ceux d'OBJET.
            if ~isa(fixation, 'matlab.unittest.fixtures.Fixture') || ~isscalar(fixation)
                error('MatLibre:unittest:fixation', ...
                      'The fixture must be a scalar matlab.unittest.fixtures.Fixture object.');
            end
            cadreEntrer(fixation, objet.CadreSession, objet.CadreNomTest, objet.CadrePortee);
            if ~objet.CadreInteractif
                fixation.CadreParent = objet;
            end
            objet.CadreDemontages{end + 1} = {@(f) cadreRetirer(f), {fixation}, false};
            try
                cadreInstaller(fixation);
            catch err
                objet.CadreFautive = [fixation.CadreFautive, {class(fixation)}];
                rethrow(err);
            end
        end
        function cadreEntrer(fixation, session, nom, portee)
            % L'état d'une fixation qui n'a encore rien installé.
            fixation.CadreInteractif = isempty(session);
            fixation.CadreSession = session;
            fixation.CadreNomTest = nom;
            fixation.CadrePortee = portee;
            fixation.CadreEchoue = false;
            fixation.CadreIncomplet = false;
            fixation.CadreRaisons = {};
            fixation.CadreTestsEchoues = false;
            fixation.CadreDemontages = {};
            fixation.CadreAjouts = {};
            fixation.CadrePret = false;
        end
        function cadreInstaller(fixation)
            setup(fixation);
            fixation.CadrePret = true;
        end
        function cadreRetirer(fixation)
            % « teardown », si « setup » est allé au bout, puis les
            % rangements d'addTeardown, qui passent dans tous les cas.
            fatale = [];
            if fixation.CadrePret
                fixation.CadrePret = false;
                try
                    teardown(fixation);
                catch err
                    switch err.identifier
                        case {'MatLibre:unittest:assertion', 'MatLibre:unittest:hypothese'}
                            % déjà noté par la qualification
                        case 'MatLibre:unittest:fatale'
                            fatale = err;
                        otherwise
                            cadreErreur(fixation, err);
                    end
                end
            end
            try
                cadreDemonter(fixation);
            catch err
                if isempty(fatale)
                    fatale = err;
                end
            end
            if ~isempty(fixation.CadreParent)
                % Un test qui garde sa fixation dans une propriété, et que la
                % session garde, fermerait un cycle que rien ne libère.
                fixation.CadreSession = [];
            end
            fixation.CadreParent = [];
            fixation.CadreAjouts = {};
            if ~isempty(fatale)
                rethrow(fatale);
            end
        end
    end
end

function [mot, evenement] = genreDe(nom)
% Le mot du diagnostic et le début du nom de l'événement.
    if strncmp(nom, 'verify', 6)
        mot = 'Verification';
    elseif strncmp(nom, 'assume', 6)
        mot = 'Assumption';
    elseif strncmp(nom, 'fatalAssert', 11)
        mot = 'Fatal assertion';
        evenement = 'FatalAssertion';
        return;
    else
        mot = 'Assertion';
    end
    evenement = mot;
end

function noms = classes(objet)
% Les classes où chercher les méthodes de la pile : celle de l'objet, puis
% celles de ce qui l'a installé.
    noms = {class(objet)};
    while ~isempty(objet.CadreParent)
        objet = objet.CadreParent;
        noms{end + 1} = class(objet); %#ok<AGROW>
    end
end

function constat(objet, nom, evenement, cadre, test, args, ecoute)
% Signale la qualification NOM : aux écouteurs d'EVENEMENT, puis à la
% session, ou à l'écran hors du lanceur.
    [pile, lignes] = matlab.unittest.internal.pileDeTest(dbstack('-completenames'), nom, ...
                                                         classes(objet));
    supplements = {};
    if strcmp(evenement(end - 5:end), 'Failed')
        supplements = ajouts(objet, strcmp(evenement, 'AssumptionFailed'));
    end
    entree = matlab.unittest.plugins.diagnosticrecord.QualificationDiagnosticRecord( ...
        struct('Evenement', evenement, 'Portee', objet.CadrePortee, ...
               'Lieu', objet.CadreNomTest, 'Qualification', nom, 'Cadre', {cadre}, ...
               'Test', {test}, 'Ajouts', {supplements}, 'Pile', {{pile, lignes}}));
    if ecoute
        notify(objet, evenement, ...
               matlab.unittest.qualifications.QualificationEventData(entree, args));
    end
    if ~isempty(objet.CadreSession)
        enregistrer(objet.CadreSession, entree);
    elseif strcmp(evenement(end - 5:end), 'Failed')
        fprintf('%s failed.\n', genreDe(nom));
        details = cadreDetails(entree);
        fprintf('%s\n', details{:});
    end
end

function textes = ajouts(objet, hypothese)
% Les diagnostics d'onFailure, une cellule de lignes pour chacun ; ceux qui
% ne prennent pas les tests filtrés sont laissés de côté pour eux.
    textes = {};
    for k = 1:numel(objet.CadreAjouts)
        tache = objet.CadreAjouts{k};
        if hypothese && ~tache{2}
            continue;
        end
        for j = 1:numel(tache{1})
            d = tache{1}{j};
            try
                if isa(d, 'function_handle')
                    texte = regexprep(evalc('feval(d)'), '\n$', '');
                    lignes = strsplit(texte, newline, 'CollapseDelimiters', false);
                else
                    lignes = matlab.unittest.internal.verifier('texteDiagnostic', {d}, 0);
                    lignes = lignes{1};
                end
            catch err
                lignes = {err.message};
            end
            textes{end + 1} = lignes; %#ok<AGROW>
        end
    end
end
