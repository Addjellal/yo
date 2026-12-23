% import, mfilename dans une methode, obj = obj@Parent, sous-classe
% d'MException, classes melangees, ObjectBeingDestroyed, findobj.
% Pages « import », « Function Precedence Order », « mfilename »,
% « Concatenating Objects of Different Classes », « handle.findobj »,
% « Handle Class Destructor ».
dossier = tempname;
mkdir(fullfile(dossier, '+pq', '+sous'));
nettoyage = onCleanup(@() ranger(dossier));
ecrire(dossier, '+pq/f.m', 'function r = f(x), r = 10*x; end');
ecrire(dossier, '+pq/sum.m', 'function r = sum(~), r = -1; end');
ecrire(dossier, '+pq/+sous/g.m', 'function r = g(), r = 7; end');
ecrire(dossier, '+pq/K.m', ['classdef K' 10 'properties, v = 0; end' 10 ...
    'properties (Constant), C = 42; end' 10 'methods' 10 ...
    'function o = K(x), if nargin, o.v = x; end, end' 10 ...
    'function r = nom(~), r = {mfilename, mfilename(''class'')}; end' 10 'end' 10 ...
    'methods (Static)' 10 'function r = st(x), r = x + 1; end' 10 'end' 10 'end']);
ecrire(dossier, '+pq/repmat.m', 'function r = repmat(varargin), r = -5; end');
mkdir(fullfile(dossier, '+pqq', '+pq'));
ecrire(dossier, '+pqq/+pq/f.m', 'function r = f(x), r = -x; end');
ecrire(dossier, 'pqscript.m', ['import pq.f' 10 'vuDuScript = f(3);']);
ecrire(dossier, 'pqaffecte.m', ['function pqaffecte()' 10 'import pq.f' 10 'f = 1;' 10 'end']);
ecrire(dossier, 'pqexception.m', ['classdef pqexception < MException' 10 ...
    'properties, valeur = 0; end' 10 'methods' 10 'function obj = pqexception(n)' 10 ...
    'obj = obj@MException(''pq:essai'', ''valeur %d'', n);' 10 'obj.valeur = n;' 10 'end' 10 ...
    'end' 10 'end']);
ecrire(dossier, 'pqa.m', ['classdef pqa' 10 'properties, v = 0; end' 10 'methods' 10 ...
    'function o = pqa(x), if nargin, o.v = x; end, end' 10 'end' 10 ...
    'methods (Access = private)' 10 'function r = ctranspose(~), r = 1; end' 10 'end' 10 'end']);
ecrire(dossier, 'pqb.m', ['classdef pqb' 10 'properties, w = 1; end' 10 'methods' 10 ...
    'function o = pqb(x), if nargin, o.w = x; end, end' 10 ...
    'function a = pqa(o), a = pqa(100*o.w); end' 10 'end' 10 'end']);
ecrire(dossier, 'pqh.m', ['classdef pqh < handle & matlab.mixin.Heterogeneous' 10 ...
    'properties, p = 0; n = ''abc''; end' 10 'events, Ev, end' 10 ...
    'methods, function m1(~), end, end' 10 'end']);
ecrire(dossier, 'pqhh.m', ['classdef pqhh < pqh' 10 ...
    'properties (Access = private), z = 1; end' 10 'end']);
addpath(dossier);

% --- import
egal(avant(), 10)
egal(joker(), {-1, 20, 30, [10 20], 'locale', 42, 5, 'pq.K'})
egal(imbriquee(), 7)
refuse(@() sansImport(), 'MATLAB:UndefinedFunction')
% Le nom court, et lui seul ; par feval, parfor, ?Classe et dans un bloc
% « arguments », mais pas dans ce que MatLibre appelle pour son compte.
egal(homonyme(), [20 -2])
egal(parAilleurs(), [10 20 30 40 50])
egal(typee(pq.K(4)), {'pq.K', 4, 'pq.K'})
egal(remplie(6), [6 6 6])
import pq.K
o = K(3); egal(o.v, 3), egal(K.C, 42)
import pq.K.st
egal(st(3), 4), g = @st; egal(g(4), 5)
import pq.*
egal(f(2), 20)
egal(import(), {'pq.K'; 'pq.K.st'; 'pq.*'})
clear import
assert(isempty(import()))
refuse(@() f(2), 'MATLAB:UndefinedFunction')
pqscript
egal(vuDuScript, 30), assert(isempty(import()))
run(fullfile(dossier, 'pqscript.m')), assert(isempty(import()))
refuse(@() eval('import pq.absent'), 'MATLAB:import:NotFound')
refuse(@() pqaffecte(), '')

% --- mfilename
egal(o.nom(), {'K', 'pq.K'}), egal(mfilename('class'), '')

