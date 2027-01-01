% Les exceptions : causes, rapport, et la pile selon qui relance l'erreur.
% Les cas viennent des pages MException, addCause, getReport, rethrow, throw,
% throwAsCaller, error et assert.
disp('--- exceptions ---');

% « MATLAB generates the stack only when it throws the exception. »
ME = MException('monComposant:entree', 'il y a %d erreurs', 10);
assert(strcmp(ME.message, 'il y a 10 erreurs'));
assert(iscell(ME.cause) && isempty(ME.cause) && isempty(ME.Correction));
assert(isstruct(ME.stack) && isequal(size(ME.stack), [0 1]));
assert(isequal(fieldnames(ME.stack), {'file'; 'name'; 'line'}));
affiche = evalc('ME');
assert(contains(affiche, 'cause: {}') && contains(affiche, 'stack: [0×1 struct]') && ...
       contains(affiche, 'Correction: []'));

% --- l'exemple de la page addCause
A = [13 42; 7 20];
idx = [1 0 1; 0 1 0];
try
    A(idx);
    assert(false, 'l''indice 0 est refusé');
catch
    base = MException('MYFUN:BadIndex', 'Unable to index into array.');
    try
        assert(islogical(idx), 'MYFUN:notLogical', 'Indexing array is not logical.')
    catch cause1
        base = addCause(base, cause1);
    end
    base = base.addCause(MException('MYFUN:incorrectSize', 'Indexing array is too large.'));
end
assert(isequal(size(base.cause), [2 1]) && strcmp(base.cause{1}.identifier, 'MYFUN:notLogical'));
assert(strcmp(getReport(base), sprintf(['Unable to index into array.\n\nCaused by:\n' ...
       '    Indexing array is not logical.\n    Indexing array is too large.'])));
assert(strcmp(base.getReport('basic'), 'Unable to index into array.'));
try
    throw(base);
catch e
end
assert(isequal(size(e.cause), [2 1]), 'les causes suivent l''exception lancée');
rapport = getReport(e, 'extended', 'hyperlinks', 'off');
assert(startsWith(rapport, sprintf('Error using test_exceptions (line %d)\n', e.stack(1).line)) && ...
       endsWith(rapport, 'Indexing array is too large.'));
% La cause d'une cause se décale encore.
enfouie = addCause(MException('a:b', 'un'), addCause(MException('c:d', 'deux'), ...
                                                     MException('e:f', 'trois')));
assert(strcmp(getReport(enfouie), sprintf( ...
       'un\n\nCaused by:\n    deux\n\n    Caused by:\n        trois')));

% --- les pages throw et rethrow : la pile
[noms, lignes, rapport] = pileDe(@(e) throw(e));
assert(strcmp(noms{1}, 'test_exceptions>pileDe') && ~any(contains(noms, 'profond')), ...
       'throw : la pile part de throw');
[noms2, lignes2, rapport2] = pileDe(@(e) rethrow(e));
assert(strcmp(noms2{1}, 'test_exceptions>plusProfond') && ...
       strcmp(noms2{2}, 'test_exceptions>profond') && ...
       strcmp(noms2{3}, 'test_exceptions>pileDe') && numel(noms2) == numel(noms) + 2, ...
       'rethrow garde la pile de l''erreur');
assert(startsWith(rapport2, sprintf('Error using cat\n')) && ...
       contains(rapport2, 'V = cat(1, a, b);') && ~contains(rapport, 'V = cat(1, a, b);'));
assert(lignes2(3) < lignes(1), 'rethrow garde la ligne du premier appel');

% throwAsCaller : « as if it occurs within the calling function »
try
    exigerTexte(42, false);
catch e
end
assert(strcmp(e.stack(1).name, 'test_exceptions>verifierTexte') && ...
       strcmp(e.stack(2).name, 'test_exceptions>exigerTexte'));
try
    exigerTexte(42, true);
catch f
end
assert(strcmp(f.stack(1).name, 'test_exceptions>exigerTexte') && ...
       numel(f.stack) == numel(e.stack) - 1 && f.stack(1).line == e.stack(2).line);

% --- une classe dérivée de MException
try
    throw(ExceptionEssai(7));
catch e
end
assert(isa(e, 'ExceptionEssai') && e.Code == 7 && ~isempty(e.stack));
e = addCause(e, ExceptionEssai(8));
try
    rethrow(e);
