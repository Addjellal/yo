function config = matlibre_web_config(url, reglages, methode, typeMedia)
%MATLIBRE_WEB_CONFIG Le fichier de configuration que curl lit pour une requête.
%   C = MATLIBRE_WEB_CONFIG(URL,REGLAGES,METHODE,TYPE) rend le texte que
%   « curl -K - » lit sur son entrée : l'adresse, le délai, l'agent,
%   l'authentification et les en-têtes que demande REGLAGES, ce que rend
%   WEBOPTIONS. METHODE et TYPE, le type déclaré du corps, peuvent être
%   vides.
%
%   Chaque option tient sur une ligne, sa valeur entre guillemets. La
%   page de curl en donne les échappements : \\, \", \t, \n, \r et \v ;
%   toute autre valeur y passe telle quelle.
%
%   Un en-tête ne peut contenir ni fin de ligne ni caractère nul : ce qui
%   suivrait serait un en-tête de plus, que personne n'a demandé (RFC
%   9110, section 5.5). La requête est alors refusée.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      o = weboptions('KeyName', 'X-Cle', 'KeyValue', 7);
%      c = matlibre_web_config('http://x', o, '', '');
%      contains(c, 'header = "X-Cle: 7"')    % 1
%
%   Voir aussi MATLIBRE_WEB_CURL, WEBOPTIONS, MATLIBRE_EXECUTER_ENTREE.
    % globoff : des crochets ou des accolades dans une adresse sont les
    % siens, non une liste d'adresses a demander l'une apres l'autre.
    % max-redirs : curl ne suit aucune redirection, il dit ou elle mene, et
    % MATLIBRE_WEB_CURL decide de ce qui part vers cette adresse.
    lignes = {'silent', 'show-error', 'location', 'max-redirs = 0', ...
              'write-out = "%{http_code}\n%{url_effective}\n%{redirect_url}"', ...
              'fail', 'globoff', ligne('url', url)};

    delai = champ(reglages, 'Timeout');
    if ~isempty(delai) && isfinite(delai) && delai > 0
        lignes{end+1} = sprintf('max-time = %g', delai);
    end
    agent = champ(reglages, 'UserAgent');
    if ~videOuSansTexte(agent)
        lignes{end+1} = ligne('user-agent', entete(agent));
    end
    identifiant = champ(reglages, 'Username');
    if ~videOuSansTexte(identifiant)
        lignes{end+1} = ligne('user', [char(identifiant) ':' char(champ(reglages, 'Password'))]);
    end

    % « These header fields add to or replace fields automatically added » :
    % un Content-Type donné l'emporte sur celui que le corps ferait déclarer.
    entetes = champ(reglages, 'HeaderFields');
    declare = false;
    for k = 1:size(entetes, 1)
        nom = entete(entetes{k, 1});
        declare = declare || strcmpi(strtrim(nom), 'Content-Type');
        lignes{end+1} = ligne('header', [nom ': ' entete(entetes{k, 2})]);   %#ok<AGROW>
    end
    nomCle = champ(reglages, 'KeyName');
    if ~videOuSansTexte(nomCle)
        % Un nombre ou un booléen s'écrivent comme le fait STRING.
        valeurCle = string(champ(reglages, 'KeyValue'));
        if isempty(valeurCle), valeurCle = ""; end
        lignes{end+1} = ligne('header', [entete(nomCle) ': ' entete(valeurCle)]);
    end
    if ~isempty(typeMedia) && ~declare
        lignes{end+1} = ligne('header', ['Content-Type: ' entete(typeMedia)]);
    end
    if ~isempty(methode)
        lignes{end+1} = ligne('request', upper(entete(methode)));
    end
    config = [strjoin(lignes, newline) newline];
end

function v = champ(reglages, nom)
    v = [];
    if isfield(reglages, nom), v = reglages.(nom); end
end

function tf = videOuSansTexte(t)
    tf = isempty(t) || isempty(char(t));
end

function t = entete(t)
    t = char(t);
    if any(t == newline | t == char(13) | t == char(0))
        error('MatLibre:web:EnteteInvalide', ...
              'A header field cannot contain a line break or a null character.');
    end
end

function t = ligne(option, valeur)
    valeur = char(valeur);
    if any(valeur == char(0))
        error('MatLibre:web:CaractereNul', 'A web request cannot contain a null character.');
    end
    valeur = strrep(valeur, '\', '\\');
    valeur = strrep(valeur, '"', '\"');
    valeur = strrep(valeur, newline, '\n');
    valeur = strrep(valeur, char(13), '\r');
    valeur = strrep(valeur, sprintf('\t'), '\t');
    valeur = strrep(valeur, char(11), '\v');
    t = [option ' = "' valeur '"'];
end
