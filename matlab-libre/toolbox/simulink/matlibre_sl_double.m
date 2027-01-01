function oui = matlibre_sl_double(nom, valeur)
%MATLIBRE_SL_DOUBLE Dit si l'espace de base contredit une variable du dictionnaire.
%   OUI = MATLIBRE_SL_DOUBLE(NOM,VALEUR) est vrai quand l'espace de travail
%   de base porte une variable NOM qui n'est pas identique à la VALEUR
%   qu'en donne le dictionnaire de données d'un modèle. Identiques,
%   Simulink lit celle du dictionnaire ; différentes, il refuse.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      assignin('base', 'kDouble', 2);
%      matlibre_sl_double('kDouble', 2)      % false
%      matlibre_sl_double('kDouble', 3)      % true
%      evalin('base', 'clear kDouble');
%
%   Voir aussi SIMULINK.DATA.DICTIONARY, SIMULINK.DATA.EXISTSINGLOBAL.
    oui = false;
    if evalin('base', sprintf('exist(''%s'', ''var'')', nom)) == 1
        enBase = evalin('base', nom);
        oui = ~strcmp(class(enBase), class(valeur)) || ~isequaln(enBase, valeur);
    end
end
