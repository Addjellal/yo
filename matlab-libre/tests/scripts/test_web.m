% test_web.m — webread, webwrite et websave contre un serveur local.
%
% Le serveur, un tcpserver, et la requête, menée par curl depuis un fil de
% fond, vivent dans le même programme. Pendant que curl attend sa réponse,
% on lit la liste des processus : ni le mot de passe ni la clé n'y sont.
disp('--- requetes web ---');

%% ------------------------------------------ LE TEXTE QUE LIT « curl -K - »
o = weboptions('Username', 'moi', 'Password', 'a"b\c');
c = matlibre_web_config('http://x/?q=1', o, '', '');
assert(contains(c, ['url = "http://x/?q=1"' newline]));
assert(contains(c, ['user = "moi:a\"b\\c"' newline]), 'guillemets et barres obliques');
% Une fin de ligne s'échappe : la ligne de configuration reste une ligne.
o.Password = sprintf('a\nb\rc\td\ve');
c = matlibre_web_config('http://x', o, '', '');
assert(contains(c, ['user = "moi:a\nb\rc\td\ve"' newline]));
assert(c(end) == newline);
% La clé est un en-tête de plus ; sa valeur peut être un nombre.
o = weboptions('KeyName', 'duration', 'KeyValue', 7);
assert(contains(matlibre_web_config('http://x', o, '', ''), 'header = "duration: 7"'));
o = weboptions("KeyName", "X-Cle", "KeyValue", "abc");
assert(contains(matlibre_web_config("http://x", o, '', ''), 'header = "X-Cle: abc"'));
% Un Content-Type donné l'emporte ; une valeur vide supprime l'en-tête.
o = weboptions('HeaderFields', ["content-type" "text/plain"; "Expect" ""]);
c = matlibre_web_config('http://x', o, 'put', 'application/json');
assert(contains(c, 'header = "content-type: text/plain"') && ~contains(c, 'application/json'));
assert(contains(c, 'header = "Expect: "') && contains(c, 'request = "PUT"'));
c = matlibre_web_config('http://x', weboptions(), 'POST', 'application/json');
assert(contains(c, 'header = "Content-Type: application/json"') && ~contains(c, 'user ='));
% curl ne suit rien de lui-même : il dit où mène la redirection.
assert(contains(c, ['max-redirs = 0' newline]) && contains(c, '%{redirect_url}'));
% Deux adresses du même serveur, et toutes les façons de n'y être pas.
memes = {'http://x/a', 'http://X:80/b'; 'https://x:443', 'https://x?q'; ...
         'http://[::1]:80/', 'http://[::1]/b'; 'http://x/a', 'http://moi:p@x/b'};
autres = {'http://x/', 'https://x/'; 'https://x/', 'http://x/'; 'http://x/', 'http://x:81/'; ...
          'http://x/', 'http://y/?http://x/'; 'http://x/', 'http://x@y/'; ...
          'http://x/', 'http://x\@y/'; 'http://x/', 'http://x:80\@y/'; ...
          'http://x/', 'http://x.y/'; 'x/a', 'x/a'; 'http://x/', ''};
assert(all(cellfun(@matlibre_web_meme_origine, memes(:, 1), memes(:, 2))));
assert(~any(cellfun(@matlibre_web_meme_origine, autres(:, 1), autres(:, 2))));
% Une fin de ligne dans un en-tête en ferait un second.
o = weboptions('HeaderFields', {'X-A', sprintf('1\r\nX-B: 2')});
erreurAttendue(@() matlibre_web_config('http://x', o, '', ''), 'MatLibre:web:EnteteInvalide');
erreurAttendue(@() matlibre_web_config(['http://x' char(0)], weboptions(), '', ''), ...
               'MatLibre:web:CaractereNul');

%% ------------------------------------------- UNE COMMANDE ET SON ENTREE
% Une commande qui n'attend pas son texte ferme le tube : son code
% revient, le programme vit.
assert(matlibre_executer_entree('exit 3', repmat('x', 1, 1e6)) == 3);
assert(matlibre_executer_entree('exit 0', '') == 0);

[sansCurl, ~] = system('curl --version');
if sansCurl ~= 0
    disp('curl est absent : le reste ne se verifie pas ici.');
    disp('ok');
    return
end

% Un dossier temporaire à soi : on y voit ce qu'une requête laisse.
neuf = tempname();
mkdir(neuf);
variables = {'TMPDIR', 'TMP', 'TEMP'};
avant = cellfun(@(v) {getenv(v)}, variables);
posees = cellfun(@isenv, variables);
remettre = onCleanup(@() rendre(variables, avant, posees, neuf));
cellfun(@(v) setenv(v, neuf), variables);
assert(contains(tempdir(), neuf(end-10:end)));

