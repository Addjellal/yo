function [ok, lignes] = evaluerContrainte(c, a, nie)
%EVALUERCONTRAINTE Évalue une contrainte que fournit MatLibre.
%   [OK, LIGNES] = matlab.unittest.internal.evaluerContrainte(C, VALEUR,
%   NIE) : OK dit si VALEUR satisfait C, une contrainte de
%   matlab.unittest.constraints ; LIGNES est son diagnostic, « HasSize
%   failed. », ou celui de ~C (« Negated HasSize failed. ») si NIE.
%   LIGNES ne se calcule que si on le demande.
%
%   Là où une qualification dit la même chose (IsTrue et verifyTrue), son
%   diagnostic sert aux deux.
%
%   Exemple :
%      c = matlab.unittest.constraints.HasLength(2);
%      matlab.unittest.internal.evaluerContrainte(c, [1 2], false)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT.
    morceaux = strsplit(class(c), '.');
    nom = morceaux{end};
    interdit = {};
    switch nom
        case {'IsTrue', 'IsFalse', 'IsEmpty', 'ReturnsTrue'}
            qualifications = struct('IsTrue', 'True', 'IsFalse', 'False', 'IsEmpty', 'Empty', ...
                                    'ReturnsTrue', 'ReturnsTrue');
            [ok, d] = qualifier(qualifications.(nom), {a});
            contraires = struct('IsTrue', 'The value must not evaluate to "true".', ...
                                'IsFalse', 'The value must not evaluate to "false".', ...
                                'IsEmpty', 'The value must not be empty.', 'ReturnsTrue', ...
                                'The function handle must not evaluate to "true".');
            contraire = contraires.(nom);
        case 'IsEqualTo'
            [ok, d] = egal(c, a);
            contraire = 'The values must not be equal.';
            interdit = {'Prohibited Value', c.Expected};
        case 'IsSameHandleAs'
            [ok, d] = qualifier('SameHandle', {a, c.ExpectedHandle});
            contraire = 'Values must not refer to the same handle.';
            interdit = {'Prohibited Handle Object', c.ExpectedHandle};
        case 'HasLength'
            [ok, d] = qualifier('Length', {a, c.Length});
            contraire = 'The value must not have the length specified.';
            interdit = {'Prohibited Length', c.Length};
        case 'HasSize'
            [ok, d] = qualifier('Size', {a, c.Size});
            contraire = 'The value must not have the size specified.';
            interdit = {'Prohibited Size', c.Size};
        case 'HasElementCount'
            [ok, d] = qualifier('NumElements', {a, c.Count});
            contraire = 'The value must not have the number of elements specified.';
            interdit = {'Prohibited Number of Elements', c.Count};
        case 'IsInstanceOf'
            [ok, d] = qualifier('InstanceOf', {a, c.Class});
            contraire = 'The value must not be an instance of the type specified.';
            interdit = {'Prohibited Type', nomDeClasse(c.Class)};
        case 'IsOfClass'
            [ok, d] = qualifier('Class', {a, c.Class});
            contraire = 'The value''s class must not be the class specified.';
            interdit = {'Prohibited Class', nomDeClasse(c.Class)};
        case 'IsGreaterThan'
            [ok, d] = qualifier('GreaterThan', {a, c.FloorValue});
            contraire = 'The value must not be greater than the value specified.';
            interdit = {'Value', c.FloorValue};
        case 'IsGreaterThanOrEqualTo'
            [ok, d] = qualifier('GreaterThanOrEqual', {a, c.FloorValue});
            contraire = 'The value must not be greater than or equal to the value specified.';
            interdit = {'Value', c.FloorValue};
        case 'IsLessThan'
            [ok, d] = qualifier('LessThan', {a, c.CeilingValue});
            contraire = 'The value must not be less than the value specified.';
            interdit = {'Value', c.CeilingValue};
        case 'IsLessThanOrEqualTo'
            [ok, d] = qualifier('LessThanOrEqual', {a, c.CeilingValue});
            contraire = 'The value must not be less than or equal to the value specified.';
            interdit = {'Value', c.CeilingValue};
        case 'Matches'
            [ok, d] = qualifier('Matches', {a, c.Expression});
            contraire = 'The value must not match the regular expression.';
            interdit = {'Regular Expression', c.Expression};
        case {'ContainsSubstring', 'StartsWithSubstring', 'EndsWithSubstring', 'IsSubstringOf'}
            [ok, d, contraire, interdit] = morceau(c, nom, a);
        case 'HasField'
            ok = isstruct(a) && isfield(a, char(c.Field));
            d = refus(a, 'The value must be a structure with the field specified.', ...
                      {'Expected Field', c.Field});
            contraire = 'The value must not have the field specified.';
            interdit = {'Prohibited Field', c.Field};
        case {'IsSameSetAs', 'IsSubsetOf', 'IsSupersetOf'}
            [ok, d, contraire, interdit] = ensembles(c, nom, a);
        case 'Eventually'
            [ok, d] = finalement(c, a);
            contraire = 'The function must never return a value that satisfies the constraint.';
        case 'Throws'
            [ok, d] = matlab.unittest.internal.verifier('verifyThrows', ...
                                                        {a, c.ExpectedException, ...
                                                         c.RequiredCauses, c.RespectSet}, ...
                                                        c.Nargout);
            contraire = '';
        case {'IssuesWarnings', 'IssuesNoWarnings'}
            [ok, d] = avertit(c, nom, a);
            contraire = '';
        otherwise
            [ok, texte, contraire] = constater(nom, a);
            d = refus(a, texte, {});
    end
    lignes = {};
    if nargout < 2
        return;
    end
    if nie
        lignes = [{['Negated ' nom ' failed.'], ['--> ' contraire], ''}, bloc('Actual Value', a)];
        if ~isempty(interdit)
            lignes = [lignes, bloc(interdit{:})];
        end
    else
        lignes = [{[nom ' failed.']}, d];
    end
