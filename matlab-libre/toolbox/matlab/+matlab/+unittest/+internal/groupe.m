function nom = groupe(test)
%GROUPE Le nom de la classe ou du fichier d'un test (interne).
%   NOM = matlab.unittest.internal.groupe(TEST), TEST étant un
%   matlab.unittest.Test : sa classe, ou le nom du fichier de fonctions ou
%   du script qui le contient.
%
%   Exemple :
%      t = matlab.unittest.Test('Essai/test', 'test', 'Essai', pwd, {}, '');
%      matlab.unittest.internal.groupe(t)    % 'Essai'
%
%   Voir aussi MATLAB.UNITTEST.TEST.
    nom = test.TestClass;
    if isempty(nom)
        nom = strtok(test.Name, '/');
    end
end