% Les deux secrets portent des caractères que le shell, cmd.exe ou le
% fichier de configuration prendraient pour les leurs.
secret = ['motdepasse' sprintf('%d', randi(9, 1, 12))];
passe = [secret ' $HOME %PATH% "x" \n & ''é'];
cle = [secret 'cle "y" \ z'];

[s, port] = lancerServeur();
adresse = sprintf('http://127.0.0.1:%d', port);

%% ------------------------------------------------------------- WEBREAD
o = weboptions('Username', 'moi', 'Password', passe, 'KeyName', 'X-Cle', 'KeyValue', cle, ...
               'HeaderFields', {'X-Jeton', [secret 'jeton']}, 'Timeout', 60);
f = parfeval(@webread, 1, [adresse '/a[1-2]{b}?cle=' secret], o);
requete = lireRequete(s);
verifierProcessus(secret);
repondre(s, 'application/json', '{"a": 3}');
r = fetchOutputs(f);
assert(isequal(r, struct('a', 3)));
assert(startsWith(requete, ['GET /a[1-2]{b}?cle=' secret ' ']), 'adresse : %s', requete);
attendu = char(matlab.net.base64encode(unicode2native(['moi:' passe], 'UTF-8')));
assert(contains(requete, ['Authorization: Basic ' attendu]), 'le mot de passe arrive entier');
assert(contains(requete, sprintf('X-Cle: %s\r\n', cle)));
assert(contains(requete, sprintf('X-Jeton: %sjeton\r\n', secret)));
assert(rienNeReste(neuf), 'webread laisse un fichier derriere lui');

