% Les blocs « arguments » et la validation des propriétés.
% Pages « arguments », « Function Argument Validation », « Validate
% Name-Value Arguments », « Validate Repeating Arguments », « Property Class
% and Size Validation », « Validate Property Values » et mustBe*.

dossier = tempname(); mkdir(dossier);
f = fopen(fullfile(dossier, 'ArgProp.m'), 'w');
fprintf(f, ['classdef ArgProp\n    properties\n' ...
    '        Valeur (1,1) double {mustBeNonnegative} = 0\n' ...
    '        Lieu (1,3)\n' ...
    '        Donnees {mustBeNumeric, mustBeFinite}\n' ...
    '        Mode {mustBeMember(Mode, {''lin'', ''cub''})} = ''lin''\n' ...
    '        Nom (1,:) char = ''abc'', Paire (2,2) string\n' ...
    '        Entier int8\n        Boite (1,2) cell\n        Lettres (1,2) char\n' ...
    '        Etat (1,1) ArgEtat\n' ...
    '    end\n    properties (SetAccess = private)\n        Prive = 1\n    end\n' ...
    '    methods\n        function o = ArgProp(v)\n            arguments\n' ...
    '                v (1,1) double = 5\n            end\n            o.Valeur = v;\n' ...
    '        end\n        function o = set.Entier(o, v)\n' ...
    '            assert(isa(v, ''int8'')); o.Entier = v;\n        end\n    end\nend\n']);
fclose(f);
f = fopen(fullfile(dossier, 'ArgFille.m'), 'w');
fprintf(f, 'classdef ArgFille < ArgProp\n    properties\n        Plus (1,1) {mustBePositive} = 1\n    end\nend\n');
fclose(f);
f = fopen(fullfile(dossier, 'ArgVide.m'), 'w');
fprintf(f, ['classdef ArgVide\n    properties\n        Fig matlab.ui.Figure\n' ...
    '        Fonc function_handle\n        Poignee handle\n    end\nend\n']);
fclose(f);
f = fopen(fullfile(dossier, 'ArgFaux.m'), 'w');
fprintf(f, 'classdef ArgFaux\n    properties\n        P (1,1) {mustBePositive}\n    end\nend\n');
fclose(f);
f = fopen(fullfile(dossier, 'ArgEtat.m'), 'w');
fprintf(f, 'classdef ArgEtat\n    enumeration\n        Marche, Arret\n    end\nend\n');
fclose(f);
addpath(dossier); rehash
menage = onCleanup(@() rmpath(dossier));

%% arguments de position : taille, classe, validateurs, valeur par défaut
assert(somme(1, 2) == 3 && somme(1) == 11 && somme("4", 1) == 5)
refuse(@() somme(), 'Not enough input arguments.')
refuse(@() somme(1, 2, 3), 'Too many input arguments.')
refuse(@() somme({1}), ['Invalid argument at position 1. Value must be double or be ' ...
                        'convertible to double.'])
refuse(@() somme([1 2]), 'Invalid argument at position 1. Size of value must be scalar.')
refuse(@() somme(1, -2), 'Invalid argument at position 2. Value must be positive.')
assert(isequal(double_de(3), [3 6]) && isequal(double_de(3, 1), [3 1]))
assert(ignore(1, 2) == 2)

%% la taille suit l'affectation indexée
assert(isequal(ligne([1; 2; 3]), [1 2 3]) && isequal(size(ligne([])), [1 0]))
refuse(@() ligne(magic(3)), 'Invalid argument at position 1. Size of value must be 1-by-N.')
assert(isequal(deuxTrois(5), 5 * ones(2, 3)) && isequal(deuxTrois(ones(2, 3)), ones(2, 3)))
refuse(@() deuxTrois(ones(3, 2)), 'Invalid argument at position 1. Size of value must be 2-by-3.')

%% nom = valeur : toujours facultatifs, le nom abrégé, le dernier l'emporte
s = trace(1, LineWidth=3);
assert(isequal(fieldnames(s), {'LineWidth'}) && s.LineWidth == 3)
s = trace(1, 'LineS', ":");
assert(s.LineWidth == 1 && s.LineStyle == ":")
s = trace(1, 'LineWidth', 2, 'linewidth', 4);
assert(s.LineWidth == 4 && ~isfield(s, 'LineStyle'))
refuse(@() trace(1, 'Line', 3), '')
refuse(@() trace(1, 'Zut', 3), '')
refuse(@() trace(1, 'LineWidth'), '')
refuse(@() trace(1, LineWidth=-1), 'Invalid name-value argument ''LineWidth''. Value must be positive.')

