function t = matlibre_depuis_excel(v)
%MATLIBRE_DEPUIS_EXCEL Les dates de numéros de série d'Excel.
%   T = MATLIBRE_DEPUIS_EXCEL(V) rend les dates que montre un classeur du
%   calendrier 1900 ; NaN donne NaT. Les jours s'affichent sans heure
%   quand aucun n'en a.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_depuis_excel(45292)      % 01-Jan-2024
%
%   Voir aussi MATLIBRE_VERS_EXCEL, DATETIME.
    v(v < 60) = v(v < 60) + 1;
    % Un numéro de série ne porte pas mieux que la milliseconde : sans
    % l'arrondi, 12:30:00 se lirait 12:29:59.999999.
    jours = floor(v);
    v = jours + round((v - jours) * 86400000) / 86400000;
    t = datetime(v, 'ConvertFrom', 'excel');
    if all(v(~isnan(v)) == floor(v(~isnan(v))))
        t.Format = 'dd-MMM-uuuu';
    end
end
