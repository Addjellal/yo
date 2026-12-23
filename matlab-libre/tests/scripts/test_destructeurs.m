% La fin d'un objet « handle » : sa méthode delete s'appelle quand sa
% dernière référence tombe (page « Handle Class Destructor »).
disp('--- destructeurs ---');
global journalDestructeur
journalDestructeur = {};

% clear, une autre valeur, la dernière copie
a = DestructeurEssai('a');
b = a;
clear a
assert(isempty(journalDestructeur), 'une copie tient encore l''objet');
b = 3;
assert(isequal(vider(), {'a0'}), 'isvalid est faux pendant delete');

% la fin d'une fonction, avant que l'appelant ne reprenne ; un objet rendu vit
x = fabriquer('locale', 'rendue');
assert(isequal(vider(), {'locale0'}) && strcmp(x.Nom, 'rendue'));
clear x
assert(isequal(vider(), {'rendue0'}));
n = numel(journalApres(DestructeurEssai('argument')));
assert(n == 0, 'l''argument vit pendant l''appel');
assert(isequal(vider(), {'argument0'}));
imbriquees = avecImbriquee();
assert(isempty(vider()) && imbriquees() == 7, 'la poignée d''une fonction imbriquée tient l''objet');

% une poignée rangée dans la portée qu'elle partage ne la tient pas en vie ;
% rendue, ou rangée dans ce que l'appelant tient, si
ImbriqueesEssai('gardee');
assert(isequal(vider(), {'gardee0'}), 'la portée ne se tient pas elle-même');
ImbriqueesEssai('objet');
assert(isequal(sort(vider()), {'objet0', 'second0'}));
for cas = {'rendue', 'relais', 'donnee'}
    tenue = ImbriqueesEssai(cas{1});
    assert(isempty(vider()), cas{1});
    if iscell(tenue), lue = tenue{1}();
    elseif isobject(tenue), lue = tenue.Contenu();
    else, lue = tenue();
    end
    assert(strcmp(lue, cas{1}));
    clear tenue
    journal = vider();
    assert(any(strcmp(journal, [cas{1} '0'])), cas{1});
end

% une erreur en route
try
    echouer();
catch
    assert(isequal(vider(), {'interrompue0'}), 'détruit avant le catch');
end

% une structure, une cellule, une boucle, une fonction anonyme
s.o = {DestructeurEssai('rangee')};
s.o = [];
assert(isequal(vider(), {'rangee0'}));
for k = 1:3
    o = DestructeurEssai(sprintf('tour%d', k));
end
assert(isequal(vider(), {'tour10', 'tour20'}));
f = @() o.Nom;
clear o
assert(isempty(vider()) && strcmp(f(), 'tour3'));
clear f
assert(isequal(vider(), {'tour30'}));

% les propriétés après leur objet ; une longue chaîne, sans récursion
a = DestructeurEssai('dehors');
a.Contenu = {DestructeurEssai('dedans')};
clear a
assert(isequal(vider(), {'dehors0', 'dedans0'}));
tete = [];
for k = 1:3000
    maillon = DestructeurEssai('m');
    maillon.Contenu = tete;
    tete = maillon;
end
clear maillon tete
assert(numel(vider()) == 3000);

% un tableau : chaque élément
t(3) = DestructeurEssai('trois');
t(1) = DestructeurEssai('un');
assert(isequal(vider(), {'?0'}), 'la case remplie d''office');
t(1) = [];
assert(isequal(vider(), {'un0'}));
clear t
assert(isequal(sort(vider()), {'?0', 'trois0'}));

% la classe, puis sa superclasse ; un appel explicite ne double rien, et
% une méthode protégée est appelée quand même
f = DestructeurFilleEssai('f');
clear f
assert(isequal(vider(), {'fille f', 'f0'}));
f = DestructeurFilleEssai('g', true);
clear f
assert(isequal(vider(), {'fille g', 'g0', 'suite'}));

% une erreur pendant la construction
leve = '';
try
    f = DestructeurFilleEssai('rate');
catch e
    leve = e.identifier;
    assert(isequal(vider(), {'fille rate', 'rate0'}));
end
assert(strcmp(leve, 'essai:construction'));

% un constructeur interdit : aucun objet n'est né, aucun ne se détruit
unique = SingletonEssai.instance();
leve = '';
try
    f = SingletonEssai();
catch e
    leve = e.identifier;
end
assert(~isempty(leve) && isempty(vider()) && isvalid(unique));

% delete explicite : une seule fois
a = DestructeurEssai('explicite');
b = a;
delete(a);
assert(~isvalid(b) && isequal(vider(), {'explicite0'}));
delete(b);
clear a b
assert(isempty(vider()));

% Sealed n'est pas un destructeur ; l'appel explicite reste permis
a = DestructeurScelleEssai;
clear a
assert(isempty(vider()));
a = DestructeurScelleEssai;
delete(a);
assert(isequal(vider(), {'scelle'}) && ~isvalid(a));

% une erreur dans delete n'empêche pas la destruction
lastwarn('');
etat = warning('off', 'MatLibre:delete:erreur');
a = DestructeurEssai('fautif');
clear a
warning(etat);
assert(contains(lastwarn, 'delete en erreur') && isequal(vider(), {'fautif0'}));
a = DestructeurEssai('fautif');
leve = '';
try
    delete(a);
catch e
    leve = e.identifier;
end
assert(strcmp(leve, 'essai:delete') && ~isvalid(a));
vider();

% ObjectBeingDestroyed, avant delete, avec l'objet encore entier
a = DestructeurEssai('ecoute');
addlistener(a, 'ObjectBeingDestroyed', @(s, ~) noter(['adieu ' s.Nom]));
clear a
assert(isequal(vider(), {'adieu ecoute', 'ecoute0'}));

% un objet relu d'un fichier a son destructeur aussi
fichier = [tempname '.mat'];
a = DestructeurEssai('relu');
save(fichier, 'a');
clear a
vider();
load(fichier, 'a');
delete(fichier);
assert(strcmp(a.Nom, 'relu') && isempty(vider()));
clear a
assert(isequal(vider(), {'relu0'}));

% onCleanup et delete, du dernier créé au premier
melange();
assert(isequal(vider(), {'second0', 'tache', 'premier0'}));

disp('destructeurs : tout est bon');

function j = vider()
    global journalDestructeur
    j = journalDestructeur;
    journalDestructeur = {};
end

function noter(texte)
    global journalDestructeur
    journalDestructeur{end + 1} = texte;
end

function r = fabriquer(locale, rendue)
    l = DestructeurEssai(locale); %#ok<NASGU>
    r = DestructeurEssai(rendue);
end

function j = journalApres(~)
    global journalDestructeur
    j = journalDestructeur;
end

function f = avecImbriquee()
    o = DestructeurEssai('partagee');
    valeur = 7;
    f = @lire;
    function v = lire()
        v = valeur + 0 * numel(o.Nom);
    end
end

function echouer()
    o = DestructeurEssai('interrompue'); %#ok<NASGU>
    error('a:b', 'x');
end

function melange()
    p = DestructeurEssai('premier'); %#ok<NASGU>
    c = onCleanup(@() noter('tache')); %#ok<NASGU>
    s = DestructeurEssai('second'); %#ok<NASGU>
end
