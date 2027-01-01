function rapportHTML(resultats, groupes, diagnostics, o)
%RAPPORTHTML Écrit un rapport de tests en HTML (interne).
%   matlab.unittest.internal.rapportHTML(RESULTATS, GROUPES, DIAGNOSTICS, O)
%   écrit le rapport d'un tableau de TestResult. GROUPES donne pour chacun
%   sa classe ou son fichier, DIAGNOSTICS une cellule de textes. O est une
%   structure : Destination, un fichier « .html » qui contiendra tout, ou un
%   dossier, vide pour un dossier temporaire ; MainFile, le nom de la page
%   du dossier ; Title ; Commandes, le texte de la fenêtre de commande.
%
%   Exemple :
%      nargin('matlab.unittest.internal.rapportHTML')    % 4
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.TESTREPORTPLUGIN, MATLAB.UNITTEST.TESTRESULT.
    fprintf('Generating test report. Please wait.\n');
    [page, dossier] = destination(o);
    fprintf('    Preparing content for the test report.\n');
    etats = repmat({'Not run'}, 1, numel(resultats));
    durees = zeros(1, numel(resultats));
    for i = 1:numel(resultats)
        r = resultats(i);
        durees(i) = r.Duration;
        if r.Failed
            etats{i} = 'Failed';
        elseif r.Incomplete
            etats{i} = 'Incomplete';
        elseif r.Passed
            etats{i} = 'Passed';
        end
    end
    fprintf('    Adding content to the test report.\n');
    corps = [entete(o.Title, etats, durees), sommaire(groupes, etats, durees)];
    for groupe = unique(groupes, 'stable')
        rangs = find(strcmp(groupes, groupe{1}));
        corps = [corps, {sprintf('<section>\n<h2 id="%s">%s</h2>', ancre(groupe{1}, groupes), ...
                                 matlab.unittest.internal.echapper(groupe{1}))}]; %#ok<AGROW>
        for i = rangs
            corps = [corps, unTest(resultats(i), etats{i}, diagnostics{i})]; %#ok<AGROW>
        end
        corps{end + 1} = '</section>'; %#ok<AGROW>
    end
    if ~isempty(o.Commandes)
        corps = [corps, {'<section>', '<h2>Command Window Output</h2>', ...
                         ['<pre>' matlab.unittest.internal.echapper(o.Commandes) '</pre>'], ...
                         '</section>'}];
    end
    fprintf('    Writing test report to file.\n');
    if isempty(dossier)
        feuille = sprintf('<style>\n%s</style>', matlab.unittest.internal.styleRapport());
    else
        feuille = '<link rel="stylesheet" href="report.css">';
        matlab.unittest.internal.ecrireTexte(fullfile(dossier, 'report.css'), ...
                                             matlab.unittest.internal.styleRapport());
    end
    titre = matlab.unittest.internal.echapper(char(o.Title));
    haut = {'<!DOCTYPE html>', '<html lang="en">', '<head>', '<meta charset="utf-8">', ...
            '<meta name="viewport" content="width=device-width, initial-scale=1">', ...
            ['<title>' titre '</title>'], feuille, '</head>', '<body>', '<main>'};
    texte = strjoin([haut, corps, {'</main>', '</body>', '</html>'}], newline);
    matlab.unittest.internal.ecrireTexte(page, [texte newline]);
    fprintf('Test report has been saved to:\n %s\n', page);
end

function [page, dossier] = destination(o)
% La page à écrire, et le dossier d'un rapport en plusieurs fichiers.
    but = char(o.Destination);
    dossier = '';
    if ~isempty(but) && ~isempty(regexpi(but, '\.html?$', 'once')) && ~isfolder(but)
        page = matlab.unittest.internal.absolu(but);
        matlab.unittest.internal.creerDossier(fileparts(page));
        return;
    end
    if isempty(but)
        but = tempname;
    end
    dossier = matlab.unittest.internal.absolu(but);
    matlab.unittest.internal.creerDossier(dossier);
    page = fullfile(dossier, char(o.MainFile));
end

function lignes = entete(titre, etats, durees)
    lignes = {'<header>', ['<h1>' matlab.unittest.internal.echapper(char(titre)) '</h1>'], ...
              sprintf(['<p class="when">%s &middot; %d test%s &middot; ' ...
                       '%.5g seconds testing time'], char(datetime('now')), numel(etats), ...
                      pluriel(numel(etats)), sum(durees)), ...
              sprintf(' &middot; MatLibre %s, %s</p>', strtok(version), computer), ...
              '</header>', '<ul class="totals">'};
    for etat = {'Passed', 'Failed', 'Incomplete', 'Not run'}
        lignes{end + 1} = sprintf('<li class="%s"><b>%d</b> %s</li>', classe(etat{1}), ...
                                  sum(strcmp(etats, etat{1})), etat{1}); %#ok<AGROW>
    end
    lignes{end + 1} = '</ul>';
end

function lignes = sommaire(groupes, etats, durees)
% Une ligne par classe ou par fichier.
    lignes = {'<div class="wide">', '<table>', ...
              ['<thead><tr><th>Test file</th><th>Passed</th><th>Failed</th>' ...
               '<th>Incomplete</th><th>Not run</th><th>Duration (s)</th></tr></thead>'], ...
              '<tbody>'};
    for groupe = unique(groupes, 'stable')
        siens = strcmp(groupes, groupe{1});
        n = cellfun(@(e) sum(siens & strcmp(etats, e)), ...
                    {'Passed', 'Failed', 'Incomplete', 'Not run'});
        lignes{end + 1} = sprintf(['<tr><td><a href="#%s">%s</a></td>%s' ...
                                   '<td>%.5g</td></tr>'], ancre(groupe{1}, groupes), ...
                                  matlab.unittest.internal.echapper(groupe{1}), ...
                                  sprintf('<td>%d</td>', n), sum(durees(siens))); %#ok<AGROW>
    end
    lignes = [lignes, {'</tbody>', '</table>', '</div>'}];
end

function lignes = unTest(r, etat, diagnostics)
    lignes = {'<article>', ...
              sprintf(['<h3><span class="state %s">%s</span> %s ' ...
                       '<span class="time">%.5g s</span></h3>'], classe(etat), etat, ...
                      matlab.unittest.internal.echapper(r.Name), r.Duration)};
    for d = diagnostics
        % Le cadre du rapport remplace les barres « ==== » de l'écran.
        texte = strjoin(regexp(d{1}, '^(?!={40,}$).*$', 'match', 'lineanchors', ...
                               'dotexceptnewline'), newline);
        lignes{end + 1} = ['<pre>' matlab.unittest.internal.echapper(texte) '</pre>']; %#ok<AGROW>
    end
    lignes{end + 1} = '</article>';
end

function s = pluriel(n)
    s = '';
    if n ~= 1
        s = 's';
    end
end

function c = classe(etat)
    c = lower(strrep(etat, ' ', ''));
end

function a = ancre(groupe, groupes)
    a = sprintf('file%d', find(strcmp(unique(groupes, 'stable'), groupe), 1));
end
