function nom = matlibre_nom_abrege(donne, noms, fonction)
%MATLIBRE_NOM_ABREGE Le nom complet que ses premières lettres désignent.
%   NOM = MATLIBRE_NOM_ABREGE(DONNE,NOMS,FONCTION) cherche DONNE dans NOMS
%   sans tenir compte de la casse ; FONCTION sert aux messages d'erreur.
%   Fonction interne : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_nom_abrege('rel', {'AbsTol', 'RelTol'}, 'ddeset')      % 'RelTol'
%
%   Voir aussi DDESET, DDEGET, VALIDATESTRING.
    if ~ischar(donne) && ~isstring(donne)
        error(['MATLAB:' fonction ':NoPropName'], 'Expected a property name.');
    end
    donne = char(donne);
    exact = strcmpi(donne, noms);
    if any(exact)
        nom = noms{exact};
        return
    end
    k = find(strncmpi(donne, noms, numel(donne)));
    if isempty(k)
        error(['MATLAB:' fonction ':InvalidPropName'], 'Unrecognized property name ''%s''.', donne);
    elseif numel(k) > 1
        error(['MATLAB:' fonction ':AmbiguousPropName'], 'Ambiguous property name ''%s'' (%s).', ...
              donne, strjoin(reshape(noms(k), 1, []), ', '));
    end
    nom = noms{k};
end