catch f
end
assert(isa(f, 'ExceptionEssai') && f.cause{1}.Code == 8 && isequal(f.stack, e.stack));

% --- rethrow et error d'une structure : la pile donnée est gardée, un numéro
% de ligne non entier tronqué, NaN mis à zéro, rien de converti
pile = struct('file', '/a/b.m', 'name', 'b', 'line', 3.7);
for relance = {@rethrow, @error}
    try
        relance{1}(struct('message', 'a\nb %d', 'identifier', 'x:y', 'stack', pile));
    catch e
    end
    assert(strcmp(e.message, 'a\nb %d') && strcmp(e.identifier, 'x:y'));
    assert(isequal(e.stack, struct('file', '/a/b.m', 'name', 'b', 'line', 3)));
    pile.line = NaN;
    try
        relance{1}(struct('stack', pile));
    catch e
    end
    assert(e.stack.line == 0 && isempty(e.message));
    pile.line = 3.2;
    try
        relance{1}(struct('message', 'sans pile'));
    catch e
    end
    assert(strcmp(e.stack(1).name, 'test_exceptions'));
    assertError(@() relance{1}(struct('autre', 1)), ['MATLAB:' func2str(relance{1}) ':InvalidInput']);
end
assertError(@() rethrow(3), 'MATLAB:rethrow:InvalidInput');
assertError(@() getReport(ME, 'court'), 'MATLAB:MException:getReport:InvalidOption');

% --- la page error : tout est vide, rien n'est levé ; un seul argument n'est
% pas converti
error('');
error('', '');
error("");
assert(strcmp(messageDe(@() error('100%\n')), '100%\n'));
assert(strcmp(messageDe(@() error('m:n', 'a\nb')), sprintf('a\nb')));
assert(strcmp(messageDe(@() error('a\n%d', 3)), sprintf('a\n3')));

% --- la page assert : l'identifiant
[m, id] = messageDe(@() assert(false, 'quadraticSolver:root1Error', 'Error in first root'));
assert(strcmp(m, 'Error in first root') && strcmp(id, 'quadraticSolver:root1Error'));
[m, id] = messageDe(@() assert(false, 'a:b', 'reste %d', 3));
assert(strcmp(m, 'reste 3') && strcmp(id, 'a:b'));
[m, id] = messageDe(@() assert(false, 'Product is type %s, not double.', 'single'));
assert(strcmp(m, 'Product is type single, not double.') && ~strcmp(id, 'a:b'));

% Le nom d'une fonction imbriquée dans la pile : MATLAB affiche « Error in
% nesty/nestmini (line 5) » (MATLAB Answers 367901).
dossierImbriquees = fullfile(fileparts(mfilename('fullpath')), 'imbriquees');
addpath(dossierImbriquees);
try
    pileImbriquee('principale')
catch e
end
assert(isequal({e.stack(1:2).name}, {'pileImbriquee/dedans', 'pileImbriquee'}), ...
       'une imbriquée de la fonction principale');
assert(contains(getReport(e), 'Error using pileImbriquee/dedans (line 10)'), 'et son rapport');
try
    pileImbriquee('locale')
catch e
end
assert(isequal({e.stack(1:4).name}, {'pileImbriquee>locale/milieu/fond', ...
       'pileImbriquee>locale/milieu', 'pileImbriquee>locale', 'pileImbriquee'}), ...
       'une imbriquée d''une fonction locale');
rmpath(dossierImbriquees);

disp('exceptions : tout est bon');

function [noms, lignes, rapport] = pileDe(relance)
    try
        try
            profond([1 2 3], [1 2]);
        catch dedans
            if contains(func2str(relance), 'rethrow')
                rethrow(dedans);
            else
                throw(dedans);
            end
        end
    catch e
        noms = {e.stack.name};
        lignes = [e.stack.line];
        rapport = getReport(e);
    end
end

function V = profond(a, b)
    V = plusProfond(a, b);
end

function V = plusProfond(a, b)
    V = cat(1, a, b);
end

function exigerTexte(t, pourLAppelant)
    verifierTexte(t, pourLAppelant);
end

function verifierTexte(t, pourLAppelant)
    if ~ischar(t)
        ME = MException('essai:texte', 'Input must be char.');
        if pourLAppelant
            throwAsCaller(ME);
        else
            throw(ME);
        end
    end
end

function [m, id] = messageDe(f)
    m = '(rien)';
    id = '';
    try
        f();
    catch e
        m = e.message;
        id = e.identifier;
    end
end
