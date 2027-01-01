classdef Session < handle
%SESSION Une exécution du lanceur de matlab.unittest (interne).
%   L'état d'un RUN de matlab.unittest.TestRunner : la suite, ce qu'il
%   advient de chaque test, les fixations partagées installées, et les
%   greffons, que ETAPE appelle l'un dans l'autre autour de chaque étape.
%   En parallèle, l'appelant a la sienne, et chaque ouvrier une pour son
%   groupe de tests, dont RECEVOIR rapporte ce qu'il en est advenu.
%
%   Exemple :
%      s = matlab.unittest.internal.Session(matlab.unittest.Test.empty(1, 0), {});
%      isempty(resultats(s, []))    % 1
%
%   Voir aussi MATLAB.UNITTEST.TESTRUNNER, MATLAB.UNITTEST.PLUGINS.TESTRUNNERPLUGIN.
    properties
        Suite
        Greffons = {}
        % Un élément par test : ce qu'il est devenu.
        Echoue
        Incomplet
        Duree
        Raisons
        Details
        Fait
        Fini
        % Le rang, dans la suite entière, de chaque test de SUITE : un ouvrier
        % n'en a qu'un groupe, le GROUPE-ième de NOMBREGROUPES.
        Rangs
        Groupe = 1
        NombreGroupes = 1
        Tampon
        % Chez l'appelant : les tests vont à des ouvriers, TRAVAUX ; chez un
        % ouvrier : ce que chaque greffon écrit ailleurs qu'à l'écran, que
        % l'appelant écrira.
        Parallele = false
        Travaux = {}
        Ouvrier = false
        Ecrits = {}
        % Les tests que concerne ce qui tourne ; le dernier qui a tourné.
        Indices = []
        Dernier = []
        % Ce que demandent les greffons.
        VeutReussites = false
        VeutEvaluations = false
        NiveauJournal = 0
        ArretErreurs = false
        % La classe en cours : l'objet dont chaque test reçoit une copie,
        % l'erreur de son constructeur, si sa mise en place l'arrête ; le
        % test, ou la fixation, en cours ; si l'étape en cours est allée au
        % bout.
        Modele = []
        ErreurObjet = []
        Arret = false
        Courant = []
        Continuer = true
        % Les fixations partagées installées, dans l'ordre ; ce que dit la
        % dernière en s'installant ou en se démontant ; celles que le
        % lanceur tient pour déjà installées ; celles de la classe en cours.
        Partagees = {}
        Description = ''
        Prefabriquees = {}
        DuGroupe = {}
        % Le dossier de la classe en cours, et ce qui rétablit celui d'avant.
        Dossier = ''
        RetourDossier = []
    end
    properties (Access = private)
        Chaines = struct()
        % Les points écrits sur la ligne en cours de chaque flux.
        Flux = {}
        Points = []
    end
    methods
        function s = Session(suite, greffons)
            n = numel(suite);
            s.Suite = suite;
            s.Greffons = greffons;
            s.Echoue = false(1, n);
            s.Incomplet = false(1, n);
            s.Duree = zeros(1, n);
            s.Raisons = repmat({{}}, 1, n);
            s.Details = repmat({struct()}, 1, n);
            s.Fait = false(1, n);
            s.Fini = false(1, n);
            s.Rangs = 1:n;
            s.Ecrits = repmat({''}, 1, numel(greffons));
            s.Tampon = matlab.unittest.plugins.plugindata.CommunicationBuffer(greffons);
        end
        function r = resultats(s, indices)
            r = matlab.unittest.TestResult.empty(1, 0);
            for i = indices
                r(end + 1) = matlab.unittest.TestResult(s.Suite(i).Name, s.Echoue(i), ...
                                                        s.Incomplet(i), s.Duree(i), ...
                                                        s.Details{i}, s.Fait(i)); %#ok<AGROW>
            end
        end
        function noter(s, i, echoue, incomplet, raisons)
            % Ce qu'il advient du test I, qui s'ajoute à ce qu'on en sait.
            s.Echoue(i) = s.Echoue(i) || echoue;
            s.Incomplet(i) = s.Incomplet(i) || incomplet;
            for raison = raisons
                if ~any(strcmp(s.Raisons{i}, raison{1}))
                    s.Raisons{i} = [s.Raisons{i}, raison];
                end
            end
        end
        function r = rapporter(s)
            % Ce qu'un ouvrier rend de son groupe.
            r = struct('Echoue', s.Echoue, 'Incomplet', s.Incomplet, 'Duree', s.Duree, ...
                       'Fait', s.Fait, 'Fini', s.Fini, 'Raisons', {s.Raisons}, ...
                       'Details', {s.Details}, 'Ecrits', {s.Ecrits}, ...
                       'Tampon', {s.Tampon.CadreDonnees}, ...
                       'Donnees', {cellfun(@(g) cadreRapporter(g), s.Greffons, ...
                                           'UniformOutput', false)}, ...
                       'Texte', '', 'Fatale', []);
        end
        function recevoir(s, rangs, r)
            for champ = {'Echoue', 'Incomplet', 'Duree', 'Fait', 'Fini', 'Raisons', 'Details'}
                s.(champ{1})(rangs) = r.(champ{1});
            end
            s.Tampon.CadreDonnees = r.Tampon;
            for k = 1:numel(s.Greffons)
                cadreReprendre(s.Greffons{k}, rangs, r.Donnees{k});
                if ~isempty(r.Ecrits{k})
                    print(cadreFlux(s.Greffons{k}), '%s', r.Ecrits{k});
                end
            end
        end
        function ajouterDetail(s, indices, champ, valeur)
            for i = indices
                if s.Fini(i)
                    continue;
                end
                details = s.Details{i};
                if isfield(details, champ)
                    details.(champ) = [details.(champ), valeur];
                else
                    details.(champ) = valeur;
                end
                s.Details{i} = details;
            end
        end
        function enregistrer(s, entree)
            for g = s.Greffons
                cadreEnregistrer(g{1}, entree, s);
            end
        end
        function evaluer(s, genre, nom)
            if s.VeutEvaluations
                for g = s.Greffons
                    cadreEvaluer(g{1}, genre, nom, s);
                end
            end
        end
        % ------------------------------------------------ les étapes
        function varargout = etape(s, nom, contenu, indices, coeur)
            % L'étape NOM (runTest, setupTestClass...) : chaque greffon qui
            % la prolonge l'entoure, le premier ajouté à l'extérieur, et
            % COEUR est ce que fait le lanceur.
            s.Indices = indices;
            greffons = chaine(s, nom);
            if isempty(greffons)
                [varargout{1:nargout}] = coeur();
                return;
            end
            donnees = donneesDe(nom, struct('Session', s, 'Contenu', contenu, ...
                                            'Indices', indices, 'Chaine', {greffons}, ...
                                            'Coeur', coeur));
            [varargout{1:nargout}] = cadreEtape(greffons{1}, nom, donnees);
        end
        function oui = exigeSonDossier(s)
            % Si finir un groupe appelle du code de l'utilisateur, qui peut
            % nommer un fichier depuis son dossier courant : un greffon ou un
            % flux à lui. Ceux d'ici retiennent des chemins entiers.
            oui = any(cellfun(@(g) ~startsWith(class(g), 'matlab.'), ...
                              chaine(s, 'reportFinalizedSuite')));
            for g = s.Greffons
                flux = cadreFlux(g{1});
                oui = oui || ~(isempty(flux) || startsWith(class(flux), 'matlab.'));
            end
        end
        % ------------------------------------------------ l'écran
        function imprimer(s, flux, varargin)
            % Ce qui va dans un fichier depuis un ouvrier attend la fin du
            % groupe : plusieurs s'y mêleraient.
            if s.Ouvrier && ~isa(flux, 'matlab.automation.streams.ToStandardOutput')
                for k = 1:numel(s.Greffons)
                    sien = cadreFlux(s.Greffons{k});
                    if ~isempty(sien) && sien == flux
                        s.Ecrits{k} = [s.Ecrits{k}, sprintf(varargin{:})];
                        return;
                    end
                end
            end
            print(flux, varargin{:});
        end
        function bloc(s, flux, lignes)
            % Des lignes entières : on finit celle des points, ou l'on laisse
            % une ligne vide sous « Running ».
            k = fluxDe(s, flux);
            imprimer(s, flux, '\n%s', sprintf('%s\n', lignes{:}));
            s.Points(k) = 0;
        end
        function ecrire(s, flux, varargin)
            % De même, sans ligne vide.
            finirPoints(s, flux);
            imprimer(s, flux, varargin{:});
        end
        function point(s, flux)
            % Un point par test, par groupes de dix, cinq groupes par ligne,
            % comme les montre la page « Create Advanced Parameterized Test ».
            k = fluxDe(s, flux);
            if s.Points(k) == 50
                imprimer(s, flux, '\n');
                s.Points(k) = 0;
            elseif s.Points(k) > 0 && mod(s.Points(k), 10) == 0
                imprimer(s, flux, ' ');
            end
            imprimer(s, flux, '.');
            s.Points(k) = s.Points(k) + 1;
        end
        function finirPoints(s, flux)
            k = fluxDe(s, flux);
            if s.Points(k) > 0
                imprimer(s, flux, '\n');
                s.Points(k) = 0;
            end
        end
        function finirTout(s)
            for k = 1:numel(s.Flux)
                finirPoints(s, s.Flux{k});
            end
        end
        % ------------------------------------------------ la fin
        function degager(s)
            % Quoi qu'il soit arrivé, « dbquit » et Ctrl-C compris : les
            % greffons rendent ce qu'ils ont pris, le dossier d'avant
            % revient, et la session ne retient plus les objets de test, qui
            % la citent.
            matlibre_arreterTravaux(s.Travaux);
            s.Travaux = {};
            for g = s.Greffons
                cadreDegager(g{1});
            end
            s.RetourDossier = [];
            for objet = [{s.Courant, s.Modele}, s.Partagees]
                if ~isempty(objet{1})
                    objet{1}.CadreSession = [];
                end
            end
            s.Courant = [];
            s.Modele = [];
            s.Partagees = {};
            s.DuGroupe = {};
        end
    end
    methods (Access = private)
        function k = fluxDe(s, flux)
            % Deux greffons qui écrivent à l'écran, ou dans le même fichier,
            % partagent une ligne.
            for k = 1:numel(s.Flux)
                if s.Flux{k} == flux || memeCible(s.Flux{k}, flux)
                    return;
                end
            end
            s.Flux{end + 1} = flux;
            s.Points(end + 1) = 0;
            k = numel(s.Flux);
        end
        function greffons = chaine(s, nom)
            % Les greffons qui surchargent l'étape NOM.
            if ~isfield(s.Chaines, nom)
                garder = false(1, numel(s.Greffons));
                for k = 1:numel(s.Greffons)
                    lieu = matlibre_lieuMethode(class(s.Greffons{k}), nom);
                    garder(k) = ~strcmp(lieu{2}, ...
                                        ['matlab.unittest.plugins.TestRunnerPlugin.' nom]);
                end
                s.Chaines.(nom) = s.Greffons(garder);
            end
            greffons = s.Chaines.(nom);
        end
    end
