function executerScript(fichierDuScript)
%EXECUTERSCRIPT Exécute un script de test dans son propre espace de travail.
%   matlab.unittest.internal.executerScript(FICHIER) lance le script : ses
%   variables naissent et meurent ici, loin de celles de l'appelant. Une
%   erreur, un assert qui échoue, font échouer le test.
%
%   Exemple :
%      % matlab.unittest.internal.executerScript('monTest.m')
%      disp('le lanceur de runtests l''appelle')
%
%   Voir aussi RUNTESTS, RUN.
    run(fichierDuScript);
end
