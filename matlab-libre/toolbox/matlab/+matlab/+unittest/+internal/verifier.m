function [reussi, cadre, test, sorties] = verifier(nomComplet, args, nsorties)
%VERIFIER Évalue une qualification de matlab.unittest.
%   [OK, CADRE, TEST, SORTIES] = matlab.unittest.internal.verifier(NOM,
%   ARGS, N) évalue la qualification NOM ('verifyEqual', 'assertTrue'...)
%   sur ARGS, les arguments qui suivent le TestCase. OK dit si elle passe ;
%   CADRE est le diagnostic du cadre (« Framework Diagnostic »), une ligne
%   par cellule, sans le retrait du bloc, et sans la ligne « verifyX
%   failed. » ; TEST est celui que donne l'appelant (« Test Diagnostic »),
%   une cellule de lignes pour chacun s'il y en a plusieurs, vide s'il n'y
%   en a pas, tel quel si la qualification passe ; SORTIES
%   les N valeurs que rendent verifyError, verifyWarning et
%   verifyWarningFree. Rien n'est écrit : c'est le TestCase qui affiche, et
%   qui décide de la suite.
%
%   Les messages sont ceux des pages de MathWorks (verifyEqual,
%   verifyTrue, verifySize...).
%
%   Exemple :
%      ok = matlab.unittest.internal.verifier('verifyTrue', {true}, 0)   % 1
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE.
    if strcmp(nomComplet, 'texteDiagnostic')
        % Les diagnostics de l'argument, évalués, pour LOG ou pour une
        % qualification qui passe : ils viennent dans OK, une cellule de
        % lignes pour chacun.
        test = exigerDiagnostic(args{1});
        reussi = textesDiagnostics(test{1});
        return;
    end
    nom = nomComplet;
    for prefixe = {'fatalAssert', 'assert', 'assume', 'verify'}
        if strncmp(nomComplet, prefixe{1}, numel(prefixe{1}))
            nom = nomComplet(numel(prefixe{1}) + 1:end);
            break;
        end
    end
    switch nom
        case 'Fail'
            arite = 0;
        case {'True', 'False', 'Empty', 'NotEmpty', 'ReturnsTrue', 'WarningFree'}
            arite = 1;
        case 'Throws'   % la contrainte Throws : la fonction, l'erreur, ses causes
            arite = 4;
        otherwise
            arite = 2;
    end
    if numel(args) < arite
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    valeurs = args(1:arite);
    reste = args(arite + 1:end);
    test = {};
    absTol = [];
    relTol = [];
    if strcmp(nom, 'Equal')
        % verifyEqual(tc, a, e, diagnostic, AbsTol=..., RelTol=...)
        if mod(numel(reste), 2) == 1
            test = exigerDiagnostic(reste{1});
            reste = reste(2:end);
        end
        for k = 1:2:numel(reste)
            switch lower(char(reste{k}))
                case 'abstol'
                    absTol = reste{k + 1};
                case 'reltol'
                    relTol = reste{k + 1};
                otherwise
                    error('MATLAB:InputParser:UnmatchedParameter', ...
                          '''%s'' is not a recognized parameter.', char(reste{k}));
            end
        end
    else
        if numel(reste) > 1
            error('MATLAB:TooManyInputs', 'Too many input arguments.');
        end
        if numel(reste) == 1
            test = exigerDiagnostic(reste{1});
        end
    end
    sorties = cell(1, nsorties);
    cadre = {};
    switch nom
        case 'Fail'
            reussi = false;
        case 'Equal'
            [reussi, raisons] = comparer(valeurs{1}, valeurs{2}, absTol, relTol);
            if ~reussi
                cadre = [raisons, {''}, bloc('Actual Value', valeurs{1}, ''), ...
                         bloc('Expected Value', valeurs{2}, '')];
            end
        case 'NotEqual'
            reussi = ~comparer(valeurs{1}, valeurs{2}, [], []);
            if ~reussi
                if isnumeric(valeurs{1})
                    raison = '--> The numeric values are equal using "isequaln".';
                else
                    raison = '--> The values are equal using "isequaln".';
                end
                cadre = [{raison, ''}, bloc('Actual Value', valeurs{1}, ''), ...
                         bloc('Prohibited Value', valeurs{2}, '')];
            end
        case {'True', 'False'}
            a = valeurs{1};
            attendu = strcmp(nom, 'True');
            reussi = islogical(a) && isscalar(a) && a == attendu;
            if ~reussi
                if ~islogical(a)
                    raison = sprintf('--> The value must be logical. It is of type "%s".', ...
                                     class(a));
                elseif ~isscalar(a)
                    raison = sprintf('--> The value must be scalar. It has a size of %s.', ...
                                     texteTaille(size(a)));
                else
                    raison = sprintf('--> The value must evaluate to "%s".', lower(nom));
                end
                cadre = [{raison, ''}, bloc('Actual Value', a, '')];
            end
        case {'Empty', 'NotEmpty'}
            a = valeurs{1};
            reussi = isempty(a) == strcmp(nom, 'Empty');
            if ~reussi
                if strcmp(nom, 'Empty')
                    raison = '--> The value must be empty.';
                    etiquette = 'Actual Value';
                else
                    raison = '--> The value must not be empty.';
                    etiquette = 'Actual Value';
                    if ischar(a)
                        etiquette = 'Actual char';
                    end
                end
                cadre = [{raison, sprintf('--> The value has a size of %s.', ...
                                          texteTaille(size(a))), ''}, bloc(etiquette, a, '')];
            end
        case 'Size'
            a = valeurs{1};
            reussi = isequal(size(a), double(valeurs{2}(:)'));
            if ~reussi
                cadre = [{'--> The value had an incorrect size.', '    '}, ...
                         bloc('Actual Size', size(a), '    '), ...
                         bloc('Expected Size', valeurs{2}, '    '), {''}, ...
                         bloc('Actual Value', a, '')];
            end
        case 'Length'
            a = valeurs{1};
            reussi = length(a) == valeurs{2};
            if ~reussi
                cadre = [{'--> The array has an incorrect length.', '    '}, ...
                         bloc('Actual Length', length(a), '    '), ...
                         bloc('Expected Length', valeurs{2}, '    '), {''}, ...
                         bloc('Actual Value', a, '')];
            end
        case 'NumElements'
            a = valeurs{1};
            reussi = numel(a) == valeurs{2};
            if ~reussi
                cadre = [{'--> The value did not have the correct number of elements.', ...
                          '    '}, ...
                         bloc('Actual Number of Elements', numel(a), '    '), ...
                         bloc('Expected Number of Elements', valeurs{2}, '    '), {''}, ...
                         bloc('Actual Value', a, '')];
            end
        case {'Class', 'InstanceOf'}
            a = valeurs{1};
            classe = nomDeClasse(valeurs{2});
            if strcmp(nom, 'Class')
                reussi = strcmp(class(a), classe);
                raison = '--> The value''s class is incorrect.';
                etiquette = 'Expected Class';
            else
                reussi = isa(a, classe);
                raison = '--> The value must be an instance of the expected type.';
                etiquette = 'Expected Type';
            end
            if ~reussi
                cadre = [{raison, '    ', '    Actual Class:', ['        ' class(a)], ...
                          ['    ' etiquette ':'], ['        ' classe], ''}, ...
                         bloc('Actual Value', a, '')];
            end
        case {'GreaterThan', 'GreaterThanOrEqual', 'LessThan', 'LessThanOrEqual'}
            [reussi, cadre] = inegalite(nom, valeurs{1}, valeurs{2});
        case {'Matches', 'Substring'}
            a = valeurs{1};
            motif = valeurs{2};
            estTexte = (ischar(a) && (isrow(a) || isempty(a))) || (isstring(a) && isscalar(a));
            if ~estTexte
                reussi = false;
                cadre = [{'--> The value must be an instance of the expected type.', '    ', ...
                          '    Actual Class:', ['        ' class(a)], '    Expected Type:', ...
                          '        string', ''}, bloc('Actual Value', a, '')];
            elseif strcmp(nom, 'Matches')
                reussi = ~isempty(regexp(char(a), char(motif), 'once', 'emptymatch'));
                if ~reussi
                    cadre = [{'--> The value does not match the regular expression.', ''}, ...
                             bloc('Actual Value', a, ''), bloc('Regular Expression', motif, '')];
                end
            else
                reussi = contains(char(a), char(motif));
                if ~reussi
                    cadre = [{'--> The value does not contain the substring.', ''}, ...
                             bloc('Actual Value', a, ''), bloc('Expected Substring', motif, '')];
                end
            end
        case {'Error', 'Throws'}
            [reussi, cadre, sorties] = verifierErreur(valeurs{1}, valeurs{2}, nsorties, ...
                                                      valeurs{3:end});
        case {'Warning', 'WarningFree'}
            if strcmp(nom, 'Warning')
                attendus = cellstr(valeurs{2});
            else
                attendus = {};
            end
            [reussi, cadre, sorties] = verifierAvertissement(valeurs{1}, attendus, ...
                                                             strcmp(nom, 'WarningFree'), nsorties);
        case 'ReturnsTrue'
            [reussi, cadre] = verifierRenvoi(valeurs{1});
        case 'SameHandle'
            [reussi, cadre] = memesPoignees(valeurs{1}, valeurs{2});
        case 'That'
            [reussi, cadre] = matlab.unittest.internal.contraindre(valeurs{1}, valeurs{2});
        otherwise
            error('MatLibre:unittest:qualificationInconnue', ...
                  'MatLibre does not provide the qualification ''%s''.', nomComplet);
    end
    % Le diagnostic de l'appelant ne s'évalue qu'en cas d'échec (« typically
    % only in the event of a test failure »).
    % Quand elle passe, il est rendu tel quel, dans une cellule.
    if ~reussi && ~isempty(test)
        test = textesDiagnostics(test{1});
    end
end

function [ok, r] = memesPoignees(a, e)
% verifySameHandle : même taille, et les mêmes objets terme à terme.
    r = {};
    ok = false;
    if ~isobject(a) || ~isa(a, 'handle')
        r = {'--> The value must be an instance of the expected type.', '    ', ...
             '    Actual Class:', ['        ' class(a)], '    Expected Type:', ...
             '        handle'};
    elseif ~isequal(size(a), size(e))
        r = [{'--> Sizes do not match.', '    '}, bloc('Actual size', size(a), '    '), ...
             bloc('Expected size', size(e), '    ')];
    else
        memes = isa(e, 'handle') && all(reshape(a == e, [], 1));
        if memes
            ok = true;
            return;
        elseif isscalar(a)
            r = {'--> Values do not refer to the same handle.'};
        else
            r = {'--> Some elements in the handle array refer to the wrong handle.'};
        end
    end
    r = [r, {''}, bloc('Actual Value', a, ''), bloc('Expected Handle Object', e, '')];
end

% ------------------------------------------------------------ égalité

function [ok, r] = comparer(a, e, absTol, relTol)
% Égalité stricte, celle d'IsEqualTo : même classe, même taille, mêmes
% valeurs, NaN égaux entre eux ; AbsTol ou RelTol relâchent la comparaison
% des valeurs numériques.
    r = {};
    if ~strcmp(class(a), class(e))
        ok = false;
        r = {'--> Classes do not match.', '    ', '    Actual Class:', ['        ' class(a)], ...
             '    Expected Class:', ['        ' class(e)]};
        return;
    end
    if ~isequal(size(a), size(e))
        ok = false;
        r = [{'--> Sizes do not match.', '    '}, bloc('Actual size', size(a), '    '), ...
             bloc('Expected size', size(e), '    ')];
        return;
    end
    if iscell(a)
        for k = 1:numel(a)
            [ok, sous] = comparer(a{k}, e{k}, absTol, relTol);
            if ~ok
                r = chemin(['{' texteIndice(size(a), k) '}'], sous, a{k}, e{k});
                return;
            end
        end
        ok = true;
        return;
    end
    if isstruct(a)
        champsA = fieldnames(a);
        champsE = fieldnames(e);
        if ~isequal(sort(champsA), sort(champsE))
            ok = false;
            r = {'--> The values are not equal using "isequaln".'};
            return;
        end
        for k = 1:numel(a)
            for c = 1:numel(champsA)
                [ok, sous] = comparer(a(k).(champsA{c}), e(k).(champsA{c}), absTol, relTol);
                if ~ok
                    lieu = ['.' champsA{c}];
                    if numel(a) > 1
                        lieu = ['(' texteIndice(size(a), k) ')' lieu];
                    end
                    r = chemin(lieu, sous, a(k).(champsA{c}), e(k).(champsA{c}));
                    return;
                end
            end
        end
        ok = true;
        return;
    end
    if isnumeric(a) && (isreal(a) ~= isreal(e) || issparse(a) ~= issparse(e))
        ok = false;
        r = {'--> The numeric values are not equal using "isequaln".'};
        return;
    end
    % Une tolérance ne vaut que pour des valeurs de sa classe (« applied
    % only to values of the same data type ») ; sinon elle est ignorée.
    ignoree = false;
    if isnumeric(a) && (~isempty(absTol) || ~isempty(relTol))
        absTol = deLaClasse(absTol, e);
        relTol = deLaClasse(relTol, e);
        if ~isempty(absTol) && ~strcmp(class(absTol), class(e))
            absTol = [];
            ignoree = true;
        end
        if ~isempty(relTol) && ~strcmp(class(relTol), class(e))
            relTol = [];
            ignoree = true;
        end
        ignoree = ignoree && isempty(absTol) && isempty(relTol);
    end
    if isnumeric(a) && (~isempty(absTol) || ~isempty(relTol))
        egaux = (a == e) | (isnan(a) & isnan(e));
        dansTolerance = false(size(a));
        if isinteger(e)
            % « abs(expected-actual) <= AbsTol » et « <= RelTol.*abs(
            % expected) », exacts : l'écart et les tolérances en uint64,
            % où ni la saturation de la classe (abs(intmin), un écart qui
            % la déborde) ni l'arrondi du double (deux int64 au-delà de
            % 2^53) ne les faussent. Un produit RelTol.*abs(expected) qui
            % sature à intmax('uint64') dépasse tout écart possible : la
            % réponse reste juste.
            ecart = ecartEntier(a, e);
            if ~isempty(absTol)
                dansTolerance = dansTolerance | ecart <= uint64(absTol);
            end
            if ~isempty(relTol)
                dansTolerance = dansTolerance | ecart <= uint64(relTol) .* moduleEntier(e);
            end
        else
            ecart = abs(double(e) - double(a));
            if ~isempty(absTol)
                dansTolerance = dansTolerance | ecart <= absTol;
            end
            if ~isempty(relTol)
                dansTolerance = dansTolerance | ecart <= relTol .* abs(double(e));
            end
        end
        bons = egaux | dansTolerance;
        ok = all(bons(:));
        if ~ok
            r = {'--> The numeric values are not equal using "isequaln".'};
            if ~isempty(absTol)
                r{end + 1} = '--> The error was not within absolute tolerance.';
            end
            if ~isempty(relTol)
                r{end + 1} = '--> The error was not within relative tolerance.';
            end
            r = [r, tableEchecs(a, e, ~bons, absTol, relTol)];
        end
        return;
    end
    ok = isequaln(a, e);
    if ~ok
        if isnumeric(a)
            r = {'--> The numeric values are not equal using "isequaln".'};
            if ignoree
                r{end + 1} = sprintf(['--> The tolerance was ignored. The tolerance as ' ...
                                      'specified does not support comparisons of %s ' ...
                                      'values.'], class(e));
            end
            r = [r, tableEchecs(a, e, ~((a == e) | (isnan(a) & isnan(e))), [], [])];
        else
            r = {'--> The values are not equal using "isequaln".'};
        end
    end
end

function tolerance = deLaClasse(tolerance, e)
% AbsoluteTolerance(1e-9, single(0.1)) donne une cellule de tolérances :
% celle de la classe de E, ou, à défaut, la première, qui sera ignorée.
    if ~iscell(tolerance) || isempty(tolerance)
        return;
    end
    rang = find(cellfun(@(x) strcmp(class(x), class(e)), tolerance), 1);
    if isempty(rang)
        rang = 1;
    end
    tolerance = tolerance{rang};
end

function r = chemin(lieu, sous, a, e)
% « Path to failure » : où, dans une cellule ou une structure, les valeurs
% diffèrent, puis le diagnostic de cet endroit, en retrait.
    r = [{['--> Path to failure: <Value>' lieu]}, retrait(sous, '    '), {'    '}, ...
         bloc(['Actual ' class(a)], a, '    '), bloc(['Expected ' class(e)], e, '    ')];
end

function r = tableEchecs(a, e, mauvais, absTol, relTol)
% « Failure table » : les éléments qui diffèrent, avec l'écart et l'écart
% relatif.
    r = {};
    if ~isreal(a) || ~isreal(e) || ~any(mauvais(:))
        return;
    end
    indices = find(mauvais(:));
    actuel = reshape(a(indices), [], 1);
    attendu = reshape(e(indices), [], 1);
    if isinteger(e)
        % Des entiers restent dans leur classe ; leur écart se calcule
        % exactement, puis en double : dans la classe il saturerait
        % (uint8(3) - uint8(10) vaut 0), en double l'écart de deux int64
        % au-delà de 2^53 se lirait nul.
        signe = 1 - 2 * double(actuel < attendu);
        ecart = signe .* double(ecartEntier(actuel, attendu));
    else
        actuel = double(actuel);
        attendu = double(attendu);
        ecart = actuel - attendu;
    end
    colonnes = {actuel, attendu, ecart, ecart ./ double(attendu)};
    noms = {'Actual', 'Expected', 'Error', 'RelativeError'};
    if numel(a) > 1
        colonnes = [{indices}, colonnes];
        noms = [{'Index'}, noms];
    end
    if ~isempty(relTol)
        colonnes{end + 1} = repmat(double(relTol(1)), numel(indices), 1);
        noms{end + 1} = 'RelativeTolerance';
    end
    if ~isempty(absTol)
        colonnes{end + 1} = repmat(double(absTol(1)), numel(indices), 1);
        noms{end + 1} = 'AbsoluteTolerance';
    end
    t = table(colonnes{:}, 'VariableNames', noms);
    texte = evalc('disp(t)');
    lignesTable = decouper(texte);
    while ~isempty(lignesTable) && isempty(strtrim(lignesTable{end}))
        lignesTable(end) = [];
    end
    r = [{'--> Failure table:'}, retrait(lignesTable, '    ')];
end

% ------------------------------------------------------------ inégalités

function [ok, cadre] = inegalite(nom, a, b)
    switch nom
        case 'GreaterThan'
            bons = a > b;
            relation = 'greater than';
            borne = 'minimum value';
            etiquette = 'Minimum Value (Exclusive)';
        case 'GreaterThanOrEqual'
            bons = a >= b;
            relation = 'greater than or equal to';
            borne = 'minimum value';
            etiquette = 'Minimum Value (Inclusive)';
        case 'LessThan'
            bons = a < b;
            relation = 'less than';
            borne = 'maximum value';
            etiquette = 'Maximum Value (Exclusive)';
        otherwise
            bons = a <= b;
            relation = 'less than or equal to';
            borne = 'maximum value';
            etiquette = 'Maximum Value (Inclusive)';
    end
    ok = all(bons(:));
    cadre = {};
    if ok
        return;
    end
    if isscalar(a) && isscalar(b)
        cadre = {sprintf('--> The value must be %s the %s.', relation, borne)};
    else
        if isscalar(b)
            raison = sprintf('--> Each element must be %s the %s.', relation, borne);
        else
            raison = sprintf(['--> Each element must be %s each corresponding element ' ...
                              'of the %s array.'], relation, borne);
        end
        cadre = [{raison, '    '}, bloc('Failing Indices', find(~bons(:))', '    ')];
    end
    cadre = [cadre, {''}, bloc('Actual Value', a, ''), bloc(etiquette, b, '')];
end

% ------------------------------------------------- erreurs, avertissements

function [ok, cadre, sorties] = verifierErreur(f, attendu, n, causes, ensemble)
% CAUSES, celles que l'erreur doit porter, où que ce soit dans l'arbre de ses
% causes (« the exception tree ») ; ENSEMBLE, vrai si elle n'en porte pas
% d'autre.
    if nargin < 5
        causes = {};
        ensemble = false;
    end
    sorties = cell(1, n);
    cadre = {};
    if ~isa(f, 'function_handle')
        ok = false;
        cadre = [mauvaisType(f), {''}, bloc('Actual Value', f, '')];
        return;
    end
    if isstruct(attendu) && isfield(attendu, 'Name')
        classe = attendu.Name;
        texteAttendu = ['?' classe];
    else
        classe = '';
        texteAttendu = ['''' char(attendu) ''''];
    end
    leve = false;
    try
        if n == 0
            f();
        else
            [sorties{1:n}] = f();
        end
    catch err
        leve = true;
    end
    if ~leve
        ok = false;
        cadre = [{'--> The function did not throw any exception.', '    ', ...
                  '    Expected Exception:', ['        ' texteAttendu], ''}, fonctionEvaluee(f)];
        return;
    end
    if isempty(classe)
        ok = strcmp(err.identifier, char(attendu));
    else
        ok = isa(err, classe);
    end
    if ok
        [ok, raisons] = causesTrouvees(err, causes, ensemble);
    else
        raisons = {'--> The function threw the wrong exception.', '    ', ...
                   '    Actual Exception:', ['        ''' err.identifier ''''], ...
                   '    Expected Exception:', ['        ' texteAttendu]};
        causes = {};
        ensemble = false;
    end
    if ok
        sorties(:) = {missing};
        return;
    end
    texteEvalue = func2str(f);
    if texteEvalue(1) ~= '@'
        texteEvalue = ['@' texteEvalue];
    end
    rapport = {};
    cadreTests = fileparts(fileparts(mfilename('fullpath')));
    if ~isempty(err.stack) && ~strcmp(err.stack(1).name, 'verifierErreur') && ...
            ~strncmp(err.stack(1).file, cadreTests, numel(cadreTests))
        rapport{end + 1} = sprintf('Error using %s (line %d)', err.stack(1).name, ...
                                   err.stack(1).line);
    elseif strncmp(texteEvalue, '@(', 2)
        rapport{end + 1} = ['Error using ' texteEvalue];
    end
    % Le message et les causes, sans la pile, qui est celle du cadre de tests.
    nue = MException(err.identifier, '%s', err.message);
    for k = 1:numel(err.cause)
        nue = addCause(nue, err.cause{k});
    end
    rapport = [rapport, decouper(getReport(nue))];
    cadre = [raisons, {'--> Actual Error Report:'}, retrait(rapport, '        '), {''}];
    if ~isempty(causes) || ensemble
        cadre = [cadre, {'Actual Error Structure:'}, arbreErreur(err, '    ', ''), {''}];
    end
    cadre = [cadre, fonctionEvaluee(f)];
end

function [ok, raisons] = causesTrouvees(err, attendues, ensemble)
    portees = arbreCauses(err);
    trouvees = false(1, numel(attendues));
    admises = false(1, numel(portees));
    for k = 1:numel(attendues)
        if isstruct(attendues)
            memes = cellfun(@(c) isa(c, attendues(k).Name), portees);
        else
            memes = cellfun(@(c) strcmp(c.identifier, attendues{k}), portees);
        end
        trouvees(k) = any(memes);
        admises = admises | memes;
    end
    raisons = {};
    if ~all(trouvees)
        raisons = {'--> The following causes were not found in the exception tree:'};
        for k = find(~trouvees)
            if isstruct(attendues)
                raisons{end + 1} = ['    --> ?' attendues(k).Name]; %#ok<AGROW>
            else
                raisons{end + 1} = ['    --> ''' attendues{k} '''']; %#ok<AGROW>
            end
        end
    end
    if ensemble && ~all(admises)
        raisons{end + 1} = ['--> The following causes were unexpectedly found in the ' ...
                            'exception tree:'];
        for k = find(~admises)
            raisons{end + 1} = ['    --> ''' portees{k}.identifier '''']; %#ok<AGROW>
        end
    end
    ok = isempty(raisons);
end

function causes = arbreCauses(err)
% Les causes de ERR, chacune suivie des siennes.
    causes = {};
    for k = 1:numel(err.cause)
        causes = [causes, err.cause(k), arbreCauses(err.cause{k})]; %#ok<AGROW>
    end
end

function lignes = arbreErreur(err, marge, fleche)
    lignes = {[marge fleche '?' class(err) ' ''' err.identifier '''']};
    if ~isempty(fleche)
        marge = [marge '    '];
    end
    for k = 1:numel(err.cause)
        lignes = [lignes, arbreErreur(err.cause{k}, marge, '--> ')]; %#ok<AGROW>
    end
end

function [ok, cadre, sorties] = verifierAvertissement(f, attendus, aucun, n)
% Les avertissements que F émet, muets pendant la vérification : tous les
% identifiants attendus doivent en être, les autres sont ignorés (page
% « verifyWarning »).
    sorties = cell(1, n);
    cadre = {};
    if ~isa(f, 'function_handle')
        ok = false;
        cadre = [mauvaisType(f), {''}, bloc('Actual Value', f, '')];
        return;
    end
    etat = warning('off', 'all');
    ecoute = matlibre_avertissements('debut');
    try
        if n == 0
            f();
        else
            [sorties{1:n}] = f();
        end
    catch err
        warning(etat);
        matlibre_avertissements('fin', ecoute);
        rethrow(err);
    end
    warning(etat);
    [identifiants, messages] = matlibre_avertissements('fin', ecoute);
    emis = ~isempty(identifiants);
    if aucun
        ok = ~emis;
        cadre = {};
        if ~ok
            cadre = {'--> The function issued warnings.', '    ', '    Warnings Issued:'};
            for k = 1:numel(identifiants)
                cadre = [cadre, {['        --> Identifier: "' identifiants{k} '"'], ...
                                 ['            Message: ' messages{k}]}]; %#ok<AGROW>
            end
            cadre = [cadre, {''}, fonctionEvaluee(f)];
        end
        return;
    end
    ok = emis && all(ismember(attendus, identifiants));
    if ok
        return;
    end
    enLignes = @(ids) cellfun(@(id) ['        --> ''' id ''''], reshape(ids, 1, []), ...
                              'UniformOutput', false);
    lignesAttendues = enLignes(attendus);
    if ~emis
        cadre = [{'--> The function handle did not issue any warnings.', '    ', ...
                  '    Expected Warning(s):'}, lignesAttendues];
    else
        cadre = [{'--> The function handle did not issue the expected warning(s).', '    ', ...
                  '    Actual Warning(s):'}, enLignes(identifiants), ...
                 {'    Expected Warning(s):'}, lignesAttendues];
    end
    cadre = [cadre, {''}, fonctionEvaluee(f)];
end

function [ok, cadre] = verifierRenvoi(f)
    if ~isa(f, 'function_handle')
        ok = false;
        cadre = [mauvaisType(f), {''}, bloc('Actual Value', f, '')];
        return;
    end
    v = f();
    ok = islogical(v) && isscalar(v) && v;
    cadre = {};
    if ok
        return;
    end
    if ~islogical(v)
        raison = sprintf(['--> The function handle did not return a logical value. The ' ...
                          'return value was of type "%s".'], class(v));
    elseif ~isscalar(v)
        raison = sprintf(['--> The function handle did not return a scalar. The return ' ...
                          'value had a size of %s.'], texteTaille(size(v)));
    else
        raison = '--> The function handle did not evaluate to "true".';
    end
    cadre = [{raison, '--> Returned value:'}, ...
             retrait(decouper(matlibre_texteValeur(v)), '    '), ...
             {''}, fonctionEvaluee(f)];
end

function r = mauvaisType(v)
    r = {'--> The value must be an instance of the expected type.', '    ', ...
         '    Actual Class:', ['        ' class(v)], '    Expected Type:', ...
         '        function_handle'};
end

function r = fonctionEvaluee(f)
    texte = func2str(f);
    if isempty(texte) || texte(1) ~= '@'
        texte = ['@' texte];
    end
    r = {'Evaluated Function:', '  function_handle with value:', '', ['    ' texte]};
end

% ------------------------------------------------------------ outils

function d = exigerDiagnostic(d)
% Le diagnostic de l'appelant : un texte, ou une fonction ; il est gardé
% tel quel et ne s'évalue qu'en cas d'échec.
    if ~(ischar(d) || isstring(d) || isa(d, 'function_handle') || ...
            isa(d, 'matlab.automation.diagnostics.Diagnostic'))
        error('MatLibre:unittest:diagnostic', ...
              ['MatLibre takes a diagnostic as text, as a function handle or as a ' ...
               'Diagnostic object.']);
    end
    d = {d};
end

function textes = textesDiagnostics(d)
% Les lignes de chaque diagnostic : un seul, ou un tableau de Diagnostic.
    if isa(d, 'matlab.automation.diagnostics.Diagnostic')
        textes = cell(1, numel(d));
        for k = 1:numel(d)
            textes{k} = texteDiagnostic({d(k)});
        end
    else
        textes = {texteDiagnostic({d})};
    end
end

function lignes = texteDiagnostic(d)
% Le texte d'un diagnostic : le texte même, ou ce qu'écrit la fonction
% quand on la lance (« the same as the text displayed at the command
% prompt when MATLAB runs the function »).
    d = d{1};
    if isa(d, 'matlab.automation.diagnostics.Diagnostic')
        diagnose(d);
        d = d.DiagnosticText;
    end
    if isa(d, 'function_handle')
        d = strtrim(evalc('feval(d)'));
    elseif isstring(d)
        d = strjoin(cellstr(d), newline);
    end
    lignes = decouper(d);
end

function c = bloc(etiquette, valeur, marge)
% « Actual Value: » suivi de la valeur telle que l'affiche MATLAB.
    c = [{[marge etiquette ':']}, retrait(decouper(matlibre_texteValeur(valeur)), marge)];
end

function c = retrait(c, marge)
    for k = 1:numel(c)
        c{k} = [marge c{k}];
    end
end

function c = decouper(texte)
    c = strsplit(char(texte), newline, 'CollapseDelimiters', false);
end

function t = texteTaille(dims)
    t = ['[' strjoin(arrayfun(@num2str, dims, 'UniformOutput', false), '  ') ']'];
end

function t = texteIndice(dims, k)
    if numel(dims) == 2 && min(dims) == 1
        t = num2str(k);
        return;
    end
    sous = cell(1, numel(dims));
    [sous{:}] = ind2sub(dims, k);
    t = strjoin(cellfun(@num2str, sous, 'UniformOutput', false), ',');
end

function nom = nomDeClasse(c)
    if isstruct(c) && isfield(c, 'Name')
        nom = c.Name;
    else
        nom = char(c);
    end
end

function d = ecartEntier(a, e)
% |a - e| exact, en uint64, pour des entiers de toute classe : ni la
% saturation de leur classe ni l'arrondi du double ne le faussent.
    if any(strcmp(class(e), {'uint8', 'uint16', 'uint32', 'uint64'}))
        a = uint64(a);
        e = uint64(e);
        d = max(a, e) - min(a, e);
        return;
    end
    a = int64(a);
    e = int64(e);
    haut = max(a, e);
    bas = min(a, e);
    d = zeros(size(haut), 'uint64');
    % De même signe, la différence tient dans int64 ; de signes opposés,
    % elle peut le déborder, et se compose de deux modules.
    meme = (haut >= 0) == (bas >= 0);
    d(meme) = uint64(haut(meme) - bas(meme));
    d(~meme) = uint64(haut(~meme)) + moduleEntier(bas(~meme));
end

function m = moduleEntier(x)
% |x| exact, en uint64 : abs(intmin('int64')) saturerait dans int64.
    if any(strcmp(class(x), {'uint8', 'uint16', 'uint32', 'uint64'}))
        m = uint64(x);
        return;
    end
    x = int64(x);
    m = zeros(size(x), 'uint64');
    negatif = x < 0;
    m(~negatif) = uint64(x(~negatif));
    m(negatif) = uint64(-(x(negatif) + 1)) + 1;
end