end

function oui = memeCible(a, b)
    ecran = 'matlab.automation.streams.ToStandardOutput';
    fichier = 'matlab.automation.streams.ToFile';
    oui = (isa(a, ecran) && isa(b, ecran)) || ...
          (isa(a, fichier) && isa(b, fichier) && strcmp(a.Filename, b.Filename));
end

function d = donneesDe(nom, etat)
% Ce que reçoit la méthode NOM d'un greffon.
    switch nom
        case {'runSession', 'runTestClass', 'runTest', 'runTestMethod'}
            d = matlab.unittest.plugins.plugindata.RunPluginData(etat);
        case 'runTestSuite'
            d = matlab.unittest.plugins.plugindata.TestSuiteRunPluginData(etat);
        case {'createSharedTestFixture', 'createTestClassInstance', 'createTestMethodInstance'}
            d = matlab.unittest.plugins.plugindata.TestContentCreationPluginData(etat);
        case {'setupSharedTestFixture', 'teardownSharedTestFixture'}
            d = matlab.unittest.plugins.plugindata.SharedTestFixturePluginData(etat);
        case 'reportFinalizedResult'
            d = matlab.unittest.plugins.plugindata.FinalizedResultPluginData(etat);
        case 'reportFinalizedSuite'
            d = matlab.unittest.plugins.plugindata.FinalizedSuitePluginData(etat);
        otherwise
            d = matlab.unittest.plugins.plugindata.ImplicitFixturePluginData(etat);
    end
end