end

function [ok, texte, contraire] = constater(nom, a)
% Les contraintes sans argument qui ne correspondent à aucune
% qualification. Leurs textes ne figurent pas sur les pages lues.
    switch nom
        case 'IsAnything'
            [ok, texte, contraire] = deal(true, '', 'No value satisfies the constraint.');
        case 'IsScalar'
            [ok, texte, contraire] = deal(isscalar(a), 'The value must be scalar.', ...
                                          'The value must not be scalar.');
        case 'IsReal'
            [ok, texte, contraire] = deal(isreal(a), 'The value must be real.', ...
                                          'The value must not be real.');
        case 'IsFinite'
            [ok, texte, contraire] = deal(all(isfinite(a(:))), ...
                                          'All elements of the value must be finite.', ...
                                          'At least one element must be nonfinite.');
        case 'IsSparse'
            [ok, texte, contraire] = deal(issparse(a), 'The value must be sparse.', ...
                                          'The value must not be sparse.');
        case 'IsValid'
            ok = isobject(a) && isa(a, 'handle') && all(reshape(isvalid(a), 1, []));
            [texte, contraire] = deal('The value must be a valid handle.', ...
                                      'The value must not be a valid handle.');
        case 'HasInf'
            [ok, texte, contraire] = deal(isnumeric(a) && any(isinf(a(:))), ...
                                          'At least one element must be Inf or -Inf.', ...
                                          'No element must be Inf or -Inf.');
        case 'HasNaN'
            [ok, texte, contraire] = deal(isnumeric(a) && any(isnan(a(:))), ...
                                          'At least one element must be NaN.', ...
                                          'No element must be NaN.');
        case 'HasMissing'
            [ok, texte, contraire] = deal(any(reshape(ismissing(a), 1, [])), ...
                                          'At least one element must be missing.', ...
                                          'No element must be missing.');
        case 'HasUniqueElements'
            [ok, texte, contraire] = deal(distincts(a), ...
                                          'The value must have only unique elements.', ...
                                          'The value must have repeated elements.');
        case 'IsFile'
            [ok, texte, contraire] = deal(estTexte(a) && isfile(a), ...
                                          'The value must be the path of a file.', ...
                                          'The value must not be the path of a file.');
        case 'IsFolder'
            [ok, texte, contraire] = deal(estTexte(a) && isfolder(a), ...
                                          'The value must be the path of a folder.', ...
                                          'The value must not be the path of a folder.');
        otherwise
            error('MatLibre:unittest:contrainte', ...
                  'MatLibre does not provide the constraint ''%s''.', nom);
    end
    ok = logical(ok);
