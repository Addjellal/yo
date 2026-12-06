% profil.m — un script sous le profileur de MatLibre, et ce qu'il coûte.
%
%   MATLIBRE_SCRIPT=chemin/script.m build/bin/matlibre --path toolbox outils/profil.m
%
% Exécute le script dans son dossier, chronomètre la durée totale, puis
% le rejoue sous « profile on » et écrit les quarante fonctions qui
% coûtent le plus, temps total et temps propre. La nuit de l'intégration
% continue s'en sert sur le script du test du bureau qui pose et simule
% tous les blocs (gardé par MATLIBRE_ESSAI_BLOCS), sous les trois
% systèmes : la même liste d'un système à l'autre montre ce qui n'est lent
% que sur l'un d'eux.
%
% Exemple :
%   setenv('MATLIBRE_SCRIPT', 'essaiBlocs.m'); run('outils/profil.m')
%
% Voir aussi : profile, tic, toc, banc

script = getenv('MATLIBRE_SCRIPT');
if isempty(script)
    error('MatLibre:profil:SansScript', 'MATLIBRE_SCRIPT ne nomme aucun script.');
end
[dossier, nomScript] = fileparts(script);
if ~isempty(dossier)
    cd(dossier);
end

debut = tic;
evalc(nomScript);
fprintf('duree du script a la console : %.1f s\n', toc(debut));

profile on
evalc(nomScript);
profile off
infos = profile('info');
fonctions = infos.FunctionTable;
[~, ordre] = sort([fonctions.TotalTime], 'descend');
fprintf('%9s %9s %9s  %s\n', 'total', 'propre', 'appels', 'fonction');
for k = ordre(1:min(40, end))
    fprintf('%8.2fs %8.2fs %9d  %s\n', fonctions(k).TotalTime, fonctions(k).SelfTime, ...
            fonctions(k).NumCalls, fonctions(k).FunctionName);
end
