function [pile, lignes] = pileDeTest(s, depuis, classes)
%PILEDETEST Les appels du code de test, sans ceux du cadre (interne).
%   [PILE, LIGNES] = matlab.unittest.internal.pileDeTest(S, DEPUIS, CLASSES)
%   garde, de la pile S (une structure file, name, line, telle que la rend
%   dbstack), les appels qui suivent celui de la fonction DEPUIS — toute la
%   pile si DEPUIS est vide —, jusqu'au lanceur exclu et sans les fonctions
%   de matlab.unittest. Une méthode n'a pas de fichier dans la pile : on la
%   rapporte à celui de la classe qui la définit, cherchée parmi CLASSES.
%   LIGNES en est le texte (« In fichier (nom) at ligne »).
%
%   Exemple :
%      s = struct('file', '', 'name', 'f', 'line', 3);
%      [p, l] = matlab.unittest.internal.pileDeTest(s, '', {});
%      l{1}    % 'In f at 3'
%
%   Voir aussi DBSTACK, MATLAB.UNITTEST.TESTCASE.
    pile = struct('file', {}, 'name', {}, 'line', {});
    lignes = {};
    debut = 1;
    if ~isempty(depuis)
        debut = find(strcmp({s.name}, depuis), 1) + 1;
        if isempty(debut)
            return;
        end
    end
    % Le dossier du cadre, lu dans la définition de TestCase : dans une
    % méthode, mfilename rend le fichier de l'appelant.
    cadre = fileparts(matlibre_methodesTest('matlab.unittest.TestCase').Fichier);
    interne = {'applyFixture', 'applyAndRun', 'createTemporaryFolder'};
    for k = debut:numel(s)
        fichier = s(k).file;
        nom = s(k).name;
        if strncmp(fichier, cadre, numel(cadre)) && ~isempty(fichier)
            [~, base] = fileparts(fichier);
            if strcmp(base, 'TestRunner')
                break;
            end
            continue;
        end
        if isempty(fichier)
            if strncmp(nom, 'cadre', 5) || any(strcmp(interne, nom))
                continue;
            end
            % Une méthode ou une fonction locale : la classe qui la définit.
            for c = 1:numel(classes)
                trouve = matlibre_lieuMethode(classes{c}, nom);
                if ~isempty(trouve{1})
                    [fichier, nom] = trouve{:};
                    break;
                end
            end
            if ~isempty(fichier) && strncmp(fichier, cadre, numel(cadre))
                continue;
            end
        end
        [~, base] = fileparts(fichier);
        if strncmp(nom, [base '>'], numel(base) + 1) && ~isempty(matlibre_methodesTest(base))
            nom = [base '.' nom(numel(base) + 2:end)];
        end
        pile(end + 1, 1) = struct('file', fichier, 'name', nom, 'line', s(k).line); %#ok<AGROW>
        if isempty(fichier)
            lignes{end + 1} = sprintf('In %s at %d', nom, s(k).line); %#ok<AGROW>
        else
            lignes{end + 1} = sprintf('In %s (%s) at %d', fichier, nom, s(k).line); %#ok<AGROW>
        end
    end
end
