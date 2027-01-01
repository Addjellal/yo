function matlibre_web_curl(url, fichierSortie, reglages, methode, fichierCorps, typeMedia)
%MATLIBRE_WEB_CURL Une requête web, menée par curl.
%   MATLIBRE_WEB_CURL(URL,FICHIER,REGLAGES) télécharge URL dans FICHIER.
%   REGLAGES est ce que rend WEBOPTIONS ; vide, ce sont les réglages par
%   défaut. MATLIBRE_WEB_CURL(URL,FICHIER,REGLAGES,METHODE,CORPS,TYPE)
%   envoie en plus le contenu du fichier CORPS, avec le type déclaré
%   TYPE et la méthode METHODE.
%
%   Rassembler ici la construction de la commande sert à ce que WEBSAVE
%   et WEBWRITE obéissent aux mêmes réglages : un délai, un agent, une
%   authentification ou un en-tête posés une fois valent pour les deux.
%
%   Ce que l'utilisateur a donné — adresse, identifiant, mot de passe,
%   en-têtes, clé — passe par l'entrée standard de curl, « -K - », et non
%   par sa ligne de commande : ps montre celle-ci à tout utilisateur de
%   la machine. N'y restent que les noms de fichiers.
%
%   Une redirection se suit ici, et non dans curl. Celui-ci ne retire que
%   le mot de passe quand elle mène à un autre hôte : la clé et les
%   en-têtes de REGLAGES y partiraient aussi. Ils restent au protocole, à
%   l'hôte et au port de l'adresse demandée ; au-delà, la requête
%   n'emporte que les en-têtes qui décrivent le contenu ou ce qu'on
%   accepte, et ne les reprend pas si une autre redirection la ramène.
%   Après un 303, ou un 301 ou un 302 en réponse à un POST, la requête
%   suivante est un GET sans corps (RFC 9110, section 15.4).
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      o = weboptions('Timeout', 30, 'UserAgent', 'MatLibre');
%      o.Timeout                       % 30 : le delai passe a curl
%
%   Voir aussi WEBSAVE, WEBREAD, WEBWRITE, WEBOPTIONS, MATLIBRE_WEB_CONFIG,
%   MATLIBRE_WEB_MEME_ORIGINE.
    if nargin < 3 || isempty(reglages)
        reglages = weboptions();
    end
    if nargin < 4, methode = ''; end
    if nargin < 5, fichierCorps = ''; end
    if nargin < 6, typeMedia = ''; end

    dossier = matlibre_dossier_prive();
    menage = onCleanup(@() rmdir(dossier, 's'));
    journal = fullfile(dossier, 'erreurs');
    reponse = fullfile(dossier, 'suite');

    fixes = {'curl', '-K -', '-o', citer(fichierSortie), ['>' citer(reponse)], ...
             ['2>' citer(journal)]};
    if isfield(reglages, 'CertificateFilename') && ~isempty(reglages.CertificateFilename)
        fixes{end+1} = ['--cacert ' citer(reglages.CertificateFilename)];
    end
    % En double : dans une classe entière, une demi-seconde qui reste à
    % attendre s'arrondit à zéro, et zéro veut dire sans limite.
    delai = [];
    if isfield(reglages, 'Timeout'), delai = double(reglages.Timeout); end

    % Le délai vaut pour la requête entière, redirections comprises.
    debut = tic;
    adresse = char(url);
    for saut = 0:REDIRECTIONS
        commande = fixes;
        if ~isempty(fichierCorps)
            commande{end+1} = ['--data-binary @' citer(fichierCorps)];   %#ok<AGROW>
        end
        if saut > 0 && ~isempty(delai) && isfinite(delai) && delai > 0
            reglages.Timeout = max(delai - toc(debut), 0.001);
        end
        config = matlibre_web_config(adresse, reglages, methode, typeMedia);
        if saut > 0
            % Ce que curl accepte d'une redirection, de lui-même : sans
            % cela, un serveur ferait lire un fichier de la machine.
            config = [config 'proto = "=http,https,ftp,ftps"' newline];   %#ok<AGROW>
        end
        code = matlibre_executer_entree(strjoin(commande, ' '), config);
        if code == 0
            return
        end
        if code ~= TROP_DE_REDIRECTIONS, break, end
        [statut, depart, suite] = lireSuite(reponse);
        if isempty(suite), break, end

        envoi = strcmpi(methode, 'POST') || (isempty(methode) && ~isempty(fichierCorps));
        if (any(statut == [301 302]) && envoi) || ...
           (statut == 303 && ~any(strcmpi(methode, {'GET', 'HEAD'})))
            methode = '';
            fichierCorps = '';
            typeMedia = '';
            reglages = garderEntetes(reglages, @(nom) ~startsWith(nom, 'content-'));
        end
        if ~matlibre_web_meme_origine(depart, suite)
            reglages = sansSecrets(reglages);
        end
        adresse = suite;
    end

    raison = '';
    if isfile(journal), raison = strtrim(fileread(journal)); end
    if code == TROP_DE_REDIRECTIONS
        raison = sprintf('more than %d redirects, or a redirect without an address.', ...
                         REDIRECTIONS);
    end
    error('MATLAB:webservices:CopyContentToDataStreamError', ...
          'The request to %s failed: %s', char(url), raison);
end

function n = REDIRECTIONS
% Autant que curl en suit de lui-même.
    n = 50;
end

function code = TROP_DE_REDIRECTIONS
% Le code de curl quand la limite, ici zéro, est atteinte.
    code = 47;
end

function [statut, depart, suite] = lireSuite(fichier)
% Ce que « write-out » a écrit : le code HTTP, l'adresse demandée, et celle
% où la réponse renvoie.
    lignes = strtrim(strsplit(fileread(fichier), newline));
    lignes(end+1:3) = {''};
    [statut, depart, suite] = deal(str2double(lignes{1}), lignes{2}, lignes{3});
end

function reglages = sansSecrets(reglages)
% Ce qui part vers un autre serveur : ni mot de passe, ni clé, ni en-tête
% à soi, hors ceux qui ne disent que le contenu ou ce qu'on accepte.
    for nom = {'Username', 'Password', 'KeyName', 'KeyValue'}
        reglages.(nom{1}) = '';
    end
    anodins = {'accept', 'accept-language', 'content-language', 'content-type', 'user-agent'};
    reglages = garderEntetes(reglages, @(nom) any(strcmp(nom, anodins)));
end

function reglages = garderEntetes(reglages, critere)
    if ~isfield(reglages, 'HeaderFields') || isempty(reglages.HeaderFields), return, end
    % Un tableau de chaînes, ou une cellule de textes ou de chaînes.
    champs = reglages.HeaderFields;
    garde = arrayfun(@(k) critere(lower(strtrim(char(champs{k, 1})))), 1:size(champs, 1));
    reglages.HeaderFields = champs(garde, :);
end

function t = citer(t)
% Un nom de fichier sur la ligne de commande, pour le shell. Sous POSIX,
% entre apostrophes : rien n'y est interprété, ni « $ », ni « ` », ni
% « \ ». Une apostrophe s'y écrit '\''. Sous Windows, cmd.exe ne connaît
% que les guillemets doubles, qu'un nom de fichier ne peut pas contenir.
    t = char(t);
    if ispc
        if any(t == '"')
            error('MATLAB:webservices:CannotOpenFile', 'Invalid file name: %s', t);
        end
        t = ['"' t '"'];
    else
        t = ['''' strrep(t, '''', '''\''''') ''''];
    end
end
