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
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      o = weboptions('Timeout', 30, 'UserAgent', 'MatLibre');
%      o.Timeout                       % 30 : le delai passe a curl
%
%   Voir aussi WEBSAVE, WEBREAD, WEBWRITE, WEBOPTIONS, MATLIBRE_WEB_CONFIG.
    if nargin < 3 || isempty(reglages)
        reglages = weboptions();
    end
    if nargin < 4, methode = ''; end
    if nargin < 5, fichierCorps = ''; end
    if nargin < 6, typeMedia = ''; end

    dossier = matlibre_dossier_prive();
    menage = onCleanup(@() rmdir(dossier, 's'));
    journal = fullfile(dossier, 'erreurs');

    morceaux = {'curl', '-K -', '-o', citer(fichierSortie)};
    if isfield(reglages, 'CertificateFilename') && ~isempty(reglages.CertificateFilename)
        morceaux{end+1} = ['--cacert ' citer(reglages.CertificateFilename)];
    end
    if ~isempty(fichierCorps)
        morceaux{end+1} = ['--data-binary @' citer(fichierCorps)];
    end
    morceaux{end+1} = ['2>' citer(journal)];

    config = matlibre_web_config(url, reglages, methode, typeMedia);
    if matlibre_executer_entree(strjoin(morceaux, ' '), config) ~= 0
        raison = '';
        if isfile(journal), raison = strtrim(fileread(journal)); end
        error('MATLAB:webservices:CopyContentToDataStreamError', ...
              'The request to %s failed: %s', char(url), raison);
    end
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
