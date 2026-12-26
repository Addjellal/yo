function nom = matlibre_nom_valide(texte)
%MATLIBRE_NOM_VALIDE Fait d'un texte un nom de champ acceptable.
%   Les caractères qui ne peuvent pas figurer dans un nom, les lettres
%   accentuées comprises, deviennent des soulignés, et un nom qui commence
%   par un chiffre reçoit un « x » en tête : un champ de structure ne peut
%   pas commencer par un chiffre.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB —
%   c'est MATLAB.LANG.MAKEVALIDNAME qui y répond.
%
%   Exemple :
%      matlibre_nom_valide('a-b')      % 'a_b'
%      matlibre_nom_valide('2x')       % 'x2x'
%
%   Voir aussi MATLIBRE_XML_BALISE, GENVARNAME, ISVARNAME.
    nom = char(texte);
    lettres = (nom >= 'a' & nom <= 'z') | (nom >= 'A' & nom <= 'Z');
    nom(~(lettres | (nom >= '0' & nom <= '9') | nom == '_')) = '_';
    if isempty(nom)
        nom = 'x';
    elseif ~lettres(1)
        nom = ['x' nom];
    end
end
