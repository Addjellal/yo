function texte = cobertura(resultats)
%COBERTURA Une mesure de couverture au format XML de Cobertura (interne).
%   TEXTE = matlab.unittest.internal.cobertura(RESULTATS) décrit un tableau
%   de matlab.coverage.Result selon la DTD « coverage-04 » de Cobertura : un
%   « package » par dossier, une « class » par fichier, une « method » par
%   fonction. Les chemins partent du dossier commun, que donne « source ».
%
%   Exemple :
%      t = matlab.unittest.internal.cobertura(matlab.coverage.Result.empty(1, 0));
%      contains(t, 'lines-valid="0"')    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.CODECOVERAGE.COBERTURAFORMAT.
    n = numel(resultats);
    fichiers = arrayfun(@(r) char(r.Filename), resultats, 'UniformOutput', false);
    [racine, relatifs] = matlab.unittest.internal.dossierCommun(fichiers);
    paquets = cell(1, n);
    lignes = cell(1, n);
    comptes = zeros(n, 2);
    for k = 1:n
        paquets{k} = fileparts(relatifs{k});
        lignes{k} = parLigne(resultats(k).Statements);
        comptes(k, :) = [sum(lignes{k}(:, 2) > 0), size(lignes{k}, 1)];
    end
    total = sum(comptes, 1);
    epoque = datetime(1970, 1, 1, 'TimeZone', 'UTC');
    sortie = {'<?xml version="1.0" encoding="UTF-8"?>', ...
              ['<!DOCTYPE coverage SYSTEM ' ...
               '"http://cobertura.sourceforge.net/xml/coverage-04.dtd">'], ...
              sprintf(['<coverage line-rate="%s" branch-rate="0" lines-covered="%d" ' ...
                       'lines-valid="%d" branches-covered="0" branches-valid="0" ' ...
                       'complexity="0" version="MatLibre %s" timestamp="%.0f">'], ...
                      part(total), total(1), total(2), strtok(version), ...
                      1000 * seconds(datetime('now', 'TimeZone', 'UTC') - epoque)), ...
              '  <sources>', ['    <source>' ech(racine) '</source>'], '  </sources>', ...
              '  <packages>'};
    for paquet = unique(paquets, 'stable')
        rangs = find(strcmp(paquets, paquet{1}));
        sortie{end + 1} = sprintf(['    <package name="%s" line-rate="%s" branch-rate="0" ' ...
                                   'complexity="0">'], ech(strrep(paquet{1}, '/', '.')), ...
                                  part(sum(comptes(rangs, :), 1))); %#ok<AGROW>
        sortie{end + 1} = '      <classes>'; %#ok<AGROW>
        for k = rangs
            sortie = [sortie, classe(resultats(k), relatifs{k}, lignes{k}, ...
                                     comptes(k, :))]; %#ok<AGROW>
        end
        sortie = [sortie, {'      </classes>', '    </package>'}]; %#ok<AGROW>
    end
    sortie = [sortie, {'  </packages>', '</coverage>', ''}];
    texte = strjoin(sortie, newline);
end

function s = classe(r, fichier, lignes, compte)
    [~, nom] = fileparts(fichier);
    s = {sprintf(['        <class name="%s" filename="%s" line-rate="%s" branch-rate="0" ' ...
                  'complexity="0">'], ech(nom), ech(fichier), part(compte)), ...
         '          <methods>'};
    % Chaque ligne va à la fonction la plus intérieure qui la contient : une
    % imbriquée commence après celle qui l'entoure, et l'emporte.
    de = zeros(size(lignes, 1), 1);
    for f = 1:size(r.Functions, 1)
        de(lignes(:, 1) >= r.Functions(f, 1) & lignes(:, 1) <= r.Ends(f)) = f;
    end
    for f = 1:size(r.Functions, 1)
        siennes = lignes(de == f, :);
        s{end + 1} = sprintf(['            <method name="%s" signature="()" line-rate="%s" ' ...
                              'branch-rate="0" complexity="0">'], ech(r.Names{f}), ...
                             part([sum(siennes(:, 2) > 0), size(siennes, 1)])); %#ok<AGROW>
        s = [s, {'              <lines>'}, balises(siennes, 16), ...
             {'              </lines>', '            </method>'}]; %#ok<AGROW>
    end
    s = [s, {'          </methods>', '          <lines>'}, balises(lignes, 12), ...
         {'          </lines>', '        </class>'}];
end

function s = balises(lignes, marge)
    s = cell(1, size(lignes, 1));
    for k = 1:numel(s)
        s{k} = sprintf('%s<line number="%d" hits="%d" branch="false"/>', blanks(marge), ...
                       lignes(k, 1), lignes(k, 2));
    end
end

function lignes = parLigne(unites)
% [ligne passages], une fois par ligne où commence une instruction.
    lignes = zeros(0, 2);
    if isempty(unites)
        return;
    end
    [numeros, ~, rangs] = unique(unites(:, 1));
    lignes = [numeros, accumarray(rangs(:), unites(:, 5), [], @max)];
end

function t = part(compte)
% Un taux entre 0 et 1 ; 1 quand il n'y avait rien à faire tourner.
    if compte(2) == 0
        t = '1';
    else
        t = sprintf('%.4g', compte(1) / compte(2));
    end
end

function t = ech(t)
    t = matlab.unittest.internal.echapper(char(t));
end
