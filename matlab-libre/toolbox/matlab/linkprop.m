classdef linkprop < handle
%LINKPROP Propriétés tenues égales d'un objet graphique à l'autre.
%   L = LINKPROP(OBJETS,'Propriete') lie une propriété de plusieurs objets
%   graphiques : la changer sur l'un la change sur tous. Au départ, tous
%   prennent la valeur du premier. LINKPROP(OBJETS,{'P1','P2'}) en lie
%   plusieurs.
%
%   Le lien dure autant que l'objet L : il faut le garder — dans une
%   variable, ou dans le UserData de la figure —, et l'effacer le rompt.
%
%   ADDTARGET(L,OBJETS) et REMOVETARGET(L,OBJETS) ajoutent et ôtent des
%   objets ; ADDPROP(L,'P') et REMOVEPROP(L,'P'), des propriétés.
%
%   Un nouvel appel sur les mêmes objets remplace le lien précédent.
%
%   Exemple :
%      h = plot([1 2 3], [1 4 9; 1 2 3]');
%      lien = linkprop(h, {'LineWidth', 'LineStyle'});
%      h(1).LineWidth = 3;
%      h(2).LineWidth                  % 3
%      addprop(lien, 'Marker');
%      set(h(2), 'Marker', 'o');
%      h(1).Marker                     % 'o'
%      close
%
%   Voir aussi LINKAXES, SET, GET.
    properties (SetAccess = private)
        Targets
        PropertyNames = {}
    end
    methods
        function lien = linkprop(objets, proprietes)
            if nargin < 2
                error('MATLAB:minrhs', 'Not enough input arguments.');
            end
            lien.Targets = enCellule(objets);
            lien.PropertyNames = reshape(cellstr(proprietes), 1, []);
            matlibre_lien(lien);
        end

        function addtarget(lien, objets)
        %ADDTARGET Lie aussi ces objets, qui prennent les valeurs du lien.
            lien.Targets = [lien.Targets, enCellule(objets)];
            matlibre_lien(lien);
        end

        function removetarget(lien, objets)
        %REMOVETARGET Libère ces objets.
            objets = enCellule(objets);
            gardes = true(1, numel(lien.Targets));
            for k = 1:numel(objets)
                gardes = gardes & ~cellfun(@(c) isequal(c, objets{k}), lien.Targets);
            end
            lien.Targets = lien.Targets(gardes);
            matlibre_lien(lien);
        end

        function addprop(lien, propriete)
        %ADDPROP Lie une propriété de plus.
            lien.PropertyNames = union(lien.PropertyNames, cellstr(propriete), 'stable');
            matlibre_lien(lien);
        end

        function removeprop(lien, propriete)
        %REMOVEPROP Libère une propriété.
            lien.PropertyNames = setdiff(lien.PropertyNames, cellstr(propriete), 'stable');
            matlibre_lien(lien);
        end
    end
end

function c = enCellule(objets)
    if iscell(objets)
        c = reshape(objets, 1, []);
    else
        c = arrayfun(@(h) h, reshape(objets, 1, []), 'UniformOutput', false);
    end
end
