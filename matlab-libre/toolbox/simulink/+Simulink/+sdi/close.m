function close(fichier)
%SIMULINK.SDI.CLOSE Ferme le Simulation Data Inspector.
%   SIMULINK.SDI.CLOSE ferme la fenêtre de l'inspecteur. Les données
%   restent : SIMULINK.SDI.VIEW les montre de nouveau.
%
%   SIMULINK.SDI.CLOSE(FICHIER), qui enregistre la session en la fermant,
%   est refusé : le format .mldatx est propre à MathWorks.
%   SIMULINK.SDI.EXPORTRUN écrit un passage dans un fichier .mat.
%
%   Exemple :
%      Simulink.sdi.close
%
%   Voir aussi SIMULINK.SDI.VIEW, SIMULINK.SDI.EXPORTRUN.
    if nargin > 0
        error('MatLibre:sdi:Fichier', ...
              ['MatLibre does not write Simulation Data Inspector sessions (''%s''): use ' ...
               'Simulink.sdi.exportRun with a MAT file.'], char(fichier));
    end
    matlibre_inspecteur('fermer');
end