%% nargin ne compte que les arguments de position (page « nargin »)
assert(compter(3, 4) == 2 && compter(3, 4, 7.62) == 3 && compter(3, 4, 7.62, Format="bank") == 3)
assert(compter(3, 4, Format="bank") == 2)

%% arguments répétés
[n, x, y] = repeter(9, 1, "a", 2, "b");
assert(n == 5 && isequal(x, {1, 2}) && isequal(y, {"a", "b"}))
[n, x] = repeter(9);
assert(n == 1 && isequal(size(x), [1 0]))
refuse(@() repeter(9, 1), '')
refuse(@() repeter(9, 1, "a", [1 2], "b"), 'Invalid argument at position 4. Size of value must be scalar.')
assert(isequal(variables(1, "2", 3), {1, 2, 3}))
% Un validateur qui cite un autre argument repete lit celui du meme groupe.
assert(isequal(apparies([1 2], [3 4], 5, 6), {2, {[3 4], 6}}))
refuse(@() apparies([1 2], [3 4], 5, [6 7]), 'Invalid argument at position 4. tailles')

%% sorties
assert(sortie("3") == 3)
refuse(@() sortie(-3), 'Invalid output ''y''. Value must be positive.')

%% opts.?Classe : les propriétés publiques, avec leur validation
s = depuisClasse(1, Valeur=4, Entier=3.6);
assert(s.Valeur == 4 && s.Entier == 3.6 && ~isfield(s, 'Lieu'))
refuse(@() depuisClasse(1, Valeur=-4), ...
       'Invalid name-value argument ''Valeur''. Value must be nonnegative.')
refuse(@() depuisClasse(1, Prive=4), '')

%% « arguments » reste un nom de variable
arguments = 4;
assert(arguments == 4)

%% propriétés : valeurs implicites
% Une classe sans valeur vide a elle laisse la propriete vide.
p = ArgVide;
assert(isempty(p.Fig) && isempty(p.Fonc) && isempty(p.Poignee))
p.Fonc = @sin;
assert(p.Fonc(0) == 0)
p = ArgProp;
assert(p.Valeur == 5 && isequal(p.Lieu, [0 0 0]) && isequal(p.Donnees, []))
assert(isequal(size(p.Paire), [2 2]) && isstring(p.Paire) && isa(p.Entier, 'int8') && isempty(p.Entier))
assert(isequal(p.Boite, {[], []}) && isequal(p.Lettres, '  ') && p.Etat == ArgEtat.Marche)
refuse(@() ArgFaux, 'Error using implicit default value of property ''P'' of class ''ArgFaux''. Value must be positive.')

%% propriétés : écriture
p.Valeur = "123"; assert(isequal(p.Valeur, 123))
p.Nom = ['a'; 'b']; assert(isequal(p.Nom, 'ab'))
p.Entier = 1.8; assert(isequal(p.Entier, int8(2)))
p.Lieu = [1; 2; 3]; assert(isequal(p.Lieu, [1 2 3]))
p.Lieu(2) = 8; assert(isequal(p.Lieu, [1 8 3]))
p.Etat = 'arret'; assert(p.Etat == ArgEtat.Arret)
erreurP = sprintf('Error setting property ''Valeur'' of class ''ArgProp'':\n');
refuse(@() poser(p, 'Valeur', [10 20]), [erreurP 'Size of value must be scalar.'])
refuse(@() poser(p, 'Valeur', {1, 2}), [erreurP 'Value must be double or be convertible to double.'])
refuse(@() poser(p, 'Valeur', -10), ...
       'Error setting property ''Valeur'' of class ''ArgProp''. Value must be nonnegative.')
refuse(@() poser(p, 'Donnees', 'a'), ...
       'Error setting property ''Donnees'' of class ''ArgProp''. Value must be numeric.')
refuse(@() poser(p, 'Mode', 'cu'), sprintf(['Error setting property ''Mode'' of class ''ArgProp''. ' ...
       'Value\n    ''cu''\nmust be a member of this set:\n    ''lin''\n    ''cub''']))
refuse(@() poser(p, 'Lieu(4)', 1), '')
q = ArgFille; q.Plus = 3;
refuse(@() poser(q, 'Valeur', -1), ...
       'Error setting property ''Valeur'' of class ''ArgFille''. Value must be nonnegative.')

