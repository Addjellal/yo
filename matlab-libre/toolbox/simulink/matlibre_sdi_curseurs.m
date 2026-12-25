function places = matlibre_sdi_curseurs(volet, places)
%MATLIBRE_SDI_CURSEURS Les curseurs d'un volet de l'inspecteur.
%   P = MATLIBRE_SDI_CURSEURS(VOLET) rend les instants des curseurs du volet
%   'inspect' ou 'compare', croissants : aucun, un ou deux.
%   MATLIBRE_SDI_CURSEURS(VOLET,P) les pose.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_sdi_curseurs('inspect', [1 2]);
%      matlibre_sdi_curseurs('inspect')         % [1 2]
%      matlibre_sdi_curseurs('inspect', []);
%
%   Voir aussi SIMULINK.SDI.SETCURSORPOSITIONS.
    switch lower(char(volet))
        case 'inspect'
            champ = 'curseursInspecter';
        case 'compare'
            champ = 'curseursComparer';
        otherwise
            error('MatLibre:sdi:Valeur', 'The view must be "inspect" or "compare".');
    end
    if nargin > 1
        matlibre_sdi_depot('poser', champ, reshape(places, 1, []));
    else
        places = matlibre_sdi_depot('lire', champ);
    end
end
