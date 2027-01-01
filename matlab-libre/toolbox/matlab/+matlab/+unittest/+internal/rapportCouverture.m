function rapportCouverture(resultats, dossier, principale)
%RAPPORTCOUVERTURE Écrit un rapport de couverture en HTML (interne).
%   matlab.unittest.internal.rapportCouverture(RESULTATS, DOSSIER, PAGE)
%   écrit dans DOSSIER la page PAGE, le taux de chaque fichier d'un tableau
%   de matlab.coverage.Result, et dans son sous-dossier « files » une page
%   par fichier : son texte, ce qui a tourné et ce qui n'a pas tourné.
%
%   Exemple :
%      nargin('matlab.unittest.internal.rapportCouverture')    % 3
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.CODECOVERAGE.COVERAGEREPORT, MATLAB.COVERAGE.RESULT.
    dossier = matlab.unittest.internal.absolu(dossier);
    pages = fullfile(dossier, 'files');
    matlab.unittest.internal.creerDossier(pages);
    fichiers = arrayfun(@(r) char(r.Filename), resultats, 'UniformOutput', false);
    [racine, relatifs] = matlab.unittest.internal.dossierCommun(fichiers);
    instructions = coverageSummary(resultats, 'statement');
    fonctions = coverageSummary(resultats, 'function');
    matlab.unittest.internal.ecrireTexte(fullfile(dossier, 'report.css'), ...
        [matlab.unittest.internal.styleRapport() style()]);
    tout = sum(instructions, 1);
    corps = {'<header>', '<h1>MATLAB Code Coverage Report</h1>', ...
             sprintf(['<p class="when">%s &middot; %d file%s &middot; MatLibre %s, %s</p>'], ...
                     char(datetime('now')), numel(fichiers), pluriel(numel(fichiers)), ...
                     strtok(version), computer), '</header>'};
    corps = [corps, totaux(tout, sum(fonctions, 1))];
    if ~isempty(racine)
        corps{end + 1} = ['<p class="when">' ech(racine) '</p>'];
    end
    corps = [corps, {'<div class="wide">', '<table>', ...
                     ['<thead><tr><th>File</th><th>Statement</th><th></th><th>Executed</th>' ...
                      '<th>Missed</th><th>Function</th></tr></thead>'], '<tbody>'}];
    for k = 1:numel(fichiers)
        s = instructions(k, :);
        corps{end + 1} = sprintf(['<tr><td><a href="files/file%d.html">%s</a></td>' ...
                                  '<td>%s</td><td>%s</td><td>%d</td><td>%d</td>' ...
                                  '<td>%s</td></tr>'], ...
                                 k, ech(relatifs{k}), matlab.unittest.internal.taux(s), ...
                                 barre(s), s(1), s(2) - s(1), ...
                                 matlab.unittest.internal.taux(fonctions(k, :), true)); %#ok<AGROW>
        unFichier(fullfile(pages, sprintf('file%d.html', k)), principale, resultats(k), ...
                  relatifs{k}, s, fonctions(k, :));
    end
    corps = [corps, {'</tbody>', '</table>', '</div>'}];
    page = fullfile(dossier, principale);
    ecrirePage(page, 'MATLAB Code Coverage Report', 'report.css', corps);
    fprintf('MATLAB code coverage report has been saved to:\n %s\n', page);
end

function unFichier(page, principale, r, relatif, instructions, fonctions)
    corps = {'<header>', ['<p class="when"><a href="../' ech(principale) '">All files</a></p>'], ...
             ['<h1>' ech(relatif) '</h1>'], ...
             ['<p class="when">' ech(char(r.Filename)) '</p>'], '</header>'};
    corps = [corps, totaux(instructions, fonctions)];
    manques = find(r.Functions(:, 5) == 0)';
    if ~isempty(manques)
        noms = arrayfun(@(k) sprintf('<li><a href="#L%d">%s</a></li>', r.Functions(k, 1), ...
                                     ech(r.Names{k})), manques, 'UniformOutput', false);
        corps = [corps, {'<h2>Functions never called</h2>', '<ul>'}, noms, {'</ul>'}];
    end
    corps = [corps, {'<h2>Source code</h2>', ...
                     ['<p class="when"><span class="hit">Executed</span> ' ...
                      '<span class="miss">Not executed</span> ' ...
                      '&middot; the left margin counts the executions</p>'], ...
                     '<div class="wide">', '<table class="source">', '<tbody>'}, ...
             source(r), {'</tbody>', '</table>', '</div>'}];
    ecrirePage(page, [relatif ' - Code Coverage'], '../report.css', corps);
end

