function matlibre_sdi_archiver(action, passage)
%MATLIBRE_SDI_ARCHIVER L'archive du Simulation Data Inspector.
%   MATLIBRE_SDI_ARCHIVER('remplacer',PASSAGE) met dans l'archive les
%   passages des simulations qui précèdent PASSAGE, et trace ses signaux à
%   la place des leurs : même case, même couleur, même trait. Un signal en
%   remplace un autre s'il sort du même bloc, du même port, du même canal,
%   et porte le même nom. MATLIBRE_SDI_ARCHIVER('limiter') efface les plus
%   anciens passages de l'archive, au-delà de sa limite.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      n = Simulink.sdi.getRunCount;
%      matlibre_sdi_archiver('limiter');
%      Simulink.sdi.getRunCount == n            % true
%
%   Voir aussi SIMULINK.SDI.SETAUTOARCHIVEMODE,
%   SIMULINK.SDI.SETARCHIVERUNLIMIT.
    passages = matlibre_sdi_depot('passages');
    if strcmp(action, 'remplacer')
        neufs = matlibre_sdi_arbre(passage.matlibre_signaux, true);
        for k = 1:numel(passages)
            p = passages{k};
            if p == passage || p.matlibre_archive || isempty(p.Model)
                continue
            end
            releguer(p, neufs);
            p.matlibre_poser('matlibre_archive', true);
        end
    end
    limite = matlibre_sdi_depot('lire', 'limite');
    if limite < 0
        return
    end
    archives = passages(cellfun(@(p) p.matlibre_archive, passages));
    for k = 1:numel(archives) - limite
        matlibre_sdi_depot('retirer', archives{k}.ID);
    end
end

% Les tracés du passage P passent aux signaux NEUFS qui leur répondent.
function releguer(p, neufs)
    for s = matlibre_sdi_arbre(p.matlibre_signaux, true)
        s = s{1}; %#ok<FXSET>
        if ~s.Checked
            continue
        end
        for n = neufs
            n = n{1}; %#ok<FXSET>
            if strcmp(n.BlockPath, s.BlockPath) && isequal(n.PortIndex, s.PortIndex) && ...
               isequal(n.Channel, s.Channel) && strcmp(n.Name, s.Name) && ...
               strcmp(n.Domain, s.Domain)
                n.matlibre_poser('matlibre_traces', ...
                                 union(n.matlibre_traces, s.matlibre_traces, 'rows'), ...
                                 'LineColor', s.LineColor, 'LineDashed', s.LineDashed, ...
                                 'LineWidth', s.LineWidth);
            end
        end
        s.Checked = false;
    end
end
