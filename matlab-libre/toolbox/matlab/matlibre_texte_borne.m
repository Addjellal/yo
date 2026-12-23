function texte = matlibre_texte_borne(borne)
%MATLIBRE_TEXTE_BORNE La borne d'un validateur, telle que l'écrit son message.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_texte_borne(2.5)     % '2.5'
%
%   Voir aussi MATLIBRE_VALIDER, MUSTBEGREATERTHAN.
    if (isnumeric(borne) || islogical(borne)) && isscalar(borne)
        texte = num2str(borne);
    elseif isnumeric(borne) || islogical(borne)
        texte = mat2str(borne);
    else
        texte = strjoin(cellstr(string(borne)), ', ');
    end
end