%% les validateurs : le vide passe, les messages de MATLAB
mustBePositive([]); mustBeGreaterThan([], 2); mustBeNonmissing('abc'); mustBeTextScalar("");
mustBeMember({'a', 'b'}, ["a" "b"]); mustBeMatrix([]); mustBeVectorOrEmpty(zeros(0, 3));
mustBeSorted([5 2 1], "descend"); mustBeBetween([0 5], 0, 5); mustBeFolder(tempdir);
refuse(@() mustBeA(3, ["string" "uint8"]), 'Value must be of the following types: ''string'' or ''uint8''.')
refuse(@() mustBeInRange(2, 0, 1), ...
       'Value must be greater than or equal to 0, and less than or equal to 1.')
refuse(@() mustBeBetween(0, 0, 5, "open"), 'Value must be within the range specified by 0 and 5.')
refuse(@() mustBeGreaterThan(1, 2), 'Value must be greater than 2.')
refuse(@() mustBeFile('zz.m'), 'These files do not exist: ''zz.m''.')
refuse(@() mustBeValidVariableName('8data'), 'These are not valid variable names: ''8data''.')
refuse(@() mustBeNonmissing([1 NaN]), 'Value must not have missing data.')
refuse(@() mustBeRow([1; 2]), 'Value must be a row vector.')
refuse(@() mustBeTextScalar({'a'}), 'Value must be a character vector or string scalar.')

%% un bloc mal écrit ne passe pas à l'analyse
mauvais = {'    arguments\n        z\n    end\n', ...                       % pas dans la signature
           '    arguments\n        a = 1\n        b\n    end\n', ...         % requis après facultatif
           '    arguments\n        a (1,1\n        b\n    end\n', ...
           '    x = 1;\n    arguments\n        a\n    end\n'};               % après du code
for k = 1:numel(mauvais)
    nom = sprintf('argMauvais%d', k);
    f = fopen(fullfile(dossier, [nom '.m']), 'w');
    fprintf(f, ['function ' nom '(a, b)\n' mauvais{k} 'end\n']); fclose(f);
    rehash
    refuse(@() feval(nom, 1, 2), '')
end

%% une fonction sans « end », dont le bloc en a un
f = fopen(fullfile(dossier, 'argSansFin.m'), 'w');
fprintf(f, ['function r = argSansFin(a)\n%% aide\narguments\n    a (1,1) double = 3 %% trois\nend\n' ...
            'r = autre(a);\nfunction r = autre(a)\nr = 2 * a;\n']); fclose(f);
rehash
assert(argSansFin() == 6 && argSansFin("4") == 8 && nargin('argSansFin') == 1)
disp('blocs arguments et validation des proprietes : ok')

% ---------------------------------------------------------------------
function o = poser(o, nom, v)
    if nom(end) == ')', o.Lieu(4) = v; else, o.(nom) = v; end
end
function refuse(f, message)
    leve = false;
    try
        f();
    catch e
        leve = true;
        if ~isempty(message)
            assert(strcmp(e.message, message), 'Attendu : %s\nObtenu : %s', message, e.message)
        end
    end
    assert(leve, 'Une erreur etait attendue : %s', func2str(f))
end
function r = somme(a, b)
    arguments
        a (1,1) double                      % requis
        b (1,1) double {mustBePositive} = 10
    end
    r = a + b;
end
function r = double_de(a, b)
    arguments
        a
        b = a * 2
    end
    r = [a b];
end
function r = ignore(~, b)
    arguments
        ~
        b
    end
    r = b;
end
function x = ligne(x)
    arguments
        x (1,:) double
    end
end
function x = deuxTrois(x)
    arguments
        x (2,3) double
    end
end
function o = trace(x, o)
    arguments
        x
        o.LineWidth (1,1) {mustBePositive, mustBeLessThan(o.LineWidth, 9)} = 1
        o.LineStyle (1,1) string {mustBeMember(o.LineStyle, ["-", ":"])}
    end
end
function n = compter(a, b, c, namedargs)
    arguments
        a
        b
        c = 1
        namedargs.Format
    end
    n = nargin;
end
function [n, x, y] = repeter(z, x, y)
    arguments
        z
    end
    arguments (Repeating)
        x (1,1) double
        y (1,1) string
    end
    n = nargin;
end
function n = apparies(x, y)
    arguments (Repeating)
        x (1,:) double
        y (1,:) double {memeTaille(x, y)}
    end
    n = {numel(x), y};
end
function memeTaille(x, y)
    if numel(x) ~= numel(y), error('essai:taille', 'tailles'); end
end
function r = variables(varargin)
    arguments (Repeating)
        varargin (1,1) double
    end
    r = varargin;
end
function y = sortie(x)
    arguments (Input)
        x
    end
    arguments (Output)
        y (1,1) double {mustBePositive}
    end
    y = x;
end
function o = depuisClasse(x, o)
    arguments
        x
        o.?ArgProp
        o.Entier
    end
end
