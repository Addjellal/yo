function figures = matlibre_sl_oscillo(resultat, modele, nom)
%MATLIBRE_SL_OSCILLO La fenêtre d'un Scope : les signaux qu'il a reçus.
%   MATLIBRE_SL_OSCILLO(RESULTAT,MODELE,NOM) ouvre la fenêtre du Scope NOM
%   du modèle MODELE, ou la met à jour si elle est ouverte, et y trace en
%   fonction du temps ce que la simulation RESULTAT (la sortie de SIM) lui
%   a fait parvenir : toutes ses entrées sur un même axe, une courbe par
%   élément de signal, comme le Scope de Simulink. Sans résultat de ce
%   modèle (RESULTAT vide, ou venu d'un autre modèle), la fenêtre s'ouvre
%   vide et dit qu'il faut simuler.
%
%   MATLIBRE_SL_OSCILLO(RESULTAT,MODELE) ouvre ou met à jour les fenêtres
%   de tous les Scopes du modèle : c'est ce que fait « Simuler » dans
%   l'éditeur du bureau. F = ... rend les numéros des figures.
%
%   MODELE est la valeur du modèle (new_system par valeur) ou son nom.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%   L'éditeur Simulink du bureau l'appelle au double-clic sur un Scope.
%
%   Exemple :
%      m = new_system('oscillo');
%      m = add_block(m, 'sine', 'Sine Wave');
%      m = add_block(m, 'scope', 'Scope');
%      m = add_line(m, 'Sine Wave', 'Scope');
%      r = sim(m, 2);
%      f = matlibre_sl_oscillo(r, m, 'Scope');
%      numel(f)                      % 1
%      close(f);
%
%   Voir aussi SIM, SIMPLOT, PLOT.
    persistent fenetres
    if isempty(fenetres)
        fenetres = containers.Map('KeyType', 'char', 'ValueType', 'double');
    end
    if ischar(modele) || isstring(modele)
        nomModele = char(modele);
        blocs = find_system(nomModele, 'SearchDepth', 1, 'BlockType', 'Scope');
        scopes = cellfun(@(c) c(numel(nomModele) + 2:end), blocs, 'UniformOutput', false);
    else
        nomModele = char(modele.nom);
        estScope = cellfun(@(b) strcmpi(b.type, 'scope'), modele.blocs);
        scopes = cellfun(@(b) b.nom, modele.blocs(estScope), 'UniformOutput', false);
    end
    if nargin >= 3
        scopes = {char(nom)};
    end
    if isempty(resultat) || ~isfield(resultat, 'signaux') || ...
       (isfield(resultat, 'blockName') && ~strcmp(char(resultat.blockName), nomModele))
        resultat = [];
    end
    figures = zeros(1, numel(scopes));
    for k = 1:numel(scopes)
        cle = [nomModele '/' scopes{k}];
        if isKey(fenetres, cle) && ishandle(fenetres(cle))
            figure(fenetres(cle));
        else
            figure;
            fenetres(cle) = get(gcf, 'Number');
        end
        set(gcf, 'Name', scopes{k});
        figures(k) = fenetres(cle);
        clf;
        tracer(resultat, scopes{k});
    end
end

function tracer(resultat, nom)
    if isempty(resultat)
        title(nom);
        text(0.5, 0.5, 'No simulation data: run the simulation.', ...
             'HorizontalAlignment', 'center');
        return
    end
    champ = regexprep(nom, '[^A-Za-z0-9_]', '_');
    if isempty(champ) || ~isletter(champ(1))
        champ = ['b_' champ];
    end
    t = resultat.temps;
    noms = {};
    hold on;
    for port = 1:64
        cle = champ;
        if port > 1
            cle = sprintf('%s_port%d', champ, port);
        end
        if ~isfield(resultat.signaux, cle)
            if port > 1, break; end
            continue
        end
        valeurs = resultat.signaux.(cle);
        valeurs = reshape(valeurs, numel(t), []);
        for j = 1:size(valeurs, 2)
            plot(t, valeurs(:, j));
            if size(valeurs, 2) > 1
                noms{end + 1} = sprintf('In%d(%d)', port, j); %#ok<AGROW>
            else
                noms{end + 1} = sprintf('In%d', port); %#ok<AGROW>
            end
        end
    end
    hold off;
    grid on;
    title(nom);
    xlabel('Time');
    if numel(t) > 1
        xlim([t(1) t(end)]);
    end
    if numel(noms) > 1
        legend(noms);
    end
end
