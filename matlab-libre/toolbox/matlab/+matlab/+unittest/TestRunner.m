classdef (Sealed) TestRunner < handle
%TESTRUNNER Lanceur de tests de matlab.unittest.
%   LANCEUR = matlab.unittest.TestRunner.withDefaultPlugins est celui de
%   RUNTESTS : il écrit l'avancement et le diagnostic des échecs, et garde
%   ces diagnostics dans les résultats (Details.DiagnosticRecord).
%   withTextOutput écrit de même, sans les garder ; withNoPlugins n'écrit
%   rien. Les deux premiers prennent OutputDetail=, le niveau de détail, et
%   LoggingLevel=, le niveau des messages de LOG à écrire : 0 à 4, ou
%   "None", "Terse", "Concise", "Detailed", "Verbose". TESTRUNNER en est le
%   raccourci.
%
%   addPlugin(LANCEUR, GREFFON) ajoute un greffon de
%   matlab.unittest.plugins ; RESULTATS = run(LANCEUR, SUITE) lance la
%   suite. RESULTATS = runInParallel(LANCEUR, SUITE) la partage en groupes
%   qu'il donne aux ouvriers du pool que rend GCP, et rend les résultats
%   dans l'ordre de la suite. Une classe peut se trouver dans plusieurs
%   groupes, et sa mise en place se refaire dans chacun ; les tests ne
%   doivent donc pas dépendre les uns des autres, ni écrire au même endroit.
%   Les greffons doivent dériver de matlab.unittest.plugins.Parallelizable :
%   tous ceux de MatLibre, sauf StopOnFailuresPlugin, le font.
%
%   ArtifactsRootFolder est le dossier des fichiers qu'un greffon
%   écrit sans qu'on lui dise où ; PrebuiltFixtures, les fixations que le
%   lanceur tient pour déjà installées : il ne les installe ni ne les
%   démonte pour les classes qui les demandent par SharedTestFixtures.
%
%   Exemple :
%      lanceur = matlab.unittest.TestRunner.withNoPlugins;
%      r = run(lanceur, testsuite('matlab.unittest.TestCase'));
%      isempty(r)    % 1
%
%   Voir aussi TESTRUNNER, RUNTESTS, TESTSUITE, MATLAB.UNITTEST.PLUGINS.TESTRUNNERPLUGIN.
    properties
        ArtifactsRootFolder = string(tempdir)
        PrebuiltFixtures = []
    end
    properties (Hidden, SetAccess = private)
        Greffons = {}
    end
    methods (Static)
        function lanceur = withNoPlugins()
            lanceur = matlab.unittest.TestRunner;
        end
        function lanceur = withTextOutput(varargin)
            lanceur = matlab.unittest.TestRunner;
            ajouterAffichage(lanceur, varargin);
        end
        function lanceur = withDefaultPlugins(varargin)
            lanceur = matlab.unittest.TestRunner;
            journal = ajouterAffichage(lanceur, varargin);
            addPlugin(lanceur, matlab.unittest.plugins.DiagnosticsRecordingPlugin( ...
                                   'LoggingLevel', journal));
        end
    end
    methods
        function set.ArtifactsRootFolder(lanceur, dossier)
            if ~isfolder(dossier)
                error('MatLibre:unittest:dossierAbsent', 'The folder ''%s'' does not exist.', ...
                      char(dossier));
            end
            lanceur.ArtifactsRootFolder = string(matlab.unittest.internal.absolu(dossier));
        end
        function set.PrebuiltFixtures(lanceur, fixations)
            if ~isempty(fixations) && ~isa(fixations, 'matlab.unittest.fixtures.Fixture')
                error('MatLibre:unittest:fixation', ...
                      'PrebuiltFixtures must be matlab.unittest.fixtures.Fixture objects.');
            end
            lanceur.PrebuiltFixtures = fixations;
        end
        function addPlugin(lanceur, greffon)
            if ~isa(greffon, 'matlab.unittest.plugins.TestRunnerPlugin') || ~isscalar(greffon)
                error('MatLibre:unittest:greffon', ...
                      ['The plugin must be a scalar ' ...
                       'matlab.unittest.plugins.TestRunnerPlugin object.']);
            end
            lanceur.Greffons{end + 1} = greffon;
        end
        function resultats = run(lanceur, suite)
            resultats = lancerTout(lanceur, reshape(suite, 1, []), 0);
        end
        function resultats = runInParallel(lanceur, suite)
            for g = lanceur.Greffons
                if ~isa(g{1}, 'matlab.unittest.plugins.Parallelizable') || ...
                        ~supportsParallel(g{1})
                    error('MatLibre:unittest:paralleleNonPris', ...
                          'The plugin ''%s'' does not support running tests in parallel.', ...
                          class(g{1}));
                end
            end
            pool = gcp;
            resultats = lancerTout(lanceur, reshape(suite, 1, []), pool.NumWorkers);
        end
    end
    methods (Static, Hidden)
        function r = cadreGroupe(lanceur, suite, rangs, groupe, nombre)
            % Sur un ouvrier : le groupe de tests SUITE, et ce que l'appelant
            % doit en savoir.
            s = matlab.unittest.internal.Session(suite, lanceur.Greffons);
            s.Ouvrier = true;
            s.Rangs = rangs;
            s.Groupe = groupe;
            s.NombreGroupes = nombre;
            preparer(s, lanceur);
            menage = onCleanup(@() degager(s)); %#ok<NASGU>
            matlibre_copieAffichage('debut');
            fatale = [];
            try
                etape(s, 'runTestSuite', '', 1:numel(suite), @() lancerSuite(s));
            catch fatale
            end
            finirTout(s);
            r = rapporter(s);
            r.Texte = matlibre_copieAffichage('fin');
            r.Fatale = fatale;
        end
    end
