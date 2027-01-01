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
    c = matlab.unittest.internal.contenuRapport(resultats, groupes, diagnostics, o);
    fprintf('    Adding content to the test report.\n');
    corps = [entete(c), sommaire(c)];
    for g = 1:numel(c.Groupes)
        corps = [corps, {sprintf('<section>\n<h2 id="file%d">%s</h2>', g, ...
                                 matlab.unittest.internal.echapper(c.Groupes(g).Nom))}]; %#ok<AGROW>
        for t = 1:numel(c.Groupes(g).Tests)
            corps = [corps, unTest(c.Groupes(g).Tests(t))]; %#ok<AGROW>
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

function lignes = entete(c)
    lignes = {'<header>', ['<h1>' matlab.unittest.internal.echapper(c.Titre) '</h1>'], ...
              ['<p class="when">' c.Date ' &middot; ' c.Nombre ' &middot; ' c.Duree], ...
              [' &middot; ' c.Machine '</p>'], '</header>', '<ul class="totals">'};
    for k = 1:4
        lignes{end + 1} = sprintf('<li class="%s"><b>%d</b> %s</li>', classe(c.Etats{k}), ...
                                  c.Comptes(k), c.Etats{k}); %#ok<AGROW>
    end
    lignes{end + 1} = '</ul>';
end

function lignes = sommaire(c)
% Une ligne par classe ou par fichier.
    lignes = {'<div class="wide">', '<table>', ...
              ['<thead><tr><th>Test file</th><th>Passed</th><th>Failed</th>' ...
               '<th>Incomplete</th><th>Not run</th><th>Duration (s)</th></tr></thead>'], ...
              '<tbody>'};
    for g = 1:numel(c.Groupes)
        lignes{end + 1} = sprintf(['<tr><td><a href="#file%d">%s</a></td>%s' ...
                                   '<td>%.5g</td></tr>'], g, ...
                                  matlab.unittest.internal.echapper(c.Groupes(g).Nom), ...
                                  sprintf('<td>%d</td>', c.Groupes(g).Comptes), ...
                                  c.Groupes(g).Duree); %#ok<AGROW>
    end
    lignes = [lignes, {'</tbody>', '</table>', '</div>'}];
end

function lignes = unTest(t)
    lignes = {'<article>', ...
              sprintf(['<h3><span class="state %s">%s</span> %s ' ...
                       '<span class="time">%.5g s</span></h3>'], classe(t.Etat), t.Etat, ...
                      matlab.unittest.internal.echapper(t.Nom), t.Duree)};
    for d = t.Diagnostics
        lignes{end + 1} = ['<pre>' matlab.unittest.internal.echapper(d{1}) '</pre>']; %#ok<AGROW>
    end
    lignes{end + 1} = '</article>';
end

function c = classe(etat)
    c = lower(strrep(etat, ' ', ''));
end
