function texte = echapper(texte)
%ECHAPPER Un texte prêt pour un fichier XML ou HTML (interne).
%   TEXTE = matlab.unittest.internal.echapper(TEXTE) remplace &, <, > et
%   les guillemets par leurs entités, et par « ? » les caractères de
%   commande que XML 1.0 n'admet pas.
%
%   Exemple :
%      matlab.unittest.internal.echapper('a < b')    % 'a &lt; b'
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.XMLPLUGIN, STRREP.
    texte = strrep(texte, '&', '&amp;');
    texte = strrep(texte, '<', '&lt;');
    texte = strrep(texte, '>', '&gt;');
    texte = strrep(texte, '"', '&quot;');
    codes = double(texte);
    texte(codes < 32 & ~ismember(codes, [9 10 13])) = '?';
end
