function v = matlibre_sf_typer(v, type)
%MATLIBRE_SF_TYPER La valeur d'une donnée de Stateflow, dans son type.
%   V = MATLIBRE_SF_TYPER(V,TYPE) convertit V dans TYPE : un nom de classe
%   de MATLAB, ou un type à virgule fixe de FIXDT. TYPE vide laisse V tel
%   quel. Un entier sature, comme les données d'un diagramme neuf.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_sf_typer(300, 'uint8')            % 255
%      double(matlibre_sf_typer(0.3, fixdt(1, 8, 2)))   % 0.25
%
%   Voir aussi STATEFLOW.DATA, FIXDT, CAST.
    if isempty(type)
        return
    elseif ~ischar(type)
        v = fi(double(v), type);
    elseif strcmp(type, 'logical')
        v = v ~= 0;
    else
        v = cast(v, type);
    end
end
