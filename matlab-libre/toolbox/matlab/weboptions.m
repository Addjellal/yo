function options = weboptions(varargin)
%WEBOPTIONS Réglages d'une requête web.
%   O = WEBOPTIONS() rend les réglages par défaut. O = WEBOPTIONS(NOM,
%   VALEUR,...) en fixe. L'objet se passe ensuite à WEBREAD, WEBWRITE ou
%   WEBSAVE.
%
%   Les réglages reconnus : 'Timeout' (secondes), 'ContentType'
%   ('auto', 'text', 'json', 'raw'), 'MediaType' (le type envoyé),
%   'RequestMethod' ('auto', 'get', 'post', 'put', 'delete'),
%   'CharacterEncoding', 'UserAgent', 'Username', 'Password',
%   'KeyName' et 'KeyValue' (un en-tête de plus, pour la clé qu'un
%   service demande ; la valeur peut être un nombre), 'HeaderFields' (une
%   matrice de cellules ou de chaînes à deux colonnes ; une valeur vide
%   supprime l'en-tête) et 'CertificateFilename'.
%
%   Les identifiants, la clé et les en-têtes ne paraissent pas dans la
%   liste des processus de la machine pendant la requête. Si le serveur
%   redirige vers un autre hôte, un autre port ou un autre protocole, même
%   de http vers https, ils ne suivent pas : donner l'adresse finale.
%
%   Exemples :
%      o = weboptions('Timeout', 30, 'ContentType', 'json');
%      o.Timeout                       % 30
%      o.ContentType                   % 'json'
%      o = weboptions('KeyName', 'duration', 'KeyValue', 7);
%      o.KeyValue                      % 7
%
%   Voir aussi WEBREAD, WEBWRITE, WEBSAVE, URLREAD.
    defauts = struct('CharacterEncoding', 'auto', ...
                     'UserAgent', 'MatLibre', ...
                     'Timeout', 5, ...
                     'Username', '', ...
                     'Password', '', ...
                     'KeyName', '', ...
                     'KeyValue', '', ...
                     'HeaderFields', {{}}, ...
                     'ContentType', 'auto', ...
                     'ContentReader', [], ...
                     'MediaType', 'auto', ...
                     'RequestMethod', 'auto', ...
                     'ArrayFormat', 'csv', ...
                     'CertificateFilename', '');
    options = matlibre_lire_options(varargin, defauts);
end
