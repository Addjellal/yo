% test_classes.m — classes, méthodes et surcharge d'opérateurs.
disp('--- classes ---');

c = Compteur(5);
assert(strcmp(class(c), 'Compteur'));
assert(isobject(c));
assert(c.valeur == 5);
assert(c.pas == 1);

% Méthode appelée sur l'objet, puis en notation fonctionnelle.
c = c.incrementer();
assert(c.valeur == 6);
c = incrementer(c);
assert(c.valeur == 7);

% Sémantique de valeur : l'original n'est pas modifié.
d = c;
d = d.incrementer();
assert(c.valeur == 7 && d.valeur == 8);

% Surcharge d'opérateur.
e = c + d;
assert(strcmp(class(e), 'Compteur'));
assert(e.valeur == 15);

% Méthode rendant autre chose qu'un objet.
assert(strcmp(versTexte(e), 'Compteur(15)'));
assert(strcmp(e.versTexte(), 'Compteur(15)'));

% Constructeur sans argument : les valeurs par défaut s'appliquent.
f = Compteur();
assert(f.valeur == 0);

% Modification directe d'une propriété.
f.valeur = 42;
assert(f.valeur == 42);

% « help » et « doc » lisent aussi le bloc d'aide d'une classe : il est
% sous « classdef » comme celui d'une fonction est sous « function ».
% « help tf » repondait « 'tf' not found » des que tf est devenue une
% classe.
for nomClasse = {'tf', 'ss', 'duration'}
    fiche = matlibre_aide_structuree(nomClasse{1});
    assert(strcmp(fiche.Source, 'classe'));
    assert(~isempty(fiche.Resume));
    assert(~isempty(fiche.Fichier));
end
% Et les sections y sont decoupees, « Exemple : » compris — l'espace
% avant le deux-points empechait de reconnaitre l'en-tete.
ficheTf = matlibre_aide_structuree('tf');
assert(numel(ficheTf.Exemples) >= 2);
assert(any(strcmp(ficheTf.VoirAussi, 'zpk')));

%% -------------------------------------------------- classes a reference
% « classdef X < handle » : l'objet partage son etat avec ses copies.
% Sans cela, une methode qui ecrit dans l'objet travaillait sur une copie
% et son effet se perdait au retour.
compteurPartage = CompteurAReference();
compteurPartage.incrementer();
compteurPartage.incrementer();
assert(compteurPartage.n == 2);
autreVue = compteurPartage;
autreVue.incrementer();
assert(compteurPartage.n == 3);      % la meme chose, vue deux fois

%% -------------------------------------------------------- inputParser
analyseur = inputParser;
addRequired(analyseur, 'x', @isnumeric);
addParameter(analyseur, 'Ordre', 2, @(v) v > 0);
addParameter(analyseur, 'Nom', 'a');
addSwitch(analyseur, 'Vite');
parse(analyseur, 3, 'Ordre', 5, 'Vite');
assert(analyseur.Results.x == 3);
assert(analyseur.Results.Ordre == 5);
assert(strcmp(analyseur.Results.Nom, 'a'));
assert(analyseur.Results.Vite);
assert(isequal(analyseur.UsingDefaults, {'Nom'}));

% Un argument facultatif prend sa valeur par defaut quand il manque.
facultatif = inputParser;
addOptional(facultatif, 'n', 10);
parse(facultatif);
assert(facultatif.Results.n == 10);

% Un prefixe non ambigu suffit a nommer un parametre, comme dans MATLAB.
partiel = inputParser;
addParameter(partiel, 'Longueur', 1);
parse(partiel, 'Long', 7);
assert(partiel.Results.Longueur == 7);

% Ce qui n'est pas declare est refuse, sauf si l'on garde les inconnus.
refuse = false;
strict = inputParser;
addParameter(strict, 'a', 1);
try
    parse(strict, 'zz', 2);
catch
    refuse = true;
end
assert(refuse);
tolerant = inputParser;
addParameter(tolerant, 'a', 1);
tolerant.KeepUnmatched = true;
parse(tolerant, 'b', 2);
assert(tolerant.Unmatched.b == 2);

% Le validateur a le dernier mot.
valide = false;
controle = inputParser;
addParameter(controle, 'a', 1, @(v) v > 0);
try
    parse(controle, 'a', -1);
catch
    valide = true;
end
assert(valide);

%% ------------------------------------------------------------- memoize
carre = memoize(@(x) x ^ 2);
assert(carre(3) == 9);
assert(carre(3) == 9);
assert(carre(4) == 16);
compte = stats(carre);
assert(compte.TotalCalls == 3 && compte.CacheHits == 1);
clearCache(carre);
assert(stats(carre).CacheOccupancyPercent == 0);
% Desactive, il recalcule sans rien retenir.
carre.Enabled = false;
assert(carre(5) == 25);
% Plusieurs sorties passent par le cache elles aussi.
deuxSorties = memoize(@(a, b) deal(a + b, a * b));
[somme1, produit1] = deuxSorties(2, 3);
[somme2, produit2] = deuxSorties(2, 3);
assert(somme1 == 5 && produit1 == 6);
assert(somme2 == 5 && produit2 == 6);

%% ------------------------------------------------------------ subsasgn
% L'affectation indexee ecrite comme une donnee : c'est ce dont a besoin
% la methode subsasgn d'une classe pour poursuivre la chaine.
assert(isequal(subsasgn([1 2 3], substruct('()', {2}), 9), [1 9 3]));
structureEcrite = subsasgn(struct('a', struct('b', 1)), ...
                           substruct('.', 'a', '.', 'c'), 5);
assert(structureEcrite.a.c == 5 && structureEcrite.a.b == 1);
celluleEcrite = subsasgn({1, 2}, substruct('{}', {1}), 'x');
assert(strcmp(celluleEcrite{1}, 'x'));

%% -------------------------------------------------------------- builtin
% builtin court-circuite la surcharge : c'est la native qui repond.
assert(isequal(builtin('size', ones(2, 3)), [2 3]));
assert(builtin(@max, [1 5 2]) == 5);
natifRefuse = false;
try
    builtin('repelem', [1 2], 2);
catch
    natifRefuse = true;
end
assert(natifRefuse);

% Une classe qui definit « subsasgn » decide de ses affectations, y
% compris quand l'objet est range dans une cellule ou une structure.
% Auparavant l'affectation cherchait une propriete du meme nom et
% n'ecrivait rien.
t = table({'a'}, {[1 2]}, 'VariableNames', {'Nom', 'Valeur'});
paquet = repmat({t}, 1, 2);
paquet{1}.Valeur = {[9 9]};
assert(isequal(paquet{1}.Valeur{1}, [9 9]));
assert(isequal(paquet{2}.Valeur{1}, [1 2]));
enveloppe.contenu = t;
enveloppe.contenu.Valeur = {[7 7]};
assert(isequal(enveloppe.contenu.Valeur{1}, [7 7]));
assert(isequal(t.Valeur{1}, [1 2]));


% Une poignee vers un nom natif doit atteindre la methode de la classe,
% comme l'atteindrait un appel direct. Sans cela « cellfun(@double, ...) »
% appelait le natif, qui ne sait pas convertir un objet.
syms xPoignee
valeurSymbolique = sym(3);
assert(double(valeurSymbolique) == 3);
poigneeDouble = @double;
assert(poigneeDouble(valeurSymbolique) == 3);
poigneeChar = @char;
assert(strcmp(poigneeChar(valeurSymbolique), '3'));
assert(feval('double', valeurSymbolique) == 3);
% Et a travers CELLFUN et ARRAYFUN, qui est l'usage courant.
lot = {sym(1), sym(2), sym(4)};
assert(isequal(cellfun(@double, lot), [1 2 4]));
assert(isequal(cellfun(@char, lot, 'UniformOutput', false), {'1', '2', '4'}));
% Un objet sans la methode demandee laisse le natif faire son travail.
assert(poigneeDouble(int8(7)) == 7);
assert(poigneeDouble([1 2 3]) == [1 2 3]);
disp('poignees vers les methodes : ok');

%% --------------------------------------------------------- HERITAGE
% Une derivee recoit de son parent ses proprietes et ses methodes ; ce
% qu'elle redefinit l'emporte, et ISA la reconnait des deux classes.
d = FormeDerivee(3, 5);
assert(d.cote == 3);                       % la propriete du parent, posee
assert(d.hauteur == 5);                    % la sienne
assert(strcmp(d.nomDeBase, 'base'));       % avec sa valeur par defaut
assert(aire(d) == 9);                      % methode heritee
assert(perimetre(d) == 12);                % heritee aussi
assert(volume(d) == 45);                   % la sienne, qui appelle l'heritee
assert(strcmp(quiSuisJe(d), 'derivee'));   % la redefinition l'emporte
assert(strcmp(quiSuisJe(FormeDeBase(1)), 'base'));

% ISA remonte la chaine : un objet est de la classe de chacun de ses
% ancetres, c'est tout le propos de l'heritage.
assert(isa(d, 'FormeDerivee'));
assert(isa(d, 'FormeDeBase'));
assert(~isa(d, 'double'));
assert(~isa(FormeDeBase(1), 'FormeDerivee'));
assert(strcmp(class(d), 'FormeDerivee'));
assert(any(strcmp(superclasses(d), 'FormeDeBase')));
assert(any(strcmp(superclasses('FormeDerivee'), 'FormeDeBase')));
assert(isempty(superclasses('FormeDeBase')));

% Le constructeur du parent, appele sans argument, laisse les valeurs par
% defaut : « obj@Parent(...) » construit la part de parent, rien de plus.
sansArgument = FormeDerivee(7);
assert(sansArgument.cote == 7 && sansArgument.hauteur == 2);

% Le constructeur du parent ne s'herite pas : appeler FormeDerivee ne doit
% pas construire un FormeDeBase.
assert(strcmp(class(FormeDerivee(1)), 'FormeDerivee'));
% Une classe a poignee compte « handle » parmi ses ancetres, ce qui est
% la facon de savoir qu'elle se copie par reference.
f = memoize(@(x) x);
assert(isa(f, 'handle'));
assert(any(strcmp(superclasses(f), 'handle')));

