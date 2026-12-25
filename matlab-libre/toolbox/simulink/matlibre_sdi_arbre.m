function tous = matlibre_sdi_arbre(signaux, feuilles)
%MATLIBRE_SDI_ARBRE Les signaux d'un passage, enfants compris.
%   T = MATLIBRE_SDI_ARBRE(SIGNAUX) met à plat la cellule SIGNAUX : chaque
%   signal, suivi de ses enfants — les éléments d'un bus, les canaux d'un
%   vecteur, les parties réelle et imaginaire d'un complexe.
%   T = MATLIBRE_SDI_ARBRE(SIGNAUX,true) ne garde que ceux qui portent des
%   données à eux seuls, dans l'ordre : ce sont les signaux que compte et
%   numérote un SIMULINK.SDI.RUN. Un signal complexe en est un ; ses deux
%   parties n'en sont pas.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      numel(matlibre_sdi_arbre({}))              % 0
%
%   Voir aussi SIMULINK.SDI.RUN, SIMULINK.SDI.SIGNAL.
    if nargin < 2
        feuilles = false;
    end
    tous = {};
    for k = 1:numel(signaux)
        s = signaux{k};
        enfants = s.matlibre_enfants;
        if feuilles && ~s.matlibre_groupe
            tous{end + 1} = s; %#ok<AGROW>
            continue
        end
        if ~feuilles
            tous{end + 1} = s; %#ok<AGROW>
        end
        tous = [tous, matlibre_sdi_arbre(enfants, feuilles)]; %#ok<AGROW>
    end
end