end

function preparer(s, lanceur)
    for k = 1:numel(lanceur.PrebuiltFixtures)
        s.Prefabriquees{k} = lanceur.PrebuiltFixtures(k);
    end
    for g = lanceur.Greffons
        cadrePreparer(g{1}, s, lanceur);
    end
end

function resultats = lancerTout(lanceur, suite, ouvriers)
% La suite, en série si OUVRIERS est nul.
    s = matlab.unittest.internal.Session(suite, lanceur.Greffons);
    s.Parallele = ouvriers > 0 && ~isempty(suite);
    preparer(s, lanceur);
    tous = 1:numel(suite);
    % Même si la session s'interrompt (« dbquit », Ctrl-C).
    menage = onCleanup(@() degager(s)); %#ok<NASGU>
    if s.ArretErreurs
        desarmer = onCleanup(@() matlibre_arretTest('erreurs', -1)); %#ok<NASGU>
    end
    coeur = @() lancerSession(s, tous);
    if s.Parallele
        coeur = @() lancerGroupes(s, lanceur, ouvriers);
    end
    try
        etape(s, 'runSession', '', tous, coeur);
    catch err
        finirTout(s);
        rethrow(err);
    end
    resultats = s.resultats(tous);
end

function journal = ajouterAffichage(lanceur, arguments)
% Les greffons de l'affichage ; JOURNAL est le niveau des messages de LOG,
% que reprend celui qui garde les diagnostics. Sans OutputDetail
% (« Display level of test output »), l'avancement est au niveau 2 et les
% diagnostics au niveau 3.
    detail = [];
    journal = 1;
    if mod(numel(arguments), 2) ~= 0
        error('MATLAB:InputParser:ParamMissingValue', 'Name-value arguments must come in pairs.');
    end
    for k = 1:2:numel(arguments)
        switch lower(char(arguments{k}))
            case 'outputdetail'
                detail = matlab.unittest.internal.niveau(arguments{k + 1}, 0);
            case 'logginglevel'
                journal = matlab.unittest.internal.niveau(arguments{k + 1}, 0);
            otherwise
                error('MATLAB:InputParser:UnmatchedParameter', ...
                      '''%s'' is not a recognized parameter.', char(arguments{k}));
        end
    end
    avancement = detail;
    if isempty(detail)
        avancement = 2;
        detail = 3;
    end
    addPlugin(lanceur, matlab.unittest.plugins.TestRunProgressPlugin.withVerbosity(avancement));
    addPlugin(lanceur, matlab.unittest.plugins.DiagnosticsOutputPlugin( ...
                           'LoggingLevel', journal, 'OutputDetail', detail));
end

% ------------------------------------------------------------ la suite

function lancerSession(s, tous)
    etape(s, 'runTestSuite', '', tous, @() lancerSuite(s));
    etape(s, 'reportFinalizedSuite', '', tous, @() []);
end

function lancerGroupes(s, lanceur, ouvriers)
% La suite partagée entre les ouvriers du pool. Chaque groupe s'affiche
% d'un bloc quand il finit, sous l'en-tête que montre la page de
% runInParallel.
    bornes = partager(s.Suite, 3 * ouvriers);
    nombre = numel(bornes) - 1;
    s.NombreGroupes = nombre;
    fprintf('Split tests into %d groups and running them on %d workers.\n', nombre, ouvriers);
    suivant = 1;
    numeros = [];
    fatale = [];
    % Pendant que des groupes tournent, le dossier courant est le leur.
    depart = pwd;
    chezSoi = exigeSonDossier(s);
    while suivant <= nombre || ~isempty(s.Travaux)
        while suivant <= nombre && numel(s.Travaux) < ouvriers
            rangs = bornes(suivant) + 1:bornes(suivant + 1);
            dossier = s.Suite(rangs(1)).BaseFolder;
            if isempty(dossier) || ~isfolder(dossier)
                dossier = depart;
            end
            s.Travaux{end + 1} = matlibre_lancerIsole( ...
                dossier, @matlab.unittest.TestRunner.cadreGroupe, 1, lanceur, ...
                s.Suite(rangs), rangs, suivant, nombre);
            numeros(end + 1) = suivant; %#ok<AGROW>
            suivant = suivant + 1;
        end
        k = matlibre_attendreTravail(s.Travaux);
        r = fetchOutputs(s.Travaux{k});
        s.Groupe = numeros(k);
        s.Travaux(k) = [];
        numeros(k) = [];
        rangs = bornes(s.Groupe) + 1:bornes(s.Groupe + 1);
        fprintf('----------------\nFinished Group %d\n----------------\n%s', s.Groupe, r.Texte);
        if ~isempty(r.Fatale) && isempty(fatale)
            % Une assertion fatale arrête tout : les groupes partis
            % finissent, pour que leurs rangements passent.
            fatale = r.Fatale;
            suivant = nombre + 1;
        end
        if chezSoi
            matlibre_dansDossier(depart, @() finirGroupe(s, rangs, r));
        else
            finirGroupe(s, rangs, r);
        end
    end
    if ~isempty(fatale)
        rethrow(fatale);
    end
end

function finirGroupe(s, rangs, r)
    recevoir(s, rangs, r);
    etape(s, 'reportFinalizedSuite', '', rangs, @() []);
end

function bornes = partager(suite, voulus)
% Des groupes de tests qui se suivent, à peu près égaux, le K-ième allant de
% BORNES(K) + 1 à BORNES(K + 1). Une limite qui tombe près d'un changement
% de classe s'y cale, pour ne pas refaire une mise en place.
    n = numel(suite);
    nombre = min(n, voulus);
    taille = n / nombre;
    bornes = round((0:nombre) * taille);
    cles = arrayfun(@(t) [cleDeGroupe(t) ' ' t.CleClasse], suite, 'UniformOutput', false);
    changements = find(~strcmp(cles(1:end - 1), cles(2:end)));
    for k = 2:nombre
        [ecart, ou] = min(abs(changements - bornes(k)));
        if ~isempty(ecart) && ecart <= taille / 3
            bornes(k) = changements(ou);
        end
    end
    bornes = unique(bornes);
end

function lancerSuite(s)
% Les tests, groupés par classe, par fichier de fonctions ou par script.
% Quoi qu'il arrive, les fixations partagées se démontent et le dossier
% courant revient.
    fatale = [];
    k = 1;
    try
        while k <= numel(s.Suite)
            j = k;
            while j < numel(s.Suite) && ...
                    strcmp(cleDeGroupe(s.Suite(j + 1)), cleDeGroupe(s.Suite(k)))
                j = j + 1;
            end
            lancerGroupe(s, k:j);
            k = j + 1;
        end
    catch err
        fatale = err;
    end
    try
        retirerPartagees(s, false(1, numel(s.Partagees)));
    catch err
        if isempty(fatale)
            fatale = err;
        end
    end
    s.RetourDossier = [];
    if ~isempty(fatale)
        rethrow(fatale);
    end
    finaliser(s, 1:numel(s.Suite));
end

function cle = cleDeGroupe(t)
    if ~isempty(t.TestClass)
        cle = t.TestClass;
    elseif ~isempty(t.Fonctions)
        cle = ['fonctions:' t.Fichier];
    else
        cle = ['script:' t.Fichier];
    end
end

function lancerGroupe(s, indices)
    t = s.Suite(indices(1));
    if ~isempty(t.TestClass)
        nomClasse = t.TestClass;
        nomAffiche = nomClasse;
    elseif ~isempty(t.Fonctions)
        nomClasse = 'matlab.unittest.FunctionTestCase';
        nomAffiche = strtok(t.Name, '/');
    else
        nomClasse = 'matlab.unittest.internal.TestCaseScript';
        [~, nomAffiche] = fileparts(t.Fichier);
    end
    entrerDossier(s, t.BaseFolder);
    installerPartagees(s, t, indices);
    % Une classe qui change de dossier n'y laisse ni la suivante ni les
    % fixations partagées : Windows refuse d'effacer le dossier courant.
    depart = pwd;
    retour = onCleanup(@() revenir(depart)); %#ok<NASGU>
    etape(s, 'runTestClass', nomAffiche, indices, ...
          @() lancerClasse(s, indices, nomClasse, nomAffiche));
end

function revenir(dossier)
    if isfolder(dossier)
        cd(dossier);
    end
end

function entrerDossier(s, dossier)
% Le temps d'une classe, son dossier est le dossier courant et figure au
% chemin (« changes the current folder to the folder that defines the test
% content and adds it to the path »). Deux classes d'un même dossier se
% suivent sans en sortir : une fixation partagée peut l'avoir changé.
    if ~isempty(s.RetourDossier) && strcmp(s.Dossier, dossier)
        return;
    end
    retirerPartagees(s, false(1, numel(s.Partagees)));
    s.RetourDossier = [];
    if isempty(dossier) || ~isfolder(dossier)
        return;
    end
    avant = pwd;
    ajoute = ~any(strcmp(strsplit(path, pathsep), dossier));
    if ajoute
        addpath(dossier);
    end
    cd(dossier);
    s.Dossier = dossier;
    s.RetourDossier = onCleanup(@() retablirDossier(avant, dossier, ajoute));
end

function retablirDossier(avant, dossier, ajoute)
    cd(avant);
    if ajoute
        rmpath(dossier);
    end
end

function finaliser(s, indices)
% « A test result is finalized when no remaining test content can modify
% it » : les greffons l'apprennent.
    for i = indices(s.Fait(indices) & ~s.Fini(indices))
        s.Fini(i) = true;
        etape(s, 'reportFinalizedResult', s.Suite(i).Name, i, @() []);
    end
end

% ------------------------------------------------- les fixations partagées

function installerPartagees(s, t, indices)
% Celles que demande la classe de T : on garde, parmi les installées,
% celles qui conviennent, on démonte les autres, puis on installe ce qui
% manque, dans l'ordre où la classe les écrit.
    demandees = {};
    if ~isempty(t.TestClass)
        demandees = matlibre_fixationsTest(t.TestClass);
    end
    garder = false(1, numel(s.Partagees));
    s.DuGroupe = cell(1, numel(demandees));
    for d = 1:numel(demandees)
        if ~isa(demandees{d}, 'matlab.unittest.fixtures.Fixture')
            error('MatLibre:unittest:fixationsPartagees', ...
                  ['The SharedTestFixtures attribute of class ''%s'' must contain ' ...
                   'matlab.unittest.fixtures.Fixture objects.'], t.TestClass);
        end
        for p = 1:numel(s.Prefabriquees)
            if memes(s.Prefabriquees{p}, demandees{d})
                s.DuGroupe{d} = s.Prefabriquees{p};
                break;
            end
        end
        for p = 1:numel(s.Partagees)
            if isempty(s.DuGroupe{d}) && memes(s.Partagees{p}, demandees{d}) && ...
                    (garder(p) || ~cadreARefaire(s.Partagees{p}))
                garder(p) = true;
                s.DuGroupe{d} = s.Partagees{p};
            end
        end
    end
    retirerPartagees(s, garder);
    if isempty(s.Partagees) && ~isempty(s.RetourDossier)
        cd(s.Dossier);   % une fixation a pu en sortir
    end
    for d = 1:numel(demandees)
        if ~isempty(s.DuGroupe{d})
            continue;
        end
        nom = nomCourt(demandees{d});
        fixation = etape(s, 'createSharedTestFixture', nom, indices, @() demandees{d});
        cadreEntrer(fixation, s, nom, 'SharedTestFixture');
        s.Partagees{end + 1} = fixation;
        s.DuGroupe{d} = fixation;
        s.Courant = fixation;
        s.Description = '';
        etape(s, 'setupSharedTestFixture', nom, indices, @() poserPartagee(s, fixation));
    end
end

function oui = memes(installee, demandee)
    oui = strcmp(class(installee), class(demandee)) && cadreConvient(installee, demandee);
end

function nom = nomCourt(fixation)
    nom = regexprep(class(fixation), '^.*\.', '');
end

function poserPartagee(s, fixation)
    try
        cadreInstaller(fixation);
    catch err
        switch err.identifier
            case {'MatLibre:unittest:assertion', 'MatLibre:unittest:hypothese'}
                % déjà noté par la qualification
            case 'MatLibre:unittest:fatale'
                rethrow(err);
            otherwise
                cadreErreur(fixation, err);
        end
    end
    s.Description = fixation.SetupDescription;
end

function retirerPartagees(s, garder)
% Démonte, de la dernière à la première, les fixations que GARDER ne
% retient pas. Un échec y est celui du dernier test qui a tourné.
    fatale = [];
    for p = numel(garder):-1:1
        if garder(p)
            continue;
        end
        fixation = s.Partagees{p};
        s.Partagees(p) = [];
        s.Courant = fixation;
        s.Description = '';
        fixation.CadreTestsEchoues = fixation.CadreTestsEchoues || fixation.CadreEchoue;
        fixation.CadreEchoue = false;
        fixation.CadreIncomplet = false;
        fixation.CadreRaisons = {};
        try
            etape(s, 'teardownSharedTestFixture', nomCourt(fixation), s.Dernier, ...
                  @() oterPartagee(s, fixation));
        catch err
            if isempty(fatale)
                fatale = err;
            end
        end
        if ~isempty(s.Dernier)
            s.noter(s.Dernier, fixation.CadreEchoue, fixation.CadreIncomplet, ...
                    fixation.CadreRaisons);
        end
        fixation.CadreSession = [];
    end
    if ~isempty(fatale)
        rethrow(fatale);
    end
    if isempty(s.Partagees)
        finaliser(s, 1:numel(s.Suite));
    end
end

function oterPartagee(s, fixation)
    cadreRetirer(fixation);
    s.Description = fixation.TeardownDescription;
end

% ------------------------------------------------------------ une classe

function lancerClasse(s, indices, nomClasse, nomAffiche)
% Les tests d'une classe, d'un fichier de fonctions ou d'un script. Chaque
% jeu de ClassSetupParameter a sa mise en place.
    k = 1;
    while k <= numel(indices)
        j = k;
        cle = s.Suite(indices(k)).CleClasse;
        while j < numel(indices) && strcmp(s.Suite(indices(j + 1)).CleClasse, cle)
            j = j + 1;
        end
        lancerInstance(s, indices(k:j), nomClasse, [nomAffiche cle]);
        k = j + 1;
    end
end

function lancerInstance(s, indices, nomClasse, nomInstance)
% Un objet de la classe, sa mise en place, les tests d'INDICES, puis ses
% rangements.
    info = matlibre_methodesTest(nomClasse);
    entrees = matlibre_parametresTest(nomClasse).Entrees;
    classe = etapesDe(s.Suite(indices(1)), info, entrees);
    fatale = [];
    s.Arret = false;
    s.ErreurObjet = [];
    s.Modele = [];
    try
        s.Modele = etape(s, 'createTestClassInstance', nomInstance, indices, ...
                         @() creerModele(s, nomClasse, nomInstance));
    catch err
        s.ErreurObjet = err;
        s.Modele = [];
    end
    if ~isempty(s.Modele)
        s.Courant = s.Modele;
        s.Continuer = ~s.Modele.CadreIncomplet;
        if ~s.Continuer
            % Une fixation partagée manque : la classe ne se met pas en
            % place, et n'a rien à ranger.
            classe.TestClassTeardown = {};
        else
            try
                etape(s, 'setupTestClass', nomInstance, indices, ...
                      @() executer(s, s.Modele, 'TestClassSetup', classe.TestClassSetup, false));
            catch err
                fatale = err;
            end
        end
        s.Arret = ~s.Continuer;
    end
    if isempty(fatale)
        try
            for i = indices
                debut = tic;
                etape(s, 'runTest', s.Suite(i).Name, i, ...
                      @() lancerTest(s, i, info, entrees, debut));
                s.Dernier = i;
                % Rien ne peut plus changer ce résultat : ni rangement de la
                % classe, ni démontage d'une fixation partagée.
                if isempty(s.Partagees) && (isempty(s.Modele) || ...
                        (isempty(classe.TestClassTeardown) && ...
                         isempty(s.Modele.CadreDemontages)))
                    finaliser(s, i);
                end
                if s.Ouvrier
                    matlibre_cederDossier;
                end
            end
        catch err
            fatale = err;
        end
    end
    if ~isempty(s.Modele)
        % Les rangements de la classe : un échec y fait échouer le résultat
        % du dernier test (« a failure condition either in a test or in
        % setting up and tearing down test fixtures »).
        s.Courant = s.Modele;
        s.Modele.CadreTestsEchoues = s.Modele.CadreTestsEchoues || s.Modele.CadreEchoue;
        s.Modele.CadreEchoue = false;
        s.Modele.CadreIncomplet = false;
        s.Modele.CadreRaisons = {};
        try
            etape(s, 'teardownTestClass', nomInstance, indices(end), ...
                  @() ranger(s, s.Modele, 'TestClassTeardown', classe.TestClassTeardown));
        catch err
            if isempty(fatale)
                fatale = err;
            end
        end
        s.noter(indices(end), s.Modele.CadreEchoue, s.Modele.CadreIncomplet, ...
                s.Modele.CadreRaisons);
        s.Modele.CadreSession = [];
    end
    if ~isempty(fatale)
        rethrow(fatale);
    end
    if isempty(s.Partagees)
        finaliser(s, indices);
    end
end

function modele = creerModele(s, nomClasse, nomInstance)
% L'objet de la classe. L'échec d'une fixation partagée est celui de la
% classe, dont aucun test ne tourne.
    modele = feval(nomClasse);
    modele.CadreInteractif = false;
    modele.CadreSession = s;
    modele.CadreNomTest = nomInstance;
    modele.CadrePortee = 'TestClass';
    modele.CadrePartagees = s.DuGroupe;
    for f = s.DuGroupe
        modele.CadreAjouts = [modele.CadreAjouts, f{1}.CadreAjouts];
        if f{1}.CadreEchoue || f{1}.CadreIncomplet
            for raison = f{1}.CadreRaisons
                cadreNoter(modele, f{1}.CadreEchoue, f{1}.CadreIncomplet, raison{1});
            end
        end
    end
end

function etapes = etapesDe(t, info, entrees)
% Ce que le lanceur appelle autour du test T, dans l'ordre : pour chaque
% étape, une cellule de {cible, arguments} ; la cible est le nom d'une
% méthode, ou une poignée pour un test écrit en fonctions, ou un script.
    etapes = struct();
    if isempty(t.TestClass)
        f = t.Fonctions;
        if isempty(f)
            f = struct('setupOnce', [], 'setup', [], 'teardown', [], 'teardownOnce', [], ...
                       'Test', @(~) matlibre_lancerScript(t.Fichier, t.Section));
        end
        etapes.TestClassSetup = seule(f.setupOnce);
        etapes.TestMethodSetup = seule(f.setup);
        etapes.Test = seule(f.Test);
        etapes.TestMethodTeardown = seule(f.teardown);
        etapes.TestClassTeardown = seule(f.teardownOnce);
        return;
    end
    listes = {'TestClassSetup', info.TestClassSetup
              'TestMethodSetup', info.TestMethodSetup
              'Test', {t.ProcedureName}
              'TestMethodTeardown', fliplr(info.TestMethodTeardown)
              'TestClassTeardown', fliplr(info.TestClassTeardown)};
    for l = 1:size(listes, 1)
        noms = listes{l, 2};
        actions = cell(1, numel(noms));
        for k = 1:numel(noms)
            arguments = {};
            for e = entrees.(noms{k})
                rang = strcmp({t.Parameterization.Property}, e{1});
                if any(rang)
                    arguments{end + 1} = t.Parameterization(rang).Value; %#ok<AGROW>
                end
            end
            actions{k} = {noms{k}, arguments};
        end
        etapes.(listes{l, 1}) = actions;
    end
end

function actions = seule(poignee)
    actions = {};
    if ~isempty(poignee)
        actions = {{poignee, {}}};
    end
end

% ------------------------------------------------------------- un test

function lancerTest(s, i, info, entrees, debut)
% Un test sur sa copie de l'objet : mise en place, méthode de test,
% rangements ; ces derniers passent toujours.
    t = s.Suite(i);
    fatale = [];
    if isempty(s.Modele)
        % Le constructeur a échoué : chaque test le dit.
        entree = matlab.unittest.plugins.diagnosticrecord.ExceptionDiagnosticRecord( ...
            struct('Evenement', 'ExceptionThrown', 'Portee', 'TestMethod', 'Lieu', t.Name, ...
                   'Exception', {{s.ErreurObjet}}, 'Classes', {{}}, 'Ajouts', {{}}));
        enregistrer(s, entree);
        s.noter(i, true, true, {'Errored.'});
    elseif s.Arret
        s.noter(i, s.Modele.CadreEchoue, true, s.Modele.CadreRaisons);
    else
        tc = etape(s, 'createTestMethodInstance', t.Name, i, @() creerInstance(s, t));
        s.Courant = tc;
        etapes = etapesDe(t, info, entrees);
        s.Continuer = true;
        try
            etape(s, 'setupTestMethod', t.Name, i, ...
                  @() executer(s, tc, 'TestMethodSetup', etapes.TestMethodSetup, false));
            if s.Continuer
                etape(s, 'runTestMethod', t.Name, i, ...
                      @() executer(s, tc, 'Test', etapes.Test, false));
            end
        catch err
            fatale = err;
        end
        try
            etape(s, 'teardownTestMethod', t.Name, i, ...
                  @() ranger(s, tc, 'TestMethodTeardown', etapes.TestMethodTeardown));
        catch err
            if isempty(fatale)
                fatale = err;
            end
        end
        s.noter(i, tc.CadreEchoue, tc.CadreIncomplet, tc.CadreRaisons);
        tc.CadreSession = [];
    end
    s.Fait(i) = true;
    s.Duree(i) = toc(debut);
    if s.Echoue(i)
        if ~isempty(s.Modele)
            s.Modele.CadreTestsEchoues = true;
        end
        for f = s.DuGroupe
            f{1}.CadreTestsEchoues = true;
        end
    end
    if ~isempty(fatale)
        rethrow(fatale);
    end
end

function tc = creerInstance(s, t)
    tc = matlibre_copierObjet(s.Modele);
    tc.CadreNomTest = t.Name;
    tc.CadrePortee = 'TestMethod';
    tc.CadreDemontages = {};
    tc.CadreTestsEchoues = false;
end

function ranger(s, tc, genre, actions)
% Les méthodes de rangement, puis ce qu'a noté addTeardown.
    fatale = [];
    try
        executer(s, tc, genre, actions, true);
    catch err
        fatale = err;
    end
    try
        cadreDemonter(tc);
    catch err
        if isempty(fatale)
            fatale = err;
        end
    end
    if ~isempty(fatale)
        rethrow(fatale);
    end
end

function executer(s, tc, genre, actions, toutes)
% Appelle les ACTIONS d'une étape sur TC (voir etapesDe) ; la première qui
% s'arrête (assertion, hypothèse, erreur) arrête les suivantes, sauf si
% TOUTES (les rangements).
    fatale = [];
    for k = 1:numel(actions)
        cible = actions{k}{1};
        arguments = actions{k}{2};
        if s.VeutEvaluations
            nom = cible;
            if ~ischar(cible)
                nom = func2str(cible);
            end
            evaluer(s, genre, nom);
        end
        arret = [];
        try
            if s.ArretErreurs
                arret = matlibre_arretTest('erreurs', true);
            end
            if ischar(cible)
                tc.(cible)(arguments{:});
            else
                cible(tc, arguments{:});
            end
            err = [];
        catch err
        end
        if ~isempty(arret)
            matlibre_arretTest('erreurs', arret);
        end
        if isempty(err)
            continue;
        end
        s.Continuer = false;
        switch err.identifier
            case {'MatLibre:unittest:assertion', 'MatLibre:unittest:hypothese'}
                % déjà noté par la qualification
            case 'MatLibre:unittest:fatale'
                % Des rangements : les suivants passent quand même, puis
                % l'assertion fatale remonte.
                if ~toutes
                    rethrow(err);
                end
                if isempty(fatale)
                    fatale = err;
                end
            otherwise
                cadreErreur(tc, err);
        end
        if ~toutes
            return;
        end
    end
    if ~isempty(fatale)
        rethrow(fatale);
    end
end
