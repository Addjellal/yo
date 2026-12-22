function v = matlibre_valeurs(v, n, nom)
%OPCOND.MATLIBRE_VALEURS Vérifie un champ d'un point de fonctionnement.
%   V = OPCOND.MATLIBRE_VALEURS(V,N,NOM) rend V en colonne de N éléments,
%   en répétant un scalaire. Known et SteadyState rendent des logiques.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      opcond.matlibre_valeurs(1, 2, 'Known')     % [1; 1], des logiques
%
%   Voir aussi OPERPOINT, OPERSPEC.
    if ~(isnumeric(v) || islogical(v)) || ~isreal(v) || ...
       ~(isscalar(v) || numel(v) == n)
        error('Simulink:Linearize:InvalidOperatingValue', ...
              '%s must be a real vector of %d element(s).', nom, n);
    end
    v = double(v(:));
    if any(isnan(v))
        error('Simulink:Linearize:InvalidOperatingValue', '%s cannot be NaN.', nom);
    end
    if isscalar(v)
        v = repmat(v, n, 1);
    end
    if any(strcmp(nom, {'Known', 'SteadyState'}))
        v = v ~= 0;
    end
end
