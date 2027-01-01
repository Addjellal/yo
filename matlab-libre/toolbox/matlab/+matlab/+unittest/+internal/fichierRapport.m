function fichier = fichierRapport(fichier, extension)
%FICHIERRAPPORT Le fichier d'un rapport PDF ou Word (interne).
%   F = matlab.unittest.internal.fichierRapport(NOM, EXTENSION) rend le
%   chemin absolu de NOM, qui doit finir par EXTENSION ('.pdf'), et crée son
%   dossier. Un nom vide donne un fichier du dossier temporaire.
%
%   Exemple :
%      f = matlab.unittest.internal.fichierRapport('', '.pdf');
%      endsWith(f, '.pdf')    % 1
%
%   Voir aussi TEMPNAME, MATLAB.UNITTEST.INTERNAL.RAPPORTPDF.
    if ~ischar(fichier) && ~(isstring(fichier) && isscalar(fichier))
        error('MatLibre:unittest:fichier', 'The file name must be text.');
    end
    fichier = char(fichier);
    matlab.unittest.internal.exigerExtension(fichier, extension)
    if isempty(fichier)
        fichier = [tempname extension];
    end
    fichier = matlab.unittest.internal.absolu(fichier);
    matlab.unittest.internal.creerDossier(fileparts(fichier));
end