% --- une exception garde sa classe
try
    throw(pqexception(4));
catch e
    assert(isa(e, 'pqexception') && isa(e, 'MException'))
    egal(e.message, 'valeur 4'), egal(e.valeur, 4), assert(isfield(e.stack, 'line'))
    try
        rethrow(e);
    catch e2
        egal(e2.valeur, 4)
    end
end
try, error('a:b', 'c'); catch e, egal(class(e), 'MException'), end

% --- classes melangees : la plus a gauche domine
x = [pqa(1) 3]; egal(class(x), 'pqa'), egal([x.v], [1 3])
x = [3 pqa(1)]; egal([x.v], [3 1])
x = [pqa(1) pqb(2)]; egal(class(x), 'pqa'), egal([x.v], [1 200])
x = [pqa(1); 5]; egal(size(x), [2 1])
x = pqa(1); x(3) = 9; egal([x.v], [1 0 9])
x(2) = pqb(1); egal(x(2).v, 100)
refuse(@() transposee(pqa), '')
v = [pqhh pqh pqhh]; egal(class(v), 'pqh'), egal(class(v(1)), 'pqhh'), egal(class(v(2)), 'pqh')

% --- ObjectBeingDestroyed
global pqjournal
pqjournal = {};
h = pqh;
addlistener(h, 'ObjectBeingDestroyed', @noter);
delete(h), delete(h)
egal(pqjournal, {'pqh', true, 'ObjectBeingDestroyed'})
clear global pqjournal
refuse(@() notify(pqh, 'ObjectBeingDestroyed'), '')

% --- findobj sur des objets « handle »
v = [pqh pqh pqhh pqh]; v(1).p = 3; v(3).p = 3;
nombre = @(varargin) numel(findobj(v, varargin{:}));
egal(size(findobj(v, 'p', 3)), [2 1]), egal(nombre(), 4)
egal([nombre('-isa', 'pqh') nombre('-class', 'pqhh') nombre('p', 3, '-not', '-class', 'pqhh')], ...
     [4 1 1])
egal([nombre('p', 0, '-or', '-regexp', 'n', '^a') nombre('-function', 'p', @(x) x > 2)], [4 2])
egal([nombre('-function', @(q) q.p == 0) nombre('-property', 'z')], [2 0])
egal([nombre('-method', 'm1') nombre('-event', 'Ev') nombre('-depth', 0, 'p', 3)], [4 4 2])
egal(nombre({'p', 3, '-xor', '-class', 'pqhh'}), 1)
vide = findobj(v, 'p', 99); assert(isempty(vide) && isa(vide, 'pqh'))
disp('objets et noms : ok')

function r = avant()
    r = f(1);
    import pq.f
end
function r = joker()
    import pq.*
    h = @() f(3);
    k = K(5);
    nu = K;   % sans parentheses
    assert(isequal({nu.v, class(K), class(feval(@() K))}, {0, 'pq.K', 'pq.K'}))
    r = {sum(3), f(2), h(), arrayfun(@(x) f(x), 1:2), locale(), K.C, k.v, class(k)};
end
function r = imbriquee()
    import pq.sous.g
    function interieur()
        r = g();
    end
    interieur();
end
function r = homonyme()
    import pqq.pq.f
    r = [pq.f(2) f(2)];
end
function r = parAilleurs()
    import pq.*
    r = [feval('f', 1) cellfun('f', {2}) 0 0 0];
    parfor k = 3:5
        r(k) = f(k);
    end
end
function r = typee(k)
    arguments
        k (1,1) K
    end
    import pq.K
    m = ?K;
    r = {class(k), k.v, m.Name};
end
function r = remplie(r)
    arguments
        r (1,3) double
    end
    import pq.*
    f(1);
end
function sansImport()
    f(1);
end
function r = locale()
    r = 'locale';
end
function r = transposee(x)
    r = x';
end
function noter(source, evenement)
    global pqjournal
    pqjournal = [pqjournal {class(source), isvalid(source), evenement.EventName}];
end
function ecrire(dossier, nom, texte)
    id = fopen(fullfile(dossier, nom), 'w');
    fprintf(id, '%s\n', texte);
    fclose(id);
end
function ranger(dossier)
    rmpath(dossier);
    rmdir(dossier, 's');
end
function egal(a, b)
    assert(isequal(a, b), 'obtenu %s, attendu %s', jsonencode(a), jsonencode(b));
end
function refuse(f, identifiant)
    leve = false;
    try
        f();
    catch e
        leve = isempty(identifiant) || strcmp(e.identifier, identifiant);
    end
    assert(leve, 'Une erreur %s etait attendue : %s', identifiant, func2str(f));
end