function rangees = source(r)
% Une rangée par ligne : ses passages, son numéro, son texte.
    try
        texte = fileread(char(r.Filename));
    catch
        rangees = {'<tr><td></td><td></td><td>The source file is not available.</td></tr>'};
        return;
    end
    lignes = regexp(texte, '\r?\n', 'split');
    if isempty(lignes{end})
        lignes(end) = [];
    end
    unites = r.Statements;
    rangees = cell(1, numel(lignes));
    premier = 1;
    for n = 1:numel(lignes)
        while premier <= size(unites, 1) && unites(premier, 3) < n
            premier = premier + 1;
        end
        morceaux = {};
        passages = [];
        fait = 0;
        k = premier;
        while k <= size(unites, 1) && unites(k, 1) <= n
            debut = 1;
            fin = numel(lignes{n});
            if unites(k, 1) == n
                debut = unites(k, 2);
                passages(end + 1) = unites(k, 5); %#ok<AGROW>
            end
            if unites(k, 3) == n
                fin = min(fin, unites(k, 4));
            end
            etat = 'hit';
            if unites(k, 5) == 0
                etat = 'miss';
            end
            blanc = find(lignes{n}(debut:fin) ~= ' ', 1) - 1;   % une ligne de suite
            if ~isempty(blanc)
                debut = debut + blanc;
                morceaux = [morceaux, {ech(lignes{n}(fait + 1:debut - 1)), ...
                                       ['<span class="' etat '">' ech(lignes{n}(debut:fin)) ...
                                        '</span>']}]; %#ok<AGROW>
                fait = fin;
            end
            k = k + 1;
        end
        compte = '';
        classe = '';
        if ~isempty(passages)
            compte = sprintf('%d', max(passages));
            if any(passages == 0)
                classe = ' class="lacking"';
            end
        end
        rangees{n} = sprintf('<tr id="L%d"%s><td>%s</td><td>%d</td><td>%s</td></tr>', n, classe, ...
                             compte, n, [morceaux{:}, ech(lignes{n}(fait + 1:end))]);
    end
end

function lignes = totaux(instructions, fonctions)
    lignes = {'<ul class="totals">', ...
              sprintf('<li><b>%s</b> Statement (%d of %d)</li>', ...
                      matlab.unittest.internal.taux(instructions), instructions), ...
              sprintf('<li><b>%s</b> Function (%d of %d)</li>', ...
                      matlab.unittest.internal.taux(fonctions), fonctions), '</ul>'};
end

function b = barre(compte)
    b = '';
    if compte(2) > 0
        b = sprintf(['<span class="bar" aria-hidden="true"><span style="width:%.1f%%">' ...
                     '</span></span>'], 100 * compte(1) / compte(2));
    end
end

function ecrirePage(fichier, titre, feuille, corps)
    haut = {'<!DOCTYPE html>', '<html lang="en">', '<head>', '<meta charset="utf-8">', ...
            '<meta name="viewport" content="width=device-width, initial-scale=1">', ...
            ['<title>' ech(titre) '</title>'], ['<link rel="stylesheet" href="' feuille '">'], ...
            '</head>', '<body>', '<main>'};
    matlab.unittest.internal.ecrireTexte(fichier, ...
        strjoin([haut, corps, {'</main>', '</body>', '</html>', ''}], newline));
end

function s = pluriel(n)
    s = '';
    if n ~= 1
        s = 's';
    end
end

function t = ech(t)
    t = matlab.unittest.internal.echapper(t);
end

function s = style()
    regles = { ...
        '.bar { display: inline-block; width: 8rem; height: 0.6rem; background: var(--bad); }', ...
        '.bar span { display: block; height: 100%; background: var(--ok); }', ...
        '.hit { background: color-mix(in srgb, var(--ok) 18%, transparent); }', ...
        '.miss { background: color-mix(in srgb, var(--bad) 24%, transparent); }', ...
        '.hit, .miss { color: var(--ink); }', ...
        '.source { width: auto; min-width: 100%; }', ...
        '.source td { border: 0; padding: 0 0.75rem; white-space: pre;', ...
        '  font: 0.8125rem/1.5 ui-monospace, monospace; }', ...
        '.source td:first-child { text-align: right; }', ...
        '.source td:nth-child(2) { color: var(--soft); user-select: none; }', ...
        '.source td:last-child { text-align: left; width: 100%; }', ...
        '.source .lacking td:nth-child(-n+2) { color: var(--bad); font-weight: 700; }', ...
        '.source tr:target { outline: 2px solid var(--part); }'};
    s = sprintf('%s\n', regles{:});
end