end

function oui = distincts(a)
% Un tableau de caractères est un ensemble de caractères, une table un
% ensemble de lignes.
    if ~istable(a)
        oui = numel(unique(a)) == numel(a);
        return;
    end
    noms = a.Properties.VariableNames;
    rangs = zeros(height(a), numel(noms));
    for k = 1:numel(noms)
        v = a.(noms{k});
        if iscolumn(v)
            [~, ~, rang] = unique(v);
        else
            [~, ~, rang] = unique(v, 'rows');
        end
        rangs(:, k) = rang;
    end
    oui = size(unique(rangs, 'rows'), 1) == height(a);
end

% ------------------------------------------------------------ égalité

function [ok, d] = egal(c, a)
% IsEqualTo : la comparaison de verifyEqual, après avoir effacé ce que les
% options disent d'ignorer ; le diagnostic montre les valeurs entières.
    e = c.Expected;
    if c.IgnoringCase || c.IgnoringWhitespace || ~isempty(c.IgnoringFields)
        an = effacer(a, c);
        en = effacer(e, c);
    else
        an = a;
        en = e;
    end
    [ok, d] = selon(c.Within, an, en);
    if ok
        return;
    end
    if isstring(a) && isstring(e) && isscalar(a) && isscalar(e)
        d = {'--> The strings are not equal.'};
    else
        % Les raisons, sans les blocs « Actual Value: » qui les suivent.
        fin = find(strcmp(d, ''), 1);
        if ~isempty(fin)
            d = d(1:fin - 1);
        end
    end
    d = [d, {''}, bloc('Actual Value', a), bloc('Expected Value', e)];
    d = [{['--> ' comparateur(e) ' failed.']}, retrait(d)];
end

function [ok, d] = selon(tolerance, a, e)
% Une tolérance combinée par & veut les deux ; par |, l'une ou l'autre,
% élément par élément quand l'une est absolue et l'autre relative.
    if isa(tolerance, 'matlab.unittest.internal.ToleranceComposee')
        [t1, t2] = tolerance.Parties{:};
        if strcmp(tolerance.Genre, 'and')
            [ok, d] = selon(t1, a, e);
            if ok
                [ok, d] = selon(t2, a, e);
            end
            return;
        end
        absolue = 'matlab.unittest.constraints.AbsoluteTolerance';
        relative = 'matlab.unittest.constraints.RelativeTolerance';
        if isa(t1, absolue) && isa(t2, relative)
            [ok, d] = comparer(a, e, t1, t2);
        elseif isa(t1, relative) && isa(t2, absolue)
            [ok, d] = comparer(a, e, t2, t1);
        else
            [ok, d] = selon(t1, a, e);
            if ~ok
                [ok, d] = selon(t2, a, e);
            end
        end
    elseif isa(tolerance, 'matlab.unittest.constraints.AbsoluteTolerance')
        [ok, d] = comparer(a, e, tolerance, []);
    elseif isa(tolerance, 'matlab.unittest.constraints.RelativeTolerance')
        [ok, d] = comparer(a, e, [], tolerance);
    elseif isempty(tolerance)
        [ok, d] = qualifier('Equal', {a, e});
    else
        error('MatLibre:unittest:tolerance', ...
              'Within takes an AbsoluteTolerance or a RelativeTolerance.');
    end
end

function [ok, d] = comparer(a, e, absolue, relative)
% Les tolérances de chaque classe passent toutes : une structure ou une
% cellule peut mêler des double et des single.
    options = {};
    if ~isempty(absolue)
        options = {'AbsTol', absolue.Values};
    end
    if ~isempty(relative)
        options = [options, {'RelTol', relative.Values}];
    end
    [ok, d] = qualifier('Equal', [{a, e}, options]);
