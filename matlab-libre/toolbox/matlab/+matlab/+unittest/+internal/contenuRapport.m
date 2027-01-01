function c = contenuRapport(resultats, groupes, diagnostics, o)
%CONTENURAPPORT Ce que dit un rapport de tests, quel que soit son format (interne).
%   C = matlab.unittest.internal.contenuRapport(RESULTATS, GROUPES,
%   DIAGNOSTICS, O) range dans une structure ce que les rapports HTML, PDF
%   et Word mettent en page. GROUPES donne pour chaque TestResult sa classe
%   ou son fichier, DIAGNOSTICS une cellule de textes ; O porte Title, le
%   titre, et Commandes, le texte de la fenêtre de commande. C.Groupes a un
%   élément par classe ou par fichier : Nom, Comptes (passés, échoués,
%   incomplets, non lancés), Duree et Tests.
%
%   Exemple :
%      r = matlab.unittest.TestResult('Essai/test', true, false, 0.5);
%      o = struct('Title', 'Rapport', 'Commandes', '');
%      c = matlab.unittest.internal.contenuRapport(r, {'Essai'}, {{}}, o);
%      c.Groupes.Comptes    % 0 1 0 0
%
%   Voir aussi MATLAB.UNITTEST.INTERNAL.RAPPORTHTML, MATLAB.UNITTEST.INTERNAL.RAPPORTPDF.
    n = numel(resultats);
    etats = repmat({'Not run'}, 1, n);
    durees = zeros(1, n);
    for i = 1:n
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
    c.Titre = char(o.Title);
    c.Date = char(datetime('now'));
    c.Nombre = sprintf('%d tests', n);
    if n == 1
        c.Nombre = '1 test';
    end
    c.Duree = sprintf('%.5g seconds testing time', sum(durees));
    c.Machine = sprintf('MatLibre %s, %s', strtok(version), computer);
    c.Commandes = o.Commandes;
    c.Etats = {'Passed', 'Failed', 'Incomplete', 'Not run'};
    c.Comptes = cellfun(@(e) sum(strcmp(etats, e)), c.Etats);
    c.Groupes = struct('Nom', {}, 'Comptes', {}, 'Duree', {}, 'Tests', {});
    for groupe = unique(groupes, 'stable')
        siens = strcmp(groupes, groupe{1});
        tests = struct('Nom', {}, 'Etat', {}, 'Duree', {}, 'Diagnostics', {});
        for i = find(siens)
            % Le cadre du rapport remplace les barres « ==== » de l'écran.
            textes = cellfun(@sansBarres, diagnostics{i}, 'UniformOutput', false);
            tests(end + 1) = struct('Nom', resultats(i).Name, 'Etat', etats{i}, ...
                                    'Duree', durees(i), 'Diagnostics', {textes}); %#ok<AGROW>
        end
        comptes = cellfun(@(e) sum(siens & strcmp(etats, e)), c.Etats);
        c.Groupes(end + 1) = struct('Nom', groupe{1}, 'Comptes', comptes, ...
                                    'Duree', sum(durees(siens)), 'Tests', tests);
    end
end

function texte = sansBarres(texte)
    texte = strjoin(regexp(texte, '^(?!={40,}$).*$', 'match', 'lineanchors', ...
                           'dotexceptnewline'), newline);
end
