% test_poignees.m — les poignées vers une méthode de classe.
%
% Les formes des pages « Create Function Handle », « Class Methods for
% Graphics Callbacks » et « Listener Callback Syntax » : @methode,
% @objet.methode et @Classe.methodeStatique.
disp('--- poignees de methodes ---');

o = PoigneeMethodeEssai(3);

%% ---------------------------------------------------------------- @methode
% Rien ne désigne la méthode tant que la poignée n'a pas reçu d'objet.
f = @ajouter;
assert(isa(f, 'function_handle') && strcmp(func2str(f), 'ajouter'));
assert(f(o) == 3 && f(o, 4, 5) == 12);
[r, n] = f(o, 4, 5);
assert(r == 12 && n == 2, 'les sorties demandees passent');
assert(isequal(cellfun(@ajouter, {o, PoigneeMethodeEssai(8)}), [3 8]));
assert(feval(@ajouter, o, 1) == 4 && feval(str2func('ajouter'), o, 1) == 4);
i = functions(f);
assert(strcmp(i.function, 'ajouter') && isempty(i.file));
% « MATLAB considers function handles that you construct from the same named
% function to be equal » ; deux fonctions anonymes ne le sont jamais, sauf
% l'une copie de l'autre ; une imbriquée, si le même appel les a faites
% (page « Compare Function Handles »).
assert(isequal(f, @ajouter) && isequal(@sin, @sin) && ~isequal(@sin, @cos));
assert(isequal(@erreurAttendue, @erreurAttendue) && ~isequal(@sin, @(x) sin(x)));
a = @(x) x;
b = a;
assert(isequal(a, b) && ~isequal(a, @(x) x));
[h1, h2] = deuxPoignees(1);
[q1, ~] = deuxPoignees(1);
assert(isequal(h1, h2) && ~isequal(h1, q1));

% « When a function handle is invoked with one or more arguments, MATLAB
% determines the dominant argument » : la méthode d'un objet passe devant
% la fonction du même nom, native ou écrite dans un fichier.
g = @cos;
assert(g(0) == 1 && strcmp(g(o), 'cosinus de la classe'));
dossier = tempname();
mkdir(dossier);
nettoyage = onCleanup(@() oublier(dossier));
ecrire(fullfile(dossier, 'doublerEssai.m'), ...
       {'function r = doublerEssai(x)', 'r = 2 * x;', 'end'});
addpath(dossier);
h = @doublerEssai;
assert(h(4) == 8 && strcmp(h(o), 'methode de la classe'));
% Une fonction locale, elle, passe avant les méthodes (page « Function
% Precedence Order »).
h = @homonyme;
assert(strcmp(h(o), 'locale') && strcmp(o.homonyme(), 'methode'));

%% ---------------------------------------------------------- @objet.methode
f = @o.ajouter;
assert(strcmp(func2str(f), '@(varargin)o.ajouter(varargin{:})'));
assert(f() == 3 && f(4, 5) == 12);
[r, n] = f(4, 5);
assert(r == 12 && n == 2);
i = functions(f);
assert(strcmp(i.type, 'anonymous'));
% L'objet est retenu à la création : changer la variable n'y fait rien.
avant = o;
o = PoigneeMethodeEssai(100);
assert(f(1) == 4);
avant.Valeur = 7;            % un objet poignée reste partagé
assert(f(1) == 8);
o = avant;
% Dans une fonction, et dans une fonction anonyme.
assert(appliquer(@o.ajouter, 2) == 9);
k = @(x) appliquer(@o.ajouter, x);
assert(k(3) == 10);
% La variable l'emporte, même sur une classe du même nom.
assert(nomDeClasse(o) == 7);
% Un champ de structure qui porte une poignée s'appelle de même.
s.plusUn = @(x) x + 1;
f = @s.plusUn;
assert(f(1) == 2);

%% --------------------------------------------------- RAPPELS ET EVENEMENTS
ecouteur = o.ecouter();
notify(o, 'Sonne');
assert(isequal(o.Journal, {'noter'}));
delete(ecouteur);
ecouteur = addlistener(o, 'Sonne', @o.noter);
notify(o, 'Sonne');
assert(numel(o.Journal) == 2);
delete(ecouteur);

%% --------------------------------------------------- @Classe.methodeStatique
f = @PoigneeMethodeEssai.doublerStatiqueEssai;
assert(f(4) == 8);
assert(strcmp(func2str(f), 'PoigneeMethodeEssai.doublerStatiqueEssai'));
f = @PoigneeMethodeEssai;
v = f(9);
assert(v.Valeur == 9, 'le constructeur');

% --- la meme methode par un objet, qu'elle ne recoit pas ------------------
% « You can also invoke static methods using an instance of the class, like
% any method: obj = MyClass; value = obj.pi(.001); » (page « Static Methods »)
porteur = PoigneeMethodeEssai(3);
assert(porteur.doublerStatiqueEssai(4) == 8);
assert(isequal(porteur.recusStatiqueEssai(), {}) && isequal(porteur.recusStatiqueEssai, {}));
assert(isequal(porteur.recusStatiqueEssai(1, 'a'), {1, 'a'}));
f = @porteur.doublerStatiqueEssai;
assert(f(6) == 12);
boite.objet = porteur;
assert(boite.objet.doublerStatiqueEssai(5) == 10);
nom = 'doublerStatiqueEssai';
assert(porteur.(nom)(7) == 14);
valeur = 1;
assert(strcmp(porteur.nomStatiqueEssai(valeur), 'valeur'), 'inputname compte sans l''objet');

