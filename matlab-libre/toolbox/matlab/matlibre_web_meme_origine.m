function tf = matlibre_web_meme_origine(depart, suite)
%MATLIBRE_WEB_MEME_ORIGINE Deux adresses vont-elles au même serveur ?
%   TF = MATLIBRE_WEB_MEME_ORIGINE(A,B) est vrai si A et B ont le même
%   protocole, le même hôte et le même port, le port par défaut du
%   protocole valant celui qu'on écrit. Une requête redirigée ailleurs
%   n'emporte ni mot de passe, ni clé.
%
%   Dans le doute, c'est non : une adresse sans protocole, ou dont l'hôte
%   porte un caractère inattendu, n'a la même origine qu'aucune autre.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_web_meme_origine('http://x/a', 'http://X:80/b')     % 1
%      matlibre_web_meme_origine('http://x/a', 'https://x/a')       % 0
%
%   Voir aussi MATLIBRE_WEB_CURL, WEBOPTIONS.
    a = origine(depart);
    tf = ~isempty(a) && isequal(a, origine(suite));
end

function o = origine(url)
% Le protocole, l'hôte et le port, ou rien. L'hôte suit le dernier « @ » :
% « http://x\@y/ » va chez y, et non chez x.
    o = {};
    t = regexp(lower(char(url)), '^([a-z][a-z0-9+.-]*)://([^/?#]*)', 'tokens', 'once');
    if isempty(t) || ~isempty(regexp(t{2}, '[^\w.~!$&''()*+,;=:%@\[\]-]', 'once'))
        return
    end
    hote = regexp(t{2}, '^(?:.*@)?(\[[^\[\]@]*\]|[^:\[\]@]+)(?::(\d*))?$', 'tokens', 'once');
    if isempty(hote)
        return
    end
    port = '';
    if numel(hote) > 1, port = hote{2}; end
    if isempty(port)
        defaut = struct('http', '80', 'https', '443', 'ftp', '21', 'ftps', '990');
        if ~isfield(defaut, t{1}), return, end
        port = defaut.(t{1});
    end
    o = {t{1}, hote{1}, str2double(port)};
end
