function t = matlibre_url_encoder(t)
%MATLIBRE_URL_ENCODER Encodage d'une valeur pour une adresse.
%   T = MATLIBRE_URL_ENCODER(TEXTE) remplace par %XX chaque octet UTF-8 qui
%   n'est ni une lettre sans accent, ni un chiffre, ni l'un des caractères
%   sûrs « -_.~ ».
%
%   Sans cela, un espace ou une esperluette dans une valeur couperait la
%   requête en deux : l'encodage n'est pas une politesse, c'est ce qui
%   sépare la donnée de la syntaxe.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_url_encoder('un chat&')   % 'un%20chat%26'
%      matlibre_url_encoder('été')        % '%C3%A9t%C3%A9'
%
%   Voir aussi WEBSAVE, WEBREAD, WEBWRITE.
    octets = double(unicode2native(char(t), 'UTF-8'));
    surs = ismember(octets, double(['A':'Z' 'a':'z' '0':'9' '-_.~']));
    morceaux = cell(1, numel(octets));
    for k = 1:numel(octets)
        if surs(k)
            morceaux{k} = char(octets(k));
        else
            morceaux{k} = sprintf('%%%02X', octets(k));
        end
    end
    t = [morceaux{:}];
    if isempty(t)
        t = '';
    end
end