%% ------------------------------------------------------------ WEBWRITE
o = weboptions('Username', 'moi', 'Password', passe, 'Timeout', 60);
f = parfeval(@webwrite, 1, [adresse '/envoi'], struct('jeton', [secret 'corps']), o);
requete = lireRequete(s);
lignes = verifierProcessus(secret);
if isunix
    % Le corps est un fichier : il ne se lit que de l'utilisateur. Un autre
    % essai peut tourner sur la machine : le nôtre est dans notre dossier.
    chemin = regexp(lignes, ['@''?([^ '']*' neuf(end-10:end) '[^ '']*)corps'], 'tokens', 'once');
    assert(~isempty(chemin) && isfile([chemin{1} 'corps']));
    [~, droits] = system(['ls -ld ''' chemin{1} '''']);
    assert(startsWith(droits, 'drwx------'), 'droits du dossier : %s', droits);
end
repondre(s, 'text/plain', 'recu');
assert(strcmp(fetchOutputs(f), 'recu'));
assert(startsWith(requete, 'POST /envoi '));
assert(contains(requete, 'Content-Type: application/json'));
assert(endsWith(requete, ['{"jeton":"' secret 'corps"}']));
assert(rienNeReste(neuf), 'webwrite laisse un fichier derriere lui');

%% ------------------------------------------------------------- WEBSAVE
sortie = fullfile(neuf, 'page.txt');
f = parfeval(@websave, 1, sortie, [adresse '/page'], 'q', 'un chat', o);
requete = lireRequete(s);
verifierProcessus(secret);
repondre(s, 'text/plain', 'bonjour');
assert(strcmp(fetchOutputs(f), sortie) && strcmp(fileread(sortie), 'bonjour'));
assert(startsWith(requete, 'GET /page?q=un%20chat '));
delete(sortie);

%% -------------------------------------------------------- REDIRECTIONS
% Sur le même serveur, tout suit. Vers un autre port, ni mot de passe, ni
% clé, ni en-tête à soi, même si la redirection suivante ramène au premier.
[autre, portAutre] = lancerServeur();
adresseAutre = sprintf('http://127.0.0.1:%d', portAutre);
secrets = {'Authorization:', 'X-Cle:', 'X-Jeton:', secret};
o = weboptions('Username', 'moi', 'Password', passe, 'KeyName', 'X-Cle', 'KeyValue', cle, ...
               'HeaderFields', ["X-Jeton" [secret 'jeton']; "Accept" "text/x-essai"], ...
               'Timeout', 60);
f = parfeval(@webread, 1, [adresse '/un'], o);
lireRequete(s);
rediriger(s, 302, '/deux');
requete = lireRequete(s);
assert(startsWith(requete, 'GET /deux ') && all(cellfun(@(t) contains(requete, t), secrets)), ...
       'sur le meme serveur, la requete reste entiere : %s', requete);
rediriger(s, 307, [adresseAutre '/trois']);
requete = lireRequete(autre);
assert(startsWith(requete, 'GET /trois ') && contains(requete, 'Accept: text/x-essai'));
assert(~any(cellfun(@(t) contains(requete, t), secrets)), 'fuite : %s', requete);
rediriger(autre, 302, [adresse '/quatre']);
requete = lireRequete(s);
assert(startsWith(requete, 'GET /quatre '));
assert(~any(cellfun(@(t) contains(requete, t), secrets)), 'fuite au retour : %s', requete);
repondre(s, 'text/plain', 'arrive');
assert(strcmp(fetchOutputs(f), 'arrive'));

% « 307 » garde la méthode et le corps ; « 303 », et « 302 » après un POST,
% demandent un GET, sans corps ni type.
f = parfeval(@webwrite, 1, [adresse '/envoi'], struct('a', 1), o);
lireRequete(s);
rediriger(s, 307, [adresseAutre '/encore']);
requete = lireRequete(autre);
assert(startsWith(requete, 'POST /encore ') && endsWith(requete, '{"a":1}'));
assert(contains(requete, 'Content-Type: application/json') && ~contains(requete, secret));
rediriger(autre, 303, '/resultat');
requete = lireRequete(autre);
assert(startsWith(requete, 'GET /resultat ') && ~contains(requete, 'Content-'));
repondre(autre, 'text/plain', 'fait');
assert(strcmp(fetchOutputs(f), 'fait'));
f = parfeval(@webwrite, 1, [adresse '/envoi'], struct('a', 1), o);
lireRequete(s);
rediriger(s, 302, '/vu');
requete = lireRequete(s);
assert(startsWith(requete, 'GET /vu ') && ~contains(requete, 'Content-'));
assert(contains(requete, 'X-Cle:'));
repondre(s, 'text/plain', 'vu');
assert(strcmp(fetchOutputs(f), 'vu'));

% Les en-têtes d'une cellule peuvent être des chaînes, comme dans l'exemple de
% la page « weboptions ». Un POST qui devient un GET, puis un autre serveur.
o2 = weboptions('HeaderFields', {"X-Jeton", "jeton"; "Accept", 'text/x-essai'}, 'Timeout', 60);
f = parfeval(@webwrite, 1, [adresse '/chaines'], struct('a', 1), o2);
requete = lireRequete(s);
assert(contains(requete, 'X-Jeton: jeton'));
rediriger(s, 302, '/suite');
requete = lireRequete(s);
assert(startsWith(requete, 'GET /suite ') && contains(requete, 'X-Jeton: jeton'));
rediriger(s, 302, [adresseAutre '/ailleurs']);
requete = lireRequete(autre);
assert(contains(requete, 'Accept: text/x-essai') && ~contains(requete, 'X-Jeton'));
repondre(autre, 'text/plain', 'fin');
assert(strcmp(fetchOutputs(f), 'fin'));

% Un délai d'une classe entière vaut encore après une redirection : ce qui en
% reste, moins d'une demi-seconde, s'arrondissait à zéro, donc sans limite. Le
% serveur ne répond plus. Si la machine traîne, le premier délai joue déjà.
[muet, portMuet] = lancerServeur();
f = parfeval(@webread, 1, sprintf('http://127.0.0.1:%d/', portMuet), ...
             weboptions('Timeout', int32(2)));
try
    lireRequete(muet);
    pause(1.6);
    rediriger(muet, 302, '/muet');
catch
end
debut = tic;
while ~matlibre_futurepret(f) && toc(debut) < 60, pause(0.05); end
assert(matlibre_futurepret(f), 'plus de delai apres une redirection');
erreur = erreurDe(@() fetchOutputs(f));
assert(strcmp(erreur.identifier, 'MATLAB:webservices:CopyContentToDataStreamError'));
delete(muet);

% Un serveur ne fait pas lire un fichier de la machine, et un fichier déjà
% là n'est pas touché par une redirection qui échoue.
sortie = fullfile(neuf, 'garde.txt');
identifiant = fopen(sortie, 'w');
fprintf(identifiant, 'avant');
fclose(identifiant);
f = parfeval(@websave, 1, sortie, [adresse '/piege'], o);
lireRequete(s);
rediriger(s, 302, ['file://' strrep(sortie, '\', '/')]);
erreur = erreurDe(@() fetchOutputs(f));
assert(strcmp(erreur.identifier, 'MATLAB:webservices:CopyContentToDataStreamError'));
assert(strcmp(fileread(sortie), 'avant'));
delete(sortie);
delete(autre);
assert(rienNeReste(neuf), 'une redirection laisse un fichier derriere elle');

%% ------------------------------------------------- UNE REQUETE QUI ECHOUE
% Un refus du serveur, puis un port fermé : l'erreur dit la raison que
% donne curl, sans le mot de passe, et rien ne reste sur le disque.
f = parfeval(@webread, 1, [adresse '/refus'], o);
lireRequete(s);
ecrire(s, ['HTTP/1.1 403 Forbidden' 13 10 'Content-Length: 0' 13 10 ...
           'Connection: close' 13 10 13 10]);
erreur = erreurDe(@() fetchOutputs(f));
assert(contains(erreur.message, '403') && ~contains(erreur.message, secret));
delete(s);
envoi = @() webwrite([adresse '/perdu'], 'a', 1, o);
erreurAttendue(envoi, 'MATLAB:webservices:CopyContentToDataStreamError');
assert(rienNeReste(neuf), 'un echec laisse un fichier derriere lui');
if isunix
    % curl introuvable : une erreur, et non la mort du programme par SIGPIPE.
    chemins = getenv('PATH');
    setenv('PATH', neuf);
    erreur = erreurDe(@() webread(adresse, o));
    setenv('PATH', chemins);
    assert(strcmp(erreur.identifier, 'MATLAB:webservices:CopyContentToDataStreamError'));
    assert(contains(erreur.message, 'curl'));
end
clear remettre

disp('ok');

function rendre(variables, avant, posees, dossier)
    for k = 1:numel(variables)
        if posees(k)
            setenv(variables{k}, avant{k});
        else
            unsetenv(variables{k});
        end
    end
    rmdir(dossier, 's');
end

function tf = rienNeReste(dossier)
    contenu = dir(dossier);
    tf = all(ismember({contenu.name}, {'.', '..'}));
end

function texte = verifierProcessus(secret)
% Les lignes de commande où curl paraît ; aucune ligne, de curl ou du
% shell qui le lance, ne porte le secret.
% [Console]::WriteLine, car PowerShell peut couper une longue ligne, et le
% secret avec elle.
    if ispc
        commande = ['powershell -NoProfile -Command "Get-CimInstance Win32_Process | ' ...
                    'ForEach-Object { [Console]::WriteLine($_.CommandLine) }"'];
    else
        commande = 'ps -axww -o args';
    end
    [etat, texte] = system(commande);
    if etat ~= 0
        disp('la liste des processus ne se lit pas ici.');
        texte = '';
        return
    end
    assert(contains(texte, 'curl -K -'), 'curl ne parait pas dans la liste');
    assert(~contains(texte, secret), 'un secret parait dans la liste des processus');
end

function texte = lireRequete(s)
% La requête entière : ses en-têtes, puis le corps que Content-Length dit.
    texte = '';
    debut = tic;
    while true
        if s.NumBytesAvailable > 0
            octets = read(s, s.NumBytesAvailable, 'uint8');
            texte = [texte char(octets)];   %#ok<AGROW>
        end
        fin = strfind(texte, char([13 10 13 10]));
        if ~isempty(fin)
            taille = regexp(texte, 'Content-Length: (\d+)', 'tokens', 'once');
            if isempty(taille) || numel(texte) >= fin(1) + 3 + str2double(taille{1})
                return
            end
        end
        assert(toc(debut) < 60, 'requete jamais venue : %s', texte);
        pause(0.01);
    end
end

function repondre(s, type, corps)
    ecrire(s, [sprintf('HTTP/1.1 200 OK\r\nContent-Type: %s\r\n', type) ...
               sprintf('Content-Length: %d\r\nConnection: close\r\n\r\n', numel(corps)) corps]);
end

function rediriger(s, statut, adresse)
    ecrire(s, sprintf(['HTTP/1.1 %d Ailleurs\r\nLocation: %s\r\nContent-Length: 6\r\n' ...
                       'Connection: close\r\n\r\nbouge.'], statut, adresse));
end

function ecrire(s, texte)
    write(s, uint8(texte));
end

function [s, port] = lancerServeur()
    for essai = 1:50
        port = randi([20000 60000]);
        try
            s = tcpserver('127.0.0.1', port);
            return
        catch e
            if ~strcmp(e.identifier, 'MATLAB:networklib:tcpserver:cannotCreateObject')
                rethrow(e);
            end
        end
    end
    error('aucun port libre');
end

function e = erreurDe(f)
    try
        f();
    catch e
        return
    end
    error('aucune erreur');
end

function erreurAttendue(f, identifiant)
    e = erreurDe(f);
    assert(strcmp(e.identifier, identifiant), 'erreur %s au lieu de %s : %s', ...
           e.identifier, identifiant, e.message);
end