end

function v = effacer(v, c)
    if ischar(v) || isstring(v)
        if c.IgnoringCase
            v = lower(v);
        end
        if c.IgnoringWhitespace
            v = regexprep(v, '\s', '');
        end
    elseif iscell(v)
        for k = 1:numel(v)
            v{k} = effacer(v{k}, c);
        end
    elseif isstruct(v)
        ignores = intersect(fieldnames(v), cellstr(c.IgnoringFields));
        if ~isempty(ignores)
            v = rmfield(v, ignores);
        end
        for champ = reshape(fieldnames(v), 1, [])
            for k = 1:numel(v)
                v(k).(champ{1}) = effacer(v(k).(champ{1}), c);
            end
        end
    end
end

function nom = comparateur(e)
    if isnumeric(e)
        nom = 'NumericComparator';
    elseif ischar(e) || isstring(e)
        nom = 'StringComparator';
    elseif islogical(e)
        nom = 'LogicalComparator';
    elseif iscell(e)
        nom = 'CellComparator';
    elseif isstruct(e)
        nom = 'StructComparator';
    elseif istable(e)
        nom = 'TableComparator';
    else
        nom = 'ObjectComparator';
    end
end

% ------------------------------------------------- textes et ensembles

function [ok, d, contraire, interdit] = morceau(c, nom, a)
    switch nom
        case 'ContainsSubstring'
            [t, texte, etiquette] = deal(c.Substring, 'contain the substring', 'Substring');
        case 'StartsWithSubstring'
            [t, texte, etiquette] = deal(c.Prefix, 'start with the substring', 'Prefix');
        case 'EndsWithSubstring'
            [t, texte, etiquette] = deal(c.Suffix, 'end with the substring', 'Suffix');
        otherwise
            [t, texte, etiquette] = deal(c.Superstring, 'be a substring of the text', ...
                                         'Superstring');
    end
    contraire = ['The value must not ' texte '.'];
    interdit = {['Prohibited ' etiquette], t};
    ok = false;
    if ~estTexte(a)
        [~, d] = qualifier('Substring', {a, t});
        return;
    end
    [x, y] = deal(char(a), char(t));
    if c.IgnoringCase
        [x, y] = deal(lower(x), lower(y));
    end
    if c.IgnoringWhitespace
        [x, y] = deal(regexprep(x, '\s', ''), regexprep(y, '\s', ''));
    end
    switch nom
        case 'ContainsSubstring'
            if isempty(c.WithCount)
                ok = contains(x, y);
            else
                n = 0;
                if ~isempty(y)
                    n = numel(regexp(x, regexptranslate('escape', y)));
                end
                ok = n == c.WithCount;
                texte = sprintf('%s the specified number of times', texte);
            end
        case 'StartsWithSubstring'
            ok = strncmp(x, y, numel(y));
        case 'EndsWithSubstring'
            ok = numel(x) >= numel(y) && strcmp(x(end - numel(y) + 1:end), y);
        otherwise
            ok = contains(y, x);
    end
    if strcmp(nom, 'ContainsSubstring') && isempty(c.WithCount)
        d = refus(a, '', {'Expected Substring', t});
        d{1} = '--> The value does not contain the substring.';
    else
        d = refus(a, ['The value must ' texte '.'], {['Expected ' etiquette], t});
    end
end

function [ok, d, contraire, interdit] = ensembles(c, nom, a)
    switch nom
        case 'IsSameSetAs'
            e = c.ExpectedSet;
            ok = contenu(a, e) && contenu(e, a);
            texte = 'have the same elements as the set specified';
        case 'IsSubsetOf'
            e = c.Superset;
            ok = contenu(a, e);
            texte = 'be a subset of the set specified';
        otherwise
            e = c.Subset;
            ok = contenu(e, a);
            texte = 'be a superset of the set specified';
    end
    d = refus(a, ['The value must ' texte '.'], {'Expected Set', e});
    contraire = ['The value must not ' texte '.'];
    interdit = {'Prohibited Set', e};
end

