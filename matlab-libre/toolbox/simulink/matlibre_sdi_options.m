function o = matlibre_sdi_options(donnees, o)
%MATLIBRE_SDI_OPTIONS Lit les options nommées d'une fonction de l'inspecteur.
%   O = MATLIBRE_SDI_OPTIONS(ARGS,DEFAUTS) range les paires nom, valeur de
%   la cellule ARGS dans une structure, aux champs de DEFAUTS. Le nom d'une
%   option ne regarde pas la casse ; une option inconnue est une erreur.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      o = matlibre_sdi_options({'abstol', 2}, struct('AbsTol', 0, 'RelTol', 0));
%      o.AbsTol                      % 2
%
%   Voir aussi SIMULINK.SDI.COMPARERUNS.
    noms = fieldnames(o);
    if mod(numel(donnees), 2) == 1
        error('MatLibre:sdi:Option', 'Options must be given as name-value pairs.');
    end
    for k = 1:2:numel(donnees)
        nom = donnees{k};
        rang = [];
        if ischar(nom) || (isstring(nom) && isscalar(nom))
            rang = find(strcmpi(noms, char(nom)), 1);
        end
        if isempty(rang)
            error('MatLibre:sdi:Option', 'Unknown option; the options are: %s.', ...
                  strjoin(noms.', ', '));
        end
        o.(noms{rang}) = donnees{k + 1};
    end
end
