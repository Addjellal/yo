function matlibre_actualiser(o)
%OPCOND.MATLIBRE_ACTUALISER Remet un point d'accord avec son modèle.
%   OPCOND.MATLIBRE_ACTUALISER(O) est ce que fait UPDATE : les états et les
%   entrées que le modèle n'a plus s'en vont, ceux qu'il a de plus
%   s'ajoutent à la fin, avec leur valeur initiale, les autres gardent leur
%   valeur.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      op = operpoint(add_block(new_system('m'), 'integrator', 'x'));
%      opcond.matlibre_actualiser(op);
%      numel(op.States)                  % 1
%
%   Voir aussi OPERPOINT, OPERSPEC.
    modele = o.Model;
    if ~isempty(o.Modele)
        modele = o.Modele;
    end
    if isa(o, 'opcond.OperatingSpec')
        neuf = operspec(modele);
        sections = {'States', 'Inputs', 'Outputs'};
    else
        neuf = operpoint(modele);
        sections = {'States', 'Inputs'};
    end
    for nom = sections
        restent = [];
        neufs = neuf.(nom{1});
        pris = false(1, numel(neufs));
        for e = reshape(o.(nom{1}), 1, [])
            if strcmp(nom{1}, 'Outputs') && ~e.Racine
                restent = [restent; e]; %#ok<AGROW>
                continue
            end
            for k = find(~pris)
                if memeElement(e, neufs(k))
                    pris(k) = true;
                    restent = [restent; e]; %#ok<AGROW>
                    break
                end
            end
        end
        for k = find(~pris)
            restent = [restent; neufs(k)]; %#ok<AGROW>
        end
        o.(nom{1}) = restent;
    end
end

function oui = memeElement(a, b)
    oui = strcmp(a.Block, b.Block);
    if isa(a, 'opcond.StatePoint')
        oui = oui && strcmp(a.StateName, b.StateName) && strcmp(a.SampleType, b.SampleType) && ...
              a.Nx == b.Nx;
    elseif isa(a, 'opcond.InputPoint')
        oui = oui && a.Nu == b.Nu;
    else
        oui = oui && a.Ny == b.Ny;
    end
end