function oui = contenu(a, b)
    if isempty(a)
        oui = true;
    elseif isempty(b)
        oui = false;
    else
        oui = all(reshape(ismember(a, b), 1, []));
    end
end

% ------------------------------------------------------------ fonctions

function [ok, d] = finalement(c, f)
% La fonction est rappelée jusqu'à ce que sa valeur convienne, ou que le
% délai passe.
    if ~isa(f, 'function_handle')
        ok = false;
        d = refus(f, 'The value must be a function handle.', {});
        return;
    end
    debut = tic;
    while true
        v = f();
        ok = c.Constraint.satisfiedBy(v);
        if ok || toc(debut) >= c.WithTimeoutOf
            break;
        end
        pause(0.01);
    end
    d = {};
    if ~ok
        detail = c.Constraint.getDiagnosticFor(v);
        lignes = matlab.unittest.internal.verifier('texteDiagnostic', {detail}, 0);
        lignes = lignes{1};
        d = [{sprintf(['--> The constraint was not satisfied within the timeout of %g ' ...
                       'second(s).'], c.WithTimeoutOf)}, retrait(lignes)];
    end
end

function [ok, d] = avertit(c, nom, f)
    if strcmp(nom, 'IssuesNoWarnings')
        [ok, d] = matlab.unittest.internal.verifier('verifyWarningFree', {f}, c.WhenNargoutIs);
        return;
    end
    attendus = reshape(cellstr(c.ExpectedWarnings), 1, []);
    strict = c.RespectingSet || c.RespectingCount || c.RespectingOrder || c.Exactly;
    if ~strict || ~isa(f, 'function_handle')
        [ok, d] = matlab.unittest.internal.verifier('verifyWarning', {f, attendus}, ...
                                                    c.WhenNargoutIs);
        return;
    end
    ecoute = matlibre_avertissements('debut');
    etat = warning('off', 'all');
    try
        if c.WhenNargoutIs == 0
            f();
        else
            [sorties{1:c.WhenNargoutIs}] = f(); %#ok<NASGU>
        end
    catch err
        warning(etat);
        matlibre_avertissements('fin', ecoute);
        rethrow(err);
    end
    warning(etat);
    emis = matlibre_avertissements('fin', ecoute);
    retenus = emis(ismember(emis, attendus));
    ok = all(ismember(attendus, emis));
    if c.Exactly
        ok = isequal(emis, attendus);
    end
    if c.RespectingSet
        ok = ok && numel(retenus) == numel(emis);
    end
    if c.RespectingCount
        ok = ok && isequal(sort(retenus), sort(attendus));
    end
    if c.RespectingOrder
        ok = ok && isequal(unique(retenus, 'stable'), unique(attendus, 'stable'));
    end
    d = {};
    if ~ok
        d = [{'--> The function handle did not issue the expected warning(s).', '    ', ...
              '    Actual Warning(s):'}, enLignes(emis), {'    Expected Warning(s):'}, ...
             enLignes(attendus)];
    end
end

% ------------------------------------------------------------ outils

function [ok, d] = qualifier(nom, arguments)
% La même question posée par une qualification.
    [ok, d] = matlab.unittest.internal.verifier(['verify' nom], arguments, 0);
end

function d = refus(a, texte, attendu)
    d = [{['--> ' texte], ''}, bloc('Actual Value', a)];
    if ~isempty(attendu)
        d = [d, bloc(attendu{:})];
    end
end

function c = bloc(etiquette, valeur)
    c = [{[etiquette ':']}, strsplit(matlibre_texteValeur(valeur), newline, ...
                                     'CollapseDelimiters', false)];
end

function c = retrait(c)
    for k = 1:numel(c)
        c{k} = ['    ' c{k}];
    end
end

function c = enLignes(noms)
    c = cellfun(@(x) ['        --> ''' x ''''], noms, 'UniformOutput', false);
end

function oui = estTexte(a)
    oui = (ischar(a) && (isrow(a) || isempty(a))) || (isstring(a) && isscalar(a));
end

function nom = nomDeClasse(c)
    if isstruct(c) && isfield(c, 'Name')
        nom = c.Name;
    else
        nom = char(c);
    end
end