%% ------------------------------------------- ACCES ET PORTEE DE LA POIGNEE
% Créée dans la classe, la poignée d'une méthode privée s'appelle partout ;
% créée dehors, nulle part.
[f, g, h, k] = o.poignees();
assert(f(o) == 70 && g() == 70 && g(5) == 75 && h(1) == 1001 && k() == 10);
assert(cellfun(f, {o}) == 70);
f = @secret;
erreurAttendue(@() f(o), 'MATLAB:class:MethodRestricted');
f = @o.secret;
erreurAttendue(@() f(), 'MATLAB:class:MethodRestricted');

%% ------------------------------------------------------- UN NOM INTROUVABLE
% La poignée se crée, l'erreur vient à l'appel ; la fonction trouvée
% depuis convient.
f = @fonctionVenueDepuisEssai;
assert(strcmp(func2str(f), 'fonctionVenueDepuisEssai'));
e = erreurAttendue(@() f(1), 'MATLAB:UndefinedFunction');
assert(contains(e.message, 'fonctionVenueDepuisEssai'));
ecrire(fullfile(dossier, 'fonctionVenueDepuisEssai.m'), ...
       {'function r = fonctionVenueDepuisEssai(x)', 'r = x + 1;', 'end'});
rehash
assert(f(1) == 2);
% Elle ne désigne pas la fonction locale de qui l'appelle.
appelant = fullfile(dossier, 'appelantEssai.m');
ecrire(appelant, {'function r = appelantEssai(f)', 'r = f(1);', 'end', '', ...
                  'function r = localeDeLAppelantEssai(x)', 'r = x;', 'end'});
rehash
erreurAttendue(@() appelantEssai(@localeDeLAppelantEssai), 'MATLAB:UndefinedFunction');
% Deux niveaux : la poignée reste un nom, que rien ne désigne.
s.objet = o;
f = @s.objet.ajouter;
erreurAttendue(@() f(1), 'MATLAB:UndefinedFunction');
clear nettoyage

%% ------------------------------------- CE QUE DECLARE UNE POIGNEE
% « If the function includes varargin in its definition, then nargin returns
% the negative of the number of inputs » (page « nargin »), anonyme ou non.
assert(nargin(@(x) x) == 1 && nargin(@(x, y) x) == 2 && nargin(@() 1) == 0);
assert(nargin(@(varargin) 1) == -1 && nargin(@(x, varargin) 1) == -2);
% « @obj.methode » : -1, quoi que la méthode déclare (MATLAB Answers 96617).
p = PoigneeMethodeEssai(1);
assert(nargin(@p.cercle) == -1 && nargin(@p.carre) == -1 && nargout(@p.carre) == -1);
% Celles qui choisissent leur appel d'après ce nombre voient la méthode.
entrees = cellfun(@matlibre_entrees, {@p.cercle, @p.carre, @p.avecSuite, @p.toutEnsemble, ...
                                      @p.doublerStatiqueEssai, @p.recusStatiqueEssai, ...
                                      @(x, y) x, @(x, varargin) x, @(varargin) p.Valeur});
assert(isequal(entrees, [2 1 -2 -1 1 -1 2 -2 -1]));
figure('Visible', 'off');
h = ezplot(@p.cercle, [-2 2]);
hold on
attendue = fimplicit(@(x, y) x.^2 + y.^2 - 1, [-2 2]);
assert(strcmp(class(h), class(attendue)) && isequal(h.XData, attendue.XData), ...
       'ezplot : une methode de deux variables est une courbe implicite');
hold off
h = ezplot(@p.carre, [0 2]);
assert(max(abs(h.YData - h.XData.^2)) < 1e-12);
close all
% Une action de Stateflow reçoit l'entrée si sa méthode la déclare.
m = sfchart('poignees');
m = sfstate(m, 'A', @p.entrer, @p.sejourner);
[~, c] = sfrun(m, [4 7], struct('trace', ''));
assert(strcmp(c.trace, 'e47'), 'actions : %s', c.trace);

disp('ok');

function [h1, h2] = deuxPoignees(a)
    h1 = @lire;
    h2 = @lire;
    function r = lire
        r = a;
    end
end

function r = homonyme(~)
    r = 'locale';
end

function r = appliquer(f, x)
    r = f(x);
end

function r = nomDeClasse(PoigneeMethodeEssai)
    f = @PoigneeMethodeEssai.ajouter;
    r = f();
end

function ecrire(nom, lignes)
    identifiant = fopen(nom, 'w');
    fprintf(identifiant, '%s\n', lignes{:});
    fclose(identifiant);
end

function oublier(dossier)
    rmpath(dossier);
    rmdir(dossier, 's');
end

function e = erreurAttendue(f, identifiant)
    try
        f();
    catch e
        assert(strcmp(e.identifier, identifiant), 'erreur %s au lieu de %s : %s', ...
               e.identifier, identifiant, e.message);
        return
    end
    error('aucune erreur, %s attendue', identifiant);
end
