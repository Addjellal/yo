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
    % Le corps est un fichier : il ne se lit que de l'utilisateur.
    chemin = regexp(lignes, '@''?([^ '']*)corps', 'tokens', 'once');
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
    if ispc
        commande = ['powershell -NoProfile -Command "Get-CimInstance Win32_Process | ' ...
                    'ForEach-Object { $_.CommandLine }"'];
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