%% ------------------------------------------ CLEARALLMEMOIZEDCACHES
% Une fonction memoisee retient ses resultats ; vider le cache les lui
% fait oublier. C'est necessaire quand ce dont elle depend change sans
% que ses arguments changent.
compteur = 0;
compter = memoize(@(x) x + 1);
compter(1);
compter(1);
avant = stats(compter);
assert(avant.CacheHits == 1);           % le second appel a ete retrouve
assert(avant.CacheOccupancyPercent > 0);
clearAllMemoizedCaches();
apres = stats(compter);
assert(apres.CacheOccupancyPercent == 0);
% Apres vidage, le meme appel est recalcule, non retrouve.
compter(1);
recalcul = stats(compter);
assert(recalcul.CacheHits == avant.CacheHits);
(compteur);   %#ok<VUNUS>

%% ------------------- ce qu'une classe declare se relit
% PROPERTIES existait seul de sa famille : METHODS, EVENTS et ENUMERATION
% manquaient, et le bloc « enumeration » etait analyse puis jete — ses
% membres se lisaient, et rien n'en restait.
assert(isequal(sort(methods('CouleurEssai')'), {'CouleurEssai', 'doublerCouleur'}));
assert(isequal(events('CouleurEssai')', {'Change', 'Efface'}));
% Comme dans MATLAB, ENUMERATION rend les membres, et leurs noms en second.
[~, nomsCouleurs] = enumeration('CouleurEssai');
assert(isequal(nomsCouleurs', {'Rouge', 'Vert', 'Bleu'}));
assert(isequal(properties('CouleurEssai')', {'code'}));
% Un objet repond comme sa classe.
assert(isequal(methods(CouleurEssai.Rouge), methods('CouleurEssai')));
% Une classe native n'a rien de declare : le dire vaut mieux qu'une erreur.
assert(isempty(methods('double')));

% METACLASS reunit tout en une structure.
description = metaclass(CouleurEssai.Rouge);
assert(strcmp(description.Name, 'CouleurEssai'));
assert(numel(description.PropertyList) == 1);
assert(numel(description.MethodList) == 2);
assert(numel(description.EventList) == 2);
assert(numel(description.EnumerationMemberList) == 3);
assert(isempty(description.SuperclassList));
% Et elle voit l'heritage.
assert(isequal(metaclass(FormeDerivee(1)).SuperclassList', {'FormeDeBase'}));
assert(metaclass(memoize(@(x) x)).HandleCompatible);
disp('reflexion : ok');

disp('heritage : ok');

%% ------------------- les paquets : +dossier
% Un dossier « +geo » sur le chemin fait un paquet : ses fonctions et ses
% classes se nomment « geo.f », « geo.Point », un « +unites » dedans
% « geo.unites.f ». Comme sous MATLAB, elles ne répondent pas à leur nom
% court. Le paquet se bâtit ici, dans un dossier temporaire.
racinePaquet = tempname();
mkdir(fullfile(racinePaquet, '+geo', '+unites'));
fichiersPaquet = {
    fullfile('+geo', 'Point.m'), {'classdef Point', '    properties', '        x = 0', ...
        '        y = 0', '    end', '    properties (Constant)', '        DIMENSION = 2', ...
        '    end', '    methods', '        function p = Point(x, y)', ...
        '            if nargin > 0', '                p.x = x;', '                p.y = y;', ...
        '            end', '        end', '        function d = norme(p)', ...
        '            d = hypot(p.x, p.y);', '        end', '    end', ...
        '    methods', '        function r = surDemande(p)', '            if nargout > 0', ...
        '                r = p.x;', '            end', '        end', '    end', ...
        '    methods (Static)', '        function p = origine()', ...
        '            p = geo.Point(0, 0);', '        end', ...
        '        function r = statiqueSurDemande()', '            if nargout > 0', ...
        '                r = 1;', '            end', '        end', '    end', 'end'}
    fullfile('+geo', 'Point3.m'), {'classdef Point3 < geo.Point', '    properties', ...
        '        z = 0', '    end', '    methods', '        function p = Point3(x, y, z)', ...
        '            p@geo.Point(x, y);', '            p.z = z;', '        end', ...
        '        function d = norme(p)', '            d = sqrt(p.x^2 + p.y^2 + p.z^2);', ...
        '        end', '    end', 'end'}
    fullfile('+geo', 'ecartOrigine.m'), {'function d = ecartOrigine(p)', '    d = p.norme();', 'end'}
    fullfile('+geo', '+unites', 'metres.m'), {'function m = metres(km)', ...
        '    m = 1000 * km;', 'end'}
    fullfile('+geo', 'surDemande.m'), {'function r = surDemande()', '    if nargout > 0', ...
        '        r = 1;', '    end', 'end'}
    fullfile('+geo', 'compte.m'), {'function n = compte()', '    n = nargout;', 'end'}
    };
for kP = 1:size(fichiersPaquet, 1)
    fid = fopen(fullfile(racinePaquet, fichiersPaquet{kP, 1}), 'w');
    fprintf(fid, '%s\n', fichiersPaquet{kP, 2}{:});
    fclose(fid);
end
addpath(racinePaquet);
p = geo.Point(3, 4);
assert(strcmp(class(p), 'geo.Point') && isa(p, 'geo.Point'), 'une classe de paquet porte son nom entier');
assert(geo.ecartOrigine(p) == 5, 'une fonction de paquet');
assert(geo.unites.metres(2) == 2000, 'un paquet dans un paquet');
assert(geo.Point.origine().x == 0, 'une methode statique de paquet');
assert(geo.Point.DIMENSION == 2, 'une constante de paquet');
vide = geo.Point.empty(0, 1);
assert(isequal(size(vide), [0 1]) && strcmp(class(vide), 'geo.Point'), 'le tableau vide d''une classe de paquet');
q = geo.Point3(1, 2, 2);
assert(strcmp(class(q), 'geo.Point3') && isa(q, 'geo.Point') && geo.ecartOrigine(q) == 3 && ...
       q.x == 1, 'une classe derivee d''une classe de paquet, et son p@geo.Point(x, y)');
assert(isequal(metaclass(q).SuperclassList', {'geo.Point'}), 'metaclass nomme le parent entier');
points(1) = geo.Point(1, 0);
points(2) = geo.Point(2, 0);
assert(isequal([points.x], [1 2]) && isequal({points.y}, {0, 0}), ...
       'la propriete d''un tableau d''objets est la liste des proprietes de chacun');
poignee = @geo.ecartOrigine;
assert(poignee(p) == 5, 'une poignee vers une fonction de paquet');
% En instruction, comme toute fonction, elles sont appelees sans sortie
% demandee : une sortie qu'elles ne posent que sur demande n'est pas due.
geo.surDemande();
geo.Point.statiqueSurDemande();
p.surDemande();
geo.compte();
assert(ans == 0, 'en instruction, nargout vaut 0, et la sortie posee va dans ans'); %#ok<NOANS>
assert(geo.compte() == 1 && geo.surDemande() == 1 && p.surDemande() == 3, ...
       'dans une expression, une sortie est demandee');
refuse = '';
try
    ecartOrigine(p); %#ok<NASGU>
catch err
    refuse = err.identifier;
end
assert(strcmp(refuse, 'MATLAB:UndefinedFunction'), ...
       'une fonction de paquet ne repond pas a son nom court');
rmpath(racinePaquet);
rmdir(racinePaquet, 's');
clear p q points poignee vide
disp('paquets : ok');

%% ------------------- accesseurs et constructeur herite
% Dans set.X, « obj.X = v » pose la propriété sans rappeler set.X ; dans
% get.X, « obj.X » la lit sans rappeler get.X. Et une classe dérivée sans
% constructeur passe ses arguments à celui de son parent.
dossierAccesseurs = tempname();
mkdir(dossierAccesseurs);
sourcesAccesseurs = {
    'ReglageDouble', {'classdef ReglageDouble < handle', '    properties', ...
        '        Valeur = 0', '        Ecritures = 0', '    end', '    methods', ...
        '        function set.Valeur(obj, v)', '            obj.Valeur = 2 * v;', ...
        '            obj.Ecritures = obj.Ecritures + 1;', '        end', ...
        '        function v = get.Valeur(obj)', '            v = obj.Valeur + 1;', ...
        '        end', '    end', 'end'}
    'ParentImplicite', {'classdef ParentImplicite', '    properties', ...
        '        valeur = -1', '        nombre = 0', '    end', '    methods', ...
        '        function o = ParentImplicite(v)', '            o.nombre = nargin;', ...
        '            if nargin > 0', '                o.valeur = v;', '            end', ...
        '        end', '    end', 'end'}
    'EnfantImplicite', {'classdef EnfantImplicite < ParentImplicite', '    properties', ...
        '        propre = 7', '    end', 'end'}
    };
for kA = 1:size(sourcesAccesseurs, 1)
    fid = fopen(fullfile(dossierAccesseurs, [sourcesAccesseurs{kA, 1} '.m']), 'w');
    fprintf(fid, '%s\n', sourcesAccesseurs{kA, 2}{:});
    fclose(fid);
end
addpath(dossierAccesseurs);
reglage = ReglageDouble;
reglage.Valeur = 5;
assert(reglage.Valeur == 11 && reglage.Ecritures == 1, ...
       'set.X et get.X posent et lisent leur propriete sans se rappeler');
enfant = EnfantImplicite(42);
assert(enfant.valeur == 42 && enfant.nombre == 1 && enfant.propre == 7 && ...
       isa(enfant, 'ParentImplicite'), 'sans constructeur, les arguments vont au parent');
enfantNu = EnfantImplicite();
assert(enfantNu.valeur == -1 && enfantNu.nombre == 0, 'et sans argument, le parent n''en recoit pas');
rmpath(dossierAccesseurs);
rmdir(dossierAccesseurs, 's');
clear reglage enfant enfantNu
disp('accesseurs et constructeur herite : ok');

%% ------------------- tableaux d'objets et de structures : reshape, repmat
% Un tableau de structures ou d'objets se remet en forme comme un autre ;
% un objet de valeur se répète par repmat. Un objet poignée, lui, ne se
% répète pas : ses copies désigneraient un même objet.
formes = [FormeDeBase(1), FormeDeBase(2), FormeDeBase(3), FormeDeBase(4)];
carre = reshape(formes, 2, 2);
assert(isequal(size(carre), [2 2]) && carre(2, 1).cote == 2 && carre(1, 2).cote == 3 && ...
       isa(carre, 'FormeDeBase'), 'reshape d''un tableau d''objets');
enColonne = reshape(formes, [], 1);
assert(isequal(size(enColonne), [4 1]) && enColonne(4).cote == 4, 'reshape avec []');
fiches = struct('n', {1, 2, 3, 4, 5, 6});
grille = reshape(fiches, 3, 2);
assert(isequal(size(grille), [3 2]) && grille(1, 2).n == 4 && grille(3, 2).n == 6, ...
       'reshape d''un tableau de structures');
refusReshape = '';
try
    reshape(fiches, 4, 2);
catch err
    refusReshape = err.identifier;
end
assert(strcmp(refusReshape, 'MATLAB:getReshapeDims:notSameNumel'), ...
       'le nombre d''elements ne change pas');
serie = repmat(FormeDeBase(7), 2, 3);
assert(isequal(size(serie), [2 3]) && serie(2, 3).cote == 7 && isa(serie, 'FormeDeBase'), ...
       'repmat d''un objet de valeur');
serie(1, 1).cote = 8;
assert(serie(2, 2).cote == 7, 'les copies sont independantes');
meme = CompteurAReference();
serie = repmat(meme, 1, 2);
serie(2).n = 5;
assert(meme.n == 5 && serie(1).n == 5, 'repmat d''un objet poignee le repete lui-meme');
clear formes carre enColonne fiches grille serie
disp('reshape et repmat de tableaux d''objets : ok');

%% ------------------- les tableaux d'objets « handle »
% Un tableau d'objets poignees porte les objets eux-memes : ce qu'on ecrit
% dans un element se voit de partout (« All copies of a handle object
% variable refer to the same underlying object »).
a = [CompteurAReference() CompteurAReference() CompteurAReference()];
a(1).n = 1;
seul = a(2);
seul.n = 2;
a(3).incrementer();
a(3).n = a(3).n + 2;
assert(isequal([a.n], 1:3), 'un element est l''objet, non sa copie');
b = a;
b(1).n = 10;
assert(a(1).n == 10, 'les copies du tableau designent les memes objets');
b(1) = CompteurAReference();
b(1).n = 7;
assert(a(1).n == 10 && b(1).n == 7, 'remplacer un element ne touche que ce tableau');
assert(isequal(a == seul, [false true false]) && isequal(a ~= b, [true false false]), ...
       '== compare les objets element par element');
assert(~any(a == 3) && ismember(seul, a) && isequal(a(2), seul), 'et rien d''autre');
rangs = {a', reshape(a, 3, 1), a(:), permute(a, [2 1])};
for k = 1:numel(rangs)
    assert(isequal(size(rangs{k}), [3 1]) && all(rangs{k}(2) == seul), 'mis en colonne');
end
tourne = fliplr(a);
assert(tourne(2) == seul && tourne(1) == a(3) && isequal(size(rot90(a)), [3 1]), 'retourne');
decale = circshift(a, 1);
assert(decale(3) == seul, 'decale');
a(1) = [];
assert(numel(a) == 2 && a(1) == seul, 'un element retire');
[a.n] = deal(20, 30);
assert(seul.n == 20 && isequal(a(2).n, 30), '[a.n] = deal(...) ecrit chaque objet');
for h = a
    h.incrementer();
end
arrayfun(@(h) h.incrementer(), a);
assert(isequal([a.n], [22 32]), 'for et arrayfun rendent les objets');
range.liste = a;
range.liste(1).n = 40;
boite = {a};
boite{1}(2).n = 41;
assert(isequal([a.n], [40 41]), 'dans une structure, dans une cellule');
% Les cases neuves viennent d'un seul appel du constructeur sans argument,
% une copie distincte chacune : « Creates unique handles for each element ».
neufs(4) = CompteurAReference();
neufs(1).n = 5;
neufs(6).n = 6;
assert(isequal([neufs.n], [5 0 0 0 0 6]) && neufs(2) ~= neufs(3), 'les trous sont des objets distincts');
carres = FormeDeBase(3);
carres(4) = FormeDeBase(9);
carres(5).cote = 2;
assert(isequal([carres.cote], [3 1 1 9 2]), 'pour une classe valeur aussi');
vides = CompteurAReference.empty;
vides(end + 1) = seul;
vides(1).n = 50;
assert(seul.n == 50 && isscalar(vides), 'un tableau vide qui grandit');
leve = '';
try
    a.n = 3;
catch err
    leve = err.identifier;
end
assert(strcmp(leve, 'MATLAB:TooManyOutputs'), 'a.n = v sur un tableau');
assert(contains(evalc('a'), '1×2 CompteurAReference array with properties:'), 'affichage');
% « 0x5 EmployeeInfo array with properties: », par disp aussi
videObjets = CompteurAReference.empty(0, 5);
assert(contains(evalc('videObjets'), '0×5 CompteurAReference array with properties:'));
assert(contains(evalc('disp(videObjets)'), '0×5 CompteurAReference array with properties:'));
assert(isempty(evalc('disp(struct([]))')) && isempty(evalc('disp([])')));
% delete appelle la methode sur chaque objet, isvalid repond element par element.
delete(a(1));
assert(isequal(isvalid(a), [false true]) && ~isvalid(seul), 'isvalid element par element');
delete(a);
assert(~any(isvalid(a)), 'delete d''un tableau');
fichier = [tempname '.mat'];
neufs = neufs(5:6);
save(fichier, 'neufs', 'carres');
lu = load(fichier);
delete(fichier);
q = lu.neufs(2);
q.n = 12;
assert(isequal([lu.neufs.n], [0 12]) && isequal(lu.carres(4).cote, 9), 'relus d''un fichier MAT');
clear a b neufs q carres h lu range boite vides rangs tourne decale seul meme serie
% L'affichage appelle les accesseurs, ceux des proprietes Dependent aussi ;
% celle dont l'accesseur echoue ne se montre pas.
montre = evalc('j = AfficheAccesseurEssai()');
assert(~isempty(regexp(montre, 'cote: 2\s+aire: 4\s+texte: ''\[a\]''\s*$', 'once')), montre);
montre = evalc('j = [j j]');
assert(~isempty(regexp(montre, 'cote\s+aire\s+perdue\s+texte\s*$', 'once')), montre);
clear j montre
disp('tableaux d''objets poignees : ok');

%% ------------------- les énumérations
% Un membre d'énumération est un objet de sa classe : il se compare aux
% autres membres et à son nom ; une énumération entière calcule sur ses
% valeurs, dans sa classe de base.
j = JourEssai.Mardi;
assert(isa(j, 'JourEssai') && isenum(j) && ~isenum(2) && strcmp(class(j), 'JourEssai'));
assert(j == JourEssai.Mardi && j ~= JourEssai.Lundi && j == 'Mardi');
assert(int32(j) == 2 && isa(int32(j), 'int32') && double(j) == 2 && strcmp(char(j), 'Mardi'));
assert(j > JourEssai.Lundi && j + 1 == 3 && isa(j + 1, 'int32') && -j == -2);
assert(isa(j, 'int32') && isa(j, 'integer') && isa(j, 'numeric'));
semaine = [JourEssai.Lundi, JourEssai.Mardi, JourEssai.Mercredi];
assert(isequal(size(semaine), [1 3]) && isequal(semaine == JourEssai.Mardi, [false true false]));
assert(isequal(int32(semaine), int32([1 2 3])) && semaine(3) == JourEssai.Mercredi);
assert(isequal(cellstr(semaine), {'Lundi', 'Mardi', 'Mercredi'}));
assert(isequal(string(semaine), ["Lundi", "Mardi", "Mercredi"]));
assert(isequal(char([JourEssai.Lundi; JourEssai.Mardi]), ['Lundi'; 'Mardi']));
[membres, noms] = enumeration('JourEssai');
assert(isequal(noms, {'Lundi'; 'Mardi'; 'Mercredi'}) && numel(membres) == 3 && ...
       membres(2) == JourEssai.Mardi && isequal(size(membres), [3 1]));
[~, nomsObjet] = enumeration(j);
assert(isequal(nomsObjet, noms));
% « Jour(3) », « Jour('Lundi') » : des valeurs et des noms devenus membres
assert(JourEssai(3) == JourEssai.Mercredi && JourEssai('Lundi') == JourEssai.Lundi);
assert(isequal(JourEssai([1 3]) == [JourEssai.Lundi, JourEssai.Mercredi], [true true]));
switch j
    case JourEssai.Lundi
        choix = 1;
    case {JourEssai.Mardi, JourEssai.Mercredi}
        choix = 2;
    otherwise
        choix = 0;
end
assert(choix == 2);
switch j
    case 'Mardi'
        parSonNom = true;
    otherwise
        parSonNom = false;
end
assert(parSonNom);
assert(ismember(JourEssai.Lundi, semaine) && ~ismember(JourEssai.Lundi, semaine(2:3)));
[dedans, rang] = ismember([JourEssai.Mercredi, JourEssai.Lundi], semaine);
assert(isequal(dedans, [true true]) && isequal(rang, [3 1]));
assert(ismember('Mardi', semaine));
nombre = 0;
for jour = semaine
    nombre = nombre + double(jour);
end
assert(nombre == 6);
% trier, dédoublonner, borner : sur les valeurs, puis rendus membres
melange = [JourEssai.Mercredi, JourEssai.Lundi, JourEssai.Mercredi];
[tries, ordre] = sort(melange);
assert(isequal(tries == [JourEssai.Lundi, JourEssai.Mercredi, JourEssai.Mercredi], ...
               [true true true]) && isequal(ordre, [2 1 3]));
assert(isequal(unique(melange) == [JourEssai.Lundi, JourEssai.Mercredi], [true true]));
assert(max(melange) == JourEssai.Mercredi && min(melange) == JourEssai.Lundi);
assert(isequal(fliplr(semaine) == [JourEssai.Mercredi, JourEssai.Mardi, JourEssai.Lundi], ...
               [true true true]));
feux = [FeuEssai.Vert, FeuEssai.Rouge, FeuEssai.Vert];
assert(isequal(cellstr(unique(feux)), {'Rouge', 'Vert'}));
% sans valeur, les membres passent par le constructeur
f = FeuEssai.Orange;
assert(f.Duree == 5 && isequal(fieldnames(f), {'Duree'}) && FeuEssai.Rouge ~= FeuEssai.Vert);
assert(FeuEssai.Vert.Duree == 25);
% l'affichage nomme la classe et les membres
texteEnum = evalc('j');
assert(~isempty(strfind(texteEnum, 'JourEssai enumeration')) && ...
       ~isempty(strfind(texteEnum, 'Mardi')));
texteEnum = evalc('disp(semaine)');
assert(~isempty(strfind(texteEnum, 'JourEssai enumeration array')) && ...
       ~isempty(strfind(texteEnum, 'Mercredi')));
enveloppe.jour = JourEssai.Lundi;
assert(~isempty(strfind(evalc('disp(enveloppe)'), 'jour: Lundi')));
texteEnum = evalc('enumeration JourEssai');
assert(~isempty(strfind(texteEnum, 'Enumeration members for class ''JourEssai''')));
% Simulink.IntEnumType : une énumération entière, en int32
n = NiveauEssai.Haut;
assert(isa(int32(n), 'int32') && int32(n) == 10 && isa(n, 'Simulink.IntEnumType') && ...
       n > NiveauEssai.Bas);
assert(isempty(NiveauEssai.getDescription()));
% un tableau agrandi au-delà de sa fin se comble du membre par défaut, le
% premier ; feval atteint un membre ou une méthode statique par son nom
agrandi = NiveauEssai.Haut;
agrandi(3) = NiveauEssai.Haut;
assert(isequal(agrandi, [NiveauEssai.Haut NiveauEssai.Bas NiveauEssai.Haut]));
carre = JourEssai.Mardi;
carre(2, 2) = JourEssai.Mercredi;
assert(isequal(carre, [JourEssai.Mardi JourEssai.Lundi; JourEssai.Lundi JourEssai.Mercredi]));
assert(feval('JourEssai.Mardi') == JourEssai.Mardi);
assert(isempty(feval('NiveauEssai.getDescription')));
% ce qu'une énumération refuse
refusEnum = {
    @() JourEssai(7), 'MATLAB:class:CannotConvert'
    @() JourEssai('Dimanche'), 'MATLAB:class:CannotConvert'
    @() FeuEssai.Rouge + 1, 'MATLAB:UndefinedFunction'
    @() double(FeuEssai.Rouge), 'MATLAB:invalidConversion'
    @() JourEssai.Jeudi, 'MATLAB:noSuchMethodOrField'
    @() JourEssai.Lundi == FeuEssai.Rouge, 'MATLAB:UndefinedFunction'
    @() JourEssai(1, 2), 'MATLAB:class:EnumerationConstructor'
    @() sort(feux), 'MATLAB:UndefinedFunction'
    @() feval('JourEssai.Jeudi'), 'MATLAB:UndefinedFunction'
    };
for kE = 1:size(refusEnum, 1)
    vu = '';
    try
        refusEnum{kE, 1}();
    catch err
        vu = err.identifier;
    end
    assert(strcmp(vu, refusEnum{kE, 2}), sprintf('enumeration, cas %d : %s attendu, %s rendu', ...
                                                 kE, refusEnum{kE, 2}, vu));
end
disp('enumerations : ok');

% Une classe qui surcharge subsref : là où une liste est attendue, sa
% méthode numArgumentsFromSubscript dit combien de valeurs rendre.
recueil = RecueilEssai(struct('elements', struct('nom', {'a', 'b', 'c'}), 'seul', 7));
assert(isequal({recueil.elements.nom}, {'a', 'b', 'c'}), 'une liste lue par subsref');
assert(isequal([recueil.seul], 7) && isequal({recueil.seul}, {7}), 'une seule valeur');
assert(strcmp(horzcat(recueil.elements.nom), 'abc'), 'la liste en arguments d''un appel');
[premier, deuxieme] = recueil.elements.nom;
assert(strcmp(premier, 'a') && strcmp(deuxieme, 'b'), 'deux sorties demandees');
% subsref par defaut : la liste des champs d'un tableau de structures
tableau = struct('v', {1, 2, 3});
[u1, u2, u3] = subsref(tableau, substruct('.', 'v'));
assert(isequal([u1 u2 u3], [1 2 3]), 'subsref rend la liste des champs');
assert(isequal(subsref(tableau(2), substruct('.', 'v')), 2), 'subsref d''un seul element');
% et une chaîne qui traverse un objet à subsref surchargé lui laisse la suite
boite = struct('table', table([4; 5], 'VariableNames', {'Data'}));
assert(isequal(subsref(boite, substruct('.', 'table', '.', 'Data', '()', {2})), 5), ...
       'subsref laisse la suite à la classe de l''objet rencontré');
disp('numArgumentsFromSubscript : ok');

% « end » au bout d'une chaîne qui traverse un objet à subsref surchargé :
% il vaut la taille de ce que la chaîne rend à cet endroit, que le pas
% d'avant soit un point, des accolades ou des parenthèses.
casier = CasierEssai({[1 2 3], struct('v', [4 5 6 7])});
range = RecueilEssai(struct('casier', casier, 'suite', [10 20 30]));
assert(range.suite(end) == 30, 'end apres un point lu par subsref');
assert(range.casier{1}(end) == 3, 'end apres des accolades lues par subsref');
assert(range.casier{2}.v(end) == 7 && range.casier{2}.v(end - 1) == 6, ...
       'end apres des accolades puis un champ');
assert(isequal(range.casier{end}.v(end - 2:end), [5 6 7]), ...
       'end dans les accolades : la methode end de la classe');
sousCasier = casier(1:2);
assert(sousCasier{end}.v(end) == 7, 'end apres des parentheses lues par subsref');
disp('end dans une chaine a subsref surcharge : ok');

%% ------------------- attributs de classdef (E3)
% Une classe abstraite se lit : ses methodes abstraites ne sont que des
% signatures, sans corps ni « end ».
mAbstraite = methods('FormeAbstraiteEssai');
assert(any(strcmp(mAbstraite, 'decrire')), 'une classe abstraite se charge');
carre = CarreConcretEssai(3);
assert(aire(carre) == 9 && strcmp(carre.decrire(), 'carre de surface 9'), ...
       'la sous-classe concrete implemente les methodes abstraites');
[perimetre, cotes] = carre.mesures(2);
assert(perimetre == 24 && cotes == 4, 'deux sorties d''une methode abstraite implementee');
assert(isa(carre, 'FormeAbstraiteEssai') && strcmp(carre.Couleur, 'rouge'), ...
       'heritage d''une classe abstraite');
% obj@Parent(...) execute le constructeur du parent sur l'objet de
% l'enfant : il en voit la classe et les methodes redefinies, et ne bati
% pas d'objet a part (la trace n'a qu'une entree).
enfantVu = EnfantVuEssai();
assert(strcmp(enfantVu.VuClasse, 'EnfantVuEssai') && strcmp(enfantVu.VuDecrit, 'enfant'), ...
       'le constructeur du parent voit l''objet de l''enfant');
assert(isequal(enfantVu.Trace, {'construit'}), 'un seul objet construit');
disp('attributs de classdef : ok');

%% ------------------- acces aux proprietes (E3)
% GetAccess, SetAccess, immutable et Constant appliques : le code de la
% classe lit et ecrit ses membres restreints, le reste non. Les messages
% sont ceux de MATLAB (« Getting the 'X' property of the 'C' class is not
% allowed. »), et nomment la classe qui declare la propriete.
acc = AccesEssai();
assert(acc.lireSecret() == 3 && acc.parLocale() == 3, 'une methode, une fonction locale');
lireParPoignee = acc.poigneeSecret();
assert(lireParPoignee() == 3, 'une fonction anonyme nee dans une methode');
assert(acc.Defaut == 42 && acc.cleConstante() == 42, 'constante privee lue par la classe');
assert(acc.LIMITE == 10 && AccesEssai.LIMITE == 10, 'constante publique');
acc.ecrireLecture(5);
assert(acc.Lecture == 5, 'SetAccess = private : ecrit par la classe, lu par tous');
assert(AccesEssai(12).Fixe == 12, 'immutable pose par le constructeur');
derive = AccesDeriveEssai();
assert(derive.lireProtegee() == 4 && derive.Fixe == 8, ...
       'la sous-classe lit le protege ; obj@ pose l''immutable du parent');
assert(AccesAmiEssai.lire(acc) == 6, 'une classe de la liste d''acces');
refus = {
    @() acc.Secret, 'MATLAB:class:GetProhibited', ...
        'Getting the ''Secret'' property of the ''AccesEssai'' class is not allowed.'
    @() acc.('Secret'), 'MATLAB:class:GetProhibited', 'Secret'
    @() getfield(acc, 'Secret'), 'MATLAB:class:GetProhibited', 'Secret'
    @() acc.Protegee, 'MATLAB:class:GetProhibited', 'Protegee'
    @() AccesEssai.CLE, 'MATLAB:class:GetProhibited', 'CLE'
    @() acc.appliquer(@(o) o.Secret), 'MATLAB:class:GetProhibited', 'Secret'
    @() derive.lireSecretParent(), 'MATLAB:class:GetProhibited', '''AccesEssai'' class'
    @() derive.lireNomme('PropreDerivee'), 'MATLAB:class:GetProhibited', ...
        '''AccesDeriveEssai'' class'
    @() AccesAmiEssai.lireSecret(acc), 'MATLAB:class:GetProhibited', 'Secret'
    @() setfield(acc, 'Lecture', 1), 'MATLAB:class:SetProhibited', ...
        'Setting the ''Lecture'' property of the ''AccesEssai'' class is not allowed.'
    @() acc.changerFixe(), 'MATLAB:class:SetProhibited', 'Fixe'
    @() AccesDeriveEssai(true), 'MATLAB:class:SetProhibited', 'Fixe'
};
for k = 1:size(refus, 1)
    leve = false;
    try
        refus{k, 1}();
    catch err
        leve = strcmp(err.identifier, refus{k, 2}) && contains(err.message, refus{k, 3});
        assert(leve, sprintf('refus %d : %s / %s', k, err.identifier, err.message));
    end
    assert(leve, sprintf('refus %d : aucune erreur', k));
end
% Les ecritures, refusees depuis le script.
ecritures = {'acc.Lecture = 1;', 'acc.Lecture(2) = 1;', 'acc.(''Lecture'') = 1;', ...
             'acc.Fixe = 2;', 'acc.Secret = 0;', 'acc.LIMITE = 3;'};
for k = 1:numel(ecritures)
    leve = false;
    try
        eval(ecritures{k});
    catch err
        leve = any(strcmp(err.identifier, {'MATLAB:class:SetProhibited', ...
                                           'MatLibre:classe:constante', ...
                                           'MATLAB:class:GetProhibited'}));
    end
    assert(leve, sprintf('ecriture refusee : %s', ecritures{k}));
end
try
    acc.LIMITE = 3;
catch err
    assert(strcmp(err.message, ['Unable to set the ''LIMITE'' property of class ' ...
                                '''AccesEssai'' because it is read-only.']), err.message);
end
assert(acc.Lecture == 5 && acc.Fixe == 5 && acc.LIMITE == 10, 'rien n''a ete ecrit');
% Un objet poignee range dans une propriete en lecture seule se modifie du
% dehors : la propriete n'est pas reecrite (page « Properties Containing
% Objects ») ; un objet valeur, lui, ne se modifie pas.
cont = ConteneurLectureEssai();
cont.Poignee.n = 7;
cont.Liste{1}.n = 8;
cont.Carte('cle') = 9;
cont.Indexee(3) = 7;
cont.Tableau(2).n = 6;
assert(isequal(cont.Indexee.Valeurs, [0 0 7]), 'poignee a subsasgn dans une propriete privee');
assert(cont.Poignee.n == 7 && cont.Liste{1}.n == 8 && cont.Carte('cle') == 9 && ...
       isequal([cont.Tableau.n], [0 6]), ...
       'poignee (et containers.Map) dans une propriete privee');
for cible = {'cont.Valeur.n = 2;', 'cont.Poignee = [];', 'cont.Liste{2} = 3;', ...
              'cont.Tableau(3).n = 1;', 'cont.Tableau(1) = [];'}
    leve = false;
    try
        eval(cible{1});
    catch err
        leve = strcmp(err.identifier, 'MATLAB:class:SetProhibited');
    end
    assert(leve, sprintf('ecriture refusee : %s', cible{1}));
end
assert(cont.Valeur.n == 1 && numel(cont.Liste) == 1, 'la valeur n''a pas change');
disp('acces aux proprietes : ok');

%% ------------------- acces aux methodes et aux constructeurs (E3)
% « Cannot access method 'm' in class 'C'. » (MATLAB:class:MethodRestricted)
% pour une methode privee, protegee ou d'une liste, appelee hors de ce que
% l'acces permet ; un constructeur prive se refuse de meme.
acc = AccesEssai();
assert(strcmp(acc.appelerPrive(), 'prive') && strcmp(acc.appelerStatique(), 'statique'), ...
       'la classe appelle ses methodes privees');
derive = AccesDeriveEssai();
assert(strcmp(derive.appelerProtegee(), 'protegee'), 'la sous-classe appelle le protege');
assert(strcmp(derive.appelerPrive(), 'prive'), ...
       'une methode heritee de la classe appelle son prive sur un objet derive');
assert(strcmp(AccesAmiEssai.appeler(acc), 'ami'), 'une classe de la liste d''acces');
unique1 = SingletonEssai.instance();
assert(unique1.Valeur == 1, 'une fabrique statique');
unique1.Valeur = 5;
assert(SingletonEssai.instance().Valeur == 5, 'une seule instance');
refus = {
    @() prive(acc), 'Cannot access method ''prive'' in class ''AccesEssai''.'
    @() acc.prive(), 'prive'
    @() acc.protegee(), 'protegee'
    @() acc.pourAmi(), 'pourAmi'
    @() AccesEssai.statiquePrivee(), 'statiquePrivee'
    @() feval('AccesEssai.statiquePrivee'), 'statiquePrivee'
    @() derive.appelerPriveParent(), '''AccesEssai'''
    @() SingletonEssai(), 'Cannot access method ''SingletonEssai'' in class ''SingletonEssai''.'
};
for k = 1:size(refus, 1)
    leve = false;
    try
        refus{k, 1}();
    catch err
        leve = strcmp(err.identifier, 'MATLAB:class:MethodRestricted') && ...
               contains(err.message, refus{k, 2});
        assert(leve, sprintf('refus %d : %s / %s', k, err.identifier, err.message));
    end
    assert(leve, sprintf('refus %d : aucune erreur', k));
end
disp('acces aux methodes : ok');

%% ------------------- Hidden, et ce que listent properties, methods (E3)
% « properties returns non-hidden properties with public GetAccess »,
% « methods returns non-hidden, public methods », et une methode cachee
% n'est pas une methode pour ismethod ; l'affichage tait aussi les
% proprietes cachees et privees. isprop dit si la propriete existe.
acc = AccesEssai();
visibles = properties(acc);
assert(isequal(visibles, properties('AccesEssai')), 'properties : objet et classe');
assert(~any(ismember({'Secret', 'Protegee', 'Cachee', 'PourAmi'}, visibles)) && ...
       all(ismember({'Publique', 'Lecture', 'Fixe', 'LIMITE', 'Defaut'}, visibles)), ...
       'properties ne montre que le public non cache');
assert(isprop(acc, 'Secret') && isprop(acc, 'Cachee'), 'isprop : la propriete existe');
assert(~any(ismember({'Secret', 'Cachee'}, fieldnames(acc))), 'fieldnames');
liste = methods(acc);
assert(any(strcmp(liste, 'lireSecret')) && ...
       ~any(ismember({'prive', 'protegee', 'pourAmi', 'statiquePrivee', 'cachee'}, liste)), ...
       'methods ne montre que le public non cache');
assert(~ismethod(acc, 'cachee') && ismethod(acc, 'lireSecret'), 'ismethod : la cachee non');
assert(acc.Cachee == 11 && strcmp(acc.cachee(), 'cachee'), 'cache n''est pas prive');
texte = evalc('acc');
assert(contains(texte, 'Publique') && ~contains(texte, 'Secret') && ...
       ~contains(texte, 'Cachee') && ~contains(texte, 'Protegee'), 'l''affichage');
texte = evalc('disp(acc)');
assert(~contains(texte, 'Secret') && ~contains(texte, 'Cachee'), 'disp');
try
    acc.Inconnue = 1;
catch err
    assert(~contains(err.message, 'Secret') && contains(err.message, 'Publique'), ...
           'le message ne nomme rien de cache');
end
disp('Hidden : ok');

%% ------------------- Abstract et Sealed (E3)
% Une classe abstraite ne s'instancie pas, ni une sous-classe qui
% n'implemente pas tout ce dont elle herite ; une classe Sealed ne peut
% etre un parent, ni une methode Sealed etre redefinie.
abstraites = {
    @() FormeAbstraiteEssai(), ...
        'Abstract classes cannot be instantiated. Class ''FormeAbstraiteEssai'' defines'
    @() FormeIncompleteEssai(), ...
        'Class ''FormeIncompleteEssai'' inherits abstract methods or properties but does not'
};
for k = 1:size(abstraites, 1)
    leve = false;
    try
        abstraites{k, 1}();
    catch err
        leve = contains(err.message, abstraites{k, 2});
        assert(leve, err.message);
    end
    assert(leve, sprintf('classe abstraite %d instanciee', k));
end
assert(metaclass('FormeAbstraiteEssai').Abstract && ~metaclass('CarreConcretEssai').Abstract, ...
       'metaclass : Abstract');
assert(isempty(FormeAbstraiteEssai.empty()), 'empty d''une classe abstraite');
% Les classes scellees s'ecrivent dans un dossier a part : une classe
% refusee ne reste pas sur le chemin des tests.
dossierScelle = tempname;
mkdir(dossierScelle);
fid = fopen(fullfile(dossierScelle, 'ScelleeEssai.m'), 'w');
fprintf(fid, ['classdef (Sealed) ScelleeEssai\n methods\n function v = m(~)\n v = 1;\n' ...
              ' end\n end\nend\n']);
fclose(fid);
fid = fopen(fullfile(dossierScelle, 'FilleScelleeEssai.m'), 'w');
fprintf(fid, 'classdef FilleScelleeEssai < ScelleeEssai\nend\n');
fclose(fid);
fid = fopen(fullfile(dossierScelle, 'MethodeScelleeEssai.m'), 'w');
fprintf(fid, ['classdef MethodeScelleeEssai\n methods (Sealed)\n function v = m(~)\n' ...
              ' v = 1;\n end\n end\nend\n']);
fclose(fid);
fid = fopen(fullfile(dossierScelle, 'RedefinieEssai.m'), 'w');
fprintf(fid, ['classdef RedefinieEssai < MethodeScelleeEssai\n methods\n function v = m(~)\n' ...
              ' v = 2;\n end\n end\nend\n']);
fclose(fid);
addpath(dossierScelle);
assert(ScelleeEssai().m() == 1 && metaclass('ScelleeEssai').Sealed, 'une classe Sealed');
for essai = 1:2
    leve = false;
    try
        FilleScelleeEssai();
    catch err
        leve = contains(err.message, ...
                        'Class ''ScelleeEssai'' is Sealed and may not be used as a superclass.');
    end
    assert(leve, sprintf('parent Sealed refuse (essai %d)', essai));
    leve = false;
    try
        RedefinieEssai();
    catch err
        leve = contains(err.message, 'cannot override the method ''m''');
    end
    assert(leve, sprintf('methode Sealed redefinie refusee (essai %d)', essai));
    % Par l'autre chemin de chargement : un appel qui passe un objet.
    leve = false;
    try
        RedefinieEssai(MethodeScelleeEssai());
    catch err
        leve = contains(err.message, 'cannot override the method ''m''');
    end
    assert(leve, sprintf('refus par classeDefinie (essai %d)', essai));
end
rmpath(dossierScelle);
rmdir(dossierScelle, 's');
disp('Abstract et Sealed : ok');

%% ------------------- acces : suite de la relecture (E3)
% Une methode protegee redefinie s'appelle depuis la superclasse (methode
% gabarit) ; une valeur par defaut et une constante appellent une methode
% statique privee ; une poignee nee dans une methode garde ses droits
% apres rehash ; une methode d'un dossier @C a ceux de C ; une propriete
% privee redeclaree ne bloque pas le parent ; une liste d'acces admet les
% superclasses de la classe qui redefinit, et reserve l'implementation
% d'une methode abstraite ; le constructeur parent restreint se controle
% au nom de la classe qui l'appelle ; un constructeur qui n'appelle pas
% celui de son parent le fait appeler sans argument.
gab = GabaritFilleEssai();
assert(strcmp(gab.executer(), 'fille') && gab.calculer() == 20, 'methode gabarit');
assert(DefautStatiqueEssai.K == 7 && DefautStatiqueEssai().Donnees == 7, ...
       'defaut et constante par une methode statique privee');
lireSecretPlusTard = acc.poigneeSecret();
rehash;
assert(lireSecretPlusTard() == 3, 'les droits d''une poignee survivent a rehash');
assert(lireCache(DossierAccesEssai()) == 7, 'methode d''un dossier @C');
pf = PriveeFilleEssai();
assert(ischar(pf.lireBase()) && strcmp(pf.lireFille(), 'fille'), 'privee redeclaree');
leve = false;
try
    EspionEssai().lire(CoffreEssai());
catch err
    leve = strcmp(err.identifier, 'MATLAB:class:GetProhibited');
end
assert(leve, 'une privee du meme nom ne donne pas acces a celle d''une autre classe');
addpath(fullfile(fileparts(mfilename('fullpath')), 'defautprive'));
assert(DefautPriveEssai().P == 11, 'une valeur par defaut voit le dossier private/ de sa classe');
assert(SimpleDefautPriveEssai().P == 11, ...
    'meme sans membre restreint, une valeur par defaut voit le private/ de sa classe');
% « pi » et « true » seuls valent leur valeur, sauf quand la classe les
% redefinit (private/pi.m, fonction locale true) ; la variable pi de
% l'appelant n'y fait rien.
pi = 7; %#ok<NASGU>
o = DefautNommeEssai();
assert(o.P == 3 && strcmp(o.L, 'locale') && o.E == 2^-52, 'pi et true redefinis par la classe');
clear pi
rmpath(fullfile(fileparts(mfilename('fullpath')), 'defautprive'));
o = ConstanteUniqueEssai();
assert(o.P == pi, 'pi sans portee');
% Une constante s'evalue une fois par classe (« Each instance of the
% class uses the results of the initial evaluation ») : une constante
% poignee est la meme a chaque lecture, une constante tiree au hasard
% garde sa valeur.
carte = ConstanteUniqueEssai.H;
carte('cle') = 1;
assert(isKey(ConstanteUniqueEssai.H, 'cle'), 'constante poignee unique');
assert(ConstanteUniqueEssai.R == ConstanteUniqueEssai.R && o.R == ConstanteUniqueEssai.R, ...
       'constante evaluee une fois');
% E68 : une valeur par defaut, constante ou non, s'evalue une fois par
% classe (« MATLAB evaluates a default expression when the property value
% is first needed », « The same default value is then used for all
% instances of a class », page « Initialize Property Values ») : rand
% tire une fois, une poignee par defaut est la meme pour tous les objets
% (« uses the same object handle as the default for the property in all
% instances ») ; une valeur se copie, et un objet qui la modifie ne
% touche pas aux autres. Une poignee posee dans le constructeur est
% propre a chaque objet.
u1 = DefautUniqueEssai();
u2 = DefautUniqueEssai();
assert(u1.R == u2.R, 'rand par defaut evalue une fois');
u1.M('cle') = 1;
assert(isKey(u2.M, 'cle'), 'containers.Map par defaut partagee');
u1.H.N = 5;
assert(u2.H.N == 5 && DefautUniqueEssai().H.N == 5, 'poignee par defaut partagee');
u1.P.N = 3;
assert(u2.P.N == 0, 'poignee du constructeur propre a chaque objet');
u1.S.a = 2;
u1.C{1} = 9;
u1.Z(2) = 4;
u3 = DefautUniqueEssai();
assert(u2.S.a == 1 && u2.C{1} == 1 && u2.Z(2) == 0 && ...
       u3.S.a == 1 && u3.C{1} == 1 && u3.Z(2) == 0, 'une valeur par defaut se copie');
% Une sous-classe lit les valeurs par defaut de son parent ; les siennes
% s'evaluent aussi une fois.
uf = FilleDefautUniqueEssai();
assert(uf.R == u1.R && uf.H.N == 5 && isKey(uf.M, 'cle'), 'valeurs heritees du parent');
assert(uf.Q == FilleDefautUniqueEssai().Q, 'valeur propre de la fille evaluee une fois');
% Une reindexation du chemin ne recharge pas une classe dont le fichier
% n'a pas change : ses valeurs restent.
rUnique = u1.R;
rehash;
addpath(tempdir);
rmpath(tempdir);
assert(DefautUniqueEssai().R == rUnique && DefautUniqueEssai().H.N == 5, ...
       'rehash et addpath gardent les valeurs par defaut');
% « clear C » et « clear classes » oublient la definition : les valeurs se
% reevaluent (« If you clear a class, then MATLAB reinitializes the class
% by reevaluating the expressions »), et la fille suit son parent.
clear DefautUniqueEssai
u4 = DefautUniqueEssai();
assert(u4.R ~= rUnique && u4.H.N == 0 && ~isKey(u4.M, 'cle'), 'clear C reevalue');
assert(FilleDefautUniqueEssai().R == u4.R, 'la fille suit le parent efface');
effacerClassesEssai();
assert(DefautUniqueEssai().R ~= u4.R && ConstanteUniqueEssai.R ~= o.R, ...
       'clear classes reevalue valeurs et constantes');
% Un fichier de classe reecrit se relit au rehash, et sa valeur par defaut
% avec lui.
dossierDefaut = tempname();
mkdir(dossierDefaut);
addpath(dossierDefaut);
for versionDefaut = 1:2
    fid = fopen(fullfile(dossierDefaut, 'ReecriteEssai.m'), 'w');
    fprintf(fid, 'classdef ReecriteEssai\n properties\n V = %d\n end\nend\n', versionDefaut);
    fclose(fid);
    rehash;
    assert(ReecriteEssai().V == versionDefaut, 'classe reecrite relue');
end
rmpath(dossierDefaut);
rmdir(dossierDefaut, 's');
% Une classe du dossier courant, hors du chemin, reste chargee a la
% reindexation comme une classe du chemin : ses valeurs ne se reevaluent
% pas a chaque addpath. Sa sous-classe y trouve son parent sans qu'on
% l'ait appele d'abord.
dossierCourant = tempname();
mkdir(dossierCourant);
fid = fopen(fullfile(dossierCourant, 'CourantParentEssai.m'), 'w');
fprintf(fid, 'classdef CourantParentEssai\n properties\n R = rand\n end\nend\n');
fclose(fid);
fid = fopen(fullfile(dossierCourant, 'CourantFilleEssai.m'), 'w');
fprintf(fid, 'classdef CourantFilleEssai < CourantParentEssai\nend\n');
fclose(fid);
dossierAvant = pwd;
cd(dossierCourant);
fille = CourantFilleEssai();
assert(isprop(fille, 'R'), 'le parent se trouve dans le dossier courant');
rCourant = CourantParentEssai().R;
assert(fille.R == rCourant, 'la fille lit la valeur du parent');
addpath(tempdir);
rmpath(tempdir);
rehash;
assert(CourantParentEssai().R == rCourant && CourantFilleEssai().R == rCourant, ...
       'la reindexation garde une classe du dossier courant');
% Un parent relu (fichier reecrit, recompile ici par help) fait oublier
% ses sous-classes, comme clear : une fille perimee rangeait l'ancienne
% valeur, R = rand, dans le nouveau parent.
fid = fopen(fullfile(dossierCourant, 'CourantParentEssai.m'), 'w');
fprintf(fid, 'classdef CourantParentEssai\n properties\n R = 2\n S = 3\n end\nend\n');
fclose(fid);
cd(dossierCourant);
aideParent = help('CourantParentEssai');
fille = CourantFilleEssai();
assert(fille.R == 2 && isprop(fille, 'S'), 'la fille suit le parent relu');
assert(CourantParentEssai().R == 2, 'le parent relu garde sa propre valeur');
cd(dossierAvant);
rmdir(dossierCourant, 's');
clear CourantFilleEssai CourantParentEssai
% Une classe chargee quand son parent manquait se relit des qu'un addpath
% l'apporte ; elle restait sans parent jusqu'a « clear ».
dossierParent = tempname();
dossierEnfant = tempname();
mkdir(dossierParent);
mkdir(dossierEnfant);
fid = fopen(fullfile(dossierParent, 'ParentTardifEssai.m'), 'w');
fprintf(fid, 'classdef ParentTardifEssai\n properties\n R = 7\n end\nend\n');
fclose(fid);
fid = fopen(fullfile(dossierEnfant, 'EnfantTardifEssai.m'), 'w');
fprintf(fid, 'classdef EnfantTardifEssai < ParentTardifEssai\nend\n');
fclose(fid);
addpath(dossierEnfant);
try
    EnfantTardifEssai();
catch
end
addpath(dossierParent);
assert(EnfantTardifEssai().R == 7, 'le parent arrive apres la fille');
rmpath(dossierParent, dossierEnfant);
rmdir(dossierParent, 's');
rmdir(dossierEnfant, 's');
% « exist » repond, sans echouer : un fichier du dossier courant qui ne
% fait que parler de classdef, ou que l'on ne sait pas lire, n'est pas une
% classe (page exist, valeur 0 : « name does not exist or cannot be found
% for other reasons »).
dossierCasse = tempname();
mkdir(dossierCasse);
fid = fopen(fullfile(dossierCasse, 'fonctionCasseeEssai.m'), 'w');
fprintf(fid, 'function fonctionCasseeEssai\n%% classdef\nx = 1 + ;\nend\n');
fclose(fid);
fid = fopen(fullfile(dossierCasse, 'ClasseCasseeEssai.m'), 'w');
fprintf(fid, 'classdef ClasseCasseeEssai\n properties\n R = 1 + ;\n end\nend\n');
fclose(fid);
fid = fopen(fullfile(dossierCasse, 'ClasseCommenteeEssai.m'), 'w');
fprintf(fid, '\n%% une classe\n%%{\nfunction\n%%}\n  classdef ClasseCommenteeEssai\nend\n');
fclose(fid);
cd(dossierCasse);
existences = [exist('fonctionCasseeEssai', 'class'), exist('ClasseCasseeEssai', 'class'), ...
              exist('ClasseCommenteeEssai', 'class')];
cd(dossierAvant);
rmdir(dossierCasse, 's');
assert(isequal(existences, [0 0 8]), 'exist d''un fichier qui n''est pas une classe');
% « clear C » garde une classe sans fichier, que rien ne relirait : ses
% objets vivants gardent leurs methodes.
eval(sprintf(['classdef SansFichierEssai\nproperties\nv = 1\nend\nmethods\n' ...
              'function r = doubler(o)\nr = 2 * o.v;\nend\nend\nend']));
SansFichierEssai = SansFichierEssai();
objetSansFichier = SansFichierEssai;
clear SansFichierEssai
assert(objetSansFichier.doubler() == 2 && SansFichierEssai().v == 1, 'classe definie par eval');
clear dossierParent dossierEnfant dossierCasse existences objetSansFichier
clear u1 u2 u3 u4 uf rUnique dossierDefaut versionDefaut fid
clear dossierCourant dossierAvant fille rCourant aideParent
% Une valeur par defaut s'evalue avec les droits de sa classe, jamais avec
% ceux de qui construit : la meme reponse depuis l'invite et depuis une
% methode de la classe proprietaire.
assert(DeriveAmieEssai().x == 5, 'une valeur par defaut lit la constante d''une classe amie');
assert(SecretConstanteEssai.lire() == 7);
for depuis = {'invite', 'fabrique'}
    leve = false;
    try
        if strcmp(depuis{1}, 'invite')
            DefautSecretEssai();
        else
            SecretConstanteEssai.fabriquer();
        end
    catch err
        leve = strcmp(err.identifier, 'MATLAB:class:GetProhibited');
    end
    assert(leve, ['constante privee d''autrui refusee depuis la ' depuis{1}]);
end
% Sans constructeur, la classe passe ses arguments a son premier parent
% declare ; sans parent, ou si ce parent est handle, ils sont refuses.
assert(SansConstructeurEssai().A == 1);
assert(isempty(PremierParentEssai().V));
for appel = {@() SansConstructeurEssai(1, 2), @() PremierParentEssai(7)}
    leve = false;
    try
        appel{1}();
    catch err
        leve = strcmp(err.identifier, 'MATLAB:TooManyInputs') && ...
               strcmp(err.message, 'Too many input arguments.');
    end
    assert(leve, ['arguments refuses : ' func2str(appel{1})]);
end
assert(EnfantListeEssai().appel() == 2, 'liste d''acces et heritage multiple');
leve = false;
try
    ConcreteHorsListeEssai();
catch err
    leve = strcmp(err.identifier, 'MatLibre:classe:abstraite');
end
assert(leve, 'implementation hors de la liste : la classe reste abstraite');
for constructeur = {'FilleIntermediaireEssai', 'PetiteFilleAmieEssai'}
    leve = false;
    try
        feval(constructeur{1});
    catch err
        leve = strcmp(err.identifier, 'MATLAB:class:MethodRestricted');
    end
    assert(leve, sprintf('constructeur parent reserve : %s', constructeur{1}));
end
assert(isequal(TraceEnfantEssai(3).Trace, {'parent'}), 'parent appele sans argument');
assert(EnfantRelaisEssai(5).X == 5, 'arguments transmis jusqu''au grand-parent');
assert(isequal(methods('essaipk.PointEssai'), {'PointEssai'; 'lecteur'; 'norme'}), ...
       'methods d''une classe de paquet');
lirePrivee = essaipk.PointEssai(4).lecteur();
rehash;
assert(lirePrivee() == 4, 'les droits d''une poignee d''une classe de paquet survivent a rehash');
assert(isequal(ConstanteLocaleEssai.TABLE, [1 2 3]), 'constante par une fonction locale');
% Une methode de l'objet passe avant le constructeur d'une classe du meme
% nom ; un objet de la classe elle-meme appelle toujours son constructeur.
assert(strcmp(table(MethodeTableEssai()), 'methode'), 'methode avant constructeur');
assert(istable(table(table([1; 2]))), 'table(table) reste le constructeur');
disp('acces, suite de la relecture : ok');

%% ------------------- evenements et ecouteurs (E4)
% notify appelle les ecouteurs d'addlistener et de listener ; les
% donnees portent Source et EventName ; Enabled suspend, delete retire ;
% l'ecouteur de listener ne vit que tant qu'on le garde ; PreSet,
% PostSet, PreGet, PostGet sur les proprietes observables.
global journalEvenements
journalEvenements = {};
noter = @(texte) evalin('base', sprintf('journalEvenements{end + 1} = ''%s'';', texte));
b = BasculeEssai();
el = addlistener(b, 'Change', @(src, ev) noter(sprintf('%s:%d:%d', ev.EventName, ...
                                                       src.Etat, isequal(ev.Source, src))));
b.basculer();
assert(isequal(journalEvenements, {'Change:1:1'}), 'addlistener et notify');
el.Enabled = false;
b.basculer();
assert(numel(journalEvenements) == 1, 'Enabled = false suspend l''ecouteur');
el.Enabled = true;
clear el
b.basculer();
assert(numel(journalEvenements) == 2, 'addlistener : l''ecouteur vit autant que la source');
journalEvenements = {};
el2 = listener(b, 'Change', @(src, ev) noter('listener'));
notify(b, 'Change');
assert(any(strcmp(journalEvenements, 'listener')), 'listener');
clear el2
journalEvenements = {};
notify(b, 'Change');
assert(~any(strcmp(journalEvenements, 'listener')), 'listener : efface avec sa variable');
% des donnees propres, une sous-classe d'event.EventData
journalEvenements = {};
b2 = BasculeEssai();
el3 = addlistener(b2, 'Change', @(src, ev) noter(sprintf('%s:%d', class(ev), ev.Valeur)));
notify(b2, 'Change', BasculeDonneesEssai(7));
assert(isequal(journalEvenements, {'BasculeDonneesEssai:7'}), 'donnees d''evenement propres');
delete(el3);
assert(~isvalid(el3), 'delete retire l''ecouteur');
journalEvenements = {};
notify(b2, 'Change', BasculeDonneesEssai(8));
assert(isempty(journalEvenements), 'un ecouteur retire ne repond plus');
% la syntaxe pointee, et un rappel qui redeclenche son evenement
journalEvenements = {};
b3 = BasculeEssai();
el4 = b3.addlistener('Change', @(src, ev) noter('point'));
el5 = addlistener(b3, 'Change', @(src, ev) notify(src, 'Change'));
b3.notify('Change');
assert(numel(journalEvenements) == 2, 'Recursive = false : pas de rappel en boucle');
% les evenements de propriete
journalEvenements = {};
b4 = BasculeEssai();
pl = addlistener(b4, 'Etat', 'PreSet', @(p, ev) noter(sprintf('%s:%s:%d', ev.EventName, ...
                                                               p.Name, ev.AffectedObject.Etat)));
pl2 = addlistener(b4, 'Etat', 'PostSet', @(p, ev) noter(sprintf('%s:%d', ev.EventName, ...
                                                                 ev.AffectedObject.Etat)));
pl3 = addlistener(b4, 'Lue', 'PostGet', @(p, ev) noter(ev.EventName));
b4.Etat = true;
v = b4.Lue; %#ok<NASGU>
assert(isequal(journalEvenements, {'PreSet:Etat:0', 'PostSet:1', 'PostGet'}), ...
       'PreSet, PostSet, PostGet');
refus = {@() addlistener(b4, 'Inconnu', @(s, e) 1), ...
         @() addlistener(b4, 'Libre', 'PostSet', @(s, e) 1), ...
         @() notify(b4, 'Inconnu'), @() addlistener(struct('a', 1), 'Change', @(s, e) 1), ...
         @() event.listener(b4, 'Inconnu', @(s, e) 1), ...
         @() event.proplistener(b4, 'Libre', 'PostSet', @(s, e) 1), ...
         @() event.proplistener(b4, 'Etat', 'Change', @(s, e) 1)};
for k = 1:numel(refus)
    leve = false;
    try
        refus{k}();
    catch
        leve = true;
    end
    assert(leve, sprintf('evenement refuse %d', k));
end
% Avec un accesseur, PreSet, PostSet, PreGet et PostGet ne partent
% qu'une fois (page « Assignment When Property Value Is Unchanged ») ; une
% propriete heritee dit la classe qui la declare.
journalEvenements = {};
ao = AccesseurObserveEssai();
la = {addlistener(ao, 'Niveau', 'PreSet', @(p, ev) noter('PreSet')), ...
      addlistener(ao, 'Niveau', 'PostSet', @(p, ev) noter('PostSet')), ...
      addlistener(ao, 'Mesure', 'PreGet', @(p, ev) noter('PreGet')), ...
      addlistener(ao, 'Mesure', 'PostGet', @(p, ev) noter('PostGet')), ...
      addlistener(ao, 'Etat', 'PostSet', @(p, ev) noter(p.DefiningClass))};
ao.Niveau = 3;
m = ao.Mesure; %#ok<NASGU>
ao.Etat = true;
assert(isequal(journalEvenements, {'PreSet', 'PostSet', 'PreGet', 'PostGet', ...
                                   'BasculeEssai'}), 'un evenement par acces');
% Une erreur dans un rappel devient un avertissement, et les rappels
% suivants passent ; un ecouteur detruit par un rappel n'est plus appele.
journalEvenements = {};
b5 = BasculeEssai();
lastwarn('');
etatAvert = warning('off', 'MatLibre:notify:rappel');
lf = addlistener(b5, 'Change', @(s, e) error('essai:rappel', 'rappel en erreur'));
l2 = listener(b5, 'Change', @(s, e) noter('apres'));
notify(b5, 'Change');
warning(etatAvert);
[~, idAvert] = lastwarn;
assert(isequal(journalEvenements, {'apres'}) && strcmp(idAvert, 'MatLibre:notify:rappel'), ...
       'erreur dans un rappel');
delete(lf);
delete(l2);
journalEvenements = {};
l1 = listener(b5, 'Change', @(s, e) evalin('base', 'delete(l3)'));
l3 = listener(b5, 'Change', @(s, e) noter('l3'));
notify(b5, 'Change');
assert(isempty(journalEvenements) && ~isvalid(l3), 'ecouteur detruit pendant la diffusion');
% Recursive = true : la limite de recursion arrete la boucle par une
% erreur ; la source ne vit pas par ses ecouteurs.
b6 = BasculeEssai();
lr = addlistener(b6, 'Change', @(s, e) notify(s, 'Change'));
lr.Recursive = true;
leve = false;
try
    notify(b6, 'Change');
catch err
    leve = strcmp(err.identifier, 'MATLAB:recursionLimit');
end
assert(leve, 'Recursive = true et limite de recursion');
% Un constructeur, ou une valeur par defaut, qui construit sa classe sans
% fin : la limite de recursion arrete aussi ces appels-la.
for appel = {@() NoeudSansFinEssai(0), @() DefautSansFinEssai()}
    leve = false;
    try
        appel{1}();
    catch err
        leve = strcmp(err.identifier, 'MATLAB:recursionLimit');
    end
    assert(leve, ['limite de recursion : ' func2str(appel{1})]);
end
% Redevenu non recursif, il est appele a chaque notify (il restait muet).
lr.Callback = @(s, e) noter('rappel');
lr.Recursive = false;
journalEvenements = {};
notify(b6, 'Change');
notify(b6, 'Change');
assert(numel(journalEvenements) == 2, 'un ecouteur passe par Recursive reste vivant');
lv = listener(BasculeEssai(), 'Change', @(s, e) 1);
assert(isempty(lv.Source), 'l''ecouteur ne retient pas sa source');
clear global journalEvenements
disp('evenements et ecouteurs : ok');

% === methode@Parent(obj, args) ============================================
e = EnfantAppelEssai();
assert(e.aire(3) == 10 && aire(e, 2) == 5);
assert(strcmp(e.journal, 'PEPE'), 'le parent travaille sur le meme objet');
[a, b, c] = e.plusieurs(1, 'x');
assert(a == 2 && b == 3 && isequal(c, {1, 'x'}), 'arguments et sorties passent');
e.ecrire('abc');
assert(endsWith(e.journal, '(ABC)'), 'appel sans sortie, en instruction');
assert(isequal(e.lireSecret(), [7 8]), 'une methode protegee du parent');
assert(contains(evalc('disp(e)'), 'enfant de   EnfantAppelEssai with'), 'disp@handle');
p = PetitEnfantAppelEssai();
assert(p.aire(2) == 50, 'deux niveaux');
leve = '';
try
    p.plusieurs();
catch err
    leve = err.identifier;
end
assert(strcmp(leve, 'MatLibre:classe:appelParent'), 'une classe qui n''est pas parente');

% === isvalid, delete et objets supprimes ==================================
copie = e;
assert(isvalid(e) && islogical(isvalid(e)));
delete(e);
assert(~isvalid(e) && ~isvalid(copie), 'toutes les copies sont supprimees');
for action = {@() copie.journal, @() copie.aire(2)}
    leve = '';
    try
        action{1}();
    catch err
        leve = err.message;
    end
    assert(strcmp(leve, 'Invalid or deleted object.'));
end
assert(contains(evalc('copie'), 'handle to deleted EnfantAppelEssai'));
delete(copie);                    % ne fait rien
g = GrandParentEssai(4);          % une classe sans methode delete
delete(g);
assert(~isvalid(g));
assert(contains(evalc('disp(g)'), 'handle to deleted GrandParentEssai'));
disp('appel du parent et objets supprimes : ok');

% === tableaux d'objets : cases vides, conversions, fonctions appliquees ====
% Une case que l'ecriture saute recoit un objet par defaut, meme quand une
% autre case ecrite existait deja.
dossierPoints = tempname;
mkdir(dossierPoints);
for nom = {'PointValeurEssai', 'PointPoigneeEssai', 'PointAutreEssai'}
    fid = fopen(fullfile(dossierPoints, [nom{1} '.m']), 'w');
    parent = ' < handle';
    if strcmp(nom{1}, 'PointValeurEssai')
        parent = '';
    end
    fprintf(fid, ['classdef %s%s\n properties\n x = 7\n end\n methods\n function o = %s(x)\n' ...
                  ' if nargin, o.x = x; end\n end\n end\nend\n'], nom{1}, parent, nom{1});
    fclose(fid);
end
addpath(dossierPoints);
for creer = {@(x) PointValeurEssai(x), @(x) PointPoigneeEssai(x)}
    p = creer{1};
    points = [p(1) p(2) p(3)];
    points([1 5]) = [p(10) p(50)];
    assert(isequal([points.x], [10 2 3 7 50]));
end
% Deux classes sans parent Heterogeneous : celle de gauche domine, et son
% constructeur recoit l'autre objet (« C = [A,ClassA(B)] », page
% « Concatenating Objects of Different Classes »).
joints = [points(1:2) PointAutreEssai(9)];
assert(isa(joints, 'PointPoigneeEssai') && joints(3).x.x == 9);
clear points joints
rmpath(dossierPoints);
rmdir(dossierPoints, 's');
trois = [datetime(2020, 1, 1), datetime(2020, 1, 2), datetime(2020, 1, 3)];
rendues = arrayfun(@(k) trois(k), 1:3);
assert(isa(rendues, 'datetime') && isequal(size(rendues), [1 3]) && isequal(rendues, trois));
durees = arrayfun(@(k) seconds(k), (1:3).');
assert(isa(durees, 'duration') && isequal(size(durees), [3 1]) && isequal(seconds(durees), (1:3).'));
genres = cellfun(@(t) categorical({t}), {'a', 'b', 'a'});
assert(isa(genres, 'categorical') && isequal(cellstr(genres), {'a', 'b', 'a'}));
lignes = plot(1:3, [1:3; 2:4; 3:5].');
memes = repmat(lignes(1), 1, 1);
memes.LineWidth = 4;
assert(lignes(1).LineWidth == 4 && isequal(size(memes), [1 1]));
close all
disp('tableaux d''objets : ok');

% === poignee d'un constructeur, d'une methode statique ====================
% « @Classe » et « @paquet.Classe » designent le constructeur.
creer = @GrandParentEssai;
assert(isa(creer(4), 'GrandParentEssai'));
creer = @containers.Map;
table = creer({'a'}, {1});
assert(table('a') == 1);
creer = @opcond.InputPoint;
assert(isa(creer(), 'opcond.InputPoint'));
disp('poignees de constructeurs : ok');

% === un accesseur qui lit la même propriété d'un autre objet =============
troisieme = ChaineEssai;
deuxieme = ChaineEssai;
deuxieme.Suivant = troisieme;
premier = ChaineEssai;
premier.Suivant = deuxieme;
assert(premier.Total == 3 && deuxieme.Total == 2 && troisieme.Total == 1);
% inputname (page de MathWorks : « the workspace variable name ») vaut aussi
% pour une fonction de paquet, une méthode et une méthode statique
tension = 5;
assert(isequal(nomsRecus(premier, tension, 3), {'premier', 'tension', ''}));
assert(isequal(premier.nomsRecus(tension), {'premier', 'tension'}));
assert(strcmp(essaipk.nomDe(1, tension), 'tension'));
assert(strcmp(ChaineEssai.nomDe(1, tension), 'tension') && isempty(essaipk.nomDe(2 + 1)));
disp('accesseurs enchaines et inputname : ok');

% Une propriété dépendante, dans un tableau d'objets : la liste de ses
% valeurs, une par objet, comme pour une propriété rangée.
mesures = [MesureEssai(2), MesureEssai(3), MesureEssai(4)];
assert(isequal({mesures.Carre}, {4, 9, 16}) && isequal([mesures.Carre], [4 9 16]) && ...
       isequal([mesures.Valeur], [2 3 4]), 'la liste d''une propriete dependante');
[c1, c2] = mesures(2:3).Carre;
assert(c1 == 9 && c2 == 16, 'deux sorties d''une propriete dependante');
seule = MesureEssai(5);
assert(isequal({seule.Carre}, {25}), 'un seul objet : une seule valeur');
% Une fonction de paquet appelée en instruction ne se voit demander
% aucune sortie ; en expression, une ; et autant qu'on en affecte.
paquetessai.sorties();
assert(evalin('base', 'sortiesEssai') == 0, 'une fonction de paquet en instruction : nargout 0');
paquetessai.sorties;
assert(evalin('base', 'sortiesEssai') == 0, 'sans parentheses non plus');
x = paquetessai.sorties(); %#ok<NASGU>
assert(evalin('base', 'sortiesEssai') == 1, 'en expression : une sortie');
[s1, s2] = paquetessai.sorties();
assert(evalin('base', 'sortiesEssai') == 2 && s1 == 1 && s2 == 2, 'deux sorties demandees');
evalin('base', 'clear sortiesEssai');
disp('proprietes dependantes et paquets : ok');

disp('classes : toutes les verifications passent');
