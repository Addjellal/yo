function exigerExtension(fichier, extension)
%EXIGEREXTENSION Refuse un nom de fichier qui finit autrement (interne).
%   matlab.unittest.internal.exigerExtension(FICHIER, EXTENSION) ; un nom
%   vide passe, c'est un fichier temporaire.
%
%   Exemple :
%      matlab.unittest.internal.exigerExtension('rapport.pdf', '.pdf')
%
%   Voir aussi MATLAB.UNITTEST.INTERNAL.FICHIERRAPPORT.
    if ~isempty(fichier) && ~endsWith(fichier, extension, 'IgnoreCase', true)
        error('MatLibre:unittest:extension', 'The file name ''%s'' must end with ''%s''.', ...
              fichier, extension);
    end
end
